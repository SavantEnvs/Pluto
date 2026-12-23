// Pluto lexer + parser + codegen on source text. The chunk is compiled, never run.
#include "harness_common.hpp"
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	lua_State* L = new_capped_state();
	if (!L) return 0;
	luaL_loadbufferx(L, (const char*)data, size, "f", "t");
	lua_close(L);
	return 0;
}
