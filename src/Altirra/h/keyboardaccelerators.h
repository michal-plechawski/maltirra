// Shared Altirra keyboard accelerator model.
#ifndef f_AT_KEYBOARDACCELERATORS_H
#define f_AT_KEYBOARDACCELERATORS_H

#include <vd2/Dita/accel.h>

enum ATUIAccelContext {
	kATUIAccelContext_Global,
	kATUIAccelContext_Display,
	kATUIAccelContext_Debugger,
	kATUIAccelContextCount
};

struct ATKeyboardAcceleratorMatch {
	const VDAccelTableEntry *mpEntry = nullptr;
	bool mbConsumed = false;
};

class ATKeyboardAccelerators {
public:
	ATKeyboardAccelerators();
	void ResetDefaults();
	const VDAccelTableDefinition *GetDefaultTables() const { return mDefaultTables; }
	VDAccelTableDefinition *GetTables() { return mTables; }
	const VDAccelTableDefinition *GetTables() const { return mTables; }
	const VDAccelTableEntry *GetByCommand(ATUIAccelContext context,const char *command) const;
	const VDAccelTableEntry *FindConflict(uint32 virtualKey,bool alt,bool ctrl,bool shift,bool extended,ATUIAccelContext context) const;
	ATKeyboardAcceleratorMatch Resolve(ATUIAccelContext context,const VDUIAccelerator& accelerator) const;

private:
	VDAccelTableDefinition mDefaultTables[kATUIAccelContextCount];
	VDAccelTableDefinition mTables[kATUIAccelContextCount];
};

uint8 ATGetKeyboardAcceleratorModifiers(bool alt,bool ctrl,bool shift,bool extended,bool up);

#endif
