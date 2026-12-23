// base32/base58/base64/url/crypto/cat codecs. First byte selects the function; round-trips where defined.
#include "harness_common.hpp"
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	static const Lib libs[] = {PLUTO_LIB_BASE, PLUTO_LIB_STRING, PLUTO_LIB_TABLE,
		{PLUTO_BASE32LIBNAME, luaopen_base32}, {PLUTO_BASE58LIBNAME, luaopen_base58}, {PLUTO_BASE64LIBNAME, luaopen_base64},
		{PLUTO_URLLIBNAME, luaopen_url}, {PLUTO_CRYPTOLIBNAME, luaopen_crypto}, {PLUTO_CATLIBNAME, luaopen_cat}};
	if (size < 1) return 0;
	static const char* script =
		"local sel = D:byte(1) % 8\n"
		"local s = D:sub(2)\n"
		"local function rt(lib)\n"
		"  local ok, d = pcall(lib.decode, s) if ok and type(d) == 'string' then pcall(lib.encode, d) end\n"
		"  pcall(lib.encode, s)\n"
		"end\n"
		"if sel == 0 then rt(base32) elseif sel == 1 then rt(base58) elseif sel == 2 then rt(base64)\n"
		"elseif sel == 3 then local ok, u = pcall(url.parse, s) pcall(url.encode, s) pcall(url.decode, s)\n"
		"elseif sel == 4 then pcall(crypto.md5, s) pcall(crypto.sha1, s) pcall(crypto.sha256, s) pcall(crypto.crc32, s) pcall(crypto.hash, 'sha512', s)\n"
		"elseif sel == 5 then local ok, v = pcall(cat.decode, s) if ok and v ~= nil then pcall(cat.encode, v) end\n"
		"elseif sel == 6 then pcall(cat.encode, s) pcall(cat.encode, {s, 1, {s}}) pcall(cat.encode, 1)\n"
		"else pcall(crypto.crc32c, s) pcall(crypto.adler32, s) pcall(crypto.joaat, s) end\n";
	run_driver(libs, 9, script, data, size);
	return 0;
}
