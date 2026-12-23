// Soup regex engine through regex.new / match / search / split / replace. Input = pattern '\n' subject.
#include "harness_common.hpp"
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	static const Lib libs[] = {PLUTO_LIB_BASE, PLUTO_LIB_STRING, PLUTO_LIB_TABLE, {PLUTO_REGEXLIBNAME, luaopen_regex}};
	static const char* script =
		"local pat, subj = D:match('^(.-)\\n(.*)$')\n"
		"if not pat then pat, subj = D, '' end\n"
		"subj = subj:sub(1, 256)\n"
		"local ok, re = pcall(regex.new, pat)\n"
		"if ok and re then\n"
		"  pcall(re.match, re, subj) pcall(re.search, re, subj) pcall(re.split, re, subj)\n"
		"  pcall(re.replace, re, subj, 'x') pcall(tostring, re)\n"
		"end\n"
		"pcall(regex.match, pat, subj)\n";
	run_driver(libs, 4, script, data, size);
	return 0;
}
