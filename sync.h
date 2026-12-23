#ifndef BWGAME_SYNC_H
#define BWGAME_SYNC_H

#include "bwgame.h"
#include "actions.h"
#include "replay.h"
#include "replay_saver.h"
#include "turn_lockstep.h"
#include "state_digest.h"

#include <chrono>
#include <random>
#include <thread>
#include <functional>
#include <type_traits>
#include <typeinfo>

namespace bwgame {

struct sync_state {
	struct scheduled_action {
		uint8_t frame;
		size_t data_begin;
		size_t data_end;
	};

	int latency = 2;
	bool is_first_bwapi_compatible_frame = true;

	int game_starting_countdown = 0;
	uint32_t start_game_seed = 0;
	// open1161HD task 1: SCBW2 house-rules (qol) negotiated by the HOST. host_qol
	// is the host's chosen bitmask (set by android_main from --qol before hosting);
	// send_start_game broadcasts it alongside the seed, and every peer (incl. the
	// host via loopback) stores the received value in start_game_qol and applies
	// the SAME config -> identical game_state.qol on all clients, so lockstep stays
	// deterministic. Clients' own host_qol is unused (only the host broadcasts).
	uint32_t host_qol = 0;
	uint32_t start_game_qol = 0;
	// Hash of this peer's exe requirement tables (0 = none); qol bit12 goes out only when all peers match.
	uint32_t local_req_hash = 0;
	// P4: the host's rules as seen in the LOBBY (carried by game_info, before the
	// start message) so a joiner's lobby can show the "SCBW2 > N" badge.
	uint32_t lobby_qol = 0;
	// G10: game-data fingerprint of the host's active mods (0 = none). Sent after
	// lobby_qol only when non-zero, so a classic lobby's bytes are unchanged.
	uint64_t host_mod_fp = 0;
	uint64_t lobby_mod_fp = 0;
	bool lobby_info_seen = false;
	bool lobby_refused = false; // host's turn setting differs from ours
	// Set by the hosting peer: both sides run on_new_client, only the host announces game_info.
	bool lobby_host = false;
	bool game_started = false;

	struct uid_t {
		std::array<uint32_t, 8> vals{};
		static uid_t generate() {
			uid_t r;
			std::array<uint32_t, 8> arr;
			arr[0] = 42;
			arr[1] = (uint32_t)std::chrono::high_resolution_clock::now().time_since_epoch().count();
			arr[2] = (uint32_t)std::hash<std::thread::id>()(std::this_thread::get_id());
			arr[3] = (uint32_t)std::chrono::high_resolution_clock::now().time_since_epoch().count();
			arr[4] = (uint32_t)std::chrono::steady_clock::now().time_since_epoch().count();
			arr[5] = (uint32_t)std::chrono::high_resolution_clock::now().time_since_epoch().count();
			arr[6] = (uint32_t)std::chrono::system_clock::now().time_since_epoch().count();
			arr[7] = 1;
			std::seed_seq seq(arr.begin(), arr.end());
			seq.generate(r.vals.begin(), r.vals.end());
			data_loading::crc32_t crc32;
			const uint8_t* c = (const uint8_t*)arr.data();
			size_t n = 32;
			for (auto& v : r.vals) {
				v ^= crc32(c, n);
				c += 2;
				n -= 2;
			}
			return r;
		}
		bool operator<(const uid_t& n) const {
			return vals > n.vals;
		}
		bool operator==(const uid_t& n) const {
			return vals == n.vals;
		}
		bool operator!=(const uid_t& n) const {
			return vals != n.vals;
		}
		a_string str() {
			a_string r;
			for (auto& v : vals) r += format(r.empty() ? "%08x" : "-%08x", v);
			return r;
		}
	};

	struct client_t {
		uid_t uid;
		bool has_uid = false;
		bool reads_parts = false;
		int local_id = 0;
		int player_slot = -1;
		const void* h = nullptr;
		a_vector<uint8_t> buffer;
		size_t buffer_begin = 0;
		size_t buffer_end = 0;
		a_circular_vector<scheduled_action> scheduled_actions;
		uint8_t frame = 0;
		a_string name;
		uint32_t req_hash = 0;
		int portrait = -1;             // portdata id of the peer's profile portrait (render-only, never in st)
		bool ready = false;            // v0.40 lobby ready-check
		int picked_race = -1;         // v0.44 chosen race (0/1/2), -1 = random
		bool game_started = false;
		bool has_greeted = false;
		bool gone = false; // turn mode: link dropped, slot kept until its leave action runs from a turn
		std::chrono::steady_clock::time_point last_synced;
	};

	a_list<client_t> clients = {{uid_t::generate(), true}};
	int next_client_id = 1;
	client_t* local_client = &clients.front();

	int sync_frame = 0;

	bool has_initialized = false;
	std::array<race_t, 12> initial_slot_races;
	std::array<int, 12> initial_slot_controllers;
	std::array<race_t, 12> picked_races;

	bool game_type_melee = false;

	game_load_functions::setup_info_t* setup_info = nullptr;
	replay_saver_state* save_replay = nullptr;

	std::array<a_string, 12> player_names;

	int successful_action_count = 0;
	int failed_action_count = 0;
	int rejected_action_count = 0;
	int malformed_message_count = 0;
	std::array<uint32_t, 4> insync_hash{};
	uint8_t insync_hash_index = 0;
	std::array<state_digest, 4> insync_parts{}; // beside insync_hash, names what a desync touched
	uint32_t desync_parts = 0;                   // state_digest mask of the first difference seen, and its frame
	int desync_parts_frame = -1;

	// Host-released turns (turn_lockstep.h). Off = the original per-frame lockstep.
	bool turns_on = false;
	turns::profile_t turn_prof = turns::lan_profile();
	turns::turn_host thost{turns::lan_profile()};
	turns::turn_client tclient{turns::lan_profile()};
	// sync_frame when turns began; turn frames count from it (sync_frame keeps running through the lobby).
	int turn_base_frame = 0;
	const void* host_h = nullptr;
	int64_t turn_ms = 84;
	std::vector<turns::lag_t> lags;
	std::vector<turns::lag_t> lags_sent; // what the host last broadcast (slots and reasons)
	int64_t lags_sent_ms = 0;
	int desync_count = 0;
	int64_t host_last_rx_ms = 0;
	// Guest: the host link is gone but already-received turns are still being played out.
	bool host_closing = false;
	// Turns that reached a guest before its own start_game.
	std::vector<std::vector<uint8_t>> early_turns;
	size_t early_turn_bytes = 0;
	// Guest: when the last turn and the last lag broadcast arrived.
	int64_t last_turn_rx_ms = 0;
	int64_t lags_rx_ms = 0;
	// Guest: the host's leave ran inside execute_scheduled_actions; host_lost() runs after the loop.
	bool host_lost_pending = false;
};

struct sync_server_noop {
	struct message_t {
		template<typename T>
		void put(T v) {}
		void put(const void* data, size_t size) {}
	};
	message_t new_message() {return {};}
	void send_message(const message_t& d, const void* h) {}
	void allow_send(const void* h, bool allow) {}
	void kill_client(const void* h) {}
	bool send_pending() const {return false;}
	template<typename F>
	void set_on_kill(const void* h, F&& f) {}
	template<typename F>
	void set_on_message(const void* h, F&& f) {}
	std::chrono::steady_clock::time_point timeout_time;
	std::function<void()> timeout_function;
	template<typename duration_T, typename callback_F>
	void set_timeout(duration_T&& duration, callback_F&& callback) {
		timeout_time = std::chrono::steady_clock::now() + duration;
		timeout_function = std::forward<callback_F>(callback);
	}
	template<typename on_new_client_F>
	void poll(on_new_client_F&& on_new_client) {
		if (timeout_function && std::chrono::steady_clock::now() >= timeout_time) {
			auto f = std::move(timeout_function);
			timeout_function = nullptr;
			f();
		}
	}
	template<typename on_new_client_F>
	void run_one(on_new_client_F&& on_new_client) {
		if (timeout_function) {
			while (std::chrono::steady_clock::now() < timeout_time) {
				std::this_thread::sleep_until(timeout_time);
			}
			auto f = std::move(timeout_function);
			timeout_function = nullptr;
			f();
		} else error("sync_server_noop::run_one: can't wait without a timeout");
	}
	template<typename on_new_client_F, typename pred_F>
	void run_until(on_new_client_F&& on_new_client, pred_F&& pred) {
		while (!pred()) {
			run_one(on_new_client);
		}
	}
};

namespace sync_messages {
	enum {
		id_client_uid,
		id_client_frame,
		id_occupy_slot,
		id_start_game,
		id_game_info,
		id_set_race,
		id_game_started,
		id_leave_game,
		id_insync_check,
		id_create_unit,
		id_kill_unit,
		id_remove_unit,
		id_custom_action,
		id_set_ready,
		id_turn_cmd,
		id_turn,
		id_turn_ack,
		id_turn_vote,
		id_turn_lag,
		id_turn_state
	};
	static_assert((int)id_turn_cmd == (int)turns::msg_cmd, "turn message ids");
	static_assert((int)id_turn == (int)turns::msg_turn, "turn message ids");
	static_assert((int)id_turn_ack == (int)turns::msg_ack, "turn message ids");
	static_assert((int)id_turn_vote == (int)turns::msg_vote, "turn message ids");
	static_assert((int)id_turn_lag == (int)turns::msg_lag, "turn message ids");
	static_assert((int)id_turn_state == (int)turns::msg_state, "turn message ids");
	enum {
		id_game_started_escape = 0xdc
	};
}

// LAN command whitelist: a peer's message is one action. 0 = accept; otherwise the
// reason it is dropped. Pure, so every peer reaches the same verdict.
enum lan_reject_t {
	lan_ok = 0, lan_reject_opcode, lan_reject_length, lan_reject_value
};
// ext_types: the Extended mod types installed (ids 256 .. 256 + ext_types - 1 are valid too).
inline int lan_action_verdict(const uint8_t* p, size_t n, size_t ext_types = 0) {
	if (n == 0) return lan_reject_length;
	auto u16 = [&](size_t o) { return (size_t)(p[o] | p[o + 1] << 8); };
	auto bad_type = [&](size_t t) { return t >= 228 && !(t >= 256 && t - 256 < ext_types); };
	const int op = p[0];
	size_t len = 0;
	switch (op) {
	case 9: case 10: case 11:
		if (n < 2 || p[1] > 12) return lan_reject_value;
		len = 2 + 2 * (size_t)p[1];
		break;
	case 12: len = 8; break;
	case 13: len = 3; break;
	case 14: len = 5; break;
	case 19: len = 3; break;
	case 20: len = 10; break;
	case 21: len = 11; break;
	case 24: case 25: case 27: case 28: case 39: case 42: case 46: case 49: case 51: case 52: case 54: case 90:
		len = 1; break;
	case 26: case 30: case 33: case 34: case 37: case 38: case 40: case 43: case 44: case 45: case 48: case 50: case 87:
		len = 2; break;
	case 31: case 32: case 35: case 41: case 53: len = 3; break;
	case 47: case 88: len = 5; break;
	case 92: len = 82; break;
	case 211: // GE5 ability: cast / learn
		if (n < 2 || p[1] > 1) return lan_reject_value;
		len = p[1] == 0 ? 8 : 3;
		break;
	default: return lan_reject_opcode; // includes 18 (cheat), 210 (debug edits) and replay-only opcodes
	}
	if (n != len) return lan_reject_length;
	switch (op) {
	case 12:
		if (p[1] >= 189 || bad_type(u16(6))) return lan_reject_value;
		break;
	case 14: {
		uint32_t v = (uint32_t)p[1] | (uint32_t)p[2] << 8 | (uint32_t)p[3] << 16 | (uint32_t)p[4] << 24;
		for (int i = 0; i != 12; ++i, v >>= 2) if ((v & 3) > 2) return lan_reject_value;
		break;
	}
	case 20:
		if (u16(7) > 228) return lan_reject_value;
		break;
	case 21:
		if (u16(7) > 228 || p[9] >= 189) return lan_reject_value;
		break;
	case 31: case 35: case 53:
		if (bad_type(u16(1))) return lan_reject_value;
		break;
	case 48:
		if (p[1] >= 44) return lan_reject_value;
		break;
	case 50:
		if (p[1] >= 61) return lan_reject_value;
		break;
	}
	return lan_ok;
}

struct sync_functions: action_functions {
	sync_state& sync_st;
	explicit sync_functions(state& st, action_state& action_st, sync_state& sync_st) : action_functions(st, action_st), sync_st(sync_st) {}

