// v0.53: JNI wrapper around minimap_gen.h so the launcher (SetupActivity) can
// render a map's minimap to a PNG for the long-press preview. This lives in its
// own small shared library (libopenbw_minimap.so) that pulls in only the
// header-only data-loading layer - no SDL, no engine state - so the launcher
// can load it cheaply without starting the game.
#include <jni.h>
#include "minimap_gen.h"
#include "oe_profile.h"
#include "korean.h"

// NewStringUTF needs modified UTF-8; map strings are CP949 or Latin-1 bytes (CheckJNI aborts on them).
static bool valid_utf8(const bwgame::a_string& s) {
	size_t i = 0, n = s.size();
	while (i < n) {
		unsigned char c = (unsigned char)s[i];
		size_t k = c < 0x80 ? 0 : (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 ? 3 : 9;
		if (k == 9 || (c == 0) || i + k >= n + (k ? 0 : 1)) return false;
		for (size_t j = 1; j <= k; ++j) if (((unsigned char)s[i + j] & 0xC0) != 0x80) return false;
		if (k == 3) return false;   // 4-byte forms are not modified UTF-8
		i += k + 1;
	}
	return true;
}

static jstring jstr(JNIEnv* env, const bwgame::a_string& s) {
	if (valid_utf8(s)) return env->NewStringUTF(s.c_str());
	bwgame::a_string kn;
	if (bwgame::korean::korean_locale_to_utf8(s, kn) && valid_utf8(kn)) return env->NewStringUTF(kn.c_str());
	bwgame::a_string out;
	for (unsigned char c : s) {
		if (c == 0) continue;
		if (c < 0x80) out += (char)c;
		else { out += (char)(0xC0 | (c >> 6)); out += (char)(0x80 | (c & 0x3F)); }
	}
	return env->NewStringUTF(out.c_str());
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_openbw_android_SetupActivity_nativeGenMinimap(
		JNIEnv* env, jclass, jstring jGameDir, jstring jMapFile, jstring jOutPng) {
	const char* gamedir = env->GetStringUTFChars(jGameDir, nullptr);
	const char* mapfile = env->GetStringUTFChars(jMapFile, nullptr);
	const char* outpng = env->GetStringUTFChars(jOutPng, nullptr);
	bwgame::a_string err;
	bool ok = false;
	try {
		ok = bwgame::minimap_gen::generate_minimap_png(gamedir, mapfile, outpng, err);
	} catch (std::exception& e) {
		err = e.what();
	} catch (...) {
		err = "unknown error";
	}
	env->ReleaseStringUTFChars(jGameDir, gamedir);
	env->ReleaseStringUTFChars(jMapFile, mapfile);
	env->ReleaseStringUTFChars(jOutPng, outpng);
	// Return null on success, or the error message so Java can log it.
	if (ok) return nullptr;
	return jstr(env, err);
}

// v0.56: scenario name + description for the campaign briefing preview.
// Returns "name\ndescription" on success, or null on failure.
extern "C" JNIEXPORT jstring JNICALL
Java_org_openbw_android_SetupActivity_nativeMapInfo(
		JNIEnv* env, jclass, jstring jMapFile) {
	const char* mapfile = env->GetStringUTFChars(jMapFile, nullptr);
	bwgame::a_string name, desc, err;
	bool ok = false;
	try { ok = bwgame::minimap_gen::get_map_info(mapfile, name, desc, err); }
	catch (...) { ok = false; }
	env->ReleaseStringUTFChars(jMapFile, mapfile);
	if (!ok) return nullptr;
	bwgame::a_string out = name + "\n" + desc;
	return jstr(env, out);
}

// UMS lobby: "<scenario 0/1>;<OWNR hex x8>;<SIDE hex x8>", or null on failure.
extern "C" JNIEXPORT jstring JNICALL
Java_org_openbw_android_SetupActivity_nativeMapSlots(
		JNIEnv* env, jclass, jstring jMapFile) {
	const char* mapfile = env->GetStringUTFChars(jMapFile, nullptr);
	bwgame::a_string name, desc, err, slots;
	bool ok = false;
	try { ok = bwgame::minimap_gen::get_map_info(mapfile, name, desc, err, &slots); }
	catch (...) { ok = false; }
	env->ReleaseStringUTFChars(jMapFile, mapfile);
	if (!ok) return nullptr;
	return jstr(env, slots);
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_openbw_android_SetupActivity_nativeMapSlotsInternal(
		JNIEnv* env, jclass, jstring jGameDir, jstring jMapPath, jstring jScratch) {
	const char* gamedir = env->GetStringUTFChars(jGameDir, nullptr);
	const char* mappath = env->GetStringUTFChars(jMapPath, nullptr);
	const char* scratch = env->GetStringUTFChars(jScratch, nullptr);
	bwgame::a_string name, desc, err, slots;
	bool ok = false;
	try { ok = bwgame::minimap_gen::get_map_info_internal(gamedir, mappath, scratch, name, desc, err, &slots); }
	catch (...) { ok = false; }
	env->ReleaseStringUTFChars(jGameDir, gamedir);
	env->ReleaseStringUTFChars(jMapPath, mappath);
	env->ReleaseStringUTFChars(jScratch, scratch);
	if (!ok) return nullptr;
	return jstr(env, slots);
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_openbw_android_SetupActivity_nativeMapInfoInternal(
		JNIEnv* env, jclass, jstring jGameDir, jstring jMapPath, jstring jScratch) {
	const char* gamedir = env->GetStringUTFChars(jGameDir, nullptr);
	const char* mappath = env->GetStringUTFChars(jMapPath, nullptr);
	const char* scratch = env->GetStringUTFChars(jScratch, nullptr);
	bwgame::a_string name, desc, err;
	bool ok = false;
	try { ok = bwgame::minimap_gen::get_map_info_internal(gamedir, mappath, scratch, name, desc, err); }
	catch (...) { ok = false; }
	env->ReleaseStringUTFChars(jGameDir, gamedir);
	env->ReleaseStringUTFChars(jMapPath, mappath);
	env->ReleaseStringUTFChars(jScratch, scratch);
	if (!ok) return nullptr;
	bwgame::a_string out = name + "\n" + desc;
	return jstr(env, out);
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_openbw_android_SetupActivity_nativeGenMinimapInternal(
		JNIEnv* env, jclass, jstring jGameDir, jstring jMapPath, jstring jOutPng) {
	const char* gamedir = env->GetStringUTFChars(jGameDir, nullptr);
	const char* mappath = env->GetStringUTFChars(jMapPath, nullptr);
	const char* outpng = env->GetStringUTFChars(jOutPng, nullptr);
	bwgame::a_string err;
	bool ok = false;
	try {
		ok = bwgame::minimap_gen::generate_minimap_png_internal(gamedir, mappath, outpng, err);
	} catch (std::exception& e) {
		err = e.what();
	} catch (...) {
		err = "unknown error";
	}
	env->ReleaseStringUTFChars(jGameDir, gamedir);
	env->ReleaseStringUTFChars(jMapPath, mappath);
	env->ReleaseStringUTFChars(jOutPng, outpng);
	if (ok) return nullptr;
	return jstr(env, err);
}

// G13: Ganymede Extended profile of a map file. null = classic map (no oe\manifest.json);
// "ok;<runtime>" = playable here; "refuse;<runtime>;<kind>;<arg>;<reason>" = refused (kind: damaged / runtime / feature).
extern "C" JNIEXPORT jstring JNICALL
Java_org_openbw_android_SetupActivity_nativeMapProfile(
		JNIEnv* env, jclass, jstring jMapFile) {
	const char* mapfile = env->GetStringUTFChars(jMapFile, nullptr);
	oeprofile::manifest m;
	try { m = oeprofile::check_map_file(mapfile); } catch (...) {}
	env->ReleaseStringUTFChars(jMapFile, mapfile);
	if (!m.present) return nullptr;
	std::string out = (m.playable ? "ok;" : "refuse;") + std::to_string(m.runtime);
	if (!m.playable) {
		std::string arg = m.arg;
		for (char& c : arg) if (c == ';') c = ',';
		out += ";" + m.kind + ";" + arg + ";" + m.reason;
	}
	return jstr(env, out);
}

// Authorship for the launcher's About page: "<author>\n<url>\n<1 = signed with the release key>".
#include "provenance.h"
extern "C" JNIEXPORT jstring JNICALL
Java_org_openbw_android_SetupActivity_nativeOrigin(JNIEnv* env, jclass, jobjectArray jDigests) {
	const std::string cert = provenance::release_cert();
	bool official = false;
	jsize n = jDigests ? env->GetArrayLength(jDigests) : 0;
	for (jsize i = 0; i < n && !official; ++i) {
		jstring s = (jstring)env->GetObjectArrayElement(jDigests, i);
		if (!s) continue;
		const char* c = env->GetStringUTFChars(s, nullptr);
		official = c && cert == c;
		if (c) env->ReleaseStringUTFChars(s, c);
		env->DeleteLocalRef(s);
	}
	std::string out = provenance::author() + "\n" + provenance::url() + "\n" + (official ? "1" : "0");
	return jstr(env, out);
}
