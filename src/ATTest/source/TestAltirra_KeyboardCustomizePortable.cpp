#include <at/attest/portabletest.h>
#include <keyboardcustomize.h>
#include <vd2/system/strutil.h>
#include <vd2/vdjson/jsonreader.h>
#include <vd2/vdjson/jsonvalue.h>
#include <algorithm>
#include <cstring>
#include <cwchar>
#include <string>
#include <vector>

namespace {

bool ContainsIndex(const vdfastvector<uint32>& indices, size_t index) {
	return std::find(indices.begin(), indices.end(), index) != indices.end();
}

bool ReadText(const std::string& text, vdfastvector<uint32>& mappings) {
	return ATReadKeyboardMap(text.data(), text.size(), mappings);
}

}

bool ATTestAltirraKeyboardCustomizeCatalogOrderAndSpecialKeys(ATPortableTestContext& context) {
	const auto scanCodes = ATGetKeyboardEditorScanCodes();
	AT_PORTABLE_TEST_ASSERT(context, scanCodes.size() > 200);
	AT_PORTABLE_TEST_ASSERT(context, scanCodes[0] == kATUIKeyScanCode_Start);
	AT_PORTABLE_TEST_ASSERT(context, scanCodes[1] == kATUIKeyScanCode_Select);
	AT_PORTABLE_TEST_ASSERT(context, scanCodes[2] == kATUIKeyScanCode_Option);
	AT_PORTABLE_TEST_ASSERT(context, scanCodes[3] == kATUIKeyScanCode_Break);
	AT_PORTABLE_TEST_ASSERT(context, scanCodes[4] == 0x3F);
	AT_PORTABLE_TEST_ASSERT(context, ATGetKeyboardEditorScanCodeIndex(0x100) == 0);
	AT_PORTABLE_TEST_ASSERT(context, ATGetKeyboardEditorScanCodeIndex(0x103) == 3);
	AT_PORTABLE_TEST_ASSERT(context, ATGetKeyboardEditorScanCodeIndex(0x1FF) == scanCodes.size());
	AT_PORTABLE_TEST_ASSERT(context, std::wcscmp(ATUIGetNameForKeyCode(scanCodes[0]), L"Start") == 0);
	AT_PORTABLE_TEST_ASSERT(context, std::wcscmp(ATUIGetNameForKeyCode(scanCodes[3]), L"Break") == 0);
	return true;
}

bool ATTestAltirraKeyboardCustomizeCaseInsensitiveFilter(ATPortableTestContext& context) {
	vdfastvector<uint32> indices;
	ATFilterKeyboardEditorScanCodes(L"sHiFt+a", indices);
	AT_PORTABLE_TEST_ASSERT(context, indices.size() == 2);
	AT_PORTABLE_TEST_ASSERT(context, ContainsIndex(indices, ATGetKeyboardEditorScanCodeIndex(0x7F)) && ContainsIndex(indices, ATGetKeyboardEditorScanCodeIndex(0xFF)));
	ATFilterKeyboardEditorScanCodes(L"BREAK", indices);
	AT_PORTABLE_TEST_ASSERT(context, indices.size() == 1 && indices[0] == 3);
	ATFilterKeyboardEditorScanCodes(L"not a key name", indices);
	AT_PORTABLE_TEST_ASSERT(context, indices.empty());
	ATFilterKeyboardEditorScanCodes(nullptr, indices);
	AT_PORTABLE_TEST_ASSERT(context, indices.size() == ATGetKeyboardEditorScanCodes().size());
	return true;
}

bool ATTestAltirraKeyboardCustomizeEditorSortOrder(ATPortableTestContext& context) {
	vdfastvector<uint32> mappings = {
		ATUIPackKeyboardMapping(0x15, 'Z', 0),
		ATUIPackKeyboardMapping(0x3F, 'A', 0),
		ATUIPackKeyboardMapping(0x100, 'B', 0),
		ATUIPackKeyboardMapping(0x3F, 'B', 0)
	};
	ATSortKeyboardEditorMappings(mappings);
	AT_PORTABLE_TEST_ASSERT(context, (mappings[0] & 0x1FF) == 0x100);
	AT_PORTABLE_TEST_ASSERT(context, (mappings[1] & 0x1FF) == 0x3F);
	AT_PORTABLE_TEST_ASSERT(context, mappings[1] < mappings[2]);
	AT_PORTABLE_TEST_ASSERT(context, (mappings[3] & 0x1FF) == 0x15);
	AT_PORTABLE_TEST_ASSERT(context, ATCompareKeyboardEditorMappings(mappings[0], mappings[1]));
	AT_PORTABLE_TEST_ASSERT(context, !ATCompareKeyboardEditorMappings(mappings[1], mappings[0]));
	return true;
}