	std::function<void(int player_slot, data_loading::data_reader_le&)> on_custom_action;
	// A peer message the whitelist dropped (lan_reject_t reason, opcode, size); the same on every peer.
	std::function<void(int player_slot, int reason, int opcode, size_t size)> on_rejected_action;

	template<typename action_F>
	void execute_scheduled_actions(action_F&& action_f) {
		for (auto i = sync_st.clients.begin(); i != sync_st.clients.end();) {
			sync_state::client_t* c = &*i;
			++i;
			while (!c->scheduled_actions.empty() && (uint8_t)sync_st.sync_frame == c->scheduled_actions.front().frame) {
				auto act = c->scheduled_actions.front();
				c->scheduled_actions.pop_front();
				c->buffer_begin = act.data_end;
				const uint8_t* data = c->buffer.data();
				if (data + act.data_end > data + c->buffer.size()) error("data beyond end");
				data_loading::data_reader_le r(data + act.data_begin, data + act.data_end);
				if (!action_f(c, r)) break;
			}
		}
	}

	void next_frame() = delete;

	template<typename server_T>
	void next_frame(server_T& server) {
		sync(server);
		action_functions::next_frame();
	}

	template<typename server_T>
	void bwapi_compatible_next_frame(server_T& server) {
		if (sync_st.is_first_bwapi_compatible_frame) sync_st.is_first_bwapi_compatible_frame = false;
		else action_functions::next_frame();
		sync(server);
	}

	template<typename reader_T>
	bool schedule_action(sync_state::client_t* client, reader_T&& r) {
		return schedule_action_at(client, r, (uint8_t)(client->frame + sync_st.latency));
	}

	template<typename reader_T>
	bool schedule_action_at(sync_state::client_t* client, reader_T&& r, uint8_t frame) {
		size_t n = r.left();
		auto& buffer = client->buffer;
		auto& buffer_begin = client->buffer_begin;
		auto& buffer_end = client->buffer_end;
		size_t pos = buffer_end;
		size_t new_end = pos + n;
		auto grow_buffer = [&]() {
			const size_t max_size = 1024u * 4 * (sync_st.turns_on ? sync_st.turn_prof.turn_frames * (sync_st.turn_prof.sync_limit_turns + 1) : sync_st.latency);
			size_t new_size = buffer.size() + buffer.size() / 2;
			if (new_size > max_size) new_size = max_size;
			size_t required_size = n;
			for (auto& v : client->scheduled_actions) {
				required_size += v.data_end - v.data_begin;
			}
			if (new_size < required_size) new_size = required_size;
			//if (new_size >= max_size) error("action buffer is full for client (%d-%s)", client->local_id, client->uid.str());
			if (new_size >= max_size) return false;
			a_vector<uint8_t> new_buffer(new_size);
			buffer_begin = 0;
			size_t end = 0;
			const uint8_t* src = buffer.data();
			uint8_t* dst = new_buffer.data();
			for (auto& v : client->scheduled_actions) {
				size_t vn = v.data_end - v.data_begin;
				std::memcpy(dst + end, src + v.data_begin, vn);
				v.data_begin = end;
				v.data_end = end + vn;
				end += vn;
			}
			buffer = std::move(new_buffer);
			buffer_end = end;
			return true;
		};
		if (buffer_end < buffer_begin) {
			if (new_end >= buffer_begin) {
				if (!grow_buffer()) return false;
				pos = buffer_end;
				new_end = pos + n;
			}
		} else if (new_end > buffer.size()) {
			if (n < buffer_begin) {
				pos = 0;
				new_end = n;
			} else {
				if (buffer.size() < new_end) {
					if (!grow_buffer()) return false;
					pos = buffer_end;
					new_end = pos + n;
				}
			}
		}
		buffer_end = new_end;
		r.get_bytes(buffer.data() + pos, n);
		a_string str;
		for (size_t i = 0; i != n; ++i) str += format("%02x", (buffer.data() + pos)[i]);
		client->scheduled_actions.push_back({frame, pos, buffer_end});
		return true;
	}

	bool schedule_action(sync_state::client_t* client, const uint8_t* data, size_t data_size) {
		data_loading::data_reader_le r(data, data + data_size);
		return schedule_action(client, r);
	}

	template<size_t max_size, bool default_little_endian = true>
	struct writer {
		std::array<uint8_t, max_size> arr;
		size_t pos = 0;
		template<typename T, bool little_endian = default_little_endian>
		void put(T v) {
			static_assert(std::is_integral<T>::value, "don't know how to write this type");
			size_t n = pos;
			skip(sizeof(T));
			data_loading::set_value_at<little_endian>(data() + n, v);
		}
		void skip(size_t n) {
			pos += n;
			if (pos > arr.size()) error("sync_functions::writer: attempt to write past end");
		}
		void put_bytes(const uint8_t* src, size_t n) {
			skip(n);
			memcpy(data() + pos - n, src, n);
		}
		size_t size() const {
			return pos;
		}
		const uint8_t* data() const {
			return arr.data();
		}
		uint8_t* data() {
			return arr.data();
		}
	};

	template<bool default_little_endian = true>
	struct dynamic_writer {
		std::vector<uint8_t> vec;
		size_t pos = 0;
		dynamic_writer() = default;
		dynamic_writer(size_t initial_size) : vec(initial_size) {}
		template<typename T, bool little_endian = default_little_endian>
		void put(T v) {
			static_assert(std::is_integral<T>::value, "don't know how to write this type");
			size_t n = pos;
			skip(sizeof(T));
			data_loading::set_value_at<little_endian>(data() + n, v);
		}
		void skip(size_t n) {
			pos += n;
			if (pos >= vec.size()) {
				if (vec.size() < 2048) vec.resize(std::max(pos, vec.size() + vec.size()));
				else vec.resize(std::max(pos, std::max(vec.size() + vec.size() / 2, (size_t)32)));
			}
		}
		void put_bytes(const uint8_t* src, size_t n) {
			skip(n);
			memcpy(data() + pos - n, src, n);
		}
		size_t size() const {
			return pos;
		}
		const uint8_t* data() const {
			return vec.data();
		}
		uint8_t* data() {
			return vec.data();
		}
	};

