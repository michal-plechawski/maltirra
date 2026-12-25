// Test-only hosts around the complete production assembler command.
#ifndef f_ATTEST_ASSEMBLERPORTABLEFIXTURE_H
#define f_ATTEST_ASSEMBLERPORTABLEFIXTURE_H
#include <assembler.h>
#include <debugger.h>
#include <consoletext.h>
#include <vd2/system/error.h>
#include <map>
#include <string>
#include <vector>
#include <functional>
#include <cstdio>
#include <initializer_list>

namespace ATAssemblerTest {
struct Fixture final : IATUIDebuggerConsoleWindow {
	struct WriteRecord { uint32 address; std::vector<uint8> bytes; };
	IATUIDebuggerConsoleWindow *previous=ATConsoleSetTextOutput(this);
	vdrefptr<IATDebuggerActiveCommand> command;
	std::map<std::string,sint32> symbols;
	std::vector<std::pair<std::string,uint32>> definitions;
	std::vector<WriteRecord> writes;
	std::string output;
	std::function<void(const char *)> outputHook;
	std::function<void(uint32,const void *,uint32)> writer;
	std::function<sint32(const char *)> resolver;
	explicit Fixture(uint32 address=0x2000) { ATCreateDebuggerCmdAssemble(address,Services(),~command); }
	~Fixture() { outputHook={}; command=nullptr; ATConsoleSetTextOutput(previous); }
	ATDebuggerAssemblerServices Services() {
		ATDebuggerAssemblerServices s;
		s.mpDefineSymbol=[this](uint32 a,const char *name) { symbols[name]=sint32(a); definitions.emplace_back(name,a); };
		s.mpResolveSymbol=[this](const char *name) { if(resolver) return resolver(name); const auto it=symbols.find(name); return it==symbols.end() ? -1 : it->second; };
		s.mpWriteMemory=[this](uint32 a,const void *data,uint32 n) { const auto *bytes=static_cast<const uint8 *>(data); writes.push_back({a,{bytes,bytes+n}}); if(writer) writer(a,data,n); };
		return s;
	}
	void Write(const char *text) override { output+=text; if(outputHook) outputHook(text); }
	void ShowEnd() override {}
	bool Line(const char *text) { output.clear(); writes.clear(); return command->ProcessSubCommand(text) && output.find("ERROR:")==std::string::npos; }
	bool Encodes(const char *text,std::initializer_list<uint8> bytes) {
		if(!Line(text) || writes.size()!=1 || writes[0].bytes!=std::vector<uint8>(bytes)) {
			std::fprintf(stderr,"Assembly '%s': %s\n",text,output.c_str()); return false;
		}
		return true;
	}
	bool At(uint32 address) { char text[64]; std::snprintf(text,sizeof text,"ORG $%X",address); return Line(text); }
	std::string Prompt() { return command->GetPrompt(); }
};
}
#endif