bool ATTestAltirraKeyboardCustomizeBindReplacementAndPreservation(ATPortableTestContext& context) {
	const uint32 inputBase = ATUIPackKeyboardMapping(0, 'Q', kATUIKeyboardMappingModifier_Shift);
	const uint32 sameSourceOtherTarget = inputBase + 0x15;
	const uint32 sameSourceCurrentTarget = inputBase + 0x3F;
	const uint32 otherSourceSameTarget = ATUIPackKeyboardMapping(0x3F, 'A', 0);
	vdfastvector<uint32> mappings = { sameSourceOtherTarget, otherSourceSameTarget, sameSourceCurrentTarget };

	const size_t index = ATBindKeyboardEditorMapping(mappings, inputBase, 0x100);
	AT_PORTABLE_TEST_ASSERT(context, index != size_t(-1) && index < mappings.size());
	AT_PORTABLE_TEST_ASSERT(context, mappings.size() == 2);
	AT_PORTABLE_TEST_ASSERT(context, std::is_sorted(mappings.begin(), mappings.end(), ATCompareKeyboardEditorMappings));
	AT_PORTABLE_TEST_ASSERT(context, ATIsKeyboardEditorScanCodeMapped(mappings, 0x100));
	AT_PORTABLE_TEST_ASSERT(context, ATIsKeyboardEditorScanCodeMapped(mappings, 0x3F));
	AT_PORTABLE_TEST_ASSERT(context, mappings[index] == inputBase + 0x100);
	uint32 replacedSourceCount = 0;
	for(uint32 mapping : mappings) {
		if((mapping & 0xFFFFFE00) == inputBase) {
			++replacedSourceCount;
			AT_PORTABLE_TEST_ASSERT(context, mapping == inputBase + 0x100);
		}
	}
	AT_PORTABLE_TEST_ASSERT(context, replacedSourceCount == 1);

	const auto before = mappings;
	AT_PORTABLE_TEST_ASSERT(context, ATBindKeyboardEditorMapping(mappings, 0, 0x3F) == size_t(-1));
	AT_PORTABLE_TEST_ASSERT(context, ATBindKeyboardEditorMapping(mappings, inputBase | 1, 0x3F) == size_t(-1));
	AT_PORTABLE_TEST_ASSERT(context, ATBindKeyboardEditorMapping(mappings, inputBase | 0x40000000, 0x3F) == size_t(-1));
	AT_PORTABLE_TEST_ASSERT(context, ATBindKeyboardEditorMapping(mappings, inputBase, 0x1FF) == size_t(-1));
	AT_PORTABLE_TEST_ASSERT(context, mappings == before);
	return true;
}

bool ATTestAltirraKeyboardCustomizeRemoveSingleRow(ATPortableTestContext& context) {
	vdfastvector<uint32> mappings = {
		ATUIPackKeyboardMapping(0x3F, 'A', 0),
		ATUIPackKeyboardMapping(0x15, 'B', 0)
	};
	AT_PORTABLE_TEST_ASSERT(context, !ATRemoveKeyboardEditorMapping(mappings, 2));
	AT_PORTABLE_TEST_ASSERT(context, ATRemoveKeyboardEditorMapping(mappings, 0));
	AT_PORTABLE_TEST_ASSERT(context, mappings.size() == 1 && (mappings[0] & 0x1FF) == 0x15);
	AT_PORTABLE_TEST_ASSERT(context, ATGetKeyboardEditorScanCodeIndex(0x100) == 0);
	return true;
}

