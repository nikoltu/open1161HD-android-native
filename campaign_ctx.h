#ifndef BWGAME_CAMPAIGN_CTX_H
#define BWGAME_CAMPAIGN_CTX_H

// .oecampaign mission context: what the launcher hands a mission at frame 0
// (carried resources / upgrades / heroes / OEScript persist vars, the chosen difficulty). The applied
// payload is recorded in the replay's "OBCY" trailer block so a replay reproduces the start without the file.
// A game without it never touches any of this.

#include "util.h"

#include <array>
#include <cstdint>

namespace bwgame {

struct campaign_ctx_t {
	enum { mask_resources = 1, mask_upgrades = 2, mask_heroes = 4, mask_vars = 8 };
	struct hero_t { a_string id; int32_t level = 1, xp = 0, points = 0; std::array<int32_t, 3> attr{}; a_vector<std::pair<a_string, int32_t>> abilities; };

	bool has_carry = false;
	bool has_difficulty = false;
	uint32_t mask = 0;
	int32_t player = 0;
	int32_t difficulty = 0;
	int32_t minerals = 0, gas = 0;
	std::array<uint8_t, 61> upgrades{};
	std::array<uint8_t, 44> tech{};
	a_vector<hero_t> heroes;
	a_vector<std::pair<a_string, int64_t>> vars;

	bool any() const { return has_carry || has_difficulty; }

	a_vector<uint8_t> serialize() const {
		a_vector<uint8_t> o;
		auto u32 = [&](uint32_t v) { for (int i = 0; i != 4; ++i) o.push_back((uint8_t)(v >> (8 * i))); };
		auto str = [&](const a_string& s) { u32((uint32_t)s.size()); o.insert(o.end(), s.begin(), s.end()); };
		u32((has_carry ? 1u : 0u) | (has_difficulty ? 2u : 0u));
		u32(mask); u32((uint32_t)player); u32((uint32_t)difficulty); u32((uint32_t)minerals); u32((uint32_t)gas);
		o.insert(o.end(), upgrades.begin(), upgrades.end());
		o.insert(o.end(), tech.begin(), tech.end());
		u32((uint32_t)heroes.size());
		for (auto& h : heroes) { str(h.id); u32((uint32_t)h.level); u32((uint32_t)h.xp); u32((uint32_t)h.points); for (int k = 0; k != 3; ++k) u32((uint32_t)h.attr[k]); }
		u32((uint32_t)vars.size());
		for (auto& v : vars) { str(v.first); u32((uint32_t)(uint64_t)v.second); u32((uint32_t)((uint64_t)v.second >> 32)); }
		// appended after vars: an older OBCY block simply ends here
		for (auto& h : heroes) { u32((uint32_t)h.abilities.size()); for (auto& a : h.abilities) { str(a.first); u32((uint32_t)a.second); } }
		return o;
	}
	bool deserialize(const uint8_t* p, size_t size) {
		const uint8_t* e = p + size;
		bool bad = false;
		auto u32 = [&]() -> uint32_t {
			if (e - p < 4) { bad = true; return 0; }
			uint32_t v = (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
			p += 4;
			return v;
		};
		auto str = [&]() -> a_string {
			uint32_t n = u32();
			if (bad || (size_t)(e - p) < n) { bad = true; return a_string(); }
			a_string s((const char*)p, n);
			p += n;
			return s;
		};
		campaign_ctx_t c;
		uint32_t f = u32();
		c.has_carry = f & 1; c.has_difficulty = (f & 2) != 0;
		c.mask = u32(); c.player = (int32_t)u32(); c.difficulty = (int32_t)u32(); c.minerals = (int32_t)u32(); c.gas = (int32_t)u32();
		if (bad || (size_t)(e - p) < c.upgrades.size() + c.tech.size()) return false;
		for (auto& b : c.upgrades) b = *p++;
		for (auto& b : c.tech) b = *p++;
		uint32_t n = u32();
		if (bad || n > 4096) return false;
		for (uint32_t i = 0; i != n && !bad; ++i) {
			hero_t h;
			h.id = str(); h.level = (int32_t)u32(); h.xp = (int32_t)u32(); h.points = (int32_t)u32();
			for (int k = 0; k != 3; ++k) h.attr[k] = (int32_t)u32();
			c.heroes.push_back(std::move(h));
		}
		n = u32();
		if (bad || n > 65536) return false;
		for (uint32_t i = 0; i != n && !bad; ++i) {
			a_string k = str();
			uint64_t lo = u32(), hi = u32();
			c.vars.emplace_back(std::move(k), (int64_t)(hi << 32 | lo));
		}
		if (!bad && p != e) for (auto& h : c.heroes) {
			uint32_t na = u32();
			if (bad || na > 64) return false;
			for (uint32_t i = 0; i != na && !bad; ++i) { a_string id = str(); int32_t r = (int32_t)u32(); h.abilities.emplace_back(std::move(id), r); }
		}
		if (bad || c.player < 0 || c.player >= 12) return false;
		*this = std::move(c);
		return true;
	}
};

}

#endif
