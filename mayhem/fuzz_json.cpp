// json.decode (text, ordered, null-preserving and msgpack modes) then json.encode of the result.
#include "harness_common.hpp"
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	static const Lib libs[] = {PLUTO_LIB_BASE, PLUTO_LIB_STRING, PLUTO_LIB_TABLE, {PLUTO_JSONLIBNAME, luaopen_json}};
	if (size < 1) return 0;
	static const char* script =
		"local flags = D:byte(1) & 7\n"
		"local ok, v = pcall(json.decode, D:sub(2), flags)\n"
		"if ok and v ~= nil then pcall(json.encode, v) pcall(json.encode, v, 0) end\n";
	run_driver(libs, 4, script, data, size);
	return 0;
}
