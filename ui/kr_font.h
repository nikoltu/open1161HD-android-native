#ifndef BWGAME_KR_FONT_H
#define BWGAME_KR_FONT_H

// Hangul (and other wide) glyphs for map text, rasterised on demand from SC:R's
// font/kostar.ttf in the user's own CASC. Nothing of the font is shipped.

#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace bwgame {
namespace kr_font {

static inline bool is_wide(unsigned cp) {
	return (cp >= 0x1100 && cp <= 0x11ff) || (cp >= 0x2e80 && cp <= 0x9fff) || (cp >= 0xac00 && cp <= 0xd7a3)
		|| (cp >= 0xf900 && cp <= 0xfaff) || (cp >= 0xff00 && cp <= 0xff60);
}

struct glyph_t { int w = 0, h = 0, xo = 0, yo = 0; std::vector<uint8_t> cov; };

struct font_t {
	bool ok = false;
	std::vector<uint8_t> bytes;
	stbtt_fontinfo info;
	int ascent = 0, descent = 0;
	std::unordered_map<uint64_t, glyph_t> cache;

	bool load(std::vector<uint8_t>&& b) {
		bytes = std::move(b);
		ok = !bytes.empty() && stbtt_InitFont(&info, bytes.data(), stbtt_GetFontOffsetForIndex(bytes.data(), 0));
		if (ok) { int lg; stbtt_GetFontVMetrics(&info, &ascent, &descent, &lg); ok = ascent > descent; }
		return ok;
	}
	bool has(unsigned cp) const { return ok && stbtt_FindGlyphIndex(&info, (int)cp) != 0; }
	// Coverage bitmap for cp at a line height of px pixels; yo is the offset from the baseline.
	const glyph_t* get(unsigned cp, int px) {
		if (!ok || px < 4 || !has(cp)) return nullptr;
		auto it = cache.find((uint64_t)cp << 16 | (unsigned)px);
		if (it != cache.end()) return &it->second;
		glyph_t g;
		const float sc = stbtt_ScaleForPixelHeight(&info, (float)px);
		int xo, yo, w, h;
		unsigned char* bm = stbtt_GetCodepointBitmap(&info, sc, sc, (int)cp, &w, &h, &xo, &yo);
		if (bm) { g.cov.assign(bm, bm + (size_t)w * h); stbtt_FreeBitmap(bm, nullptr); g.w = w; g.h = h; }
		g.xo = xo; g.yo = yo;
		return &(cache[(uint64_t)cp << 16 | (unsigned)px] = std::move(g));
	}
};

} // namespace kr_font
} // namespace bwgame

#endif
