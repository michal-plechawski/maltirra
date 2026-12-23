#include <algorithm>
#include <memory>
#include <vector>
#include <at/attest/portabletest.h>
#include <memorymanager.h>
namespace {
	struct Mapping {
		Mapping(uint32 page,uint32 count,bool readOnly=false) : bytes(size_t(count)*256,0xA6),memory(std::make_unique<ATMemoryManager>()) {
			memory->Init(); memory->SetHighMemoryEnabled(true);
			base=memory->CreateLayer(kATMemoryPri_BaseRAM,bytes.data(),page,count,readOnly);
			memory->EnableLayer(base,true);
		}
		~Mapping() { if (overlay) memory->DeleteLayer(overlay); memory->DeleteLayer(base); }
		std::vector<uint8> bytes;
		std::unique_ptr<ATMemoryManager> memory;
		ATMemoryLayer *base=nullptr,*overlay=nullptr;
	};
}
bool ATTestAltirraMemoryManagerFastBanks(ATPortableTestContext& context) {
	Mapping f(0,0x10000);
	for (uint32 bank=0;bank<256;++bank) for (uint16 offset : {uint16(0),uint16(0x1234),uint16(0xFFFF)})
		f.bytes[(bank<<16)+offset]=uint8(bank^offset^0xA6);
	for (uint32 bank=0;bank<256;++bank) for (uint16 offset : {uint16(0),uint16(0x1234),uint16(0xFFFF)}) {
		AT_PORTABLE_TEST_ASSERT(context,f.memory->ExtReadByte(offset,uint8(bank))==uint8(bank^offset^0xA6) && f.memory->DebugExtReadByte(offset,uint8(bank))==uint8(bank^offset^0xA6));
		f.memory->ExtWriteByte(offset,uint8(bank),uint8(bank^offset^0x59));
		AT_PORTABLE_TEST_ASSERT(context,f.bytes[(bank<<16)+offset]==uint8(bank^offset^0x59));
	}
	return true;
}
bool ATTestAltirraMemoryManagerFastPartialBank(ATPortableTestContext& context) {
	Mapping f(0,0x10000); f.bytes[0x123456]=0x37; f.bytes[0x3456]=0x59;
	alignas(2) uint8 temporary[256]; std::fill_n(temporary,256,0xA6);
	f.overlay=f.memory->CreateLayer(kATMemoryPri_Hardware,temporary,0x1234,1,false); f.memory->EnableLayer(f.overlay,true);
	AT_PORTABLE_TEST_ASSERT(context,f.memory->ExtReadByte(0x3456,0x12)==0xA6);
	f.memory->DeleteLayer(f.overlay); f.overlay=nullptr;
	AT_PORTABLE_TEST_ASSERT(context,f.memory->ExtReadByte(0x3456,0x12)==0x37 && f.memory->DebugExtReadByte(0x3456,0x12)==0x37);
	f.memory->ExtWriteByte(0x3456,0x12,0x75);
	AT_PORTABLE_TEST_ASSERT(context,f.bytes[0x123456]==0x75 && f.bytes[0x3456]==0x59);
	return true;
}
bool ATTestAltirraMemoryManagerFastUnmappedBanks(ATPortableTestContext& context) {
	Mapping f(0x80,0x100); f.bytes[0]=0x37; f.bytes[0x8000]=0x59;
	AT_PORTABLE_TEST_ASSERT(context,f.memory->ExtReadByte(0x8000,0)==0x37 && f.memory->ExtReadByte(0,1)==0x59);
	for (uint8 bank : {uint8(2),uint8(3),uint8(0xFF)}) {
		AT_PORTABLE_TEST_ASSERT(context,f.memory->ExtReadByte(0,bank)==0xFF && f.memory->DebugExtReadByte(0,bank)==0xFF);
		f.memory->ExtWriteByte(0,bank,0x75);
		AT_PORTABLE_TEST_ASSERT(context,f.bytes[0x8000]==0x59);
	}
	return true;
}
bool ATTestAltirraMemoryManagerFastReadOnlyBanks(ATPortableTestContext& context) {
	Mapping f(0xF0,0x200,true);
	for (uint8 bank : {uint8(1),uint8(2)}) {
		AT_PORTABLE_TEST_ASSERT(context,f.memory->ExtReadByte(0,bank)==0xA6);
		f.memory->ExtWriteByte(0,bank,0x37);
		AT_PORTABLE_TEST_ASSERT(context,f.memory->ExtReadByte(0,bank)==0xA6);
	}
	AT_PORTABLE_TEST_ASSERT(context,f.memory->ExtReadByte(0,3)==0xFF);
	return true;
}
