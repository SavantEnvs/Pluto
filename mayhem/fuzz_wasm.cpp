// WebAssembly module parser: wasm.describe(bytes).
#include "harness_common.hpp"
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	static const Lib libs[] = {PLUTO_LIB_BASE, PLUTO_LIB_STRING, PLUTO_LIB_TABLE, {PLUTO_WASMLIBNAME, luaopen_wasm}};
	static const char* script = "pcall(wasm.describe, D)\n";
	run_driver(libs, 4, script, data, size);
	return 0;
}
