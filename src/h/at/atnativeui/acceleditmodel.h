// Platform-free accelerator editor state.
#ifndef f_AT_ATNATIVEUI_ACCELEDITMODEL_H
#define f_AT_ATNATIVEUI_ACCELEDITMODEL_H

#include <vd2/Dita/accel.h>

struct ATUIAcceleratorEditorCommand {
	VDStringA mName;
	uint32 mId = 0;
};

struct ATUIAcceleratorEditorBinding {
	VDStringA mCommand;
	uint32 mCommandId = 0;
	VDUIAccelerator mAccelerator {};
	uint32 mContext = 0;
};

class ATUIAcceleratorEditorModel {
public:
	bool Initialize(const VDAccelToCommandEntry *commands,uint32 commandCount,const VDAccelTableDefinition *tables,uint32 tableCount);
	const vdvector<ATUIAcceleratorEditorCommand>& GetCommands() const { return mCommands; }
	void FilterCommands(const char *wildcard,vdfastvector<uint32>& indices) const;
	const vdvector<ATUIAcceleratorEditorBinding>& GetBindings() const { return mBindings; }
	bool LoadTables(const VDAccelTableDefinition *tables,uint32 tableCount);
	bool CopyTables(VDAccelTableDefinition *tables,uint32 tableCount) const;
	size_t FindConflict(const VDUIAccelerator& accelerator) const;
	size_t Bind(const char *command,uint32 commandId,const VDUIAccelerator& accelerator,uint32 context);
	bool Remove(size_t index);
	void CycleSortColumn(uint32 column);
	const int *GetSortAxes() const { return mSortAxes; }

private:
	void SortBindings();
	vdvector<ATUIAcceleratorEditorCommand> mCommands;
	vdvector<ATUIAcceleratorEditorBinding> mBindings;
	uint32 mTableCount = 0;
	int mSortAxes[3] { 0,4,2 };
};

#endif
