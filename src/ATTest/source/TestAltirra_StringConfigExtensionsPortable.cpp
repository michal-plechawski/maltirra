#include <at/attest/portabletest.h>
#include <uiconfgeneric.h>
#include <cwchar>
#include <stdexcept>
#include <string>
#include "genericconfigportablefixture.h"

using namespace ATGenericConfigTest;

bool ATTestAltirraGenericStringValidation(ATPortableTestContext& context) {
	HeadlessView view;
	auto& flag = view.AddCheckbox();
	flag.SetTag("flag").SetDefault(false);
	auto& stringView = view.AddStringEdit();
	stringView.SetTag("text").SetDefault(L"default").SetRequired(true).SetValidation(
		[](VDStringW& candidate) {
			candidate = L"mutated rejected copy";
			return false;
		},
		L"Text rejected by test validation.");
	auto& string = view.Find<StringField>("text");

	ATPropertySet properties;
	properties.SetBool("flag", false);
	properties.SetString("text", L"original text");
	properties.SetString("unrelated", L"keep");
	view.Read(properties);
	flag.SetValue(true);
	string.SetValue(L"raw rejected value");

	bool rejected = false;
	try {
		view.Write(properties);
	} catch (const std::invalid_argument& e) {
		rejected = true;
		AT_PORTABLE_TEST_ASSERT(context, std::string(e.what()) == "Text rejected by test validation.");
	}
	AT_PORTABLE_TEST_ASSERT(context, rejected);
	AT_PORTABLE_TEST_ASSERT(context, !properties.GetBool("flag", true));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(properties.GetString("text"), L"original text"));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(properties.GetString("unrelated"), L"keep"));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(string.GetValue(), L"raw rejected value"));
	return true;
}

bool ATTestAltirraGenericStringValidationNormalization(ATPortableTestContext& context) {
	HeadlessView view;
	auto& stringView = view.AddStringEdit();
	stringView.SetTag("text").SetDefault(L"F16").SetRequired(true).SetValidation(
		[](VDStringW& candidate) {
			if (candidate == L"  F16  ")
				candidate = L"F16";
			return true;
		},
		L"Invalid text value.");
	auto& string = view.Find<StringField>("text");

	ATPropertySet properties;
	properties.SetString("text", L"stored old value");
	properties.SetString("unrelated", L"preserved");
	view.Read(properties);
	string.SetValue(L"  F16  ");
	view.Write(properties);
	const wchar_t *storedText = nullptr;
	AT_PORTABLE_TEST_ASSERT(context, !properties.TryGetString("text", storedText));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(string.GetValue(), L"  F16  "));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(properties.GetString("unrelated"), L"preserved"));

	string.SetValidation([](VDStringW& candidate) {
		candidate.clear();
		return true;
	}, L"Empty after normalization.");
	string.SetValue(L"will normalize empty");
	bool requiredRejected = false;
	try {
		view.Write(properties);
	} catch (const std::invalid_argument&) {
		requiredRejected = true;
	}
	AT_PORTABLE_TEST_ASSERT(context, requiredRejected);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(string.GetValue(), L"will normalize empty"));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(properties.GetString("unrelated"), L"preserved"));
	AT_PORTABLE_TEST_ASSERT(context, !properties.TryGetString("text", storedText));

	string.SetValidation(vdfunction<bool(VDStringW&)>(), L"");
	string.SetValue(L"F16");
	view.Write(properties);
	AT_PORTABLE_TEST_ASSERT(context, !properties.TryGetString("text", storedText));

	bool taglessValidationRan = false;
	auto& taglessView = view.AddStringEdit();
	taglessView.SetTag("temporary").SetValue(L"tagless input").SetValidation(
		[&](VDStringW& candidate) {
			taglessValidationRan = true;
			candidate = L"ignored normalized value";
			return false;
		},
		L"Tagless rejected.");
	auto& tagless = view.Find<StringField>("temporary");
	tagless.SetTag("");
	bool taglessRejected = false;
	try {
		view.Write(properties);
	} catch (const std::invalid_argument&) {
		taglessRejected = true;
	}
	AT_PORTABLE_TEST_ASSERT(context, taglessValidationRan && taglessRejected);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(tagless.GetValue(), L"tagless input"));
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(properties.GetString("unrelated"), L"preserved"));
	return true;
}
