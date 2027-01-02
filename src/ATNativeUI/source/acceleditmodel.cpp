// Platform-free accelerator editor state.
#include <at/atnativeui/acceleditmodel.h>
#include <vd2/system/filesys.h>
#include <vd2/system/strutil.h>
#include <algorithm>
#include <vector>

namespace {
bool BindingLess(const ATUIAcceleratorEditorBinding& x,const ATUIAcceleratorEditorBinding& y,const int *axes) {
	for(int i=0;i<3;++i) {
		int result=0;
		switch(axes[i]) {
			case 0: if(x.mContext!=y.mContext) return x.mContext<y.mContext; break;
			case 1: if(x.mContext!=y.mContext) return x.mContext>y.mContext; break;
			case 2: result=vdstricmp(x.mCommand.c_str(),y.mCommand.c_str()); if(result) return result<0; break;
			case 3: result=vdstricmp(x.mCommand.c_str(),y.mCommand.c_str()); if(result) return result>0; break;
			case 4:
				if(x.mAccelerator.mModifiers!=y.mAccelerator.mModifiers) return x.mAccelerator.mModifiers<y.mAccelerator.mModifiers;
				if(x.mAccelerator.mVirtKey!=y.mAccelerator.mVirtKey) return x.mAccelerator.mVirtKey<y.mAccelerator.mVirtKey;
				break;
			case 5:
				if(x.mAccelerator.mModifiers!=y.mAccelerator.mModifiers) return x.mAccelerator.mModifiers>y.mAccelerator.mModifiers;
				if(x.mAccelerator.mVirtKey!=y.mAccelerator.mVirtKey) return x.mAccelerator.mVirtKey>y.mAccelerator.mVirtKey;
				break;
		}
	}
	return false;
}
}

bool ATUIAcceleratorEditorModel::Initialize(const VDAccelToCommandEntry *commands,uint32 commandCount,const VDAccelTableDefinition *tables,uint32 tableCount) {
	if((commandCount && !commands) || (tableCount && !tables)) return false;
	vdvector<ATUIAcceleratorEditorCommand> newCommands;
	newCommands.reserve(commandCount);
	for(uint32 i=0;i<commandCount;++i) {
		if(!commands[i].mpName) return false;
		ATUIAcceleratorEditorCommand& command=newCommands.push_back();
		command.mName=commands[i].mpName;
		command.mId=commands[i].mId;
	}
	std::sort(newCommands.begin(),newCommands.end(),[](const auto& x,const auto& y) { return vdstricmp(x.mName.c_str(),y.mName.c_str())<0; });
	vdvector<ATUIAcceleratorEditorBinding> newBindings;
	for(uint32 context=0;context<tableCount;++context) {
		const VDAccelTableDefinition& table=tables[context];
		newBindings.reserve(newBindings.size()+table.GetSize());
		for(uint32 i=0;i<table.GetSize();++i) {
			const VDAccelTableEntry& entry=table[i];
			if(!entry.mpCommand) return false;
			ATUIAcceleratorEditorBinding& binding=newBindings.push_back();
			binding.mCommand=entry.mpCommand;
			binding.mCommandId=entry.mCommandId;
			binding.mAccelerator=entry.mAccel;
			binding.mContext=context;
		}
	}
	std::sort(newBindings.begin(),newBindings.end(),[&](const auto& x,const auto& y) { return BindingLess(x,y,mSortAxes); });
	mCommands.swap(newCommands);
	mBindings.swap(newBindings);
	mTableCount=tableCount;
	return true;
}

void ATUIAcceleratorEditorModel::FilterCommands(const char *wildcard,vdfastvector<uint32>& indices) const {
	indices.clear();
	if(!wildcard) wildcard="*";
	for(uint32 i=0;i<mCommands.size();++i) if(VDFileWildMatch(wildcard,mCommands[i].mName.c_str())) indices.push_back(i);
}

