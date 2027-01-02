// Portable keyboard accelerator model behavior.
#include <keyboardaccelerators.h>
#include <at/attest/portabletest.h>
#include <cstring>

namespace {
VDAccelTableEntry Entry(const char *command,uint32 commandId,uint32 key,uint8 modifiers) {
	VDAccelTableEntry entry; entry.mpCommand=command; entry.mCommandId=commandId; entry.mAccel={key,modifiers}; return entry;
}
bool Same(const VDAccelTableEntry& entry,const char *command,uint32 key,uint8 modifiers) {
	return !std::strcmp(entry.mpCommand,command) && entry.mCommandId==0 && entry.mAccel.mVirtKey==key && entry.mAccel.mModifiers==modifiers;
}
}

bool ATTestAltirraKeyboardAcceleratorsPortableExactDefaultTablesAndOrder(ATPortableTestContext& context) {
	static const VDAccelTableEntry global[]={
		{"Cheat.CheatDialog",0,{'H',6}},{"File.BootImage",0,{'B',4}},{"File.OpenImage",0,{'O',4}},{"Debug.OpenSourceFile",0,{'O',6}},{"Disk.DrivesDialog",0,{'D',4}},
		{"Pane.Display",0,{'1',4}},{"Pane.Console",0,{'2',4}},{"Pane.Registers",0,{'3',4}},{"Pane.Disassembly",0,{'4',4}},{"Pane.CallStack",0,{'5',4}},{"Pane.History",0,{'6',4}},{"Pane.Memory1",0,{'7',4}},{"Pane.PrinterOutput",0,{'8',4}},{"Pane.ProfileView",0,{'0',6}},{"System.Configure",0,{'S',4}},
		{"Debug.RunStop",0,{0x77,0}},{"Debug.StepInto",0,{0x7A,0}},{"Debug.StepOver",0,{0x79,0}},{"Debug.StepOut",0,{0x7A,2}},{"Debug.Break",0,{3,0x09}}
	};
	static const VDAccelTableEntry display[]={
		{"System.PulseWarpOn",0,{0x70,0}},{"System.PulseWarpOff",0,{0x70,0x10}},{"Input.CycleQuickMaps",0,{0x70,2}},{"Console.HoldKeys",0,{0x70,4}},{"System.WarmReset",0,{0x74,0}},{"System.ColdReset",0,{0x74,2}},{"Video.ToggleStandardNTSCPAL",0,{0x76,1}},{"View.NextANTICVisMode",0,{0x77,2}},{"View.NextGTIAVisMode",0,{0x77,1}},{"System.TogglePause",0,{0x78,0}},{"Input.CaptureMouse",0,{0x7B,0}},{"View.ToggleFullScreen",0,{0x0D,4}},{"System.ToggleSlowMotion",0,{0x08,4}},
		{"Audio.ToggleChannel1",0,{'1',6}},{"Audio.ToggleChannel2",0,{'2',6}},{"Audio.ToggleChannel3",0,{'3',6}},{"Audio.ToggleChannel4",0,{'4',6}},{"Edit.PasteText",0,{'V',6}},{"Edit.SaveFrame",0,{0x79,4}},{"Edit.CopyText",0,{'C',6}},{"Edit.CopyFrame",0,{'M',6}},{"Edit.SelectAll",0,{'A',6}},{"Edit.Deselect",0,{'D',6}}
	};
	static const VDAccelTableEntry debugger[]={
		{"Debug.Run",0,{0x74,0}},{"Debug.ToggleBreakpoint",0,{0x78,0}},{"Debug.NewBreakpoint",0,{'B',1}}
	};
	ATKeyboardAccelerators model;
	const VDAccelTableDefinition *tables=model.GetDefaultTables();
	AT_PORTABLE_TEST_ASSERT(context,tables[kATUIAccelContext_Global].GetSize()==sizeof global/sizeof global[0]);
	AT_PORTABLE_TEST_ASSERT(context,tables[kATUIAccelContext_Display].GetSize()==sizeof display/sizeof display[0]);
	AT_PORTABLE_TEST_ASSERT(context,tables[kATUIAccelContext_Debugger].GetSize()==sizeof debugger/sizeof debugger[0]);
	for(uint32 i=0;i<sizeof global/sizeof global[0];++i) AT_PORTABLE_TEST_ASSERT(context,Same(tables[kATUIAccelContext_Global][i],global[i].mpCommand,global[i].mAccel.mVirtKey,global[i].mAccel.mModifiers));
	for(uint32 i=0;i<sizeof display/sizeof display[0];++i) AT_PORTABLE_TEST_ASSERT(context,Same(tables[kATUIAccelContext_Display][i],display[i].mpCommand,display[i].mAccel.mVirtKey,display[i].mAccel.mModifiers));
	for(uint32 i=0;i<sizeof debugger/sizeof debugger[0];++i) AT_PORTABLE_TEST_ASSERT(context,Same(tables[kATUIAccelContext_Debugger][i],debugger[i].mpCommand,debugger[i].mAccel.mVirtKey,debugger[i].mAccel.mModifiers));
	AT_PORTABLE_TEST_ASSERT(context,tables[0].GetSize()+tables[1].GetSize()+tables[2].GetSize()==46);
	return true;
}

