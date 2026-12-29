#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <uiconfgeneric.h>
#include <cstring>
#include <cwchar>
#include "genericconfigportablefixture.h"

namespace {
using namespace ATGenericConfigTest;
bool HasProperty(const ATPropertySet& props, const char *tag) {
	bool found=false;
	props.EnumProperties([&](const char *name,const ATPropertyValue&) { if(!std::strcmp(name,tag))found=true; });
	return found;
}
bool HasUint32(const ATPropertySet& props,const char *tag,uint32 expected) {
	bool found=false;
	props.EnumProperties([&](const char *name,const ATPropertyValue& value) {
		if(!std::strcmp(name,tag)) found=value.mType==kATPropertyType_Uint32 && value.mValU32==expected;
	});
	return found;
}
}

bool ATTestAltirraMyIDE2ConfigVersions(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view,ATUIBuildConfigDevMyIDE2);
	auto& version=view.Find<IntDropField>("cpldver");
	AT_PORTABLE_TEST_ASSERT(context,view.fields.size()==1 && version.defaultValue==1 && version.choices.size()==2);
	AT_PORTABLE_TEST_ASSERT(context,version.choices[0].first==1 && version.choices[0].second==L"Original");
	AT_PORTABLE_TEST_ASSERT(context,version.choices[1].first==2 && version.choices[1].second==L"Updated CPLD with video playback window");
	ATPropertySet props;
	props.SetString("unrelated",L"preserved");
	view.Read(props);
	AT_PORTABLE_TEST_ASSERT(context,version.GetValue()==1);
	view.Write(props);
	AT_PORTABLE_TEST_ASSERT(context,!HasProperty(props,"cpldver"));
	version.SetValue(2);
	view.Write(props);
	AT_PORTABLE_TEST_ASSERT(context,HasUint32(props,"cpldver",2));
	version.SetValue(1);
	view.Write(props);
	AT_PORTABLE_TEST_ASSERT(context,!HasProperty(props,"cpldver") && !std::wcscmp(props.GetString("unrelated"),L"preserved"));
	const uint32 imported[]={0,1,2,3,UINT32_MAX};
	const sint32 expected[]={1,1,2,2,2};
	for(size_t i=0;i<5;++i) {
		props.SetUint32("cpldver",imported[i]);
		view.Read(props);
		AT_PORTABLE_TEST_ASSERT(context,version.GetValue()==expected[i]);
		view.Write(props);
		AT_PORTABLE_TEST_ASSERT(context,expected[i]==2 ? HasUint32(props,"cpldver",2) : !HasProperty(props,"cpldver"));
	}
	props.SetInt32("cpldver",-1);
	view.Read(props);
	AT_PORTABLE_TEST_ASSERT(context,version.GetValue()==1);
	props.SetString("cpldver",L"$2");
	view.Read(props);
	AT_PORTABLE_TEST_ASSERT(context,version.GetValue()==2);
	version.SetValue(99);
	AT_PORTABLE_TEST_ASSERT(context,version.GetValue()==1);
	return true;
}

bool ATTestAltirraDiskDriveFullConfigIds(ATPortableTestContext& context) {
	HeadlessView view;
	Build(view,ATUIBuildConfigDevDiskDriveFull);
	auto& id=view.Find<IntDropField>("id");
	AT_PORTABLE_TEST_ASSERT(context,view.fields.size()==1 && id.defaultValue==0 && id.choices.size()==4);
	const wchar_t *labels[]={L"Drive 1 (D1:)",L"Drive 2 (D2:)",L"Drive 3 (D3:)",L"Drive 4 (D4:)"};
	for(sint32 i=0;i<4;++i) {
		AT_PORTABLE_TEST_ASSERT(context,id.choices[i].first==i && id.choices[i].second==labels[i]);
	}
	ATPropertySet props;
	props.SetBool("slow",true);
	props.SetBool("wpenable",true);
	props.SetString("unrelated",L"keep");
	view.Read(props);
	AT_PORTABLE_TEST_ASSERT(context,id.GetValue()==0);
	for(uint32 raw : {0U,1U,2U,3U,4U,7U,UINT32_MAX}) {
		props.SetUint32("id",raw);
		view.Read(props);
		AT_PORTABLE_TEST_ASSERT(context,id.GetValue()==(sint32)(raw&3));
		view.Write(props);
		AT_PORTABLE_TEST_ASSERT(context,HasUint32(props,"id",raw&3));
		AT_PORTABLE_TEST_ASSERT(context,props.GetBool("slow") && props.GetBool("wpenable") && !std::wcscmp(props.GetString("unrelated"),L"keep"));
	}
	props.SetString("id",L"$2");
	view.Read(props);
	AT_PORTABLE_TEST_ASSERT(context,id.GetValue()==2);
	props.SetFloat("id",3.9f);
	view.Read(props);
	AT_PORTABLE_TEST_ASSERT(context,id.GetValue()==3);
	id.SetValue(9);
	AT_PORTABLE_TEST_ASSERT(context,id.GetValue()==0);
	view.Write(props);
	AT_PORTABLE_TEST_ASSERT(context,HasUint32(props,"id",0));
	return true;
}
