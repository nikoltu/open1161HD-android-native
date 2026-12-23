#ifndef BWGAME_UI_CAMPAIGN_L10N_H
#define BWGAME_UI_CAMPAIGN_L10N_H

// A campaign mission in another language of the user's own StarCraft: Remastered install. The mission stays the
// original one; only the texts its triggers, briefing, unit names and forces show are taken from the same place of the
// language's map, and with that language's speech the times its lines need.

#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace bwgame {
namespace campaign_l10n {

static const char* const languages[] = {"enUS", "deDE", "frFR", "plPL", "ruRU", "esES", "esMX", "itIT", "ptBR", "koKR", "jaJP", "zhCN", "zhTW"};

struct result { int texts = 0, times = 0, unpaired = 0; };

inline bool valid_utf8(const std::string& s) {
	for (size_t i = 0; i != s.size();) {
		const unsigned char c = (unsigned char)s[i++];
		int n = c < 0x80 ? 0 : c >= 0xc2 && c < 0xe0 ? 1 : c >= 0xe0 && c < 0xf0 ? 2 : c >= 0xf0 && c < 0xf5 ? 3 : -1;
		if (n < 0) return false;
		for (; n; --n, ++i) if (i >= s.size() || ((unsigned char)s[i] & 0xc0) != 0x80) return false;
	}
	return true;
}

struct chk_view {
	struct section { size_t pos = 0, size = 0; };
	const uint8_t* d;
	size_t n;
	std::map<std::string, section> sections; // the last of a name counts
	bool ok = false;

