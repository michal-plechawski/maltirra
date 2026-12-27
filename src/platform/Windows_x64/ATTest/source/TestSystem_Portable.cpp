// Adapter for running the shared portable tests in the Windows test harness.

#include <stdafx.h>
#include <stdio.h>
#include <windows.h>
#include <at/attest/portabletest.h>
#include <test.h>

void ATPortableTestPumpMessages() {
	MSG msg;
	while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
}

DEFINE_TEST(System_Portable) {
	size_t testCount = 0;
	const ATPortableTestCase *tests = ATGetPortableTests(testCount);
	size_t failures = 0;

	for(size_t i = 0; i < testCount; ++i) {
		ATPortableTestContext context;
		printf("Running portable test: %s\n", tests[i].mpName);
		fflush(stdout);
		bool succeeded = false;
		try {
			succeeded = tests[i].mpTestFn(context);
		} catch (const VDException& e) {
			fprintf(stderr, "Portable test %s threw an exception: %ls\n", tests[i].mpName, e.wc_str());
			++failures;
			continue;
		}

		if (!succeeded) {
			fprintf(stderr, "Portable test %s failed at %s:%d: %s\n",
				tests[i].mpName,
				context.mpFile ? context.mpFile : "<unknown>",
				context.mLine,
				context.mpExpression ? context.mpExpression : "<no expression>");
			++failures;
		}
	}

	printf("Portable tests complete. Tests: %zu, failures: %zu\n", testCount, failures);
	fflush(stdout);
	TEST_ASSERTF(!failures, "Portable tests failed: %zu of %zu", failures, testCount);
	return 0;
}
