// Verify the portable parser against the canonical Windows menu definition.
#include <menudefinition.h>
#include <oshelper.h>
#include <at/attest/portabletest.h>
#include <vd2/system/Error.h>
#include <vd2/system/strutil.h>
#include "../../Altirra/res/resource.h"
#include <algorithm>
#include <string>
#include <vector>

namespace {
ATMenuDefinition LoadCanonicalMenu() {
	vdfastvector<uint8> bytes;
	if(!ATLoadMiscResource(IDR_MENU_DEFAULT,bytes)) return {};
	const VDStringW text=VDTextU8ToW(reinterpret_cast<const char *>(bytes.data()),static_cast<int>(bytes.size()));
	return ATParseMenuDefinition(text.data(),text.size());
}
const ATMenuDefinitionItem *FindItem(const ATMenuDefinition& definition,ATMenuDefinitionKind kind,const wchar_t *text,const char *command=nullptr) {
	for(const auto& item:definition) {
		if(item.mKind!=kind || ATStripMenuMnemonics(item.mText.c_str())!=text) continue;
		if(command && item.mCommand!=command) continue;
		return &item;
	}
	return nullptr;
}
bool ErrorContainsLine(const wchar_t *source,uint32 line) {
	try { (void)ATParseMenuDefinition(source,wcslen(source)); }
	catch(const MyError& error) {
		const std::string message=error.c_str();
		return message.find("on line "+std::to_string(line)+":")!=std::string::npos;
	} catch(...) { return false; }
	return false;
}
}

bool ATTestAltirraMenuDefinitionPortableTopLevelOrder(ATPortableTestContext& context) {
	const auto definition=LoadCanonicalMenu(); AT_PORTABLE_TEST_ASSERT(context,!definition.empty());
	const wchar_t *expected[]={L"File",L"View",L"System",L"Input",L"Cheat",L"Debug",L"Record",L"Tools",L"Window",L"Help"};
	unsigned index=0;
	for(const auto& item:definition) if(item.mDepth==0 && item.mKind==ATMenuDefinitionKind::Popup) {
		AT_PORTABLE_TEST_ASSERT(context,index<sizeof expected/sizeof expected[0]);
		AT_PORTABLE_TEST_ASSERT(context,ATStripMenuMnemonics(item.mText.c_str())==expected[index]);
		AT_PORTABLE_TEST_ASSERT(context,item.mLine>0);
		++index;
	}
	AT_PORTABLE_TEST_ASSERT(context,index==sizeof expected/sizeof expected[0]);
	return true;
}

bool ATTestAltirraMenuDefinitionPortableFileAndSystemCommands(ATPortableTestContext& context) {
	const auto definition=LoadCanonicalMenu(); AT_PORTABLE_TEST_ASSERT(context,!definition.empty());
	AT_PORTABLE_TEST_ASSERT(context,FindItem(definition,ATMenuDefinitionKind::Command,L"Boot Image...","File.BootImage"));
	AT_PORTABLE_TEST_ASSERT(context,FindItem(definition,ATMenuDefinitionKind::Popup,L"Recently Booted","$mru"));
	AT_PORTABLE_TEST_ASSERT(context,FindItem(definition,ATMenuDefinitionKind::Command,L"Open Image...","File.OpenImage"));
	AT_PORTABLE_TEST_ASSERT(context,FindItem(definition,ATMenuDefinitionKind::Command,L"Load State...","File.LoadState"));
	AT_PORTABLE_TEST_ASSERT(context,FindItem(definition,ATMenuDefinitionKind::Command,L"Save State...","File.SaveState"));
	const auto *boot=FindItem(definition,ATMenuDefinitionKind::Command,L"Boot Image...","File.BootImage");
	const size_t bootIndex=static_cast<size_t>(boot-definition.data());
	AT_PORTABLE_TEST_ASSERT(context,bootIndex+3<definition.size());
	AT_PORTABLE_TEST_ASSERT(context,definition[bootIndex+1].mKind==ATMenuDefinitionKind::Popup && definition[bootIndex+1].mCommand=="$mru");
	AT_PORTABLE_TEST_ASSERT(context,definition[bootIndex+2].mKind==ATMenuDefinitionKind::Separator);
	AT_PORTABLE_TEST_ASSERT(context,definition[bootIndex+3].mKind==ATMenuDefinitionKind::Command && definition[bootIndex+3].mCommand=="File.OpenImage");
	AT_PORTABLE_TEST_ASSERT(context,FindItem(definition,ATMenuDefinitionKind::Command,L"Warm Reset","System.WarmReset"));
	AT_PORTABLE_TEST_ASSERT(context,FindItem(definition,ATMenuDefinitionKind::Command,L"Cold Reset","System.ColdReset"));
	AT_PORTABLE_TEST_ASSERT(context,FindItem(definition,ATMenuDefinitionKind::Command,L"Cold Reset (Computer Only)","System.ColdResetComputerOnly"));
	AT_PORTABLE_TEST_ASSERT(context,FindItem(definition,ATMenuDefinitionKind::Command,L"Internal BASIC (Boot Without Option Key)","System.ToggleBASIC"));
	AT_PORTABLE_TEST_ASSERT(context,FindItem(definition,ATMenuDefinitionKind::Command,L"Auto","System.PowerOnDelayAuto"));
	AT_PORTABLE_TEST_ASSERT(context,FindItem(definition,ATMenuDefinitionKind::Command,L"3 Seconds","System.PowerOnDelay3s"));
	const auto *automatic=FindItem(definition,ATMenuDefinitionKind::Command,L"Auto","System.PowerOnDelayAuto");
	const size_t delayIndex=static_cast<size_t>(automatic-definition.data());
	const char *delayCommands[]={"System.PowerOnDelayNone","System.PowerOnDelay1s","System.PowerOnDelay2s","System.PowerOnDelay3s"};
	for(size_t i=0;i<sizeof delayCommands/sizeof delayCommands[0];++i)
		AT_PORTABLE_TEST_ASSERT(context,delayIndex+i+1<definition.size() && definition[delayIndex+i+1].mCommand==delayCommands[i]);
	return true;
}

