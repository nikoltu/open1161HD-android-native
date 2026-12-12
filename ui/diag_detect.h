#pragma once
// The read-only DIAG detectors (econ/unit invariants, movement anomalies, order thrash,
// aiscript_stall, trig_stall, perf_hitch), shared by the game UI (ui.h diag_frame_tick) and
// the desktop test host (tools/oetest.cpp --diag). They only read the committed state.
#include <chrono>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace bwgame {
namespace diag_detect {

enum class Sev { info, warn, error, fatal };   // same order as bwgame::diag::Sev

struct detector {
	using DSev = Sev;
	using sink_t = std::function<void(long frame, const char* cat, Sev sev, const char* code, const std::string& msg, const std::string& data)>;
	sink_t sink;
	std::function<std::vector<int>()> players;   // players whose triggers trig_stall watches; empty = 0..7

	std::unordered_set<uint64_t> diag_seen;
	std::unordered_map<uint64_t, uint32_t> trig_since;
	long long last_tick_us = 0, avg_us = 0;
	int ticks = 0;
	uint32_t last_hitch_f = 0, prev_frame = 0xffffffffu;

	bool once(uint32_t kind, uint32_t id) { return diag_seen.insert(((uint64_t)kind << 32) | id).second; }
	void emit(long frame, const char* cat, Sev sev, const char* code, const std::string& msg, const std::string& data = std::string()) {
		if (sink) sink(frame, cat, sev, code, msg, data);
	}
	void reset() { diag_seen.clear(); mvs.clear(); trig_since.clear(); }
	std::vector<int> trig_players() {
		if (players) return players();
		return {0, 1, 2, 3, 4, 5, 6, 7};
	}

	struct mv_t {
		xy prev{};               // last-frame committed position
		uint32_t epoch = 0;      // st.current_frame+1 of last touch (0 == never seen -> no prev)
		uint16_t stuck = 0;      // consecutive ordered-but-not-moving frames
		int16_t last_cx = -32768, last_cy = 0; // last DISTINCT tile pushed to the ring
		int16_t ring_x[6] = {0}, ring_y[6] = {0}; uint8_t rhead = 0, rcnt = 0; // distinct-cell trail
		uint8_t to1 = 255, to2 = 255, flips = 0; // order_thrash: last two distinct orders + flip count
	};
	std::unordered_map<uint32_t, mv_t> mvs;

	static bool order_thrash_ok(int oid) {
		switch (oid) {
		case (int)Orders::AttackUnit: case (int)Orders::MoveToAttack: case (int)Orders::AttackMove:
		case (int)Orders::AttackDefault: case (int)Orders::AttackFixedRange: case (int)Orders::AttackTile:
		case (int)Orders::Follow: case (int)Orders::Patrol:
		case (int)Orders::MoveToMinerals: case (int)Orders::WaitForMinerals: case (int)Orders::MiningMinerals:
		case (int)Orders::ReturnMinerals: case (int)Orders::MoveToGas: case (int)Orders::WaitForGas:
		case (int)Orders::HarvestGas: case (int)Orders::ReturnGas: case (int)Orders::Harvest1:
		case (int)Orders::Harvest2: case (int)Orders::ResetHarvestCollision: case (int)Orders::ResetCollision:
		case (int)Orders::HealMove: case (int)Orders::MedicHeal: case (int)Orders::MedicHealToIdle:
		case (int)Orders::InterceptorAttack: case (int)Orders::InterceptorReturn:
		case (int)Orders::Guard: case (int)Orders::PlayerGuard: case (int)Orders::Nothing:
			return false; // excluded (legit fast alternation / idle-revert)
		default: return true;
		}
	}

