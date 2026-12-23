// Shared helpers for the Pluto fuzz harnesses: build a Lua state with selected libs and run a
// fixed Lua driver script with the fuzz bytes exposed as the global string `D`.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"

// Allocator with a 256 MB cap: an oversized request fails with an ordinary Lua memory error
// instead of ASan aborting on the allocation size. Per-input state: reset in new_capped_state().
static size_t g_used;
static const size_t kMemLimit = 256u << 20;

static void* limited_alloc(void*, void* ptr, size_t osize, size_t nsize) {
	if (!ptr) osize = 0;
	if (nsize == 0) { g_used -= osize; free(ptr); return nullptr; }
	if (g_used - osize + nsize > kMemLimit) return nullptr;
	void* p = realloc(ptr, nsize);
	if (p) g_used = g_used - osize + nsize;
	return p;
}

static lua_State* new_capped_state() {
	g_used = 0;
	return lua_newstate(limited_alloc, nullptr, 0);
}

struct Lib { const char* name; lua_CFunction open; };

#define PLUTO_LIB_BASE   {LUA_GNAME, luaopen_base}
#define PLUTO_LIB_STRING {LUA_STRLIBNAME, luaopen_string}
#define PLUTO_LIB_TABLE  {LUA_TABLIBNAME, luaopen_table}
#define PLUTO_LIB_MATH   {LUA_MATHLIBNAME, luaopen_math}
#define PLUTO_LIB_UTF8   {LUA_UTF8LIBNAME, luaopen_utf8}

static void open_libs(lua_State* L, const Lib* libs, size_t n) {
	for (size_t i = 0; i != n; ++i) {
		luaL_requiref(L, libs[i].name, libs[i].open, 1);
		lua_pop(L, 1);
	}
}

// Runs `script` once in a fresh state that has `libs` open and D = the input. Errors are
// expected (the script uses pcall for the fuzzed call); the state is always closed.
static void run_driver(const Lib* libs, size_t nlibs, const char* script, const uint8_t* data, size_t size) {
	lua_State* L = new_capped_state();
	if (!L) return;
	open_libs(L, libs, nlibs);
	lua_pushlstring(L, (const char*)data, size);
	lua_setglobal(L, "D");
	if (luaL_loadstring(L, script) == LUA_OK) {
		lua_pcall(L, 0, 0, 0);
	}
	lua_close(L);
}