bool ATTestAltirraKeyboardAcceleratorsPortableResetIsIdempotent(ATPortableTestContext& context) {
	ATKeyboardAccelerators model;
	model.ResetDefaults(); model.ResetDefaults();
	const VDAccelTableDefinition *defaults=model.GetDefaultTables(); const VDAccelTableDefinition *current=model.GetTables();
	AT_PORTABLE_TEST_ASSERT(context,defaults[0].GetSize()==20 && defaults[1].GetSize()==23 && defaults[2].GetSize()==3);
	AT_PORTABLE_TEST_ASSERT(context,current[0].GetSize()==20 && current[1].GetSize()==23 && current[2].GetSize()==3);
	return true;
}

bool ATTestAltirraKeyboardAcceleratorsPortableInstancesAreIndependent(ATPortableTestContext& context) {
	ATKeyboardAccelerators a,b;
	a.GetTables()[kATUIAccelContext_Display].RemoveAt(0);
	AT_PORTABLE_TEST_ASSERT(context,a.GetTables()[kATUIAccelContext_Display].GetSize()==22);
	AT_PORTABLE_TEST_ASSERT(context,b.GetTables()[kATUIAccelContext_Display].GetSize()==23 && b.GetDefaultTables()[kATUIAccelContext_Display].GetSize()==23);
	return true;
}

bool ATTestAltirraKeyboardAcceleratorsPortableOverridesAndClears(ATPortableTestContext& context) {
	ATKeyboardAccelerators model;
	VDAccelTableEntry replacement=Entry("System.PulseWarpOn.User",17,0x70,0);
	model.GetTables()[kATUIAccelContext_Display].RemoveAt(0); model.GetTables()[kATUIAccelContext_Display].Add(replacement);
	AT_PORTABLE_TEST_ASSERT(context,model.GetByCommand(kATUIAccelContext_Display,"System.PulseWarpOn.User")==&model.GetTables()[kATUIAccelContext_Display][22]);
	AT_PORTABLE_TEST_ASSERT(context,model.GetByCommand(kATUIAccelContext_Display,"System.PulseWarpOn")==nullptr);
	model.ResetDefaults();
	AT_PORTABLE_TEST_ASSERT(context,model.GetTables()[kATUIAccelContext_Display].GetSize()==23 && model.GetByCommand(kATUIAccelContext_Display,"System.PulseWarpOn"));
	return true;
}

bool ATTestAltirraKeyboardAcceleratorsPortableContextFallbackAndPriority(ATPortableTestContext& context) {
	ATKeyboardAccelerators model;
	const auto localUp=model.Resolve(kATUIAccelContext_Display,VDUIAccelerator{0x70,VDUIAccelerator::kModUp});
	AT_PORTABLE_TEST_ASSERT(context,localUp.mpEntry && !std::strcmp(localUp.mpEntry->mpCommand,"System.PulseWarpOff"));
	const auto global=model.Resolve(kATUIAccelContext_Global,VDUIAccelerator{0x77,0});
	const auto display=model.Resolve(kATUIAccelContext_Display,VDUIAccelerator{0x77,0});
	AT_PORTABLE_TEST_ASSERT(context,global.mpEntry && !std::strcmp(global.mpEntry->mpCommand,"Debug.RunStop") && global.mbConsumed);
	AT_PORTABLE_TEST_ASSERT(context,display.mpEntry==global.mpEntry && display.mbConsumed);
	VDAccelTableEntry local=Entry("Local.F8",90,0x77,0);
	model.GetTables()[kATUIAccelContext_Display].Add(local);
	const auto localMatch=model.Resolve(kATUIAccelContext_Display,VDUIAccelerator{0x77,0});
	AT_PORTABLE_TEST_ASSERT(context,localMatch.mpEntry && !std::strcmp(localMatch.mpEntry->mpCommand,"Local.F8"));
	return true;
}

