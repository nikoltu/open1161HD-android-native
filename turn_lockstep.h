#ifndef BWGAME_TURN_LOCKSTEP_H
#define BWGAME_TURN_LOCKSTEP_H

#include <cstddef>
#include <cstdint>
#include <vector>

namespace bwgame {
namespace turns {

struct profile_t {
	int turn_frames;
	int sync_limit_turns;
	int ack_every_turns;
	int catchup_above_frames;
	int catchup_until_frames;
	int max_extra_per_render;
	int lag_after_ms;
	int vote_after_ms;
	int auto_drop_ms;
};
const size_t max_cmd_bytes = 2048;
const size_t max_pending_per_slot = 64;
// Encoded TURN size limit; the socket message buffers hold ~16 KB and the length prefix is u16.
const size_t max_turn_bytes = 6144;

inline profile_t lan_profile() { return {2, 10, 1, 6, 2, 2, 2000, 30000, 120000}; }
inline profile_t wan_profile() { return {6, 10, 4, 18, 6, 2, 2000, 30000, 120000}; }

// Appended after sync_messages::id_set_ready (13); sync.h static_asserts the match.
enum : uint8_t { msg_cmd = 14, msg_turn = 15, msg_ack = 16, msg_vote = 17, msg_lag = 18, msg_state = 19 };
enum : uint8_t { reason_lagging = 0, reason_background = 1, reason_reconnecting = 2 };

struct entry_t {
	uint8_t slot;
	std::vector<uint8_t> bytes;
};
struct turn_t {
	uint32_t index = 0;
	std::vector<entry_t> entries;
};
struct lag_t {
	uint8_t slot;
	uint8_t reason;
	int waited_ms;
};

namespace wire {
inline void u16(std::vector<uint8_t>& o, uint32_t v) { o.push_back((uint8_t)v); o.push_back((uint8_t)(v >> 8)); }
inline void u32(std::vector<uint8_t>& o, uint32_t v) { u16(o, v & 0xffff); u16(o, v >> 16); }
struct reader {
	const uint8_t* p;
	const uint8_t* e;
	bool ok = true;
	uint32_t get(int n) {
		if (e - p < n) { ok = false; p = e; return 0; }
		uint32_t v = 0;
		for (int i = 0; i != n; ++i) v |= (uint32_t)p[i] << (8 * i);
		p += n;
		return v;
	}
	bool done() const { return ok && p == e; }
};
}

inline std::vector<uint8_t> encode_turn(const turn_t& t) {
	std::vector<uint8_t> o;
	o.push_back(msg_turn);
	wire::u32(o, t.index);
	o.push_back((uint8_t)t.entries.size());
	for (auto& en : t.entries) {
		o.push_back(en.slot);
		wire::u16(o, (uint32_t)en.bytes.size());
		o.insert(o.end(), en.bytes.begin(), en.bytes.end());
	}
	return o;
}
inline bool decode_turn(const uint8_t* p, size_t n, turn_t& t) {
	wire::reader r{p, p + n};
	if (r.get(1) != msg_turn) return false;
	t.index = r.get(4);
	size_t count = r.get(1);
	t.entries.clear();
	for (size_t i = 0; i != count && r.ok; ++i) {
		entry_t en;
		en.slot = (uint8_t)r.get(1);
		size_t len = r.get(2);
		if ((size_t)(r.e - r.p) < len) return false;
		en.bytes.assign(r.p, r.p + len);
		r.p += len;
		t.entries.push_back(std::move(en));
	}
	return r.done();
}
inline std::vector<uint8_t> encode_ack(uint32_t turn, uint8_t hash_index, uint32_t hash, const uint32_t* parts = nullptr, size_t parts_n = 0) {
	std::vector<uint8_t> o;
	o.push_back(msg_ack);
	wire::u32(o, turn);
	o.push_back(hash_index);
	wire::u32(o, hash);
	for (size_t i = 0; i != parts_n; ++i) wire::u32(o, parts[i]);
	return o;
}
// The per-part checksums (state_digest.h) follow only when the host said it reads them.
inline bool decode_ack(const uint8_t* p, size_t n, uint32_t& turn, uint8_t& hash_index, uint32_t& hash, std::vector<uint32_t>* parts = nullptr) {
	wire::reader r{p, p + n};
	if (r.get(1) != msg_ack) return false;
	turn = r.get(4);
	hash_index = (uint8_t)r.get(1);
	hash = r.get(4);
	if (parts) {
		parts->clear();
		while (r.e - r.p >= 4 && parts->size() != 32) parts->push_back(r.get(4));
	}
	return r.done();
}
inline std::vector<uint8_t> encode_lag(const std::vector<lag_t>& lags) {
	std::vector<uint8_t> o;
	o.push_back(msg_lag);
	o.push_back((uint8_t)lags.size());
	for (auto& l : lags) {
		o.push_back(l.slot);
		o.push_back(l.reason);
		wire::u32(o, (uint32_t)l.waited_ms);
	}
	return o;
}
inline bool decode_lag(const uint8_t* p, size_t n, std::vector<lag_t>& lags) {
	wire::reader r{p, p + n};
	if (r.get(1) != msg_lag) return false;
	size_t count = r.get(1);
	lags.clear();
	for (size_t i = 0; i != count && r.ok; ++i) {
		lag_t l;
		l.slot = (uint8_t)r.get(1);
		l.reason = (uint8_t)r.get(1);
		l.waited_ms = (int)r.get(4);
		lags.push_back(l);
	}
	return r.done();
}

struct turn_host {
	struct peer_t {
		uint8_t slot;
		int64_t acked;
		int64_t last_progress_ms; // lag timer start: when it became blocking
		uint8_t reason;
		bool absent;
		std::vector<uint8_t> votes_against; // slots of players voting to drop this peer
		int64_t unblocked_ms = -1;          // when it last stopped being blocking
		int64_t last_ack_ms = -1;
	};
	profile_t prof;
	uint32_t next_turn = 0;
	int64_t next_due_ms = 0;
	std::vector<peer_t> peers;
	std::vector<entry_t> pending;
	uint32_t rejected_cmds = 0;

