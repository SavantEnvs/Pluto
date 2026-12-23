// xml.decode then xml.encode of the decoded tree.
#include "harness_common.hpp"
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	static const Lib libs[] = {PLUTO_LIB_BASE, PLUTO_LIB_STRING, PLUTO_LIB_TABLE, {PLUTO_XMLLIBNAME, luaopen_xml}};
	static const char* script =
		"local ok, v = pcall(xml.decode, D)\n"
		"if ok and type(v) == 'table' then pcall(xml.encode, v) end\n";
	run_driver(libs, 4, script, data, size);
	return 0;
}
