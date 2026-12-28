#include <uiconfvalidation.h>

#include <cerrno>
#include <cwchar>
#include <cwctype>

bool ATUIConfigTryParseInt(const wchar_t *text, sint32 minimum, sint32 maximum, sint32& value) {
	if (!text || minimum > maximum)
		return false;

	wchar_t *end = nullptr;
	errno = 0;
	const long long parsed = std::wcstoll(text, &end, 10);
	if (end == text || errno == ERANGE || parsed < minimum || parsed > maximum)
		return false;

	while (*end && std::iswspace(*end))
		++end;
	if (*end)
		return false;

	value = (sint32)parsed;
	return true;
}

bool ATUIConfigIsTextValid(const wchar_t *text, bool required) {
	return !required || (text && *text != L'\0');
}