	chk_view(const uint8_t* data, size_t size) : d(data), n(size) {
		size_t p = 0;
		while (p + 8 <= n) {
			const uint32_t len = u32(p + 4);
			if (len > n - p - 8) return;
			sections[std::string((const char*)d + p, 4)] = {p + 8, len};
			p += 8 + len;
		}
		ok = p == n;
	}
	uint32_t u32(size_t p) const { return (uint32_t)d[p] | (uint32_t)d[p + 1] << 8 | (uint32_t)d[p + 2] << 16 | (uint32_t)d[p + 3] << 24; }
	uint16_t u16(size_t p) const { return (uint16_t)(d[p] | d[p + 1] << 8); }
	section get(const char* name) const { auto i = sections.find(name); return i == sections.end() ? section() : i->second; }
	// Strings by their 1-based index; empty when the table is unreadable.
	std::vector<std::string> strings() const {
		std::vector<std::string> r;
		const section s = get("STR ");
		if (s.size < 2) return r;
		const size_t count = u16(s.pos);
		if (2 + count * 2 > s.size) return r;
		r.resize(count + 1);
		for (size_t i = 0; i != count; ++i) {
			size_t o = u16(s.pos + 2 + i * 2);
			for (; o < s.size && d[s.pos + o]; ++o) r[i + 1] += (char)d[s.pos + o];
		}
		return r;
	}
};

// The sounds a map's triggers and briefing play, with forward slashes and no extension.
template<typename bytes_T>
std::vector<std::string> sounds(const bytes_T& chk) {
	std::vector<std::string> r;
	const chk_view a(chk.data(), chk.size());
	for (std::string s : a.strings()) {
		if (s.size() < 5 || s.size() > 200) continue;
		for (auto& c : s) c = c == '\\' ? '/' : c >= 'A' && c <= 'Z' ? (char)(c + 32) : c;
		if (s.compare(s.size() - 4, 4, ".wav") == 0) r.push_back(s.substr(0, s.size() - 4));
	}
	return r;
}

// Writes the language's texts (and with speech its times) into chk. False, with chk untouched, when the two maps cannot be paired.
template<typename bytes_T>
bool localize(bytes_T& chk, const uint8_t* other, size_t other_size, bool speech, result& res) {
	const chk_view a(chk.data(), chk.size()), b(other, other_size);
	if (!a.ok || !b.ok || a.sections.count("STRx") || b.sections.count("STRx")) return false;
	std::vector<std::string> sa = a.strings();
	const std::vector<std::string> sb = b.strings();
	if (sa.empty() || sb.empty()) return false;

	std::vector<char> fixed(sa.size()); // looked up by their text: sound files, the next mission
	std::vector<uint32_t> to(sa.size());
	std::vector<std::pair<size_t, uint32_t>> times;
	auto pair = [&](uint32_t x, uint32_t y) {
		if (x && y && x < sa.size() && y < sb.size() && !to[x]) to[x] = y;
	};
	auto fix = [&](uint32_t x) { if (x && x < fixed.size()) fixed[x] = 1; };

	const auto wavs = a.get("WAV ");
	for (size_t i = 0; i + 4 <= wavs.size; i += 4) fix(a.u32(wavs.pos + i));
	for (const char* name : {"TRIG", "MBRF"}) {
		const bool briefing = name[0] == 'M';
		const auto x = a.get(name), y = b.get(name);
		for (size_t t = 0; t + 2400 <= x.size; t += 2400) {
			const size_t px = x.pos + t + 320, py = y.pos + t + 320;
			for (int k = 0; k != 64; ++k) {
				fix(a.u32(px + k * 32 + 8));
				if (!briefing && a.d[px + k * 32 + 26] == 10) fix(a.u32(px + k * 32 + 4));
			}
			bool same = x.size == y.size;
			for (int k = 0; same && k != 64; ++k) same = a.d[px + k * 32 + 26] == b.d[py + k * 32 + 26];
			if (!same) { ++res.unpaired; continue; }
			for (int k = 0; k != 64; ++k) {
				const size_t q = px + k * 32, w = py + k * 32;
				const int type = a.d[q + 26];
				if (!type) continue;
				pair(a.u32(q + 4), b.u32(w + 4));
				// a line's length: transmissions, and the briefing's waits and sounds that go with them
				const bool timed = briefing ? type == 1 || type == 2 || type == 3 || type == 8 : type == 7;
				if (speech && timed && a.u32(q + 12) != b.u32(w + 12)) times.push_back({q + 12, b.u32(w + 12)});
			}
		}
	}
	auto names = [&](const char* name, size_t at, size_t count) {
		const auto x = a.get(name), y = b.get(name);
		if (x.size < at + count * 2 || y.size < at + count * 2) return;
		for (size_t i = 0; i != count; ++i) pair(a.u16(x.pos + at + i * 2), b.u16(y.pos + at + i * 2));
	};
	names("SPRP", 0, 2);
	names("FORC", 8, 4);
	names("UNIS", 228 * 14, 228);
	names("UNIx", 228 * 14, 228);

	result r = res;
	for (size_t i = 1; i != sa.size(); ++i) {
		if (!to[i] || fixed[i] || sa[i].empty()) continue;
		const std::string& s = sb[to[i]];
		if (s.empty() || s == sa[i] || !valid_utf8(s)) continue;
		sa[i] = s;
		++r.texts;
	}
	std::vector<uint8_t> str(2 + (sa.size() - 1) * 2 + 1);
	const size_t none = str.size() - 1; // the shared empty string
	auto put16 = [&](size_t p, size_t v) { str[p] = (uint8_t)v; str[p + 1] = (uint8_t)(v >> 8); };
	put16(0, sa.size() - 1);
	for (size_t i = 1; i != sa.size(); ++i) {
		const size_t o = sa[i].empty() ? none : str.size();
		if (o > 0xffff) return false;
		put16(i * 2, o);
		if (!sa[i].empty()) { str.insert(str.end(), sa[i].begin(), sa[i].end()); str.push_back(0); }
	}
	for (auto& t : times) for (int k = 0; k != 4; ++k) chk[t.first + k] = (uint8_t)(t.second >> (8 * k));
	r.times += (int)times.size();
	const auto s = a.get("STR ");
	bytes_T out(chk.begin(), chk.begin() + (s.pos - 4));
	for (int k = 0; k != 4; ++k) out.push_back((uint8_t)(str.size() >> (8 * k)));
	out.insert(out.end(), str.begin(), str.end());
	out.insert(out.end(), chk.begin() + s.pos + s.size, chk.end());
	chk = std::move(out);
	res = r;
	return true;
}

// Length of an Ogg Vorbis file in milliseconds, 0 for anything else.
inline int64_t ogg_duration_ms(const uint8_t* d, size_t n) {
	if (n < 58 || std::memcmp(d, "OggS", 4) != 0) return 0;
	const size_t h = 27 + d[26]; // the first page holds the identification header
	if (h + 16 > n || std::memcmp(d + h, "\x01vorbis", 7) != 0) return 0;
	const uint32_t rate = (uint32_t)d[h + 12] | (uint32_t)d[h + 13] << 8 | (uint32_t)d[h + 14] << 16 | (uint32_t)d[h + 15] << 24;
	if (!rate) return 0;
	for (size_t p = n - 14 + 1; p-- > 0;) {
		if (std::memcmp(d + p, "OggS", 4) != 0) continue;
		uint64_t g = 0;
		for (int k = 0; k != 8; ++k) g |= (uint64_t)d[p + 6 + k] << (8 * k);
		return g == ~(uint64_t)0 ? 0 : (int64_t)(g * 1000 / rate);
	}
	return 0;
}

} // namespace campaign_l10n
} // namespace bwgame

#endif