	template<typename state_t, typename funcs_t>
	void tick(state_t& st, funcs_t& sf) {
		using namespace bwgame;
		// a frame counter going backwards is a new game in the same process
		if ((uint32_t)st.current_frame < prev_frame) reset();
		prev_frame = (uint32_t)st.current_frame;
		long cf = (long)st.current_frame;
		{
			int64_t now_us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
			if (last_tick_us) {
				int64_t dt = now_us - last_tick_us;
				avg_us = avg_us ? (avg_us * 15 + dt) / 16 : dt;
				if (ticks > 120 && dt > avg_us * 3 && dt > 50000 && (uint32_t)st.current_frame - last_hitch_f > 60) {
					last_hitch_f = (uint32_t)st.current_frame;
					emit(cf, "perf", DSev::warn, "PERF_HITCH", "single-frame time spike",
						"\"frame_us\":" + std::to_string(dt) + ",\"avg_us\":" + std::to_string(avg_us));
				}
			}
			last_tick_us = now_us; ++ticks;
		}
		for (int p = 0; p < 12; ++p) {
			// econ_invariant (B3): negative resources / supply above the legal cap. A small
			// tolerance over 200 absorbs the transient Zerg morph-completion overshoot.
			if (st.current_minerals[p] < 0 && once(1, (uint32_t)p))
				emit(cf, "econ", DSev::error, "ECON_MINERALS_NEG",
					"player minerals went negative", "\"player\":" + std::to_string(p) + ",\"minerals\":" + std::to_string(st.current_minerals[p]));
			if (st.current_gas[p] < 0 && once(2, (uint32_t)p))
				emit(cf, "econ", DSev::error, "ECON_GAS_NEG",
					"player gas went negative", "\"player\":" + std::to_string(p) + ",\"gas\":" + std::to_string(st.current_gas[p]));
			for (int rc = 0; rc < 3; ++rc)
				if (st.supply_used[p][rc].integer_part() > 216 && once(3, (uint32_t)(p * 4 + rc)))
					emit(cf, "econ", DSev::error, "ECON_SUPPLY_OVERFLOW",
						"supply_used above the legal cap", "\"player\":" + std::to_string(p) + ",\"race\":" + std::to_string(rc) +
						",\"used\":" + std::to_string(st.supply_used[p][rc].integer_part()) +
						",\"avail\":" + std::to_string(st.supply_available[p][rc].integer_part()));
			// unit sweep: off-map position + hp/energy over the unit's own maximum.
			for (unit_t* u : ptr(st.player_units[p])) {
				uint32_t id = (uint32_t)sf.get_unit_id(u).raw_value;
				if (!sf.is_in_map_bounds(u->position) && once(4, id))
					emit(cf, "unit", DSev::error, "UNIT_OFFMAP",
						"unit position is outside the map", "\"unit\":" + std::to_string(id) +
						",\"pos\":[" + std::to_string(u->position.x) + "," + std::to_string(u->position.y) + "]");
				if (sf.unit_max_hp(u).integer_part() > 0
				    && u->hp.integer_part() > sf.unit_max_hp(u).integer_part() + 1 && once(5, id))
					emit(cf, "unit", DSev::error, "UNIT_HP_OVER_MAX",
						"unit hp exceeds its type maximum", "\"unit\":" + std::to_string(id) +
						",\"hp\":" + std::to_string(u->hp.integer_part()) + ",\"max\":" + std::to_string(sf.unit_max_hp(u).integer_part()));
				if (u->energy.integer_part() > sf.unit_max_energy(u).integer_part() + 1 && once(6, id))
					emit(cf, "unit", DSev::warn, "UNIT_ENERGY_OVER_MAX",
						"unit energy exceeds its maximum", "\"unit\":" + std::to_string(id) +
						",\"energy\":" + std::to_string(u->energy.integer_part()) + ",\"max\":" + std::to_string(sf.unit_max_energy(u).integer_part()));
				// ---- movement-anomaly detectors (Cat 2): teleport / stuck / oscillate ------
				// Compare the committed position against the harness-owned previous frame.
				// Read-only; each fault de-duped per unit. Detectors gate on top_speed>0 so
				// immobile buildings never fire (their entries still exist but GC reclaims them).
				{
					mv_t& mv = mvs[id];
					bool had_prev = mv.epoch != 0;
					xy pos = u->position;
					int oid = u->order_type ? (int)u->order_type->id : -1;
					int top = u->flingy_top_speed.integer_part();
					// one-frame relocations that are legitimate, not a teleport bug.
					bool warp_ok = sf.u_loaded(u)
						|| oid == (int)Orders::CastRecall || oid == (int)Orders::Teleport
						|| oid == (int)Orders::WarpIn || oid == (int)Orders::ArchonWarp
						|| oid == (int)Orders::DarkArchonMeld || oid == (int)Orders::EnterNydusCanal
						|| oid == (int)Orders::EnterTransport || oid == (int)Orders::Unload
						|| oid == (int)Orders::MoveUnload || oid == (int)Orders::Pickup4
						|| oid == (int)Orders::PickupTransport || oid == (int)Orders::PickupBunker
						|| oid == (int)Orders::Burrowing || oid == (int)Orders::Unburrowing
						|| oid == (int)Orders::BuildingLiftoff || oid == (int)Orders::LiftingOff
						|| oid == (int)Orders::BuildingLand || oid == (int)Orders::DroneLand
						|| oid == (int)Orders::DroneLiftOff;
					// 2a teleport: single-frame jump beyond 4x top speed AND beyond a 128px (4-tile)
					// absolute floor. The floor kills the benign micro-snaps a normal melee makes
					// -- larva wiggle, worker mineral/harvest collision resets (orders Larva /
					// MoveToMinerals / MiningMinerals / ResetHarvestCollision, all measured <=92px on
					// a 5-min bot-vs-AI run) -- while any real teleport (Recall, blink, a placement
					// bug) moves hundreds of pixels and still trips.
					if (had_prev && top > 0 && !warp_ok) {
						int dist = sf.xy_length(pos - mv.prev);
						if (dist > top * 4 && dist > 128 && once(7, id))
							emit(cf, "unit", DSev::warn, "UNIT_TELEPORT",
								"single-frame displacement exceeds 4x top speed",
								"\"unit\":" + std::to_string(id) + ",\"dist\":" + std::to_string(dist) +
								",\"top\":" + std::to_string(top) + ",\"order\":" + std::to_string(oid) +
								",\"from\":[" + std::to_string(mv.prev.x) + "," + std::to_string(mv.prev.y) +
								"],\"to\":[" + std::to_string(pos.x) + "," + std::to_string(pos.y) + "]");
					}
					// 2c stuck: an explicit Move/AttackMove order (Follow excluded -- a follower
					// legitimately parks next to a stationary leader) with a distinct target, yet
					// zero displacement for STUCK_FRAMES. Any 1px collision-jostle resets the
					// counter, so brief chokepoint congestion (which micro-jitters) never reaches
					// the threshold -- only a truly frozen unit does. 120 frames ~= 5 s at fastest.
					// Split by path: no route == UNIT_UNREACHABLE (info, expected on a walled goal);
					// a real path yet no progress == UNIT_STUCK (warn, the engine-fault signal).
					bool stuck_order = oid == (int)Orders::Move || oid == (int)Orders::AttackMove
						|| oid == (int)Orders::MoveToAttack;
					if (had_prev && top > 0 && stuck_order && u->move_target.pos != pos && pos == mv.prev) {
						if (++mv.stuck == 120) {
							bool no_path = u->path == nullptr;
							std::string d = "\"unit\":" + std::to_string(id) + ",\"pos\":[" + std::to_string(pos.x) + "," +
								std::to_string(pos.y) + "],\"target\":[" + std::to_string(u->move_target.pos.x) + "," +
								std::to_string(u->move_target.pos.y) + "],\"order\":" + std::to_string(oid);
							if (no_path && once(10, id))
								emit(cf, "unit", DSev::info, "UNIT_UNREACHABLE",
									"unit ordered to move but has no path to the target", d);
							else if (!no_path && once(8, id))
								emit(cf, "unit", DSev::warn, "UNIT_STUCK",
									"unit has a path yet has not advanced for 120 frames", d);
						}
					} else mv.stuck = 0;
					// 2d oscillate: under a persistent move/attack/follow order, the unit re-enters
					// a tile it already visited >=2 times within the last 6 DISTINCT-cell
					// transitions (net-zero pathing thrash). Distinct-cell trail avoids counting a
					// slow crossing. Follow is kept here (orbit thrash is a real anomaly) but the
					// >=3-visit threshold makes normal leader-following a non-issue.
					bool moving_order = stuck_order || oid == (int)Orders::Follow;
					if (moving_order) {
						int16_t cx = (int16_t)(pos.x / 32), cy = (int16_t)(pos.y / 32);
						if (cx != mv.last_cx || cy != mv.last_cy) {
							int revisits = 0;
							for (int i = 0; i < mv.rcnt; ++i)
								if (mv.ring_x[i] == cx && mv.ring_y[i] == cy) ++revisits;
							mv.ring_x[mv.rhead] = cx; mv.ring_y[mv.rhead] = cy;
							mv.rhead = (uint8_t)((mv.rhead + 1) % 6); if (mv.rcnt < 6) ++mv.rcnt;
							mv.last_cx = cx; mv.last_cy = cy;
							if (revisits >= 2 && once(9, id))
								emit(cf, "unit", DSev::warn, "UNIT_OSCILLATE",
									"unit thrashing between tiles under a move order",
									"\"unit\":" + std::to_string(id) + ",\"cell\":[" + std::to_string(cx) + "," +
									std::to_string(cy) + "],\"revisits\":" + std::to_string(revisits + 1) +
									",\"order\":" + std::to_string(oid));
						}
					} else { mv.rcnt = 0; mv.rhead = 0; mv.last_cx = -32768; }
					// order_thrash (B7): the unit's order strictly alternates A<->B for many frames
					// = AI/bot indecision (re-issuing conflicting commands). Only counts when BOTH
					// alternating orders are non-combat/non-harvest (those flip legitimately).
					if (oid != mv.to1) {
						if (oid == mv.to2 && mv.to1 != 255) { if (mv.flips < 255) ++mv.flips; }
						else mv.flips = 0;             // a third order breaks the A<->B cycle
						mv.to2 = mv.to1; mv.to1 = (uint8_t)oid;
						if (mv.flips >= 12 && order_thrash_ok(mv.to1) && order_thrash_ok(mv.to2)
						    && once(17, id))
							emit(cf, "unit", DSev::warn, "ORDER_THRASH",
								"unit order alternates between two commands (AI/bot indecision)",
								"\"unit\":" + std::to_string(id) + ",\"order_a\":" + std::to_string(mv.to1) +
								",\"order_b\":" + std::to_string(mv.to2) + ",\"flips\":" + std::to_string(mv.flips));
					}
					mv.prev = pos; mv.epoch = (uint32_t)st.current_frame + 1;
				}
			}
		}
		// aiscript_stall (Cat 1b): an AI thread parked on the SAME wait_build/wait_train gate
		// for too long -- the "town making no progress" fault. Rides the engine's OWN
		// block_since tracking (bwgame.h ai_thread_t: block_pc + block_since, added for the
		// campaign terran08 Control-Tower-stuck case) instead of re-deriving. In melee the AI's
		// production manager satisfies its waits within a few seconds, so a >900-frame (30 s)
		// block is a genuine stall. De-duped per (owner, block_pc) so one stuck gate reports once.
		for (int owner = 0; owner < 8; ++owner) {
			auto& ai = st.ai_players[owner];
			if (!ai.active) continue;
			for (size_t ti = 0; ti < ai.threads.size(); ++ti) {
				auto& th = ai.threads[ti];
				// The engine's live "currently blocked" sentinel is block_pc != 0 -- on gate
				// clear it sets block_pc = 0 but NEVER resets block_since, so guarding on
				// block_since would keep firing 900f after any already-cleared wait. Guard on
				// block_pc; block_since is only meaningful while block_pc != 0.
				if (!th.active || th.block_pc == 0) continue;
				int frames_stuck = (int)st.current_frame - th.block_since;
				if (frames_stuck > 900 && once(11, (uint32_t)(owner * 8 + ti) ^ (th.block_pc << 6)))
					emit(cf, "ai", DSev::warn, "AISCRIPT_STALL",
						"AI thread parked on the same wait gate for over 900 frames",
						"\"player\":" + std::to_string(owner) + ",\"thread\":" + std::to_string(ti) +
						",\"block_pc\":" + std::to_string(th.block_pc) + ",\"frames_stuck\":" + std::to_string(frames_stuck) +
						",\"town\":[" + std::to_string(th.town.x) + "," + std::to_string(th.town.y) + "]");
			}
		}
		// trig_stall (Cat 1a): a trigger stuck "one condition away" (all conditions pass but
			// exactly one) for a long time -- the campaign soft-lock. test_trigger_condition is
			// const (read-only) so re-evaluating it here cannot affect the sim (determinism-safe).
			// 30-frame cadence = the engine's own trigger poll. Keyed by (rt.t ^ player), pruned
			// each poll (only triggers still one-away survive) + on new-game. Emits the blocking
			// condition (type/group/unit/count/loc) so a stuck mission is diagnosable over adb.
			if (((uint32_t)st.current_frame % 30) == 0) {
				std::unordered_map<uint64_t, uint32_t> seen;
				for (int i : trig_players()) {
					for (auto& rt : st.running_triggers[i]) {
						if ((rt.flags & 8) || (rt.flags & 1) || !rt.t) continue; // disabled / waiting mid-exec
						// Skip end-condition triggers: a Victory(1)/Defeat(2) trigger is legitimately
						// "one condition away" for the WHOLE game (waiting for the win/lose state), so
						// it is NOT a soft-lock. A real soft-lock is a PROGRESSION trigger (transmission,
						// create-unit, set-next-scenario, ...) stuck one-away. This is what keeps melee
						// (whose triggers are just victory conditions) from false-firing every game.
						bool end_cond = false;
						for (size_t ai = 0; ai < rt.t->actions.size(); ++ai) {
							int at = rt.t->actions[ai].type;
							if (at == 0) break;                 // end sentinel
							if (at == 1 || at == 2) { end_cond = true; break; }
						}
						if (end_cond) continue;
						int fails = 0, total = 0, blk = -1, blk_type = 0, blk_group = 0, blk_unit = 0, blk_count = 0, blk_loc = 0;
						for (size_t ci = 0; ci < rt.t->conditions.size(); ++ci) {
							const auto& c = rt.t->conditions[ci];
							if (c.type == 0) break;          // end sentinel
							if (c.flags & 2) continue;       // disabled in the editor
							++total;
							if (!sf.test_trigger_condition(c, i)) {
								++fails;
								if (blk < 0) { blk = (int)ci; blk_type = c.type; blk_group = c.group;
									blk_unit = c.unit_id; blk_count = c.count_n; blk_loc = c.location; }
							}
						}
						if (total == 0 || fails != 1) continue;   // only the "one condition away" case
						uint64_t key = (uint64_t)(uintptr_t)rt.t ^ ((uint64_t)i * 0x9E3779B97F4A7C15ull);
						auto it = trig_since.find(key);
						uint32_t since = (it == trig_since.end()) ? (uint32_t)st.current_frame : it->second;
						seen[key] = since;
						int frames_stuck = (int)st.current_frame - (int)since;
						if (frames_stuck > 1800 && once(16, (uint32_t)(key ^ (key >> 32))))
							emit(cf, "trigger", DSev::warn, "TRIG_STALL",
								"trigger one condition away, blocked >1800 frames (soft-lock candidate)",
								"\"player\":" + std::to_string(i) + ",\"blocking_cond\":" + std::to_string(blk) +
								",\"cond_type\":" + std::to_string(blk_type) + ",\"frames_stuck\":" + std::to_string(frames_stuck) +
								",\"group\":" + std::to_string(blk_group) + ",\"unit\":" + std::to_string(blk_unit) +
								",\"count\":" + std::to_string(blk_count) + ",\"loc\":" + std::to_string(blk_loc));
					}
				}
				trig_since.swap(seen);   // prune triggers that fired or left the one-away state
			}
			// Prune dead-unit movement entries every 1024 frames so the map can't grow forever
		// (living units refresh epoch every frame; anything >2 frames stale is gone).
		if (((uint32_t)st.current_frame & 1023u) == 0 && !mvs.empty()) {
			uint32_t now = (uint32_t)st.current_frame + 1;
			for (auto it = mvs.begin(); it != mvs.end();)
				it = (now - it->second.epoch > 2) ? mvs.erase(it) : std::next(it);
		}
	}
};

}
}