bool ATUIAcceleratorEditorModel::LoadTables(const VDAccelTableDefinition *tables,uint32 tableCount) {
	if(tableCount!=mTableCount || (tableCount && !tables)) return false;
	vdvector<ATUIAcceleratorEditorBinding> newBindings;
	for(uint32 context=0;context<tableCount;++context) {
		const VDAccelTableDefinition& table=tables[context];
		newBindings.reserve(newBindings.size()+table.GetSize());
		for(uint32 i=0;i<table.GetSize();++i) {
			const VDAccelTableEntry& entry=table[i];
			if(!entry.mpCommand) return false;
			ATUIAcceleratorEditorBinding& binding=newBindings.push_back();
			binding.mCommand=entry.mpCommand;
			binding.mCommandId=entry.mCommandId;
			binding.mAccelerator=entry.mAccel;
			binding.mContext=context;
		}
	}
	std::sort(newBindings.begin(),newBindings.end(),[&](const auto& x,const auto& y) { return BindingLess(x,y,mSortAxes); });
	mBindings.swap(newBindings);
	return true;
}

bool ATUIAcceleratorEditorModel::CopyTables(VDAccelTableDefinition *tables,uint32 tableCount) const {
	if(tableCount!=mTableCount || (tableCount && !tables)) return false;
	std::vector<VDAccelTableDefinition> staged(tableCount);
	for(const ATUIAcceleratorEditorBinding& binding:mBindings) {
		if(binding.mContext>=tableCount) return false;
		VDAccelTableEntry entry { binding.mCommand.c_str(),binding.mCommandId,binding.mAccelerator };
		staged[binding.mContext].Add(entry);
	}
	for(uint32 i=0;i<tableCount;++i) tables[i].Swap(staged[i]);
	return true;
}

size_t ATUIAcceleratorEditorModel::FindConflict(const VDUIAccelerator& accelerator) const {
	for(size_t i=0;i<mBindings.size();++i) if(mBindings[i].mAccelerator==accelerator) return i;
	return size_t(-1);
}

size_t ATUIAcceleratorEditorModel::Bind(const char *command,uint32 commandId,const VDUIAccelerator& accelerator,uint32 context) {
	if(!command || !mTableCount) return size_t(-1);
	const VDStringA commandCopy(command);
	const VDUIAccelerator acceleratorCopy=accelerator;
	if(acceleratorCopy.mVirtKey==0 && acceleratorCopy.mModifiers==0) return size_t(-1);
	if(context>=mTableCount) context=0;
	for(size_t i=0;i<mBindings.size();) {
		if(mBindings[i].mAccelerator==acceleratorCopy) mBindings.erase(mBindings.begin()+i);
		else ++i;
	}
	ATUIAcceleratorEditorBinding& binding=mBindings.push_back();
	binding.mCommand=commandCopy;
	binding.mCommandId=commandId;
	binding.mAccelerator=acceleratorCopy;
	binding.mContext=context;
	SortBindings();
	for(size_t i=0;i<mBindings.size();++i) {
		const auto& candidate=mBindings[i];
		if(candidate.mCommandId==commandId && candidate.mContext==context && candidate.mAccelerator==acceleratorCopy && candidate.mCommand==commandCopy) return i;
	}
	return size_t(-1);
}

bool ATUIAcceleratorEditorModel::Remove(size_t index) {
	if(index>=mBindings.size()) return false;
	mBindings.erase(mBindings.begin()+index);
	return true;
}

void ATUIAcceleratorEditorModel::CycleSortColumn(uint32 column) {
	if(column>=3) return;
	for(int i=0;i<3;++i) if((mSortAxes[i]>>1)==(int)column) {
		if(!i) mSortAxes[i]^=1;
		else std::rotate(mSortAxes,mSortAxes+i,mSortAxes+i+1);
		break;
	}
	SortBindings();
}

void ATUIAcceleratorEditorModel::SortBindings() {
	std::sort(mBindings.begin(),mBindings.end(),[&](const auto& x,const auto& y) { return BindingLess(x,y,mSortAxes); });
}
