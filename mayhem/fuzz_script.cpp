// Sandboxed script runner: fuzz bytes are loaded and run as Pluto source with only pure libs
// (no io/os/package/debug/socket/http/ffi). A deterministic instruction-count hook and a memory cap
// bound each run (both raise ordinary Lua errors, no timers or non-local exits).
#include "harness_common.hpp"

static void count_hook(lua_State* L, lua_Debug*) {
	luaL_error(L, "instruction limit");
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	static const Lib libs[] = {PLUTO_LIB_BASE, PLUTO_LIB_STRING, PLUTO_LIB_TABLE, PLUTO_LIB_MATH, PLUTO_LIB_UTF8,
		{LUA_COLIBNAME, luaopen_coroutine}, {PLUTO_JSONLIBNAME, luaopen_json}, {PLUTO_XMLLIBNAME, luaopen_xml},
		{PLUTO_CATLIBNAME, luaopen_cat}, {PLUTO_BIGINTLIBNAME, luaopen_bigint}, {PLUTO_BASE32LIBNAME, luaopen_base32},
		{PLUTO_BASE64LIBNAME, luaopen_base64}, {PLUTO_BASE58LIBNAME, luaopen_base58}, {PLUTO_URLLIBNAME, luaopen_url},
		{PLUTO_REGEXLIBNAME, luaopen_regex}, {PLUTO_VECTOR3LIBNAME, luaopen_vector3}, {PLUTO_ASSERTLIBNAME, luaopen_assert},
		{PLUTO_BUFFERLIBNAME, luaopen_buffer}};
	lua_State* L = new_capped_state();
	if (!L) return 0;
	open_libs(L, libs, sizeof(libs) / sizeof(libs[0]));
	// Remove everything that touches the filesystem or process, and silence output.
	static const char* strip =
		"dofile = nil loadfile = nil print = function() end warn = function() end "
		"collectgarbage = nil require = nil io = nil os = nil debug = nil package = nil";
	if (luaL_dostring(L, strip) == LUA_OK &&
	    luaL_loadbufferx(L, (const char*)data, size, "=f", "t") == LUA_OK) {
		lua_sethook(L, count_hook, LUA_MASKCOUNT, 1000000);
		lua_pcall(L, 0, 0, 0);
	}
	lua_close(L);
	return 0;
}
