// Portable functional tests for compiling and running ATVM programs.
#include <cstring>
#include <cstdio>
#include <at/atvm/compiler.h>
#include <at/attest/portabletest.h>

namespace {
const ATVMFunction *CompileIntProgram(ATVMCompiler& compiler, const char *body) {
	const ATVMScriptFragment fragment { body, 0, std::strlen(body) };
	const ATVMFunction *function = compiler.DeferCompile(kATVMTypeInt, fragment);
	if (!compiler.CompileDeferred()) {
		std::fprintf(stderr, "ATVM compilation failed: %s\n", compiler.GetError());
		return nullptr;
	}
	return function;
}

sint32 AddWithDomain(sint32 a, sint32 b, ATVMDomain& domain) {
	return (sint32)domain.mNumThreadVariables + a * 10 + b;
}

const ATVMObjectClass kATVMTestMathClass {
	"TestMath",
	{
		ATVMExternalMethod::Bind<&AddWithDomain>("add_with_domain")
	}
};
}

bool ATTestATVMCompilerArithmetic(ATPortableTestContext& context) {
	ATVMDomain domain;
	ATVMCompiler compiler(domain);
	const ATVMFunction *function = CompileIntProgram(compiler, "{ return (17 + 5) * 3 - 4 / 2; }");
	AT_PORTABLE_TEST_ASSERT(context, function != nullptr);
	ATVMThread thread;
	thread.Init(domain);
	AT_PORTABLE_TEST_ASSERT(context, thread.RunInt(*function) == 64);
	return true;
}

bool ATTestATVMCompilerControlFlow(ATPortableTestContext& context) {
	ATVMDomain domain;
	ATVMCompiler compiler(domain);
	const ATVMFunction *function = CompileIntProgram(compiler,
		"{ int i = 0; int total = 0; while (i < 5) { total = total + i; i = i + 1; } "
		"if (total == 10) return total; else return -1; }");
	AT_PORTABLE_TEST_ASSERT(context, function != nullptr);
	ATVMThread thread;
	thread.Init(domain);
	AT_PORTABLE_TEST_ASSERT(context, thread.RunInt(*function) == 10);
	return true;
}

bool ATTestATVMCompilerExternalMethodDomainParameter(ATPortableTestContext& context) {
	ATVMDomain domain;
	ATVMCompiler compiler(domain);
	compiler.DefineClass(kATVMTestMathClass);
	const ATVMFunction *function = CompileIntProgram(compiler,
		"{ return TestMath.add_with_domain(4, 9); }");
	AT_PORTABLE_TEST_ASSERT(context, function != nullptr);
	ATVMThread thread;
	thread.Init(domain);
	AT_PORTABLE_TEST_ASSERT(context, thread.RunInt(*function) == 49);
	return true;
}
