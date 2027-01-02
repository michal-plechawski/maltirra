// Portable accelerator editor model behavior.
#include <at/atnativeui/acceleditmodel.h>
#include <at/attest/portabletest.h>
#include <cstring>

namespace {
VDAccelTableEntry Entry(const char *command,uint32 id,uint32 key,uint32 modifiers) {
	return {command,id,{key,modifiers}};
}
bool SameAccel(const VDUIAccelerator& a,uint32 key,uint32 modifiers) {
	return a.mVirtKey==key && a.mModifiers==modifiers;
}
}

bool ATTestATNativeUIAccelEditModelOwnsCatalogAndBindings(ATPortableTestContext& context) {
	char commandName[]="Zebra.Command"; char boundName[]="Action.Bound";
	VDAccelToCommandEntry commands[]={{19,commandName},{7,"alpha.command"}};
	VDAccelTableDefinition table; table.Add(Entry(boundName,31,'B',VDUIAccelerator::kModCtrl));
	ATUIAcceleratorEditorModel model;
	AT_PORTABLE_TEST_ASSERT(context,model.Initialize(commands,2,&table,1));
	commandName[0]='X'; boundName[0]='X'; commands[0].mpName="Changed.Command";
	AT_PORTABLE_TEST_ASSERT(context,model.GetCommands().size()==2 && model.GetCommands()[0].mName=="alpha.command" && model.GetCommands()[1].mName=="Zebra.Command");
	AT_PORTABLE_TEST_ASSERT(context,model.GetCommands()[1].mId==19 && model.GetBindings().size()==1 && model.GetBindings()[0].mCommand=="Action.Bound");
	return true;
}

bool ATTestATNativeUIAccelEditModelWildcardFilterSortedIndices(ATPortableTestContext& context) {
	const VDAccelToCommandEntry commands[]={{1,"Video.Toggle"},{2,"File.Open"},{3,"View.Toggle"},{4,"file.Close"}};
	ATUIAcceleratorEditorModel model; AT_PORTABLE_TEST_ASSERT(context,model.Initialize(commands,4,nullptr,0));
	vdfastvector<uint32> indices; model.FilterCommands("*toggle*",indices);
	AT_PORTABLE_TEST_ASSERT(context,indices.size()==2 && model.GetCommands()[indices[0]].mName=="Video.Toggle" && model.GetCommands()[indices[1]].mName=="View.Toggle");
	model.FilterCommands(nullptr,indices); AT_PORTABLE_TEST_ASSERT(context,indices.size()==4);
	model.FilterCommands("File.*",indices); AT_PORTABLE_TEST_ASSERT(context,indices.size()==2 && model.GetCommands()[indices[0]].mName=="file.Close" && model.GetCommands()[indices[1]].mName=="File.Open");
	return true;
}

bool ATTestATNativeUIAccelEditModelLoadCopyRoundTripAndAtomicCounts(ATPortableTestContext& context) {
	const VDAccelToCommandEntry commands[]={{1,"One"}};
	VDAccelTableDefinition source[2]; source[0].Add(Entry("One",1,'1',VDUIAccelerator::kModCtrl)); source[1].Add(Entry("One",1,'2',VDUIAccelerator::kModAlt));
	ATUIAcceleratorEditorModel model; AT_PORTABLE_TEST_ASSERT(context,model.Initialize(commands,1,source,2));
	VDAccelTableDefinition output[2]; output[0].Add(Entry("Sentinel",99,'X',0)); output[1].Add(Entry("Sentinel",99,'Y',0));
	AT_PORTABLE_TEST_ASSERT(context,model.CopyTables(output,2));
	AT_PORTABLE_TEST_ASSERT(context,output[0].GetSize()==1 && output[1].GetSize()==1 && !std::strcmp(output[0][0].mpCommand,"One") && output[1][0].mAccel.mVirtKey=='2');
	const VDAccelTableEntry before=output[0][0];
	AT_PORTABLE_TEST_ASSERT(context,!model.LoadTables(source,1) && model.GetBindings().size()==2);
	AT_PORTABLE_TEST_ASSERT(context,!model.CopyTables(output,1) && output[0].GetSize()==1 && output[0][0].mAccel==before.mAccel);
	return true;
}