bool ATTestAltirraKeyboardAcceleratorsPortableModifierBits(ATPortableTestContext& context) {
	const uint8 expected=VDUIAccelerator::kModAlt|VDUIAccelerator::kModCtrl|VDUIAccelerator::kModShift|VDUIAccelerator::kModExtended|VDUIAccelerator::kModUp;
	AT_PORTABLE_TEST_ASSERT(context,ATGetKeyboardAcceleratorModifiers(true,true,true,true,true)==expected);
	AT_PORTABLE_TEST_ASSERT(context,ATGetKeyboardAcceleratorModifiers(false,false,false,false,false)==0);
	return true;
}

bool ATTestAltirraKeyboardAcceleratorsPortableKeyUpConsumesBeforeGlobalFallback(ATPortableTestContext& context) {
	ATKeyboardAccelerators model;
	VDAccelTableEntry localDown=Entry("Local.Down",80,'K',VDUIAccelerator::kModCtrl);
	VDAccelTableEntry globalUp=Entry("Global.Up",81,'K',VDUIAccelerator::kModCtrl|VDUIAccelerator::kModUp);
	model.GetTables()[kATUIAccelContext_Display].Add(localDown);
	model.GetTables()[kATUIAccelContext_Global].Add(globalUp);
	const auto result=model.Resolve(kATUIAccelContext_Display,VDUIAccelerator{'K',VDUIAccelerator::kModCtrl|VDUIAccelerator::kModUp});
	AT_PORTABLE_TEST_ASSERT(context,result.mbConsumed && !result.mpEntry);
	const auto fallback=model.Resolve(kATUIAccelContext_Debugger,VDUIAccelerator{'K',VDUIAccelerator::kModCtrl|VDUIAccelerator::kModUp});
	AT_PORTABLE_TEST_ASSERT(context,fallback.mbConsumed && fallback.mpEntry && !std::strcmp(fallback.mpEntry->mpCommand,"Global.Up"));
	return true;
}

bool ATTestAltirraKeyboardAcceleratorsPortableConflictOrderAndFallback(ATPortableTestContext& context) {
	ATKeyboardAccelerators model;
	VDAccelTableEntry globalDown=Entry("Global.Down",1,'Z',VDUIAccelerator::kModAlt);
	VDAccelTableEntry globalUp=Entry("Global.Up",2,'Z',VDUIAccelerator::kModAlt|VDUIAccelerator::kModUp);
	model.GetTables()[kATUIAccelContext_Global].Add(globalUp);
	model.GetTables()[kATUIAccelContext_Global].Add(globalDown);
	const VDAccelTableEntry *conflict=model.FindConflict('Z',true,false,false,false,kATUIAccelContext_Display);
	AT_PORTABLE_TEST_ASSERT(context,conflict && !std::strcmp(conflict->mpCommand,"Global.Down"));
	model.GetTables()[kATUIAccelContext_Display].Add(Entry("Local.Up",3,'Z',VDUIAccelerator::kModAlt|VDUIAccelerator::kModUp));
	conflict=model.FindConflict('Z',true,false,false,false,kATUIAccelContext_Display);
	AT_PORTABLE_TEST_ASSERT(context,conflict && !std::strcmp(conflict->mpCommand,"Local.Up"));
	return true;
}

bool ATTestAltirraKeyboardAcceleratorsPortableCommandLookupCaseAndFallback(ATPortableTestContext& context) {
	ATKeyboardAccelerators model;
	const VDAccelTableEntry *entry=model.GetByCommand(kATUIAccelContext_Display,"File.OpenImage");
	AT_PORTABLE_TEST_ASSERT(context,entry && !std::strcmp(entry->mpCommand,"File.OpenImage"));
	AT_PORTABLE_TEST_ASSERT(context,!model.GetByCommand(kATUIAccelContext_Global,"View.NextGTIAVisMode"));
	AT_PORTABLE_TEST_ASSERT(context,!model.GetByCommand(kATUIAccelContext_Display,"file.openimage"));
	AT_PORTABLE_TEST_ASSERT(context,!model.GetByCommand(kATUIAccelContext_Display,nullptr));
	return true;
}

bool ATTestAltirraKeyboardAcceleratorsPortableInvalidContexts(ATPortableTestContext& context) {
	ATKeyboardAccelerators model; const ATUIAccelContext invalid=(ATUIAccelContext)kATUIAccelContextCount;
	const auto result=model.Resolve(invalid,VDUIAccelerator{'A',0});
	AT_PORTABLE_TEST_ASSERT(context,!result.mpEntry && !result.mbConsumed);
	AT_PORTABLE_TEST_ASSERT(context,!model.GetByCommand(invalid,"Debug.RunStop"));
	AT_PORTABLE_TEST_ASSERT(context,!model.FindConflict('A',false,false,false,false,invalid));
	return true;
}