	explicit turn_host(profile_t p) : prof(p) {}

	peer_t* find(uint8_t slot) {
		for (auto& p : peers) if (p.slot == slot) return &p;
		return nullptr;
	}
	const peer_t* find(uint8_t slot) const {
		for (auto& p : peers) if (p.slot == slot) return &p;
		return nullptr;
	}
	void add_peer(uint8_t slot, int64_t now_ms) {
		peers.push_back({slot, -1, now_ms, reason_lagging, false, {}});
	}
	bool on_cmd(uint8_t slot, const uint8_t* p, size_t n) {
		size_t queued = 0;
		for (auto& e : pending) if (e.slot == slot) ++queued;
		if (n == 0 || n > max_cmd_bytes || queued >= max_pending_per_slot) { ++rejected_cmds; return false; }
		pending.push_back({slot, std::vector<uint8_t>(p, p + n)});
		return true;
	}
	// A leave/drop must always reach the turn stream, so it bypasses the per-slot caps.
	void on_leave(uint8_t slot, uint8_t reason_byte) {
		pending.push_back({slot, std::vector<uint8_t>{87, reason_byte}});
	}
	void on_ack(uint8_t slot, uint32_t turn, int64_t now_ms) {
		peer_t* p = find(slot);
		if (!p || turn >= next_turn || (int64_t)turn <= p->acked) return;
		bool was_blocking = blocking(*p);
		p->acked = turn;
		p->reason = reason_lagging;
		// Acks closer than lag_after_ms apart are steady (if slow) play; only sparse acks keep the lag timer running.
		bool steady = p->last_ack_ms >= 0 && now_ms - p->last_ack_ms < prof.lag_after_ms;
		p->last_ack_ms = now_ms;
		if (steady) {
			p->last_progress_ms = now_ms;
			p->votes_against.clear();
			p->unblocked_ms = -1;
		} else if (was_blocking && !blocking(*p)) p->unblocked_ms = now_ms;
	}
	void on_state(uint8_t slot, uint8_t reason) {
		if (peer_t* p = find(slot)) p->reason = reason;
	}
	// The host votes with its own slot (it has no peer_t).
	void on_vote(uint8_t voter, uint8_t target) {
		peer_t* p = find(target);
		if (!p || voter == target) return;
		for (uint8_t v : p->votes_against) if (v == voter) return;
		p->votes_against.push_back(voter);
	}
	bool blocking(const peer_t& p) const {
		return !p.absent && (int64_t)next_turn - p.acked > prof.sync_limit_turns;
	}
	bool can_release() const {
		for (auto& p : peers) if (blocking(p)) return false;
		return true;
	}
	bool due(int64_t now_ms) const { return now_ms >= next_due_ms; }
	// A long stall owes at most one extra turn afterwards, so peers are not flooded.
	// Entries past max_turn_bytes (or 255) roll into the next turn, in order.
	bool release(int64_t now_ms, int turn_ms, turn_t& out) {
		if (!can_release()) return false;
		out.index = next_turn++;
		size_t k = 0, bytes = 6;
		while (k != pending.size() && k != 255 && bytes + 3 + pending[k].bytes.size() <= max_turn_bytes) bytes += 3 + pending[k++].bytes.size();
		out.entries.assign(pending.begin(), pending.begin() + k);
		pending.erase(pending.begin(), pending.begin() + k);
		// A peer blocking again soon after it unblocked (an ack trickle) keeps its lag timer and votes.
		int64_t settle_ms = prof.lag_after_ms + (int64_t)prof.sync_limit_turns * turn_ms;
		for (auto& p : peers) {
			if (p.absent || (int64_t)next_turn - p.acked != prof.sync_limit_turns + 1) continue;
			if (p.unblocked_ms >= 0 && now_ms - p.unblocked_ms < settle_ms) continue;
			p.last_progress_ms = now_ms;
			p.votes_against.clear();
		}
		int64_t floor = now_ms - turn_ms;
		next_due_ms = (next_due_ms > floor ? next_due_ms : floor) + turn_ms;
		return true;
	}
	std::vector<lag_t> laggards(int64_t now_ms) const {
		std::vector<lag_t> r;
		for (auto& p : peers) {
			if (!blocking(p)) continue;
			int waited = (int)(now_ms - p.last_progress_ms);
			if (waited >= prof.lag_after_ms) r.push_back({p.slot, p.reason, waited});
		}
		return r;
	}
	// After vote_after_ms one vote by any waiting player (the host included) drops; after auto_drop_ms no vote is needed.
	bool drop_agreed(uint8_t target, int64_t now_ms) const {
		const peer_t* t = find(target);
		if (!t || !blocking(*t)) return false;
		int64_t waited = now_ms - t->last_progress_ms;
		if (waited >= prof.auto_drop_ms) return true;
		if (waited < prof.vote_after_ms) return false;
		for (uint8_t v : t->votes_against) {
			const peer_t* p = find(v);
			if (!p || (!p->absent && !blocking(*p))) return true;
		}
		return false;
	}
	void drop(uint8_t slot) {
		if (peer_t* p = find(slot)) p->absent = true;
	}
};

struct turn_client {
	profile_t prof;
	uint32_t expected = 0;
	int allowed_until = 0; // sync frames <= allowed_until may run
	bool catching_up = false;