	template<typename server_T>
	struct syncer_t {
		sync_functions& funcs;
		server_T& server;
		state& st;
		sync_state& sync_st;
		syncer_t(sync_functions& funcs, server_T& server) : funcs(funcs), server(server), st(funcs.st), sync_st(funcs.sync_st) {}

		const uint32_t greeting_value = 0x39e2506c; // LAN v4: the rules of 1.1.8; versions must match

		void send(const uint8_t* data, size_t size, const void* h = nullptr) {
			if (size == 0) error("attempt to send no data");
			if (sync_st.turns_on && sync_st.game_started && !h) {
				send_turn_cmd(data, size);
				return;
			}
			auto d = server.new_message();
			d.put(data, size);
			server.send_message(d, h);
			if (!h || h == sync_st.local_client) recv(sync_st.local_client, data, size);
		}
		template<typename data_T>
		void send(data_T&& data, const void* h = nullptr) {
			send(data.data(), data.size(), h);
		}
		template<typename reader_T>
		void recv(sync_state::client_t* client, reader_T&& r) {
			auto t = r.tell();
			int id = r.template get<uint8_t>();
			if (sync_st.turns_on && client->h && client->h == sync_st.host_h) sync_st.host_last_rx_ms = now_ms();
			// Without turns, 14-19 are BW action opcodes (alliance, hotkey, ...), not turn messages.
			if (!sync_st.turns_on && id >= sync_messages::id_turn_cmd && id <= sync_messages::id_turn_state) id = -1;
			switch (id) {
			case sync_messages::id_client_frame:
				client->frame = r.template get<uint8_t>();
				break;
			case sync_messages::id_client_uid: {
				sync_state::uid_t uid;
				for (auto& v : uid.vals) v = r.template get<uint32_t>();
				if (get_client(uid)) {
					this->kill_client(client);
				} else {
					size_t clients_with_uid = 0;
					for (auto* c : ptr(sync_st.clients)) {
						if (c->has_uid) ++clients_with_uid;
					}
					if (clients_with_uid >= 2) {
						this->kill_client(client);
					} else {
						client->uid = uid;
						client->has_uid = true;

						client->name.clear();
						client->name.reserve(31);
						while (client->name.size() < 31) {
							char c = r.template get<uint8_t>();
							if (!c) break;
							client->name += c;
						}
						// A 31-char name still carries its 0 terminator; skip it or every field after it is misread.
						if (client->name.size() == 31 && r.left() && !r.ptr[0]) r.template get<uint8_t>();
						client->req_hash = r.left() >= 4 ? r.template get<uint32_t>() : 0;
						// Tagged trailer (old builds stop after req_hash and ignore it).
						client->portrait = -1;
						client->reads_parts = false;
						while (r.left() >= 2) {
							const uint8_t tag = r.template get<uint8_t>();
							const int v = (int)r.template get<uint8_t>();
							if (tag == uid_portrait_tag) client->portrait = v >= 1 && v <= 250 ? v - 1 : -1;
							else if (tag == uid_parts_tag) client->reads_parts = v == state_digest::domains_n;
							else break;
						}

						for (int i = 0; i != 12; ++i) {
							st.players[i].controller = sync_st.initial_slot_controllers[i];
							st.players[i].race = sync_st.initial_slot_races[i];
						}

						for (auto* c : ptr(sync_st.clients)) {
							c->player_slot = -1;
							clear_scheduled_actions(c);
							c->frame = 0;
						}
						sync_st.sync_frame = 0;
						if (client->h) {
							server.allow_send(client->h, true);
							if (sync_st.lobby_host) send_game_info(client->h);
						}

						sync_st.clients.sort([&](auto& a, auto& b) {
							return a.uid < b.uid;
						});
					}
				}
				break;
			}
			case sync_messages::id_turn_cmd:
				if (sync_st.turns_on && sync_st.lobby_host && sync_st.game_started && client->player_slot != -1 && !client->gone) {
					if (!sync_st.thost.on_cmd((uint8_t)client->player_slot, r.ptr, r.left())) ++sync_st.rejected_action_count;
				}
				break;
			case sync_messages::id_turn: {
				r.seek(t);
				if (!sync_st.turns_on || sync_st.lobby_host || !client->h || client->h != sync_st.host_h) {
					kill_client(client);
					break;
				}
				if (!sync_st.game_started) {
					if (sync_st.early_turns.size() >= (size_t)sync_st.turn_prof.sync_limit_turns + 4 || sync_st.early_turn_bytes + r.left() > 0x10000) {
						kill_client(client);
						break;
					}
					sync_st.early_turn_bytes += r.left();
					sync_st.early_turns.emplace_back(r.ptr, r.ptr + r.left());
					break;
				}
				turns::turn_t turn;
				if (!turns::decode_turn(r.ptr, r.left(), turn) || !guest_turn(turn)) kill_client(client);
				break;
			}
			case sync_messages::id_turn_ack: {
				r.seek(t);
				uint32_t turn, hash; uint8_t idx;
				std::vector<uint32_t> parts;
				if (sync_st.turns_on && sync_st.lobby_host && sync_st.game_started && client->player_slot != -1 && turns::decode_ack(r.ptr, r.left(), turn, idx, hash, &parts)) {
					sync_st.thost.on_ack((uint8_t)client->player_slot, turn, now_ms());
					// Compare only when this host has already passed the acked frame (and the ring still holds it).
					int ahead = sync_st.sync_frame - (sync_st.turn_base_frame + (int)(turn + 1) * sync_st.turn_prof.turn_frames);
					if (idx < sync_st.insync_hash.size() && ahead >= 0 && ahead < 32 * 3 && sync_st.desync_parts_frame < 0 && parts.size() == state_digest::domains_n) {
						for (size_t i = 0; i != parts.size(); ++i) if (parts[i] != sync_st.insync_parts[idx].v[i]) sync_st.desync_parts |= 1u << i;
						if (sync_st.desync_parts) {
							sync_st.desync_parts_frame = (int)st.current_frame - ahead;
							// a part the short checksum does not cover: report it once
							if (hash == sync_st.insync_hash[idx] && funcs.on_desync) funcs.on_desync(client->player_slot);
						}
					}
					if (idx < sync_st.insync_hash.size() && ahead >= 0 && ahead < 32 * 3 && hash != sync_st.insync_hash[idx]) {
						++sync_st.desync_count;
						if (funcs.on_desync) funcs.on_desync(client->player_slot);
					}
				}
				break;
			}
			case sync_messages::id_turn_vote:
				if (sync_st.turns_on && sync_st.lobby_host && sync_st.game_started && client->player_slot != -1 && r.left() == 1)
					sync_st.thost.on_vote((uint8_t)client->player_slot, r.template get<uint8_t>());
				break;
			case sync_messages::id_turn_lag: {
				r.seek(t);
				std::vector<turns::lag_t> lags;
				if (sync_st.turns_on && !sync_st.lobby_host && client->h && client->h == sync_st.host_h && turns::decode_lag(r.ptr, r.left(), lags)) {
					sync_st.lags = std::move(lags);
					sync_st.lags_rx_ms = now_ms();
				}
				break;
			}
			case sync_messages::id_turn_state:
				if (sync_st.turns_on && sync_st.lobby_host && sync_st.game_started && client->player_slot != -1 && r.left() == 1)
					sync_st.thost.on_state((uint8_t)client->player_slot, r.template get<uint8_t>());
				break;
			default:
				if (!client->has_uid) kill_client(client);
				else if (sync_st.turns_on && sync_st.game_started) break; // a lobby message that crossed the start
				else {
					r.seek(t);
					funcs.schedule_action(client, r);
				}
			}
		}

		void recv(sync_state::client_t* client, const uint8_t* data, size_t data_size) {
			data_loading::data_reader_le r(data, data + data_size);
			return recv(client, r);
		}

