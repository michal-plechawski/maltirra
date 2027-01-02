// Shared Altirra keyboard accelerator model.
#include <keyboardaccelerators.h>
#include <cstring>

namespace {
constexpr uint8 kCtrl=VDUIAccelerator::kModCtrl;
constexpr uint8 kShift=VDUIAccelerator::kModShift;
constexpr uint8 kAlt=VDUIAccelerator::kModAlt;
constexpr uint8 kUp=VDUIAccelerator::kModUp;
constexpr uint8 kExtended=VDUIAccelerator::kModExtended;

const VDAccelTableEntry kDefaultGlobal[]={
	{"Cheat.CheatDialog",0,{'H',kAlt+kShift}},
	{"File.BootImage",0,{'B',kAlt}},
	{"File.OpenImage",0,{'O',kAlt}},
	{"Debug.OpenSourceFile",0,{'O',kAlt+kShift}},
	{"Disk.DrivesDialog",0,{'D',kAlt}},
	{"Pane.Display",0,{'1',kAlt}},
	{"Pane.Console",0,{'2',kAlt}},
	{"Pane.Registers",0,{'3',kAlt}},
	{"Pane.Disassembly",0,{'4',kAlt}},
	{"Pane.CallStack",0,{'5',kAlt}},
	{"Pane.History",0,{'6',kAlt}},
	{"Pane.Memory1",0,{'7',kAlt}},
	{"Pane.PrinterOutput",0,{'8',kAlt}},
	{"Pane.ProfileView",0,{'0',kAlt+kShift}},
	{"System.Configure",0,{'S',kAlt}},
	{"Debug.RunStop",0,{0x77,0}},
	{"Debug.StepInto",0,{0x7A,0}},
	{"Debug.StepOver",0,{0x79,0}},
	{"Debug.StepOut",0,{0x7A,kShift}},
	{"Debug.Break",0,{0x03,kCtrl+kExtended}},
};

const VDAccelTableEntry kDefaultDisplay[]={
	{"System.PulseWarpOn",0,{0x70,0}},
	{"System.PulseWarpOff",0,{0x70,kUp}},
	{"Input.CycleQuickMaps",0,{0x70,kShift}},
	{"Console.HoldKeys",0,{0x70,kAlt}},
	{"System.WarmReset",0,{0x74,0}},
	{"System.ColdReset",0,{0x74,kShift}},
	{"Video.ToggleStandardNTSCPAL",0,{0x76,kCtrl}},
	{"View.NextANTICVisMode",0,{0x77,kShift}},
	{"View.NextGTIAVisMode",0,{0x77,kCtrl}},
	{"System.TogglePause",0,{0x78,0}},
	{"Input.CaptureMouse",0,{0x7B,0}},
	{"View.ToggleFullScreen",0,{0x0D,kAlt}},
	{"System.ToggleSlowMotion",0,{0x08,kAlt}},
	{"Audio.ToggleChannel1",0,{'1',kAlt+kShift}},
	{"Audio.ToggleChannel2",0,{'2',kAlt+kShift}},
	{"Audio.ToggleChannel3",0,{'3',kAlt+kShift}},
	{"Audio.ToggleChannel4",0,{'4',kAlt+kShift}},
	{"Edit.PasteText",0,{'V',kAlt+kShift}},
	{"Edit.SaveFrame",0,{0x79,kAlt}},
	{"Edit.CopyText",0,{'C',kAlt+kShift}},
	{"Edit.CopyFrame",0,{'M',kAlt+kShift}},
	{"Edit.SelectAll",0,{'A',kAlt+kShift}},
	{"Edit.Deselect",0,{'D',kAlt+kShift}},
};

const VDAccelTableEntry kDefaultDebugger[]={
	{"Debug.Run",0,{0x74,0}},
	{"Debug.ToggleBreakpoint",0,{0x78,0}},
	{"Debug.NewBreakpoint",0,{'B',kCtrl}},
};

bool IsValidContext(ATUIAccelContext context) {
	return (unsigned)context<(unsigned)kATUIAccelContextCount;
}
}

ATKeyboardAccelerators::ATKeyboardAccelerators() {
	ResetDefaults();
}

void ATKeyboardAccelerators::ResetDefaults() {
	for(int i=0;i<kATUIAccelContextCount;++i) {
		mDefaultTables[i]=VDAccelTableDefinition();
		mTables[i]=VDAccelTableDefinition();
	}
	mDefaultTables[kATUIAccelContext_Global].AddRange(kDefaultGlobal,sizeof kDefaultGlobal/sizeof kDefaultGlobal[0]);
	mDefaultTables[kATUIAccelContext_Display].AddRange(kDefaultDisplay,sizeof kDefaultDisplay/sizeof kDefaultDisplay[0]);
	mDefaultTables[kATUIAccelContext_Debugger].AddRange(kDefaultDebugger,sizeof kDefaultDebugger/sizeof kDefaultDebugger[0]);
	for(int i=0;i<kATUIAccelContextCount;++i) mTables[i]=mDefaultTables[i];
}

const VDAccelTableEntry *ATKeyboardAccelerators::GetByCommand(ATUIAccelContext context,const char *command) const {
	if(!command || !IsValidContext(context)) return nullptr;
	for(;;) {
		const VDAccelTableDefinition& table=mTables[context];
		for(uint32 i=0;i<table.GetSize();++i) if(!std::strcmp(table[i].mpCommand,command)) return &table[i];
		if(context==kATUIAccelContext_Global) return nullptr;
		context=kATUIAccelContext_Global;
	}
}

const VDAccelTableEntry *ATKeyboardAccelerators::FindConflict(uint32 virtualKey,bool alt,bool ctrl,bool shift,bool extended,ATUIAccelContext context) const {
	if(!IsValidContext(context)) return nullptr;
	VDUIAccelerator accelerator { virtualKey,ATGetKeyboardAcceleratorModifiers(alt,ctrl,shift,extended,false) };
	for(;;) {
		const VDAccelTableDefinition& table=mTables[context];
		if(const VDAccelTableEntry *entry=table(accelerator)) return entry;
		accelerator.mModifiers|=VDUIAccelerator::kModUp;
		if(const VDAccelTableEntry *entry=table(accelerator)) return entry;
		if(context==kATUIAccelContext_Global) return nullptr;
		context=kATUIAccelContext_Global;
		accelerator.mModifiers&=~VDUIAccelerator::kModUp;
	}
}

ATKeyboardAcceleratorMatch ATKeyboardAccelerators::Resolve(ATUIAccelContext context,const VDUIAccelerator& input) const {
	if(!IsValidContext(context)) return {};
	for(;;) {
		const VDAccelTableDefinition& table=mTables[context];
		if(const VDAccelTableEntry *entry=table(input)) return {entry,true};
		if(input.mModifiers&VDUIAccelerator::kModUp) {
			VDUIAccelerator down=input;
			down.mModifiers&=~VDUIAccelerator::kModUp;
			if(table(down)) return {nullptr,true};
		}
		if(context==kATUIAccelContext_Global) return {};
		context=kATUIAccelContext_Global;
	}
}

uint8 ATGetKeyboardAcceleratorModifiers(bool alt,bool ctrl,bool shift,bool extended,bool up) {
	uint8 modifiers=0;
	if(ctrl) modifiers|=VDUIAccelerator::kModCtrl;
	if(shift) modifiers|=VDUIAccelerator::kModShift;
	if(alt) modifiers|=VDUIAccelerator::kModAlt;
	if(extended) modifiers|=VDUIAccelerator::kModExtended;
	if(up) modifiers|=VDUIAccelerator::kModUp;
	return modifiers;
}
