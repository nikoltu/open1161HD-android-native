// HD foliage (SC:R terrain dressing): tileset/foliage.bin + tileset/<name>.fol + foliage.anim.
//
// Measured:
//   foliage.bin  79 x 60 B: 9 f32 (alpha min, alpha max, flip chance, x0, x1, y0, y1, 2 x scale),
//                u32 variants, u32 flags, u32 sheet, u32 first frame, u32 canvas w, h (HD px).
//   <ts>.fol     u32 megatiles, u32 79, u32 10 (mask bytes), then per megatile 14 B:
//                f32 density + 10-byte bitmask over the 79 entries.
//   foliage.anim ANIM header, a table of 3 u32 sprite offsets at 332; each sprite is the usual
//                12 B header + 12 B texture record (DXT5 atlas) + 16 B frames.
// What the SC:R exe does with the floats and the density is not measurable (packed), so the
// placement below is an approximation: every entry set in a megatile's mask is drawn with
// probability density% at a hash-chosen spot of that megatile. Presentation only; the hash
// uses the tile position, never the sim state.
#ifndef BWGAME_UI_FOLIAGE_H
#define BWGAME_UI_FOLIAGE_H

#include "anim.h"
#include <cmath>
#include <cstdint>
#include <vector>

namespace bwgame {
namespace foliage {

struct entry_t {
	float alpha_min = 1, alpha_max = 1, flip = 0, x0 = 0, x1 = 1, y0 = 0, y1 = 1;
	uint32_t variants = 1, sheet = 0, first = 0;
	int canvas_w = 128, canvas_h = 128;   // HD px (4 per map px)
};

struct frame_t { int x = 0, y = 0, w = 0, h = 0, ox = 0, oy = 0; };   // atlas px

struct sheet_t {
	bool tried = false, ok = false;
	std::vector<uint32_t> px;
	int w = 0, h = 0;
	std::vector<frame_t> frames;
	size_t off = 0, tex_off = 0, tex_size = 0, frame_arr = 0, frame_count = 0;
};

struct data_t {
	bool ok = false;
	int tileset = -1;
	std::vector<entry_t> entries;
	struct tile_t { uint8_t pct = 0; uint8_t mask[10] = {}; };
	std::vector<tile_t> tiles;
	std::vector<uint8_t> anim_bytes;
	int file_scale = 2;
	int density = 2;   // sheet px per map px: 2 (HD2), or 1 when the world buffer is 1:1
	sheet_t sheets[3];
};

static inline float rdf(const uint8_t* p) { uint32_t v = anim::detail::rd32(p); float f; memcpy(&f, &v, 4); return f; }

static inline bool parse(data_t& d, int density, const std::vector<uint8_t>& bin, const std::vector<uint8_t>& fol, std::vector<uint8_t> anim_file) {
	using anim::detail::rd16; using anim::detail::rd32;
	if (bin.size() < 60 || bin.size() % 60 || fol.size() < 12) return false;
	size_t n_entries = bin.size() / 60;
	if (rd32(fol.data() + 4) != n_entries || rd32(fol.data() + 8) != 10 || n_entries > 80) return false;
	size_t n_tiles = rd32(fol.data());
	if (fol.size() < 12 + n_tiles * 14) return false;
	d.entries.resize(n_entries);
	for (size_t i = 0; i != n_entries; ++i) {
		const uint8_t* p = bin.data() + i * 60;
		entry_t& e = d.entries[i];
		e.alpha_min = rdf(p); e.alpha_max = rdf(p + 4); e.flip = rdf(p + 8);
		e.x0 = rdf(p + 12); e.x1 = rdf(p + 16); e.y0 = rdf(p + 20); e.y1 = rdf(p + 24);
		e.variants = rd32(p + 36) ? rd32(p + 36) : 1;
		e.sheet = rd32(p + 44); e.first = rd32(p + 48);
		e.canvas_w = (int)rd32(p + 52); e.canvas_h = (int)rd32(p + 56);
		if (e.sheet > 2) return false;
	}
	d.tiles.resize(n_tiles);
	for (size_t i = 0; i != n_tiles; ++i) {
		const uint8_t* p = fol.data() + 12 + i * 14;
		float dens = rdf(p);
		d.tiles[i].pct = dens <= 0 ? 0 : dens >= 100 ? 100 : (uint8_t)(dens + 0.5f);
		memcpy(d.tiles[i].mask, p + 4, 10);
		bool any = false;
		for (int k = 0; k != 10; ++k) any |= d.tiles[i].mask[k] != 0;
		if (!any) d.tiles[i].pct = 0;
	}
	const uint8_t* a = anim_file.data();
	size_t as = anim_file.size();
	if (as < 344 || rd32(a) != 0x4d494e41u || rd16(a + 10) != 3) return false;
	d.density = density < 1 ? 1 : 2;
	d.file_scale = a[4];
	if (d.file_scale != 2 && d.file_scale != 4) return false;
	for (int s = 0; s != 3; ++s) {
		sheet_t& sh = d.sheets[s];
		sh.off = rd32(a + 332 + 4 * s);
		if (sh.off + 24 > as) return false;
		sh.frame_count = rd16(a + sh.off);
		sh.frame_arr = rd32(a + sh.off + 8);
		sh.tex_off = rd32(a + sh.off + 12);
		sh.tex_size = rd32(a + sh.off + 16);
		if (sh.tex_off + sh.tex_size > as || sh.frame_arr + sh.frame_count * 16 > as) return false;
	}
	d.anim_bytes = std::move(anim_file);
	d.ok = true;
	return true;
}

// Decodes a sheet on first use and brings it to HD2 density.
static inline bool prepare_sheet(data_t& d, int s) {
	using anim::detail::rd16;
	sheet_t& sh = d.sheets[s];
	if (sh.tried) return sh.ok;
	sh.tried = true;
	std::vector<uint32_t> full;
	int tw = 0, th = 0;
	if (!anim::detail::decode_dds(d.anim_bytes.data() + sh.tex_off, sh.tex_size, full, tw, th)) return false;
	int f = d.file_scale / d.density;
	if (f < 1) f = 1;
	anim::detail::downscale_argb(full, tw, th, f, sh.px, sh.w, sh.h);
	sh.frames.resize(sh.frame_count);
	for (size_t i = 0; i != sh.frame_count; ++i) {
		const uint8_t* p = d.anim_bytes.data() + sh.frame_arr + i * 16;
		frame_t& fr = sh.frames[i];
		fr.x = rd16(p) / f; fr.y = rd16(p + 2) / f;
		fr.ox = (int16_t)rd16(p + 4) / f; fr.oy = (int16_t)rd16(p + 6) / f;
		fr.w = rd16(p + 8) / f; fr.h = rd16(p + 10) / f;
		if (fr.x + fr.w > sh.w) fr.w = sh.w - fr.x;
		if (fr.y + fr.h > sh.h) fr.h = sh.h - fr.y;
		if (fr.w < 0) fr.w = 0;
		if (fr.h < 0) fr.h = 0;
	}
	sh.ok = true;
	return true;
}

static inline uint32_t hash3(uint32_t a, uint32_t b, uint32_t c) {
	uint32_t h = a * 0x9e3779b1u ^ (b + 0x7f4a7c15u) * 0x85ebca6bu ^ (c + 0x165667b1u) * 0xc2b2ae35u;
	h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; h *= 0x297a2d39u; h ^= h >> 15;
	return h;
}

static inline float unit(uint32_t h) { return (h & 0xffffff) / 16777216.0f; }

// One decal: `cx, cy` is the canvas centre in buffer px, `ws` buffer px per map px.
static inline void blit(data_t& d, const entry_t& e, uint32_t frame_i, bool flip, float alpha,
	int cx, int cy, int ws, uint32_t* data, size_t pitch, int screen_w, int screen_h) {
	sheet_t& sh = d.sheets[e.sheet];
	if (frame_i >= sh.frames.size()) return;
	const frame_t& fr = sh.frames[frame_i];
	if (fr.w <= 0 || fr.h <= 0) return;
	// atlas px -> buffer px
	const int num = ws, den = d.density;
	const int cw = e.canvas_w * d.density / 4;   // canvas in atlas px
	const int ch = e.canvas_h * d.density / 4;
	int ox = flip ? cw - fr.ox - fr.w : fr.ox;
	int x0 = cx + ((ox - cw / 2) * num) / den, y0 = cy + ((fr.oy - ch / 2) * num) / den;
	int dw = (fr.w * num + den - 1) / den, dh = (fr.h * num + den - 1) / den;
	if (x0 >= screen_w || y0 >= screen_h || x0 + dw <= 0 || y0 + dh <= 0) return;
	const int a256 = (int)(alpha * 256.0f);
	const bool same = num == den;
	for (int y = y0 < 0 ? -y0 : 0; y < dh && y0 + y < screen_h; ++y) {
		const uint32_t* srow = &sh.px[(size_t)(fr.y + (same ? y : (y * den) / num)) * sh.w + fr.x];
		uint32_t* drow = data + (size_t)(y0 + y) * pitch + x0;
		int xs = x0 < 0 ? -x0 : 0, xe = x0 + dw > screen_w ? screen_w - x0 : dw;
		for (int x = xs; x < xe; ++x) {
			int sx = same ? x : (x * den) / num;
			if (flip) sx = fr.w - 1 - sx;
			uint32_t c = srow[sx];
			uint32_t ca = c >> 24;
			if (!ca) continue;
			int a = (int)(ca * a256) >> 8;
			if (a < 4) continue;
			uint32_t o = drow[x];
			a += a >> 7;
			uint32_t ia = 256 - a;
			uint32_t rb = (((c & 0xff00ffu) * a + (o & 0xff00ffu) * ia) + 0x000000u) >> 8 & 0xff00ffu;
			uint32_t g = (((c & 0xff00u) * a + (o & 0xff00u) * ia) + 0u) >> 8 & 0xff00u;
			drow[x] = (o & 0xff000000u) | rb | g;   // keeps the water-mask alpha
		}
	}
}

} // namespace foliage
} // namespace bwgame

#endif