bool ATTestAltirraMenuDefinitionPortableDynamicIdentityAndSeparators(ATPortableTestContext& context) {
	const auto definition=LoadCanonicalMenu(); AT_PORTABLE_TEST_ASSERT(context,!definition.empty());
	const char *expected[]={"$mru","$profiles","$videooutputs","$port1","$port1none","$port2","$port2none","$port3","$port3none","$port4","$port4none"};
	for(const char *command:expected) {
		bool found=false;
		for(const auto& item:definition) if(item.mCommand==command) { found=true; break; }
		AT_PORTABLE_TEST_ASSERT(context,found);
	}
	AT_PORTABLE_TEST_ASSERT(context,FindItem(definition,ATMenuDefinitionKind::Popup,L"Profiles","$profiles"));
	AT_PORTABLE_TEST_ASSERT(context,FindItem(definition,ATMenuDefinitionKind::InlineDynamic,L"","$videooutputs"));
	AT_PORTABLE_TEST_ASSERT(context,FindItem(definition,ATMenuDefinitionKind::Popup,L"Port 1","$port1"));
	AT_PORTABLE_TEST_ASSERT(context,FindItem(definition,ATMenuDefinitionKind::Command,L"None","$port1none"));
	unsigned separators=0;
	for(const auto& item:definition) if(item.mKind==ATMenuDefinitionKind::Separator) { ++separators; AT_PORTABLE_TEST_ASSERT(context,item.mText.empty() && item.mCommand.empty()); }
	AT_PORTABLE_TEST_ASSERT(context,separators>20);
	return true;
}

bool ATTestAltirraMenuDefinitionPortableWindowsNewlinesAndMnemonics(ATPortableTestContext& context) {
	const wchar_t source[]=L"\uFEFF&Root\r\n\tLiteral && Mark &X {Test.Act}\n\t---\r\n";
	const auto definition=ATParseMenuDefinition(source,sizeof source/sizeof source[0]-1);
	AT_PORTABLE_TEST_ASSERT(context,definition.size()==3);
	AT_PORTABLE_TEST_ASSERT(context,definition[0].mKind==ATMenuDefinitionKind::Popup && definition[0].mDepth==0);
	AT_PORTABLE_TEST_ASSERT(context,definition[1].mKind==ATMenuDefinitionKind::Command && definition[1].mCommand=="Test.Act" && definition[1].mDepth==1);
	AT_PORTABLE_TEST_ASSERT(context,ATStripMenuMnemonics(definition[1].mText.c_str())==L"Literal & Mark X");
	AT_PORTABLE_TEST_ASSERT(context,definition[2].mKind==ATMenuDefinitionKind::Separator && definition[2].mDepth==1);
	AT_PORTABLE_TEST_ASSERT(context,ATStripMenuMnemonics(L"&&A &B &&&& C")==L"&A B && C");
	const wchar_t specials[]=L"&Root\n\tOS {$firmware_os}\n\tBASIC {$firmware_basic}\n";
	const auto dynamic=ATParseMenuDefinition(specials,sizeof specials/sizeof specials[0]-1);
	bool os=false,basic=false;
	for(const auto& item:dynamic) { os|=item.mCommand=="$firmware_os"; basic|=item.mCommand=="$firmware_basic"; }
	AT_PORTABLE_TEST_ASSERT(context,os && basic);
	const wchar_t braces[]=L"&Root\n\tBraces {{literal}} {Test.Braces}\n";
	const auto literal=ATParseMenuDefinition(braces,sizeof braces/sizeof braces[0]-1);
	AT_PORTABLE_TEST_ASSERT(context,literal.size()==2 && literal[1].mText==L"Braces {literal}" && literal[1].mCommand=="Test.Braces");
	return true;
}

bool ATTestAltirraMenuDefinitionPortableRejectsInvalidIndentation(ATPortableTestContext& context) {
	AT_PORTABLE_TEST_ASSERT(context,ErrorContainsLine(L"&Root\n\t\tSkipped {Test.Command}\n",2));
	AT_PORTABLE_TEST_ASSERT(context,ErrorContainsLine(L"&Root\n\t---\n\t\tChildOfSeparator {Test.Command}\n",3));
	AT_PORTABLE_TEST_ASSERT(context,ErrorContainsLine(L"&Root\n\tParent\n\t\tLeaf {File.OpenImage}\nSibling {File.SaveState}\n\tWrong {File.OpenImage}\n",5));
	std::wstring deep=L"&Root\n"; deep.append(17,L'\t'); deep+=L"Too deep {Test.Command}\n";
	AT_PORTABLE_TEST_ASSERT(context,ErrorContainsLine(deep.c_str(),2));
	return true;
}

bool ATTestAltirraMenuDefinitionPortableRejectsMalformedBracesAndSpecials(ATPortableTestContext& context) {
	AT_PORTABLE_TEST_ASSERT(context,ErrorContainsLine(L"&Root\n\tBroken {Test.Command\n",2));
	AT_PORTABLE_TEST_ASSERT(context,ErrorContainsLine(L"&Root\n\t{$unknown-special}\n",2));
	AT_PORTABLE_TEST_ASSERT(context,ErrorContainsLine(L"&Root\n\tBad } brace\n",2));
	return true;
}