		static int64_t now_ms() {
			return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
		}
		sync_state::client_t* client_for_slot(int slot) {
			for (auto& c : sync_st.clients) if (c.player_slot == slot) return &c;
			return nullptr;
		}
		template<typename bytes_T>
		auto make_message(const bytes_T& bytes) {
			auto d = server.new_message();
			d.put(bytes.data(), bytes.size());
			return d;
		}
		// A guest refuses a turn starting further ahead than an honest host could release it.
		bool guest_turn(const turns::turn_t& turn) {
			if (sync_st.tclient.too_far(turn.index, sync_st.sync_frame - sync_st.turn_base_frame)) return false;
			if (!on_turn(turn)) return false;
			sync_st.last_turn_rx_ms = now_ms();
			return true;
		}
		bool client_alive(const sync_state::client_t* client) const {
			for (auto& c : sync_st.clients) if (&c == client) return true;
			return false;
		}
		// Every peer, the host included, schedules a turn's commands at its first frame in the host's order.
		bool on_turn(const turns::turn_t& turn) {
			if (!sync_st.tclient.accept(turn)) return false;
			uint8_t frame = (uint8_t)(sync_st.turn_base_frame + sync_st.tclient.first_frame(turn.index));
			for (auto& e : turn.entries) {
				sync_state::client_t* c = client_for_slot(e.slot);
				if (!c || e.bytes.empty()) continue;
				data_loading::data_reader_le r(e.bytes.data(), e.bytes.data() + e.bytes.size());
				if (!funcs.schedule_action_at(c, r, frame)) {
					++sync_st.desync_count;
					if (funcs.on_desync) funcs.on_desync(e.slot);
				}
			}
			return true;
		}
		// A local game command in turn mode: the host queues it, a guest sends it to the host.
		void send_turn_cmd(const uint8_t* data, size_t size) {
			int slot = sync_st.local_client->player_slot;
			if (slot == -1) return;
			if (sync_st.lobby_host) {
				if (!sync_st.thost.on_cmd((uint8_t)slot, data, size)) ++sync_st.rejected_action_count;
			} else if (size > turns::max_cmd_bytes) {
				++sync_st.rejected_action_count;
			} else if (sync_st.host_h) {
				auto d = server.new_message();
				d.template put<uint8_t>(sync_messages::id_turn_cmd);
				d.put(data, size);
				server.send_message(d, sync_st.host_h);
			}
		}
		void host_tick() {
			if (sync_st.host_lost_pending) host_lost();
			if (sync_st.turns_on && !sync_st.lobby_host && sync_st.game_started) {
				int64_t now = now_ms();
				if (sync_st.host_h && sync_st.host_last_rx_ms && now - sync_st.host_last_rx_ms > sync_st.turn_prof.auto_drop_ms)
					host_link_closing();
				if (!sync_st.lags.empty() && now - sync_st.lags_rx_ms > 3000) sync_st.lags.clear(); // the host stopped refreshing them
				if (sync_st.host_closing && sync_st.sync_frame - sync_st.turn_base_frame > sync_st.tclient.allowed_until) {
					host_lost();
					return;
				}
			}
			if (!sync_st.turns_on || !sync_st.lobby_host || !sync_st.game_started) return;
			int64_t now = now_ms();
			turns::turn_t turn;
			const int K = sync_st.turn_prof.turn_frames;
			// The host paces itself like a peer acking its own played turns, so its queue stays bounded.
			while (sync_st.thost.due(now)
					&& (int64_t)sync_st.thost.next_turn * K - (sync_st.sync_frame - sync_st.turn_base_frame) <= (int64_t)sync_st.turn_prof.sync_limit_turns * K
					&& sync_st.thost.release(now, (int)sync_st.turn_ms, turn)) {
				auto bytes = turns::encode_turn(turn);
				for (auto& c : sync_st.clients) {
					if (c.h && !c.gone && &c != sync_st.local_client) server.send_message(make_message(bytes), c.h);
				}
				on_turn(turn);
			}
			auto lags = sync_st.thost.laggards(now);
			sync_st.lags = lags;
			bool changed = lags.size() != sync_st.lags_sent.size();
			for (size_t i = 0; !changed && i != lags.size(); ++i)
				changed = lags[i].slot != sync_st.lags_sent[i].slot || lags[i].reason != sync_st.lags_sent[i].reason;
			if (changed || (!lags.empty() && now - sync_st.lags_sent_ms >= 1000)) {
				sync_st.lags_sent = lags;
				sync_st.lags_sent_ms = now;
				auto bytes = turns::encode_lag(lags);
				for (auto& c : sync_st.clients) {
					if (c.h && !c.gone && &c != sync_st.local_client) server.send_message(make_message(bytes), c.h);
				}
			}
			for (auto& l : lags) {
				if (sync_st.thost.drop_agreed(l.slot, now)) {
					sync_st.thost.drop(l.slot);
					// Mark the peer gone and close its link, so a later TCP close cannot queue a second leave.
					if (auto* c = client_for_slot(l.slot)) {
						const void* h = c->h;
						c->h = nullptr;
						c->gone = true;
						if (h) server.kill_client(h);
					}
					sync_st.thost.on_leave(l.slot, 6);
					if (funcs.on_drop) funcs.on_drop(l.slot, 6);
				}
			}
		}
		void guest_after_frame() {
			if (!sync_st.turns_on || sync_st.lobby_host || !sync_st.game_started || !sync_st.host_h) return;
			uint32_t played;
			if (sync_st.tclient.ack_due(sync_st.sync_frame - sync_st.turn_base_frame, played)) {
				bool parts = false;
				for (auto& c : sync_st.clients) if (c.h && c.h == sync_st.host_h) parts = c.reads_parts;
				auto bytes = turns::encode_ack(played, sync_st.insync_hash_index, sync_st.insync_hash[sync_st.insync_hash_index],
					sync_st.insync_parts[sync_st.insync_hash_index].v.data(), parts ? (size_t)state_digest::domains_n : 0);
				server.send_message(make_message(bytes), sync_st.host_h);
			}
		}
		bool turn_ready_next() const {
			return sync_st.sync_frame + 1 - sync_st.turn_base_frame <= sync_st.tclient.allowed_until;
		}
		// The host link is gone: host migration is phase 2, so fall back to the old lockstep (the game ends as before).
		void host_lost() {
			sync_st.turns_on = false;
			sync_st.host_closing = false;
			sync_st.host_lost_pending = false;
			sync_st.host_h = nullptr;
			sync_st.lags.clear();
			// Turn mode stopped sending client frames; the fallback lockstep compares against this.
			sync_st.local_client->frame = (uint8_t)sync_st.sync_frame;
			std::vector<sync_state::client_t*> others;
			for (auto& c : sync_st.clients) if (&c != sync_st.local_client) others.push_back(&c);
			for (auto* c : others) kill_client(c);
		}
		// The host link is gone: keep playing the turns already received (the host's own leave may be in them), then host_lost().
		void host_link_closing() {
			if (sync_st.host_closing) return;
			sync_st.host_closing = true;
			const void* h = sync_st.host_h;
			sync_st.host_h = nullptr;
			for (auto& c : sync_st.clients) if (h && c.h == h) { c.h = nullptr; c.gone = true; }
			if (h) server.kill_client(h);
		}
		// Turn mode: the client's leave action has executed (or its link is gone); remove it.
		void retire_client(sync_state::client_t* client) {
			if (client == sync_st.local_client) error("attempt to kill local client");
			if (!sync_st.lobby_host && client->h && client->h == sync_st.host_h) {
				client->player_slot = -1; // its leave just ran; host_lost must not run it again
				sync_st.host_lost_pending = true;
				return;
			}
			if (sync_st.lobby_host && client->player_slot != -1) sync_st.thost.drop((uint8_t)client->player_slot);
			client->player_slot = -1;
			if (client->h) server.kill_client(client->h);
			for (auto i = sync_st.clients.begin(); i != sync_st.clients.end(); ++i) {
				if (&*i == client) {
					sync_st.clients.erase(i);
					break;
				}
			}
		}

		sync_state::client_t* get_host_client() {
			if (!sync_st.host_h) return nullptr;
			for (auto& c : sync_st.clients) if (c.h == sync_st.host_h) return &c;
			return nullptr;
		}

		void send_greeting(const void* h) {
			auto d = server.new_message();
			d.template put<uint32_t>(greeting_value);
			d.template put<uint8_t>(sync_st.sync_frame);
			server.send_message(d, h);
		}

		sync_state::client_t* get_client(const sync_state::uid_t& uid) {
			for (auto& c : sync_st.clients) {
				if (c.uid == uid) return &c;
			}
			return nullptr;
		}

		auto get_player_left_action(bool player_left) {
			writer<2> w;
			w.put<uint8_t>(87);
			w.put<uint8_t>(player_left ? 0 : 6);
			return w;
		}

		void kill_client(sync_state::client_t* client, bool player_left = false) {
			if (sync_st.turns_on && sync_st.game_started && client != sync_st.local_client) {
				if (client->gone) return;
				if (sync_st.lobby_host) {
					if (client->player_slot != -1) {
						// The leave must run from a turn so it lands on the same frame everywhere.
						const void* h = client->h;
						client->h = nullptr;
						client->gone = true;
						if (h) server.kill_client(h);
						uint8_t slot = (uint8_t)client->player_slot;
						sync_st.thost.drop(slot);
						sync_st.thost.on_leave(slot, 0);
						return;
					}
				} else if (client->h && client->h == sync_st.host_h) {
					host_link_closing();
					return;
				}
			}
			if (client->player_slot != -1) {
				if (sync_st.game_started) {
					auto w = get_player_left_action(player_left);
					data_loading::data_reader_le r(w.data(), w.data() + w.size());
					if (sync_st.save_replay) replay_saver_functions(*sync_st.save_replay).add_action(st.current_frame, client->player_slot, w.data(), w.size());
					if (funcs.read_action(client->player_slot, r)) ++sync_st.successful_action_count;
					else ++sync_st.failed_action_count;
				} else {
					st.players[client->player_slot].controller = player_t::controller_open;
				}
				client->player_slot = -1;
			}
			if (client == sync_st.local_client) error("attempt to kill local client");
			if (client->h) server.kill_client(client->h);
			for (auto i = sync_st.clients.begin(); i != sync_st.clients.end(); ++i) {
				if (&*i == client) {
					sync_st.clients.erase(i);
					break;
				}
			}
		}
		sync_state::client_t* new_client(const void* h) {
			sync_st.clients.emplace_back();
			sync_st.clients.back().local_id = sync_st.next_client_id++;
			sync_st.clients.back().h = h;
			sync_st.clients.back().last_synced = std::chrono::steady_clock::now();
			return &sync_st.clients.back();
		}
		static const uint8_t uid_portrait_tag = 0x50;
		static const uint8_t uid_parts_tag = 0x51; // this build reads per-part checksums in an ack
		void send_uid(const void* h) {
			writer<1 + 32 + 32 + 4 + 2 + 2> w;
			w.put<uint8_t>(sync_messages::id_client_uid);
			for (auto& v : sync_st.local_client->uid.vals) w.put<uint32_t>(v);
			size_t n = 0;
			for (char c : sync_st.local_client->name) {
				if (n >= 31) break;
				++n;
				w.put<uint8_t>(c);
			}
			w.put<uint8_t>(0);
			w.put<uint32_t>(sync_st.local_req_hash);
			const int portrait = sync_st.local_client->portrait;
			if (portrait >= 0 && portrait < 250) {
				w.put<uint8_t>(uid_portrait_tag);
				w.put<uint8_t>((uint8_t)(portrait + 1));
			}
			w.put<uint8_t>(uid_parts_tag);
			w.put<uint8_t>((uint8_t)state_digest::domains_n);
			send(w, h);
		}