bool ATTestATNativeUIAccelEditModelSortAxesRotationAndDirections(ATPortableTestContext& context) {
	const VDAccelToCommandEntry commands[]={{1,"Zulu"},{2,"Alpha"}};
	VDAccelTableDefinition tables[2];
	tables[0].Add(Entry("Zulu",1,'Z',0)); tables[0].Add(Entry("Alpha",2,'A',0));
	tables[1].Add(Entry("Alpha",2,'B',0)); tables[1].Add(Entry("Zulu",1,'A',0));
	ATUIAcceleratorEditorModel model; AT_PORTABLE_TEST_ASSERT(context,model.Initialize(commands,2,tables,2));
	const int *axes=model.GetSortAxes(); AT_PORTABLE_TEST_ASSERT(context,axes[0]==0 && axes[1]==4 && axes[2]==2);
	const auto& sorted=model.GetBindings(); AT_PORTABLE_TEST_ASSERT(context,sorted[0].mContext==0 && sorted[0].mAccelerator.mVirtKey=='A' && sorted[1].mAccelerator.mVirtKey=='Z');
	model.CycleSortColumn(0); AT_PORTABLE_TEST_ASSERT(context,axes[0]==1 && model.GetBindings()[0].mContext==1);
	model.CycleSortColumn(0); AT_PORTABLE_TEST_ASSERT(context,axes[0]==0);
	model.CycleSortColumn(1); AT_PORTABLE_TEST_ASSERT(context,axes[0]==2 && axes[1]==0 && axes[2]==4);
	model.CycleSortColumn(2); AT_PORTABLE_TEST_ASSERT(context,axes[0]==4 && axes[1]==2 && axes[2]==0);
	model.CycleSortColumn(2); AT_PORTABLE_TEST_ASSERT(context,axes[0]==5 && axes[1]==2 && axes[2]==0);
	model.CycleSortColumn(9); AT_PORTABLE_TEST_ASSERT(context,axes[0]==5 && axes[1]==2 && axes[2]==0);
	return true;
}

bool ATTestATNativeUIAccelEditModelConflictEqualityAcrossContexts(ATPortableTestContext& context) {
	const VDAccelToCommandEntry commands[]={{1,"OldA"},{2,"OldB"},{3,"New"}};
	VDAccelTableDefinition tables[3];
	VDUIAccelerator exact{'A',VDUIAccelerator::kModCtrl|VDUIAccelerator::kModExtended};
	tables[0].Add(Entry("OldA",1,'A',exact.mModifiers));
	tables[1].Add(Entry("OldB",2,'A',exact.mModifiers));
	tables[2].Add(Entry("Other",4,'A',VDUIAccelerator::kModCtrl));
	ATUIAcceleratorEditorModel model; AT_PORTABLE_TEST_ASSERT(context,model.Initialize(commands,3,tables,3));
	AT_PORTABLE_TEST_ASSERT(context,model.FindConflict(exact)!=size_t(-1));
	const size_t index=model.Bind("New",3,exact,2);
	AT_PORTABLE_TEST_ASSERT(context,index!=size_t(-1) && model.GetBindings().size()==2);
	const size_t conflict=model.FindConflict(exact);
	AT_PORTABLE_TEST_ASSERT(context,conflict!=size_t(-1) && model.GetBindings()[conflict].mCommand=="New" && model.GetBindings()[conflict].mContext==2);
	AT_PORTABLE_TEST_ASSERT(context,model.FindConflict(VDUIAccelerator{'A',VDUIAccelerator::kModCtrl})!=size_t(-1));
	return true;
}

bool ATTestATNativeUIAccelEditModelBindSnapshotsAliasedArguments(ATPortableTestContext& context) {
	const VDAccelToCommandEntry commands[]={{1,"OldA"},{2,"OldB"}};
	const VDUIAccelerator exact{'A',VDUIAccelerator::kModCtrl|VDUIAccelerator::kModExtended};
	VDAccelTableDefinition tables[3];
	tables[0].Add(Entry("OldA",1,exact.mVirtKey,exact.mModifiers));
	tables[1].Add(Entry("OldB",2,exact.mVirtKey,exact.mModifiers));
	ATUIAcceleratorEditorModel model;
	AT_PORTABLE_TEST_ASSERT(context,model.Initialize(commands,2,tables,3));
	const size_t sourceIndex=model.FindConflict(exact);
	AT_PORTABLE_TEST_ASSERT(context,sourceIndex!=size_t(-1));
	const auto& source=model.GetBindings()[sourceIndex];
	const size_t boundIndex=model.Bind(source.mCommand.c_str(),source.mCommandId,source.mAccelerator,2);
	AT_PORTABLE_TEST_ASSERT(context,boundIndex!=size_t(-1) && model.GetBindings().size()==1);
	const auto& result=model.GetBindings()[boundIndex];
	AT_PORTABLE_TEST_ASSERT(context,result.mCommand=="OldA" && result.mCommandId==1);
	AT_PORTABLE_TEST_ASSERT(context,result.mAccelerator.mVirtKey=='A' && result.mAccelerator.mModifiers==(VDUIAccelerator::kModCtrl|VDUIAccelerator::kModExtended));
	AT_PORTABLE_TEST_ASSERT(context,result.mContext==2);
	return true;
}

