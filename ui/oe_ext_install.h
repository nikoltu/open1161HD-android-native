#pragma once
// Installs Extended mod files (extensions.json per mod) into a global_state, for the desktop
// tools (oetest, aidump replay). The fingerprint is what a replay's OBMD trailer records.
#include <cstdio>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "oe_extensions.h"

namespace oetest {

using ext_file_list = std::vector<std::pair<std::string, std::string>>; // mod id, extensions.json path

inline uint64_t ext_fingerprint(const std::vector<std::pair<std::string, std::string>>& id_and_data) {
	uint64_t h = 1469598103934665603ull;
	auto mix = [&](const std::string& s) { for (unsigned char c : s) { h ^= c; h *= 1099511628211ull; } h ^= 0xff; h *= 1099511628211ull; };
	for (auto& e : id_and_data) { mix(e.first); mix(e.second); }
	return h ? h : 1;
}

// Returns an error text, empty when installed. fp and ids_csv describe the mods for the replay trailer.
inline std::string install_ext(bwgame::global_state& gs, const ext_file_list& files, uint64_t& fp, std::string& ids_csv, bool verbose) {
	oeext::registry reg;
	std::vector<std::pair<std::string, std::string>> blobs;
	for (auto& e : files) {
		std::string data;
		FILE* f = fopen(e.second.c_str(), "rb");
		if (!f) return "extensions file not found: " + e.second;
		char b[16384];
		size_t n;
		while ((n = fread(b, 1, sizeof(b), f)) != 0) data.append(b, n);
		fclose(f);
		oeext::add_file(reg, e.first, data.data(), data.size());
		blobs.emplace_back(e.first, data);
		if (!ids_csv.empty()) ids_csv += ',';
		ids_csv += e.first;
	}
	oeext::finish(reg);
	if (!reg.errors.empty()) return "Extended mod refused: " + reg.errors.front();
	oeext::to_engine<bwgame::ext_unit_def>(reg, gs.ext_unit_defs);
	oeext::to_engine_heroes<bwgame::ext_hero_def>(reg, gs.ext_hero_defs);
	oeext::to_engine_abilities<bwgame::ext_ability_def>(reg, gs.ext_ability_defs);
	if (verbose)
		for (auto& d : reg.defs)
			if (d.kind == oeext::k_unit || d.kind == oeext::k_building) printf("oetest: %s %d %s\n", oeext::kind_name(d.kind), d.index, d.id.c_str());
	fp = ext_fingerprint(blobs);
	return std::string();
}

}