		void send_start_game() {
			bool req_ok = sync_st.local_req_hash != 0;
			for (auto* c : ptr(sync_st.clients)) {
				if (c->has_uid && c != sync_st.local_client && c->req_hash != sync_st.local_req_hash) req_ok = false;
			}
			const uint32_t qol = req_ok ? sync_st.host_qol | 4096u : sync_st.host_qol & ~4096u;
			writer<9> w;
			w.put<uint8_t>(sync_messages::id_start_game);
			uint32_t seed = 0;
			for (uint32_t v : sync_state::uid_t::generate().vals) {
				seed ^= v;
			}
			w.put<uint32_t>(seed);
			w.put<uint32_t>(qol); // task 1: negotiate house-rules to every peer
			send(w);
		}
		void send_switch_to_slot(int n) {
			writer<3> w;
			if (sync_st.game_started) w.put<uint8_t>(sync_messages::id_game_started_escape);
			w.put<uint8_t>(sync_messages::id_occupy_slot);
			w.put<uint8_t>(n);
			send(w);
		}
		void send_set_race(race_t race) {
			writer<2> w;
			w.put<uint8_t>(sync_messages::id_set_race);
			w.put<uint8_t>((int)race);
			send(w);
		}
		void send_set_ready(bool ready) {
			writer<2> w;
			w.put<uint8_t>(sync_messages::id_set_ready);
			w.put<uint8_t>(ready ? 1 : 0);
			send(w);
		}
		void send_create_unit(const unit_type_t* unit_type, xy pos, int owner) {
			writer<15> w;
			if (sync_st.game_started) w.put<uint8_t>(sync_messages::id_game_started_escape);
			w.put<uint8_t>(sync_messages::id_create_unit);
			w.put<uint32_t>((int)unit_type->id);
			w.put<int32_t>(pos.x);
			w.put<int32_t>(pos.y);
			w.put<uint8_t>(owner);
			send(w);
		}
		void send_kill_unit(unit_t* u) {
			writer<6> w;
			if (sync_st.game_started) w.put<uint8_t>(sync_messages::id_game_started_escape);
			w.put<uint8_t>(sync_messages::id_kill_unit);
			w.put<uint32_t>(funcs.get_unit_id_32(u).raw_value);
			send(w);
		}
		void send_remove_unit(unit_t* u) {
			writer<6> w;
			if (sync_st.game_started) w.put<uint8_t>(sync_messages::id_game_started_escape);
			w.put<uint8_t>(sync_messages::id_remove_unit);
			w.put<uint32_t>(funcs.get_unit_id_32(u).raw_value);
			send(w);
		}

		void clear_scheduled_actions(sync_state::client_t* client) {
			client->buffer.clear();
			client->buffer_begin = 0;
			client->buffer_end = 0;
			client->scheduled_actions.clear();
		}

		// Rules only, no client list: the slot snapshot would overwrite slots the joiner is still negotiating (measured: split lobbies).
		uint8_t turn_tag() const {
			return sync_st.turns_on ? (sync_st.turn_prof.turn_frames == turns::wan_profile().turn_frames ? 2 : 1) : 0;
		}

		void send_game_info(const void* h) {
			dynamic_writer<> w(0x100);
			w.put<uint8_t>(sync_messages::id_game_info);
			w.put<uint8_t>(0);
			w.put<uint32_t>(sync_st.host_qol); // P4: lobby badge on the joiner (after the 0 terminator)
			if (sync_st.host_mod_fp || sync_st.turns_on) {
				w.put<uint32_t>((uint32_t)sync_st.host_mod_fp);
				w.put<uint32_t>((uint32_t)(sync_st.host_mod_fp >> 32));
			}
			if (sync_st.turns_on) { // 'T' + 1 lan / 2 wan; only after a full fp, so the length tells it apart from a bare fp
				w.put<uint8_t>(0x54);
				w.put<uint8_t>(turn_tag());
			}
			send(w, h);
		}

		void on_new_client(const void* h) {
			if (sync_st.game_started || sync_st.game_starting_countdown) {
				server.kill_client(h);
				return;
			}
			auto* c = new_client(h);
			send_greeting(h);
			send_uid(h);
			auto frame = sync_st.sync_frame;
			sync_st.sync_frame = 0;
			sync_st.sync_frame = frame;
			server.allow_send(h, false);
			server.set_on_message(h, std::bind(&syncer_t::on_message, this, c, std::placeholders::_1, std::placeholders::_2));
			server.set_on_kill(h, std::bind(&syncer_t::kill_client, this, c, false));
		}
		// A malformed message from the network drops that peer (the normal kill path) instead of throwing out of poll.
		void on_message(sync_state::client_t* client, const void* data, size_t size) {
			try {
				data_loading::data_reader_le r((const uint8_t*)data, (const uint8_t*)data + size);
				if (!client->has_greeted) {
					auto v = r.get<uint32_t>();
					if (v != greeting_value) {
						if (!sync_st.lobby_host && !sync_st.game_started) sync_st.lobby_refused = true;
						kill_client(client);
					} else client->has_greeted = true;
					return;
				}
				recv(client, (const uint8_t*)data, size);
			} catch (const std::exception&) {
				++sync_st.malformed_message_count;
				if (client != sync_st.local_client && client_alive(client)) kill_client(client);
			}
		}
		void send_client_frame() {
			writer<2> w;
			w.put<uint8_t>(sync_messages::id_client_frame);
			w.put<uint8_t>(sync_st.sync_frame);
			send(w);
		}
		void timeout_func() {
			auto now = std::chrono::steady_clock::now();
			for (auto i = sync_st.clients.begin(); i != sync_st.clients.end();) {
				auto* c = &*i;
				++i;
				if (sync_st.turns_on && sync_st.game_started) break;
				if (now - c->last_synced >= std::chrono::seconds(60)) {
					if ((int8_t)(sync_st.sync_frame - c->frame) >= (int8_t)sync_st.latency) {
						kill_client(c);
					}
				}
			}
			server.set_timeout(std::chrono::seconds(1), std::bind(&syncer_t::timeout_func, this));
		}

		void update_insync_hash() {
			uint32_t hash = 2166136261u;
			auto add = [&](auto v) {
				hash ^= (uint32_t)v;
				hash *= 16777619u;
			};
			add(sync_st.successful_action_count);
			add(sync_st.failed_action_count);
			add(st.lcg_rand_state);
			for (auto v : st.current_minerals) add(v);
			for (auto v : st.current_gas) add(v);
			for (auto v : st.total_minerals_gathered) add(v);
			for (auto v : st.total_gas_gathered) add(v);
			add(st.active_orders_size);
			add(st.active_bullets_size);
			add(st.active_thingies_size);
			for (unit_t* u : ptr(st.visible_units)) {
				add((u->shield_points + u->hp).raw_value);
				add(u->exact_position.x.raw_value);
				add(u->exact_position.y.raw_value);
			}
			if (!st.game->ext_heroes.empty()) {
				for (unit_t* u : ptr(st.visible_units)) {
					if (u->hero < 0) continue;
					add(u->hero_level);
					add(u->hero_xp);
					add(u->hero_points);
					for (int a : u->hero_attr) add(a);
				}
			}
			if (st.game->oescript.loaded) {
				uint64_t h = st.oes.hash();
				add((uint32_t)h);
				add((uint32_t)(h >> 32));
			}

			if (sync_st.insync_hash_index == sync_st.insync_hash.size() - 1) sync_st.insync_hash_index = 0;
			else ++sync_st.insync_hash_index;
			sync_st.insync_hash[sync_st.insync_hash_index] = hash;
			if (sync_st.turns_on) sync_st.insync_parts[sync_st.insync_hash_index] = digest_state(st);
		}

		void send_insync_check() {
			writer<7> w;
			if (sync_st.game_started) w.put<uint8_t>(sync_messages::id_game_started_escape);
			w.put<uint8_t>(sync_messages::id_insync_check);
			w.put<uint8_t>(sync_st.insync_hash_index);
			w.put<uint32_t>(sync_st.insync_hash[sync_st.insync_hash_index]);
			send(w);
		}

		void send_game_started() {
			writer<1> w;
			w.put<uint8_t>(sync_messages::id_game_started);
			send(w);
		}
		void send_leave_game() {
			if (!sync_st.game_started) {
				writer<1> w;
				w.put<uint8_t>(sync_messages::id_leave_game);
				send(w);
			} else {
				send(get_player_left_action(true));
			}
		}

		void send_custom_action(const uint8_t* data, size_t size) {
			if (size == 0) error("attempt to send no data");
			dynamic_writer<> w;
			if (sync_st.game_started) w.template put<uint8_t>(sync_messages::id_game_started_escape);
			w.template put<uint8_t>(sync_messages::id_custom_action);
			w.put_bytes(data, size);
			send(w);
		}

