#ifndef BWGAME_STATE_DIGEST_H
#define BWGAME_STATE_DIGEST_H

// One checksum per part of the simulation state, so a desync names the part that differs first.
#include "bwgame.h"

namespace bwgame {

struct state_digest {
	enum domain { rng, economy, tech, units, orders, combat, map, triggers, ai, domains_n };
	std::array<uint32_t, domains_n> v{};

	static const char* name(int d) {
		static const char* const names[domains_n] = {"rng", "economy", "tech", "units", "orders", "combat", "map", "triggers", "ai"};
		return d >= 0 && d < domains_n ? names[d] : "?";
	}
	static uint32_t diff(const state_digest& a, const state_digest& b) {
		uint32_t mask = 0;
		for (int i = 0; i != domains_n; ++i) if (a.v[i] != b.v[i]) mask |= 1u << i;
		return mask;
	}
	static a_string names(uint32_t mask) {
		a_string s;
		for (int i = 0; i != domains_n; ++i) if (mask & (1u << i)) { if (!s.empty()) s += ","; s += name(i); }
		return s;
	}
};

inline state_digest digest_state(const state& st) {
	state_digest r;
	int d = 0;
	auto add = [&](uint32_t x) { r.v[d] = (r.v[d] ^ x) * 16777619u; };
	auto at = [&](xy p) { add((uint32_t)p.x); add((uint32_t)p.y); };
	auto unit = [&](const unit_t* u) { add(u ? (uint32_t)u->index + 1 : 0u); };
	for (auto& x : r.v) x = 2166136261u;

	d = state_digest::rng;
	add(st.lcg_rand_state);
	add((uint32_t)st.current_frame);

	d = state_digest::economy;
	for (int p = 0; p != 12; ++p) {
		add(st.current_minerals[p]); add(st.current_gas[p]);
		add(st.total_minerals_gathered[p]); add(st.total_gas_gathered[p]);
		for (auto& s : st.supply_used[p]) add(s.raw_value);
		for (auto& s : st.supply_available[p]) add(s.raw_value);
		add(st.unit_score[p]); add(st.building_score[p]);
		add(st.shared_vision[p]);
		for (int q = 0; q != 12; ++q) add((uint32_t)st.alliances[p][q]);
		add((uint32_t)st.players[p].controller); add((uint32_t)st.players[p].victory_state);
	}

	d = state_digest::tech;
	for (int p = 0; p != 12; ++p) {
		for (auto& x : st.upgrade_levels[p]) add((uint32_t)x);
		for (auto& x : st.upgrade_upgrading[p]) add((uint32_t)x);
		for (auto& x : st.tech_researched[p]) add((uint32_t)x);
		for (auto& x : st.tech_researching[p]) add((uint32_t)x);
	}

	for (int p = 0; p != 12; ++p) for (const unit_t* u : ptr(st.player_units[p])) {
		d = state_digest::units;
		add((uint32_t)u->index); add((uint32_t)u->unit_id_generation); add((uint32_t)u->unit_type->id); add((uint32_t)p);
		add((uint32_t)u->hp.raw_value); add((uint32_t)u->shield_points.raw_value); add((uint32_t)u->energy.raw_value);
		add((uint32_t)u->exact_position.x.raw_value); add((uint32_t)u->exact_position.y.raw_value);
		add((uint32_t)u->status_flags); add((uint32_t)u->remaining_build_time);
		d = state_digest::orders;
		add((uint32_t)u->order_type->id); add((uint32_t)u->order_state); add((uint32_t)u->main_order_timer); add((uint32_t)u->order_process_timer);
		at(u->order_target.pos); unit(u->order_target.unit); unit(u->auto_target_unit);
		at(u->move_target.pos); unit(u->move_target.unit); add((uint32_t)u->movement_state);
		add((uint32_t)u->order_queue_count); add((uint32_t)u->build_queue.size());
		for (auto* t : u->build_queue) add((uint32_t)t->id);
	}

	d = state_digest::combat;
	add((uint32_t)st.active_orders_size); add((uint32_t)st.active_bullets_size); add((uint32_t)st.active_thingies_size);
	for (const bullet_t* b : ptr(st.active_bullets)) {
		add((uint32_t)b->weapon_type->id); add((uint32_t)b->remaining_time); add((uint32_t)b->exact_position.x.raw_value); add((uint32_t)b->exact_position.y.raw_value);
		unit(b->bullet_target); unit(b->bullet_owner_unit);
	}

	d = state_digest::map;
	for (auto& t : st.tiles) add((uint32_t)t.flags | (uint32_t)t.explored << 16 | (uint32_t)t.visible << 24);
	for (auto x : st.tiles_mega_tile_index) add(x);

	d = state_digest::triggers;
	add((uint32_t)st.trigger_timer); add((uint32_t)st.countdown_timer_ms); add((uint32_t)st.countdown_paused | (uint32_t)st.trigger_paused << 1);
	for (auto& list : st.running_triggers) for (auto& t : list) { add((uint32_t)t.flags); add((uint32_t)t.current_action_index); }
	for (int p = 0; p != 12; ++p) {
		add((uint32_t)st.trigger_wait_timers[p]); add((uint32_t)st.trigger_waiting[p]);
		add((uint32_t)st.custom_score[p]); add((uint32_t)st.kills_score[p]); add((uint32_t)st.razings_score[p]);
		for (auto& x : st.unit_deaths[p]) add((uint32_t)x);
		for (auto& x : st.unit_kills[p]) add((uint32_t)x);
	}
	for (bool b : st.trigger_switches) add(b);
	for (auto& l : st.locations) { at(l.area.from); at(l.area.to); }
	if (st.game->oescript.loaded) { uint64_t h = st.oes.hash(); add((uint32_t)h); add((uint32_t)(h >> 32)); }

	d = state_digest::ai;
	add(st.ai_main_countdown); add(st.ai_main_player); add(st.ai_region_cursor_player); add(st.ai_region_cursor_region);
	for (auto& a : st.ai_players) {
		add(a.active);
		if (!a.active) continue;
		for (auto& t : a.threads) { add(t.active); add(t.pc); add((uint32_t)t.wait_until_frame); at(t.town); }
		for (auto& g : a.town_goals) { add(g.count); add(g.pri); add(g.id); }
		for (auto& q : a.requests) { add(q.pri); add(q.kind); add(q.unit); add(q.region); }
		for (auto& w : a.attack_wanted) add(w);
		for (auto x : a.town_units) add(x);
		for (auto& t : a.towns) at(t);
		add((uint32_t)a.budget_min); add((uint32_t)a.budget_gas); add((uint32_t)a.budget_sup);
		add(a.attack_region); add(a.attack_frame); add(a.attack_cooldown); add(a.last_attacked_frame);
	}
	for (auto& regions : st.ai_regions) for (auto& x : regions) {
		add(x.state); add(x.flags); add(x.def_ground); add(x.def_air); add(x.enemy_ground); add(x.enemy_air);
		for (auto g : x.guards) add(g);
	}
	for (auto& guards : st.ai_guards) for (auto& g : guards) { add(g.unit); add(g.type); at(g.home); add(g.deaths); }
	return r;
}

}

#endif
