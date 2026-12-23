// Lua string library on fuzz input: pack/unpack/format/find/gsub/rep-free paths. Input = selector byte, format, '\n', data.
#include "harness_common.hpp"
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	static const Lib libs[] = {PLUTO_LIB_BASE, PLUTO_LIB_STRING, PLUTO_LIB_TABLE, PLUTO_LIB_UTF8};
	if (size < 1) return 0;
	static const char* script =
		"local sel = D:byte(1) % 6\n"
		"local fmt, rest = D:sub(2):match('^(.-)\\n(.*)$')\n"
		"if not fmt then fmt, rest = D:sub(2), '' end\n"
		"rest = rest:sub(1, 512)\n"
		"if sel == 0 then pcall(string.unpack, fmt, rest) pcall(string.packsize, fmt)\n"
		"elseif sel == 1 then pcall(string.pack, fmt, rest, 1, 2.5)\n"
		"elseif sel == 2 then pcall(string.format, fmt, rest, 1, 2.5)\n"
		"elseif sel == 3 then pcall(string.find, rest, fmt) pcall(string.match, rest, fmt)\n"
		"elseif sel == 4 then pcall(string.gsub, rest, fmt, '%0') pcall(string.gsub, rest, fmt, {a=1})\n"
		"else pcall(utf8.len, rest) pcall(utf8.codepoint, rest, 1, -1) pcall(utf8.char, rest:byte(1, 8)) pcall(string.format, '%q', rest) end\n";
	run_driver(libs, 4, script, data, size);
	return 0;
}
