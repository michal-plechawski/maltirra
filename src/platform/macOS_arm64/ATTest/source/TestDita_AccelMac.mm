#import <AppKit/AppKit.h>
#include <at/attest/portabletest.h>
#include <vd2/Dita/accel.h>
#include <vd2/Dita/accel_macos.h>

bool ATTestDitaAccelMacPhysicalKeyBoundaries(ATPortableTestContext& context) {
	bool extended=true;
	AT_PORTABLE_TEST_ASSERT(context,VDUIGetVirtualKeyForMacKey(0x00,extended)=='A' && !extended);
	AT_PORTABLE_TEST_ASSERT(context,VDUIGetVirtualKeyForMacKey(0x32,extended)==0xC0 && !extended);
	AT_PORTABLE_TEST_ASSERT(context,VDUIGetVirtualKeyForMacKey(0x0A,extended)==0xE2 && !extended);
	AT_PORTABLE_TEST_ASSERT(context,VDUIGetVirtualKeyForMacKey(0x5D,extended)==0xDC && !extended);
	AT_PORTABLE_TEST_ASSERT(context,VDUIGetVirtualKeyForMacKey(0x5E,extended)==0xE2 && !extended);
	AT_PORTABLE_TEST_ASSERT(context,VDUIGetVirtualKeyForMacKey(0x66,extended)==0x19 && !extended);
	AT_PORTABLE_TEST_ASSERT(context,VDUIGetVirtualKeyForMacKey(0x68,extended)==0x15 && !extended);
	AT_PORTABLE_TEST_ASSERT(context,VDUIGetVirtualKeyForMacKey(0xFF,extended)==0 && !extended);
	return true;
}

bool ATTestDitaAccelMacExtendedAndKeypadKeys(ATPortableTestContext& context) {
	bool extended=false;
	AT_PORTABLE_TEST_ASSERT(context,VDUIGetVirtualKeyForMacKey(0x3E,extended)==0x11 && extended);
	AT_PORTABLE_TEST_ASSERT(context,VDUIGetVirtualKeyForMacKey(0x3D,extended)==0x12 && extended);
	AT_PORTABLE_TEST_ASSERT(context,VDUIGetVirtualKeyForMacKey(0x36,extended)==0x5C && extended);
	AT_PORTABLE_TEST_ASSERT(context,VDUIGetVirtualKeyForMacKey(0x4C,extended)==0x0D && extended);
	AT_PORTABLE_TEST_ASSERT(context,VDUIGetVirtualKeyForMacKey(0x41,extended)==0x6E && !extended);
	AT_PORTABLE_TEST_ASSERT(context,VDUIGetVirtualKeyForMacKey(0x7B,extended)==0x25 && extended);
	AT_PORTABLE_TEST_ASSERT(context,VDUIGetVirtualKeyForMacKey(0x75,extended)==0x2E && extended);
	AT_PORTABLE_TEST_ASSERT(context,VDUIGetVirtualKeyForMacKey(0x69,extended)==0x7C && !extended);
	AT_PORTABLE_TEST_ASSERT(context,VDUIGetVirtualKeyForMacKey(0x5F,extended)==0x6C && !extended);
	return true;
}

bool ATTestDitaAccelMacFunctionKeyRange(ATPortableTestContext& context) {
	const uint32 codes[]={0x7A,0x78,0x63,0x76,0x60,0x61,0x62,0x64,0x65,0x6D,0x67,0x6F,0x69,0x6B,0x71,0x6A,0x40,0x4F,0x50,0x5A};
	for(uint32 i=0;i<20;++i) {
		bool extended=true;
		AT_PORTABLE_TEST_ASSERT(context,VDUIGetVirtualKeyForMacKey(codes[i],extended)==0x70+i && !extended);
	}
	return true;
}

bool ATTestDitaAccelMacFormatting(ATPortableTestContext& context) {
	VDStringW text;
	VDUIAccelerator accel{0x70,VDUIAccelerator::kModCtrl|VDUIAccelerator::kModAlt|VDUIAccelerator::kModShift};
	VDUIGetAcceleratorString(accel,text);
	AT_PORTABLE_TEST_ASSERT(context,text==L"Control+Option+Shift+F1");
	accel.mModifiers|=VDUIAccelerator::kModUp;
	VDUIGetAcceleratorString(accel,text);
	AT_PORTABLE_TEST_ASSERT(context,text==L"^Control+Option+Shift+F1");
	accel={L'a',VDUIAccelerator::kModCooked};
	VDUIGetAcceleratorString(accel,text);
	AT_PORTABLE_TEST_ASSERT(context,text==L"\"a\"");
	accel={L' ',VDUIAccelerator::kModCooked};
	VDUIGetAcceleratorString(accel,text);
	AT_PORTABLE_TEST_ASSERT(context,text==L"\"Space\"");
	return true;
}

bool ATTestDitaAccelMacCharacterMappingUsesCurrentLayout(ATPortableTestContext& context) {
	VDUIAccelerator accel{};
	if(!VDUIGetVkAcceleratorForChar(accel,L'a')) return true;
	AT_PORTABLE_TEST_ASSERT(context,accel.mVirtKey!=0 && !(accel.mModifiers&VDUIAccelerator::kModCooked));
	VDUIAccelerator back=accel;
	AT_PORTABLE_TEST_ASSERT(context,VDUIGetCharAcceleratorForVk(back));
	AT_PORTABLE_TEST_ASSERT(context,(back.mModifiers&VDUIAccelerator::kModCooked) && back.mVirtKey=='a');
	return true;
}

bool ATTestDitaAccelMacCharacterConversionsAreAtomic(ATPortableTestContext& context) {
	VDUIAccelerator unchanged{0x1234,VDUIAccelerator::kModAlt};
	VDUIAccelerator result=unchanged;
	AT_PORTABLE_TEST_ASSERT(context,!VDUIGetVkAcceleratorForChar(result,L'\0'));
	AT_PORTABLE_TEST_ASSERT(context,result.mVirtKey==unchanged.mVirtKey && result.mModifiers==unchanged.mModifiers);
	AT_PORTABLE_TEST_ASSERT(context,!VDUIGetVkAcceleratorForChar(result,(wchar_t)0xD800));
	AT_PORTABLE_TEST_ASSERT(context,result.mVirtKey==unchanged.mVirtKey && result.mModifiers==unchanged.mModifiers);
	AT_PORTABLE_TEST_ASSERT(context,!VDUIGetVkAcceleratorForChar(result,(wchar_t)0x1F642));
	AT_PORTABLE_TEST_ASSERT(context,result.mVirtKey==unchanged.mVirtKey && result.mModifiers==unchanged.mModifiers);
	result={0xFFFFFFFF,0};
	AT_PORTABLE_TEST_ASSERT(context,!VDUIGetCharAcceleratorForVk(result));
	AT_PORTABLE_TEST_ASSERT(context,result.mVirtKey==0xFFFFFFFF && result.mModifiers==0);
	return true;
}

bool ATTestDitaAccelMacAlreadyCookedIsPreserved(ATPortableTestContext& context) {
	VDUIAccelerator accel{0x20,VDUIAccelerator::kModCooked|VDUIAccelerator::kModShift};
	const VDUIAccelerator original=accel;
	AT_PORTABLE_TEST_ASSERT(context,VDUIGetCharAcceleratorForVk(accel));
	AT_PORTABLE_TEST_ASSERT(context,accel.mVirtKey==original.mVirtKey && accel.mModifiers==original.mModifiers);
	return true;
}