bool ATTestAltirraKeyboardCustomizeATKMapRoundTripAndSchema(ATPortableTestContext& context) {
	const std::string input =
		R"({".comment":"ignored",".type":"keymap","mappings":[)"
		R"({"scancode":63,"char":"A"},)"
		R"({"scancode":21,"vk":"F","modifiers":3},)"
		R"({"scancode":256,"vk":65}]})";
	vdfastvector<uint32> mappings;
	AT_PORTABLE_TEST_ASSERT(context, ReadText(input, mappings));
	AT_PORTABLE_TEST_ASSERT(context, mappings.size() == 3 && std::is_sorted(mappings.begin(), mappings.end()));
	AT_PORTABLE_TEST_ASSERT(context, mappings[0] == ATUIPackKeyboardMapping(0x100, 'A', 0));
	AT_PORTABLE_TEST_ASSERT(context, mappings[1] == ATUIPackKeyboardMapping(0x15, 'F', 3u << 25));
	AT_PORTABLE_TEST_ASSERT(context, mappings[2] == ATUIPackKeyboardMapping(0x3F, 'A', kATUIKeyboardMappingModifier_Cooked));

	VDStringW output;
	ATWriteKeyboardMap(mappings, output);
	AT_PORTABLE_TEST_ASSERT(context, output.find(L".comment") != VDStringW::npos);
	AT_PORTABLE_TEST_ASSERT(context, output.find(L"Altirra keyboard map") != VDStringW::npos);
	AT_PORTABLE_TEST_ASSERT(context, output.find(L".type") != VDStringW::npos);
	AT_PORTABLE_TEST_ASSERT(context, output.find(L"keymap") != VDStringW::npos);
	VDJSONReader reader;
	VDJSONDocument document;
	AT_PORTABLE_TEST_ASSERT(context, reader.Parse(output.data(), output.size() * sizeof(wchar_t), document));
	AT_PORTABLE_TEST_ASSERT(context, std::wcscmp(document.Root()[".comment"].AsString(), L"Altirra keyboard map") == 0);
	AT_PORTABLE_TEST_ASSERT(context, std::wcscmp(document.Root()[".type"].AsString(), L"keymap") == 0);
	const auto outputMappings = document.Root()["mappings"];
	AT_PORTABLE_TEST_ASSERT(context, outputMappings.IsArray() && outputMappings.GetArrayLength() == 3);
	AT_PORTABLE_TEST_ASSERT(context, outputMappings[size_t(0)]["scancode"].AsInt64() == 0x100);
	AT_PORTABLE_TEST_ASSERT(context, outputMappings[size_t(0)]["vk"].IsString() && std::wcscmp(outputMappings[size_t(0)]["vk"].AsString(), L"A") == 0);
	AT_PORTABLE_TEST_ASSERT(context, outputMappings[size_t(1)]["vk"].IsString() && std::wcscmp(outputMappings[size_t(1)]["vk"].AsString(), L"F") == 0);
	AT_PORTABLE_TEST_ASSERT(context, outputMappings[size_t(1)]["modifiers"].AsInt64() == 3);
	AT_PORTABLE_TEST_ASSERT(context, outputMappings[size_t(2)]["char"].IsString() && std::wcscmp(outputMappings[size_t(2)]["char"].AsString(), L"A") == 0);

	const VDStringW mapOutput=output;
	const uint32 numericExport[] = {
		ATUIPackKeyboardMapping(0x20, 0x80, kATUIKeyboardMappingModifier_Cooked),
		ATUIPackKeyboardMapping(0x21, 'a', 0)
	};
	ATWriteKeyboardMap(numericExport, output);
	VDJSONReader numericReader;
	VDJSONDocument numericDocument;
	AT_PORTABLE_TEST_ASSERT(context, numericReader.Parse(output.data(), output.size() * sizeof(wchar_t), numericDocument));
	const auto numericMappings = numericDocument.Root()["mappings"];
	AT_PORTABLE_TEST_ASSERT(context, numericMappings[size_t(0)]["vk"].AsInt64() == 'a');
	AT_PORTABLE_TEST_ASSERT(context, numericMappings[size_t(1)]["char"].AsInt64() == 0x80);

	const VDStringA utf8(VDTextWToU8(mapOutput));
	vdfastvector<uint32> roundTrip;
	AT_PORTABLE_TEST_ASSERT(context, ATReadKeyboardMap(utf8.data(), utf8.size(), roundTrip));
	AT_PORTABLE_TEST_ASSERT(context, roundTrip == mappings);
	return true;
}