		// start_game runs inside process_messages of frame F on every peer, so frame F is the last
		// one before turn 0; turn 0 schedules F + 1. Per-client "started" markers are implicit here.
		void start_turns() {
			sync_st.turn_base_frame = sync_st.sync_frame;
			auto pending = std::move(sync_st.thost.pending);
			sync_st.thost = turns::turn_host(sync_st.turn_prof);
			sync_st.thost.pending = std::move(pending);
			sync_st.tclient = turns::turn_client(sync_st.turn_prof);
			sync_st.turn_ms = (int64_t)sync_st.turn_prof.turn_frames * 42;
			sync_st.lags.clear();
			sync_st.host_last_rx_ms = now_ms();
			sync_st.last_turn_rx_ms = now_ms();
			for (auto& c : sync_st.clients) {
				c.game_started = true;
				clear_scheduled_actions(&c);
			}
			if (sync_st.lobby_host) {
				for (auto& c : sync_st.clients)
					if (&c != sync_st.local_client && c.player_slot != -1) sync_st.thost.add_peer((uint8_t)c.player_slot, now_ms());
			}
			auto early = std::move(sync_st.early_turns);
			sync_st.early_turns.clear();
			sync_st.early_turn_bytes = 0;
			for (auto& b : early) {
				turns::turn_t turn;
				if (!turns::decode_turn(b.data(), b.size(), turn) || !guest_turn(turn)) {
					if (auto* h = get_host_client()) kill_client(h);
					break;
				}
			}
		}

		void start_game(uint32_t seed) {

			// Order-INDEPENDENT mix of client UIDs: the host and each guest can
			// hold sync_st.clients in a different order, so concatenating in list
			// order produced a different crc32 -> different seed -> instant
			// lockstep desync. XOR is commutative, so every peer derives the same
			// seed regardless of client-list order.
			uint32_t uid_mix = 0;
			for (auto& v : sync_st.clients) {
				a_string s = v.uid.str();
				uid_mix ^= data_loading::crc32_t()((const uint8_t*)s.data(), s.size());
			}
			uint32_t rand_state = seed ^ uid_mix;
			st.lcg_rand_state = rand_state;

			// v0.44: re-apply every client's chosen race to its final slot before
			// the random pass. Deterministic (same client list + picked_race on
			// every peer), so it never desyncs, and it fixes races being lost to
			// message ordering / the map's initial slot race gating.
			for (auto* c : ptr(sync_st.clients)) {
				if (c->player_slot >= 0 && c->player_slot < 12 && c->picked_race >= 0 && c->picked_race <= 2
						&& (sync_st.game_type_melee || (int)sync_st.initial_slot_races[c->player_slot] == 5))
					st.players[c->player_slot].race = (bwgame::race_t)c->picked_race;
			}

			for (int i = 0; i != 12; ++i) {
				auto& v = st.players[i];
				if (v.controller == player_t::controller_computer) {
					// UMS: a map computer stays a computer (its triggers and AI run)
					v.controller = sync_st.game_type_melee ? player_t::controller_occupied : player_t::controller_computer_game;
				}
				sync_st.picked_races[i] = v.race;
				if (!funcs.player_slot_active(i)) {
					v.controller = player_t::controller_inactive;
				} else {
					// UMS: only user-selectable / random slots; independent and neutral keep their race
					if ((int)v.race > 2 && (sync_st.game_type_melee || (int)v.race == 5 || (int)v.race == 6))
						v.race = (bwgame::race_t)funcs.lcg_rand(144, 0, 2);
				}
			}

			auto slot_available = [&](size_t index) {
				auto c = sync_st.initial_slot_controllers[index];
				if (c == player_t::controller_open) return true;
				if (c == player_t::controller_computer) return true;
				if (c == player_t::controller_rescue_passive) return true;
				if (c == player_t::controller_unused_rescue_active) return true;
				if (c == player_t::controller_neutral) return true;
				return false;
			};

			auto randomize_slots = [&](auto pred) {
				bwgame::static_vector<size_t, 12> available_slots;
				for (auto& v : st.players) {
					size_t index = (size_t)(&v - st.players.data());
					if (slot_available(index) && pred(index)) {
						size_t index = (size_t)(&v - st.players.data());
						if (index < 8) available_slots.push_back(index);
					}
				}
				for (size_t i = available_slots.size(); i > 1;) {
					--i;
					size_t old_index = available_slots[i];
					size_t new_index = available_slots[funcs.lcg_rand(33, 0, i)];
					if (old_index == new_index) continue;
					std::swap(st.players[old_index], st.players[new_index]);
					std::swap(sync_st.picked_races[old_index], sync_st.picked_races[new_index]);
					for (auto* c : ptr(sync_st.clients)) {
						if ((int)old_index == c->player_slot) c->player_slot = new_index;
						else if ((int)new_index == c->player_slot) c->player_slot = old_index;
					}
				}
			};

			// UMS keeps the map's slot order: each player is in the slot it took
			if (sync_st.game_type_melee) {
				randomize_slots([](size_t){return true;});
			}
			sync_st.game_started = true;

			sync_st.clients.sort([&](auto& a, auto& b) {
				if ((unsigned)a.player_slot != (unsigned)b.player_slot) return (unsigned)a.player_slot < (unsigned)b.player_slot;
				return a.uid < b.uid;
			});
			if (sync_st.turns_on) start_turns();
			else send_game_started();

			for (auto* c : ptr(sync_st.clients)) {
				if (c->player_slot != -1) sync_st.player_names.at(c->player_slot) = c->name;
			}

			if (sync_st.save_replay) {
				auto& r = *sync_st.save_replay;
				r.random_seed = st.lcg_rand_state;
				r.player_name = sync_st.local_client->name;
				r.map_tile_width = st.game->map_tile_width;
				r.map_tile_height = st.game->map_tile_height;
				r.active_player_count = 1;
				r.slot_count = range_size(funcs.active_players());
				r.game_type = sync_st.game_type_melee ? 2 : 10;
				r.tileset = st.game->tileset_index;

				r.game_name = "openbw game";
				r.map_name = st.game->scenario_name;
				r.setup_info = *sync_st.setup_info;
				r.players = st.players;
				r.player_names = sync_st.player_names;

			}

		}