	explicit turn_client(profile_t p) : prof(p) {}

	bool accept(const turn_t& t) {
		if (t.index != expected) return false;
		++expected;
		allowed_until = (int)expected * prof.turn_frames;
		return true;
	}
	int first_frame(uint32_t index) const { return (int)index * prof.turn_frames + 1; }
	// An honest host waits for acks, so a turn never starts more than ~sync_limit_turns ahead of the frame played.
	bool too_far(uint32_t index, int frame) const {
		return first_frame(index) - frame > (prof.sync_limit_turns + 2) * prof.turn_frames;
	}
	int backlog(int frame) const { return allowed_until > frame ? allowed_until - frame : 0; }
	int extra_frames(int frame) {
		int b = backlog(frame);
		if (!catching_up && b > prof.catchup_above_frames) catching_up = true;
		else if (catching_up && b <= prof.catchup_until_frames) catching_up = false;
		if (!catching_up) return 0;
		int e = b - prof.catchup_until_frames;
		return e < prof.max_extra_per_render ? e : prof.max_extra_per_render;
	}
	// frame = the sync frame just completed; a turn ends on a multiple of turn_frames.
	bool ack_due(int frame, uint32_t& played) const {
		if (frame <= 0 || frame % prof.turn_frames != 0) return false;
		played = (uint32_t)(frame / prof.turn_frames - 1);
		return (played + 1) % (uint32_t)prof.ack_every_turns == 0;
	}
};

}
}

#endif
