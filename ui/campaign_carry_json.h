#ifndef OE_CAMPAIGN_CARRY_JSON_H
#define OE_CAMPAIGN_CARRY_JSON_H

// carry.json: written when an .oecampaign mission ends, read by the next one (--oec-carry).
// File I/O and JSON only; the sim side is campaign_ctx_t + state_functions::apply_campaign_ctx.

#include "campaign_ctx.h"
#include "mini_json.h"
#include "oescript.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <string>

namespace campaign_carry_json {

inline std::string quote(const std::string& s) {
	std::string r = "\"";
	for (unsigned char c : s) {
		if (c == '"' || c == '\\') { r += '\\'; r += (char)c; }
		else if (c < 0x20) { char b[8]; snprintf(b, sizeof(b), "\\u%04x", c); r += b; }
		else r += (char)c;
	}
	return r + "\"";
}

// persist values the next mission sees: the ones this mission started with, overwritten by what it set
inline void merged_vars(const bwgame::oescript::runtime& rt, bwgame::campaign_ctx_t& c) {
	std::map<std::string, int64_t> m;
	for (auto& v : rt.persist_in) m[std::string(v.first.c_str(), v.first.size())] = v.second;
	for (auto& v : rt.persist_out) m[std::string(v.first.c_str(), v.first.size())] = v.second;
	c.vars.clear();
	for (auto& v : m) c.vars.emplace_back(bwgame::a_string(v.first.c_str(), v.first.size()), v.second);
}

inline std::string to_json(const bwgame::campaign_ctx_t& c, const std::string& next_mission) {
	std::string s = "{\"format\":\"oecarry/1\",\"player\":" + std::to_string(c.player) + ",\"minerals\":" + std::to_string(c.minerals)
		+ ",\"gas\":" + std::to_string(c.gas) + ",\"upgrades\":[";
	for (size_t i = 0; i != c.upgrades.size(); ++i) s += (i ? "," : "") + std::to_string((int)c.upgrades[i]);
	s += "],\"tech\":[";
	for (size_t i = 0; i != c.tech.size(); ++i) s += (i ? "," : "") + std::to_string((int)c.tech[i]);
	s += "],\"heroes\":[";
	for (size_t i = 0; i != c.heroes.size(); ++i) {
		auto& h = c.heroes[i];
		s += (i ? "," : "") + std::string("{\"id\":") + quote(std::string(h.id.c_str(), h.id.size())) + ",\"level\":" + std::to_string(h.level)
			+ ",\"xp\":" + std::to_string(h.xp) + ",\"points\":" + std::to_string(h.points) + ",\"attr\":[" + std::to_string(h.attr[0]) + ","
			+ std::to_string(h.attr[1]) + "," + std::to_string(h.attr[2]) + "],\"abilities\":{";
		for (size_t k = 0; k != h.abilities.size(); ++k)
			s += (k ? "," : "") + quote(std::string(h.abilities[k].first.c_str(), h.abilities[k].first.size())) + ":" + std::to_string(h.abilities[k].second);
		s += "}}";
	}
	s += "],\"vars\":{";
	for (size_t i = 0; i != c.vars.size(); ++i)
		s += (i ? "," : "") + quote(std::string(c.vars[i].first.c_str(), c.vars[i].first.size())) + ":" + std::to_string((long long)c.vars[i].second);
	s += "},\"next\":" + quote(next_mission) + "}";
	return s;
}

inline bool write_file(const std::string& path, const std::string& text) {
	FILE* f = fopen(path.c_str(), "wb");
	if (!f) return false;
	bool ok = fwrite(text.data(), 1, text.size(), f) == text.size();
	fclose(f);
	return ok;
}

inline bool read_file(const std::string& path, std::string& out) {
	FILE* f = fopen(path.c_str(), "rb");
	if (!f) return false;
	char b[8192];
	size_t n;
	out.clear();
	while ((n = fread(b, 1, sizeof(b), f)) != 0 && out.size() < (8u << 20)) out.append(b, n);
	fclose(f);
	return true;
}

// Fills c from carry.json text. Only what `mask` allows is taken; `vars` limits the persist names (empty = all).
// The player is the caller's: the carried values go to whoever is the human of this mission.
inline bool from_json(const std::string& text, uint32_t mask, const std::set<std::string>& vars, int player, bwgame::campaign_ctx_t& c, std::string* err = nullptr) {
	mini_json::value root;
	std::string e;
	if (!mini_json::parse(text.data(), text.size(), root, &e) || root.kind != mini_json::value::object_v) {
		if (err) *err = e.empty() ? "carry.json is not an object" : e;
		return false;
	}
	c.has_carry = true;
	c.mask = mask & 15;
	c.player = player;
	if (mask & bwgame::campaign_ctx_t::mask_resources) {
		c.minerals = (int32_t)std::max<long long>(0, std::min<long long>(root.int_at("minerals"), 0x7fffffff));
		c.gas = (int32_t)std::max<long long>(0, std::min<long long>(root.int_at("gas"), 0x7fffffff));
	}
	if (mask & bwgame::campaign_ctx_t::mask_upgrades) {
		if (auto* a = root.get("upgrades")) for (size_t i = 0; i != a->arr.size() && i != c.upgrades.size(); ++i) c.upgrades[i] = (uint8_t)std::max<long long>(0, std::min<long long>(a->arr[i].as_int(), 255));
		if (auto* a = root.get("tech")) for (size_t i = 0; i != a->arr.size() && i != c.tech.size(); ++i) c.tech[i] = a->arr[i].as_int() ? 1 : 0;
	}
	if (mask & bwgame::campaign_ctx_t::mask_heroes) {
		if (auto* a = root.get("heroes")) for (auto& x : a->arr) {
			if (x.kind != mini_json::value::object_v || c.heroes.size() >= 256) continue;
			bwgame::campaign_ctx_t::hero_t h;
			std::string id = x.str_at("id");
			h.id = bwgame::a_string(id.c_str(), id.size());
			h.level = (int32_t)x.int_at("level", 1); h.xp = (int32_t)x.int_at("xp"); h.points = (int32_t)x.int_at("points");
			if (auto* at = x.get("attr")) for (size_t k = 0; k != 3 && k != at->arr.size(); ++k) h.attr[k] = (int32_t)at->arr[k].as_int();
			if (auto* ab = x.get("abilities")) for (auto& kv : ab->obj) if (h.abilities.size() < 64)
				h.abilities.emplace_back(bwgame::a_string(kv.first.c_str(), kv.first.size()), (int32_t)std::max<long long>(0, std::min<long long>(kv.second.as_int(), 255)));
			if (!h.id.empty()) c.heroes.push_back(std::move(h));
		}
	}
	if (mask & bwgame::campaign_ctx_t::mask_vars) {
		if (auto* o = root.get("vars")) for (auto& kv : o->obj) {
			if (!vars.empty() && !vars.count(kv.first)) continue;
			if (kv.first.empty() || kv.first.size() > 64 || c.vars.size() >= 256) continue;
			c.vars.emplace_back(bwgame::a_string(kv.first.c_str(), kv.first.size()), (int64_t)kv.second.as_int());
		}
	}
	return true;
}

inline std::set<std::string> split_vars(const std::string& csv) {
	std::set<std::string> r;
	size_t i = 0;
	while (i <= csv.size()) {
		size_t j = csv.find(',', i);
		if (j == std::string::npos) j = csv.size();
		if (j > i) r.insert(csv.substr(i, j - i));
		i = j + 1;
	}
	return r;
}

}

#endif