		void process_messages() {

			if (sync_st.game_starting_countdown) {
				--sync_st.game_starting_countdown;
				if (sync_st.game_starting_countdown == 0) {
					start_game(sync_st.start_game_seed);
				}
			}

			if (sync_st.game_started) {
				funcs.execute_scheduled_actions([this](sync_state::client_t* client, auto& r) {
					if (client->game_started) {
						if (client->player_slot != -1) {
							auto reject = [&](int reason, int opcode) {
								++sync_st.rejected_action_count;
								if (funcs.on_rejected_action) funcs.on_rejected_action(client->player_slot, reason, opcode, r.left());
								return true;
							};
							if (r.left() == 0) return reject(lan_reject_length, -1);
							int sync_message_id = r.template get<uint8_t>();
							if (sync_message_id == sync_messages::id_game_started_escape) {
								if (r.left() == 0) return reject(lan_reject_length, 0xdc);
								int id = r.template get<uint8_t>();
								if (id == sync_messages::id_create_unit || id == sync_messages::id_kill_unit || id == sync_messages::id_remove_unit
										|| (sync_st.turns_on && id == sync_messages::id_insync_check)) {
									return reject(lan_reject_opcode, 0xdc00 | id); // turn mode: hashes travel in acks; a peer must not trigger a kill
								}
								if (id == sync_messages::id_insync_check && (r.left() != 5 || r.ptr[0] >= sync_st.insync_hash.size())) {
									return reject(lan_reject_length, 0xdc00 | id);
								}
								switch (id) {
								case sync_messages::id_insync_check: {
									uint8_t index = r.template get<uint8_t>();
									uint32_t hash = r.template get<uint32_t>();
									if (hash != sync_st.insync_hash.at(index)) {
										this->kill_client(client);
										return false;
									}
									break;
								}
								case sync_messages::id_create_unit: {
									const unit_type_t* unit_type = funcs.get_unit_type((UnitTypes)r.template get<uint32_t>());
									int x = r.template get<int32_t>();
									int y = r.template get<int32_t>();
									int owner = r.template get<uint8_t>();
									funcs.trigger_create_unit(unit_type, {x, y}, owner);
									break;
								}
								case sync_messages::id_kill_unit: {
									unit_t* u = funcs.get_unit(unit_id_32(r.template get<uint32_t>()));
									if (u) funcs.state_functions::kill_unit(u);
									break;
								}
								case sync_messages::id_remove_unit: {
									unit_t* u = funcs.get_unit(unit_id_32(r.template get<uint32_t>()));
									if (u) {
										funcs.hide_unit(u);
										funcs.state_functions::kill_unit(u);
									}
									break;
								}
								case sync_messages::id_custom_action: {
									try {
										if (funcs.on_custom_action) funcs.on_custom_action(client->player_slot, r);
									} catch (const std::exception&) {
										return reject(lan_reject_length, 0xdc00 | id);
									}
									break;
								}
								}
								return true;
							} else {
								r.seek(r.tell() - 1);
							}
							if (int reason = lan_action_verdict(r.ptr, r.left(), st.game->ext_unit_types.size())) return reject(reason, sync_message_id);
							if (sync_st.save_replay) {
								size_t t = r.tell();
								size_t n = r.left();
								replay_saver_functions(*sync_st.save_replay).add_action(st.current_frame, client->player_slot, r.get_n(n), n);
								r.seek(t);
							}
							funcs.read_action(client->player_slot, r);
							if (st.players.at(client->player_slot).controller != player_t::controller_occupied) {
								if (client != sync_st.local_client) {
									if (sync_st.turns_on) this->retire_client(client);
									else this->kill_client(client);
								}
								else this->clear_scheduled_actions(client);
								return false;
							}
						}
					} else {
						int id = r.template get<uint8_t>();
						if (id == sync_messages::id_game_started) {
							client->game_started = true;
						}
					}
					return true;
				});
				if (sync_st.host_lost_pending) host_lost();
			} else {
				funcs.execute_scheduled_actions([this](sync_state::client_t* client, auto& r) {
					try {
					int id = r.template get<uint8_t>();
					switch (id) {
					case sync_messages::id_game_info:
						while (r.template get<uint8_t>() != 0) {
							sync_state::uid_t uid;
							for (auto& v : uid.vals) v = r.template get<uint32_t>();
							sync_state::client_t* c = this->get_client(uid);
							if (!c) {
								c = this->new_client(nullptr);
								c->uid = uid;
							}
							c->player_slot = r.template get<int8_t>();
							if (c->player_slot < 0 || c->player_slot >= 12) c->player_slot = -1;
							int race = r.template get<int8_t>();
							if (c->player_slot != -1) {
								for (auto* c2 : ptr(sync_st.clients)) {
									if (c != c2 && c2->player_slot == c->player_slot) c2->player_slot = -1;
								}
								st.players[c->player_slot].controller = player_t::controller_occupied;
								st.players[c->player_slot].race = (bwgame::race_t)race;
							}
							size_t n = r.template get<uint8_t>();
							c->name.resize(std::min(n, (size_t)0x20));
							for (size_t i = 0; i != n; ++i) {
								if (i < c->name.size()) c->name[i] = (char)r.template get<uint8_t>();
							}
						}
						sync_st.lobby_qol = r.template get<uint32_t>(); // P4: host's house-rules for the badge
						if (r.left() >= 8) {
							uint64_t lo = r.template get<uint32_t>();
							uint64_t hi = r.template get<uint32_t>();
							sync_st.lobby_mod_fp = lo | (hi << 32);
						} else sync_st.lobby_mod_fp = 0;
						{
							int host_turns = 0;
							if (r.left() >= 2 && r.ptr[0] == 0x54) host_turns = r.ptr[1];
							if (!sync_st.lobby_host && host_turns != (int)turn_tag()) {
								sync_st.lobby_refused = true;
								this->kill_client(client);
								return false;
							}
						}
						sync_st.lobby_info_seen = true;
						if (!sync_st.lobby_host) sync_st.host_h = client->h;
						break;
					case sync_messages::id_occupy_slot: {
						int n = r.template get<uint8_t>();
						for (int i = 0; i != 12; ++i) {
							if (i == n && st.players[i].controller == player_t::controller_open) {
								race_t race = sync_st.initial_slot_races[i];
								if (client->player_slot != -1) {
									race = st.players[client->player_slot].race;
									st.players[client->player_slot].controller = player_t::controller_open;
									st.players[client->player_slot].race = sync_st.initial_slot_races[client->player_slot];
								}
								client->player_slot = i;
								st.players[i].controller = player_t::controller_occupied;
								if (sync_st.initial_slot_races[i] == (bwgame::race_t)5) {
									st.players[i].race = race;
								}
								break;
							}
						}
						break;
					}
					case sync_messages::id_set_race: {
						race_t race = (race_t)r.template get<uint8_t>();
						if (client->player_slot != -1) {
							// v0.44: remember the choice on the client itself so
							// start_game can re-apply it regardless of the map's
							// initial slot race or message ordering (fixes the
							// host race being knocked to random).
							if (!sync_st.game_type_melee && (int)sync_st.initial_slot_races[client->player_slot] != 5) break;
							client->picked_race = (int)race;
							if ((int)race >= 0 && (int)race <= 2)
								st.players[client->player_slot].race = race;
						}
						break;
					}
					case sync_messages::id_set_ready: {
						client->ready = r.template get<uint8_t>() != 0;
						break;
					}
					case sync_messages::id_start_game:
						if (!sync_st.game_starting_countdown) {
							sync_st.game_starting_countdown = 10;
							sync_st.start_game_seed = r.template get<uint32_t>();
							sync_st.start_game_qol = r.template get<uint32_t>(); // task 1: adopt host's house-rules
						}
						break;
					case sync_messages::id_leave_game:
						if (client != sync_st.local_client) this->kill_client(client);
						else this->clear_scheduled_actions(client);
						return false;
					default: error("unknown pre game message id %d", id);
					}
					return true;
					} catch (const std::exception&) {
						// A malformed lobby message drops its sender.
						++sync_st.malformed_message_count;
						if (client == sync_st.local_client) throw;
						if (client_alive(client)) this->kill_client(client);
						return false;
					}
				});
			}
		}

		void sync_next_frame() {
			if (!sync_st.has_initialized) {
				if (!sync_st.setup_info) error("sync_state::setup_info is null");
				sync_st.has_initialized = true;
				for (int i = 0; i != 12; ++i) {
					sync_st.initial_slot_races[i] = st.players[i].race;
					sync_st.initial_slot_controllers[i] = st.players[i].controller;
					sync_st.picked_races[i] = st.players[i].race;
				}
			}
			++sync_st.sync_frame;
			if (!sync_st.turns_on || !sync_st.game_started) send_client_frame();

			if (sync_st.game_started && sync_st.sync_frame % 32 == 0) {
				update_insync_hash();
				if (!sync_st.turns_on) send_insync_check();
			}
		}

		bool all_clients_in_sync() {
			for (auto* c : ptr(sync_st.clients)) {
				if ((int8_t)(sync_st.sync_frame - c->frame) >= (int8_t)sync_st.latency) {
					return false;
				}
			}
			return true;
		}

		void sync() {
			sync_next_frame();

			server.set_timeout(std::chrono::seconds(1), std::bind(&syncer_t::timeout_func, this));
			server.poll(std::bind(&syncer_t::on_new_client, this, std::placeholders::_1));

			if (sync_st.turns_on && sync_st.game_started) {
				auto turn_pred = [this]() {
					host_tick();
					return !sync_st.turns_on || sync_st.sync_frame - sync_st.turn_base_frame <= sync_st.tclient.allowed_until;
				};
				while (!turn_pred()) {
					server.set_timeout(std::chrono::milliseconds(sync_st.turn_ms / 4 + 1), []{});
					server.run_one(std::bind(&syncer_t::on_new_client, this, std::placeholders::_1));
				}
				process_messages();
				guest_after_frame();
				return;
			}

			auto pred = [this]() {
				return all_clients_in_sync();
			};

			if (!sync_st.game_started && !sync_st.game_starting_countdown && pred()) {
				auto any_scheduled_actions = [&]() {
					for (auto& c : sync_st.clients) {
						if (!c.scheduled_actions.empty()) return true;
					}
					return false;
				};
				bool timed_out = false;
				server.set_timeout(std::chrono::milliseconds(50), [&]{
					timed_out = true;
				});
				while (!any_scheduled_actions() && !timed_out) {
					server.run_one(std::bind(&syncer_t::on_new_client, this, std::placeholders::_1));
				}
				if (!pred()) {
					server.set_timeout(std::chrono::seconds(1), std::bind(&syncer_t::timeout_func, this));
					server.run_until(std::bind(&syncer_t::on_new_client, this, std::placeholders::_1), pred);
				}
			} else {
				server.run_until(std::bind(&syncer_t::on_new_client, this, std::placeholders::_1), pred);
			}

			auto now = std::chrono::steady_clock::now();
			for (auto& c : sync_st.clients) {
				c.last_synced = now;
			}

			process_messages();
		}

		// v0.54 (experimental FPS parity): non-blocking network pump. Processes
		// any received frame/action messages so peer frame counters advance,
		// without the blocking run_until barrier that sync() uses.
		void poll_nonblocking() {
			server.set_timeout(std::chrono::seconds(1), std::bind(&syncer_t::timeout_func, this));
			server.poll(std::bind(&syncer_t::on_new_client, this, std::placeholders::_1));
			host_tick();
			process_messages();
		}

		// True only when advancing one sim frame will NOT block: after the
		// advance increments sync_frame, every peer must still be within the
		// latency window. Conservative (uses sync_frame + 1) so next_frame()
		// returns immediately without entering the run_until wait.
		bool ready_to_advance() {
			if (sync_st.turns_on && sync_st.game_started) {
				host_tick();
				if (sync_st.turns_on && sync_st.host_closing && !turn_ready_next()) host_lost();
				if (sync_st.turns_on) return turn_ready_next();
			}
			if (sync_st.host_lost_pending) host_lost();
			if (sync_st.game_started && sync_st.clients.size() == 1) return true; // alone: nobody to wait for
			for (auto* c : ptr(sync_st.clients)) {
				if ((int8_t)(sync_st.sync_frame + 1 - c->frame) >= (int8_t)sync_st.latency) return false;
			}
			return true;
		}

