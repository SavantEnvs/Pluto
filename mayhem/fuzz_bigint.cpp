// Soup Bigint through the bigint library. Input = number A '\n' number B; pow exponent is bounded by the driver.
#include "harness_common.hpp"
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	static const Lib libs[] = {PLUTO_LIB_BASE, PLUTO_LIB_STRING, PLUTO_LIB_TABLE, {PLUTO_BIGINTLIBNAME, luaopen_bigint}};
	static const char* script =
		"local a, b = D:match('^(.-)\\n(.*)$')\n"
		"if not a then a, b = D, '3' end\n"
		"a, b = a:sub(1, 200), b:sub(1, 200)\n"
		"local ok1, x = pcall(bigint.new, a)\n"
		"local ok2, y = pcall(bigint.new, b)\n"
		"if ok1 and ok2 then\n"
		"  pcall(function() return x + y end) pcall(function() return x - y end) pcall(function() return x * y end)\n"
		"  pcall(function() return x / y end) pcall(function() return x % y end) pcall(function() return x == y end)\n"
		"  pcall(function() return x < y end) pcall(function() return x <= y end)\n"
		"  pcall(bigint.tostring, x) pcall(bigint.hex, x) pcall(tostring, x)\n"
		"  pcall(bigint.pow, x, (tonumber(b) or 2) % 64)\n"
		"end\n";
	run_driver(libs, 4, script, data, size);
	return 0;
}