bool ATTestATNativeUIAccelEditModelBindRejectsEmptyAndFallsBackContext(ATPortableTestContext& context) {
	const VDAccelToCommandEntry commands[]={{1,"New"}}; VDAccelTableDefinition table;
	ATUIAcceleratorEditorModel model; AT_PORTABLE_TEST_ASSERT(context,model.Initialize(commands,1,&table,1));
	AT_PORTABLE_TEST_ASSERT(context,model.Bind("New",1,VDUIAccelerator{0,0},0)==size_t(-1) && model.GetBindings().empty());
	const size_t index=model.Bind("New",1,VDUIAccelerator{'N',VDUIAccelerator::kModShift},99);
	AT_PORTABLE_TEST_ASSERT(context,index==0 && model.GetBindings()[0].mContext==0);
	ATUIAcceleratorEditorModel empty; AT_PORTABLE_TEST_ASSERT(context,empty.Initialize(nullptr,0,nullptr,0));
	AT_PORTABLE_TEST_ASSERT(context,empty.Bind("New",1,VDUIAccelerator{'N',0},0)==size_t(-1));
	return true;
}

bool ATTestATNativeUIAccelEditModelRemoveAndTableStagingIsolation(ATPortableTestContext& context) {
	const VDAccelToCommandEntry commands[]={{1,"One"},{2,"Two"}}; VDAccelTableDefinition input[2];
	input[0].Add(Entry("One",1,'1',0)); input[1].Add(Entry("Two",2,'2',0));
	ATUIAcceleratorEditorModel model; AT_PORTABLE_TEST_ASSERT(context,model.Initialize(commands,2,input,2));
	VDAccelTableDefinition staged[2]; AT_PORTABLE_TEST_ASSERT(context,model.CopyTables(staged,2));
	AT_PORTABLE_TEST_ASSERT(context,model.Remove(0) && !model.Remove(20) && model.GetBindings().size()==1);
	AT_PORTABLE_TEST_ASSERT(context,staged[0].GetSize()==1 && staged[1].GetSize()==1);
	VDAccelTableDefinition after[2]; AT_PORTABLE_TEST_ASSERT(context,model.CopyTables(after,2));
	AT_PORTABLE_TEST_ASSERT(context,after[0].GetSize()==0 && after[1].GetSize()==1);
	return true;
}

bool ATTestATNativeUIAccelEditModelLoadInvalidIsAtomic(ATPortableTestContext& context) {
	const VDAccelToCommandEntry commands[]={{1,"One"}}; VDAccelTableDefinition source[1]; source[0].Add(Entry("One",1,'1',0));
	ATUIAcceleratorEditorModel model; AT_PORTABLE_TEST_ASSERT(context,model.Initialize(commands,1,source,1));
	VDAccelTableDefinition output[1]; AT_PORTABLE_TEST_ASSERT(context,model.CopyTables(output,1));
	AT_PORTABLE_TEST_ASSERT(context,!model.Initialize(nullptr,1,source,1));
	AT_PORTABLE_TEST_ASSERT(context,!model.Initialize(commands,1,nullptr,1));
	AT_PORTABLE_TEST_ASSERT(context,!model.LoadTables(nullptr,1));
	VDAccelTableDefinition after[1]; AT_PORTABLE_TEST_ASSERT(context,model.CopyTables(after,1));
	AT_PORTABLE_TEST_ASSERT(context,after[0].GetSize()==output[0].GetSize() && after[0][0].mAccel==output[0][0].mAccel);
	return true;
}