		void final_sync() {
			bool timed_out = false;
			server.set_timeout(std::chrono::milliseconds(250), [&]{
				timed_out = true;
			});
			while (!sync_st.local_client->scheduled_actions.empty() && !timed_out) {
				sync_next_frame();
				server.poll(std::bind(&syncer_t::on_new_client, this, std::placeholders::_1));
				while (!all_clients_in_sync() && !timed_out) {
					server.run_one(std::bind(&syncer_t::on_new_client, this, std::placeholders::_1));
				}
				if (!timed_out) process_messages();
			}
		}

		// The host's leave must run from a turn like everyone's: release it past the pacing wait, then let the sends drain before closing.
		void host_release_leave() {
			int slot = sync_st.local_client->player_slot;
			if (slot == -1) return;
			sync_st.thost.on_leave((uint8_t)slot, 0);
			auto on_new = std::bind(&syncer_t::on_new_client, this, std::placeholders::_1);
			int64_t deadline = now_ms() + sync_st.turn_prof.lag_after_ms;
			bool released = false;
			while (!released) {
				turns::turn_t turn;
				if (sync_st.thost.release(now_ms(), (int)sync_st.turn_ms, turn)) {
					auto bytes = turns::encode_turn(turn);
					for (auto& c : sync_st.clients) {
						if (c.h && !c.gone && &c != sync_st.local_client) server.send_message(make_message(bytes), c.h);
					}
					on_turn(turn);
					for (auto& e : turn.entries) if (e.slot == slot && e.bytes.size() == 2 && e.bytes[0] == 87) released = true;
				} else if (now_ms() >= deadline) {
					return;
				} else {
					server.set_timeout(std::chrono::milliseconds(5), []{});
					server.run_one(on_new);
				}
			}
			deadline = now_ms() + 1000;
			while (server.send_pending() && now_ms() < deadline) {
				server.set_timeout(std::chrono::milliseconds(5), []{});
				server.run_one(on_new);
			}
		}

		void leave_game() {
			if (sync_st.turns_on && sync_st.game_started && sync_st.lobby_host) {
				host_release_leave();
				return;
			}
			send_leave_game();
			if (!sync_st.turns_on || !sync_st.game_started) final_sync();
		}
	};

	struct syncer_container_t {
		static const size_t size = 0x40;
		static const size_t alignment = alignof(std::max_align_t);
		const std::type_info* type = nullptr;
		const void* server_ptr = nullptr;
		std::aligned_storage<size, alignment>::type obj;
		void (syncer_container_t::* destroy_f)();

		syncer_container_t() = default;
		syncer_container_t(const syncer_container_t&) = delete;
		syncer_container_t& operator=(const syncer_container_t&) = delete;
		~syncer_container_t() {
			destroy();
		}

		void destroy() {
			if (type) (this->*destroy_f)();
		}

		template<typename T, typename server_T>
		void construct(sync_functions& funcs, server_T& server) {
			static_assert(sizeof(T) <= size || alignof(T) <= alignment, "syncer_container_t size or alignment too small");
			new ((T*)&obj) T(funcs, server);
			type = &typeid(T);
			server_ptr = &server;
			destroy_f = &syncer_container_t::destroy<T>;
		}
		template<typename T>
		void destroy() {
			as<T>().~T();
			type = nullptr;
		}
		template<typename T>
		T& as() {
			static_assert(sizeof(T) <= size || alignof(T) <= alignment, "syncer_container_t size or alignment too small");
			return (T&)obj;
		}

		template<typename T, typename server_T>
		T& get(sync_functions& funcs, server_T& server) {
			if (type) {
				if (type == &typeid(T) || *type == typeid(T)) {
					if (server_ptr == &server) return as<T>();
				}
				error("sync_functions::syncer_container_t: attempt to use multiple servers in the same instance");
			}
			construct<T>(funcs, server);
			return as<T>();
		}
	};

	syncer_container_t syncer_container;

	template<typename server_T>
	syncer_t<server_T>& get_syncer(server_T& server) {
		return syncer_container.get<syncer_t<server_T>>(*this, server);
	}

	template<typename server_T>
	void sync(server_T& server) {
		get_syncer(server).sync();
	}

	// v0.54 (experimental FPS parity): see syncer_t::poll_nonblocking / ready_to_advance.
	template<typename server_T>
	void poll(server_T& server) {
		get_syncer(server).poll_nonblocking();
	}

	template<typename server_T>
	bool ready_to_advance(server_T& server) {
		return get_syncer(server).ready_to_advance();
	}

	template<typename server_T>
	void start_game(server_T& server) {
		if (sync_st.game_started) return;
		get_syncer(server).send_start_game();
	}

	template<typename server_T>
	void switch_to_slot(server_T& server, int n) {
		get_syncer(server).send_switch_to_slot(n);
	}

	void set_local_client_name(a_string name) {
		if (sync_st.game_started) return;
		sync_st.local_client->name = std::move(name);
	}
	void set_local_client_portrait(int portrait) {
		if (sync_st.game_started) return;
		sync_st.local_client->portrait = portrait;
	}

	template<typename server_T>
	void set_local_client_race(server_T& server, race_t race) {
		if (sync_st.game_started) return;
		get_syncer(server).send_set_race(race);
	}

	template<typename server_T>
	void set_local_client_ready(server_T& server, bool ready) {
		if (sync_st.game_started) return;
		get_syncer(server).send_set_ready(ready);
	}

	// True when every occupied client has toggled ready (host start gate).
	bool all_clients_ready() const {
		int occupied = 0, ready = 0;
		for (auto& c : sync_st.clients) {
			if (c.player_slot < 0) continue;
			++occupied;
			if (c.ready) ++ready;
		}
		return occupied >= 2 && ready == occupied;
	}

	template<typename server_T>
	void input_action(server_T& server, const uint8_t* data, size_t size) {
		get_syncer(server).send(data, size);
	}

	template<typename server_T>
	int turn_backlog(server_T&) {
		return sync_st.turns_on && sync_st.game_started ? sync_st.tclient.backlog(sync_st.sync_frame - sync_st.turn_base_frame) : 0;
	}
	template<typename server_T>
	int turn_extra_frames(server_T&) {
		return sync_st.turns_on && sync_st.game_started ? sync_st.tclient.extra_frames(sync_st.sync_frame - sync_st.turn_base_frame) : 0;
	}
	// Drop button (after vote_after_ms of a lag line): one vote by any waiting player, the host included, drops the slot.
	template<typename server_T>
	void turn_vote_drop(server_T& server, int slot) {
		if (!sync_st.turns_on || !sync_st.game_started || slot < 0 || slot >= 12) return;
		if (sync_st.lobby_host) {
			int own = sync_st.local_client->player_slot;
			if (own != -1) sync_st.thost.on_vote((uint8_t)own, (uint8_t)slot);
			return;
		}
		if (!sync_st.host_h) return;
		auto d = server.new_message();
		d.template put<uint8_t>(sync_messages::id_turn_vote);
		d.template put<uint8_t>((uint8_t)slot);
		server.send_message(d, sync_st.host_h);
	}
	template<typename server_T>
	void turn_app_state(server_T& server, uint8_t reason) {
		if (!sync_st.turns_on || !sync_st.game_started || sync_st.lobby_host || !sync_st.host_h) return;
		auto d = server.new_message();
		d.template put<uint8_t>(sync_messages::id_turn_state);
		d.template put<uint8_t>(reason);
		server.send_message(d, sync_st.host_h);
	}
	// Guest: ms since the last turn while everything received is played and no lag line is shown (the host itself is
	// silent or slow); 0 when not waiting for the host or under lag_after_ms.
	template<typename server_T>
	int turn_host_wait_ms(server_T&) {
		if (!sync_st.turns_on || !sync_st.game_started || sync_st.lobby_host || !sync_st.host_h || !sync_st.lags.empty()) return 0;
		if (sync_st.tclient.backlog(sync_st.sync_frame - sync_st.turn_base_frame) > 0) return 0;
		int64_t waited = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count() - sync_st.last_turn_rx_ms;
		return waited > sync_st.turn_prof.lag_after_ms ? (int)waited : 0;
	}
	// Guest: stop waiting for the host. The turns already received are played out, then the game goes on alone (host_lost).
	template<typename server_T>
	void turn_drop_host(server_T& server) {
		if (!sync_st.turns_on || !sync_st.game_started || sync_st.lobby_host || !sync_st.host_h) return;
		get_syncer(server).host_link_closing();
	}
	std::function<void(int slot)> on_desync;
	std::function<void(int slot, int reason)> on_drop;

	template<typename server_T>
	void leave_game(server_T& server) {
		get_syncer(server).leave_game();
	}

	int connected_player_count() {
		int clients_with_uid = 0;
		for (auto* c : ptr(sync_st.clients)) {
			if (c->has_uid) ++clients_with_uid;
		}
		return clients_with_uid;
	}

	template<typename server_T>
	void create_unit(server_T& server, const unit_type_t* unit_type, xy pos, int owner) {
		get_syncer(server).send_create_unit(unit_type, pos, owner);
	}

	template<typename server_T>
	void kill_unit(server_T& server, unit_t* u) {
		get_syncer(server).send_kill_unit(u);
	}

	template<typename server_T>
	void remove_unit(server_T& server, unit_t* u) {
		get_syncer(server).send_remove_unit(u);
	}

	template<typename server_T>
	void send_custom_action(server_T& server, const void* data, size_t size) {
		get_syncer(server).send_custom_action((const uint8_t*)data, size);
	}

};


}

#endif
