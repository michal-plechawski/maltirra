#include <at/atnativeui/progress.h>
#include <at/attest/portabletest.h>

namespace {

VDGUIHandle MakeHandle(int& value) {
	return reinterpret_cast<VDGUIHandle>(&value);
}

}

bool ATTestNativeUIProgressParentNestedScopesRestoreInLifoOrder(ATPortableTestContext& context) {
	const VDGUIHandle original = ATUIGetProgressParent();
	int firstToken = 0;
	int secondToken = 0;
	const VDGUIHandle first = MakeHandle(firstToken);
	const VDGUIHandle second = MakeHandle(secondToken);

	{
		ATUIProgressParentScope restore(original);
		AT_PORTABLE_TEST_ASSERT(context, ATUIGetProgressParent() == original);
		{
			ATUIProgressParentScope firstScope(first);
			AT_PORTABLE_TEST_ASSERT(context, ATUIGetProgressParent() == first);
			{
				ATUIProgressParentScope secondScope(second);
				AT_PORTABLE_TEST_ASSERT(context, ATUIGetProgressParent() == second);
			}
			AT_PORTABLE_TEST_ASSERT(context, ATUIGetProgressParent() == first);
		}
		AT_PORTABLE_TEST_ASSERT(context, ATUIGetProgressParent() == original);
	}

	AT_PORTABLE_TEST_ASSERT(context, ATUIGetProgressParent() == original);
	return true;
}

bool ATTestNativeUIProgressParentNullAndExceptionRestore(ATPortableTestContext& context) {
	const VDGUIHandle original = ATUIGetProgressParent();
	int token = 0;
	const VDGUIHandle parent = MakeHandle(token);
	{
		ATUIProgressParentScope restore(original);
		{
			ATUIProgressParentScope parentScope(parent);
			AT_PORTABLE_TEST_ASSERT(context, ATUIGetProgressParent() == parent);
			{
				ATUIProgressParentScope nullScope(nullptr);
				AT_PORTABLE_TEST_ASSERT(context, ATUIGetProgressParent() == nullptr);
			}
			AT_PORTABLE_TEST_ASSERT(context, ATUIGetProgressParent() == parent);
			try {
				ATUIProgressParentScope exceptionScope(nullptr);
				throw 17;
			} catch(int value) {
				AT_PORTABLE_TEST_ASSERT(context, value == 17);
			}
			AT_PORTABLE_TEST_ASSERT(context, ATUIGetProgressParent() == parent);
		}
		AT_PORTABLE_TEST_ASSERT(context, ATUIGetProgressParent() == original);
	}
	AT_PORTABLE_TEST_ASSERT(context, ATUIGetProgressParent() == original);
	return true;
}