bool ATTestAltirraKeyboardCustomizeATKMapDuplicateAndRangeRules(ATPortableTestContext& context) {
	const std::string input =
		R"({".type":"keymap","mappings":[)"
		R"({"scancode":63,"vk":65},{"scancode":63,"vk":65},)"
		R"({"scancode":9,"vk":66},{"scancode":512,"vk":67},)"
		R"({"scancode":63,"vk":68,"modifiers":0},)"
		R"({"scancode":63,"vk":65536},{"scancode":63,"char":65535},)"
		R"({"scancode":63,"char":65534},{"scancode":"63","vk":69}]})";
	vdfastvector<uint32> mappings = { 0x12345678 };
	AT_PORTABLE_TEST_ASSERT(context, ReadText(input, mappings));
	AT_PORTABLE_TEST_ASSERT(context, mappings.size() == 3);
	AT_PORTABLE_TEST_ASSERT(context, mappings[0] == ATUIPackKeyboardMapping(0x3F, 'A', 0));
	AT_PORTABLE_TEST_ASSERT(context, mappings[1] == ATUIPackKeyboardMapping(0, 'E', 0));
	AT_PORTABLE_TEST_ASSERT(context, mappings[2] == ATUIPackKeyboardMapping(0x3F, 65534, kATUIKeyboardMappingModifier_Cooked));
	return true;
}

bool ATTestAltirraKeyboardCustomizeATKMapMalformedAtomicAndLimit(ATPortableTestContext& context) {
	vdfastvector<uint32> mappings = { ATUIPackKeyboardMapping(0x3F, 'A', 0) };
	const auto original = mappings;
	for(const char *text : {
		"not json",
		R"({".type":"other","mappings":[]})",
		R"({".type":"keymap","mappings":{}})",
		R"({".type":"keymap","mappings":[2]})",
		R"({".type":"keymap","mappings":[{}]})",
		R"({".type":"keymap","mappings":[{"scancode":63,"char":"AB"}]})",
		R"({".type":"keymap","mappings":[{"scancode":63,"vk":"a"}]})",
		R"({".type":"keymap","mappings":[{"scancode":63,"vk":65,"modifiers":"1"}]})"
	}) {
		AT_PORTABLE_TEST_ASSERT(context, !ATReadKeyboardMap(text, std::strlen(text), mappings));
		AT_PORTABLE_TEST_ASSERT(context, mappings == original);
	}
	std::string oversize(0x1000001, ' ');
	AT_PORTABLE_TEST_ASSERT(context, !ReadText(oversize, mappings));
	AT_PORTABLE_TEST_ASSERT(context, mappings == original);
	return true;
}

bool ATTestAltirraKeyboardCustomizeATKMapUTFEncodingsAndBMPBoundary(ATPortableTestContext& context) {
	const std::string json = R"({".type":"keymap","mappings":[{"scancode":63,"char":"A"}]})";
	std::vector<char> utf16;
	std::vector<char> utf32;
	for(unsigned char c : json) {
		utf16.push_back(static_cast<char>(c));
		utf16.push_back(0);
		utf32.push_back(static_cast<char>(c));
		utf32.insert(utf32.end(), 3, 0);
	}
	vdfastvector<uint32> mappings;
	AT_PORTABLE_TEST_ASSERT(context, ATReadKeyboardMap(utf16.data(), utf16.size(), mappings));
	AT_PORTABLE_TEST_ASSERT(context, mappings.size() == 1);
	AT_PORTABLE_TEST_ASSERT(context, ATReadKeyboardMap(utf32.data(), utf32.size(), mappings));
	AT_PORTABLE_TEST_ASSERT(context, mappings.size() == 1);
	const std::string bmp = R"({".type":"keymap","mappings":[{"scancode":63,"char":"\u00E9"}]})";
	AT_PORTABLE_TEST_ASSERT(context, ReadText(bmp, mappings));
	AT_PORTABLE_TEST_ASSERT(context, mappings.size() == 1);
	AT_PORTABLE_TEST_ASSERT(context, mappings[0] == ATUIPackKeyboardMapping(0x3F, 0xE9, kATUIKeyboardMappingModifier_Cooked));
	const std::string nonBMP = R"({".type":"keymap","mappings":[{"scancode":63,"char":"\uD83D\uDE80"}]})";
	const auto before = mappings;
	AT_PORTABLE_TEST_ASSERT(context, !ReadText(nonBMP, mappings));
	AT_PORTABLE_TEST_ASSERT(context, mappings == before);
	return true;
}
