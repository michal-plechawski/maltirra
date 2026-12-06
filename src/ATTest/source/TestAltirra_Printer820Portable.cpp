#include "printer820portablefixture.h"
using namespace Printer820Portable;

bool ATTestAltirraPrinter820Interfaces(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto& d=*f->device; ATDeviceInfo info {}; d.GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, !strcmp(info.mpDef->mpTag,"820full") && d.AsInterface(IATDeviceFirmware::kTypeID) && d.AsInterface(IATDeviceSIO::kTypeID) && d.AsInterface(IATDeviceScheduling::kTypeID) && d.AsInterface(ATRIOT6532Emulator::kTypeID) && !d.AsInterface(0));
	AT_PORTABLE_TEST_ASSERT(context, d.GetDisasmMode()==kATDebugDisasmMode_6502 && d.GetDisplayCPUClock()==1000000 && d.GetTimestampFrequency()==1000000 && d.GetDebugTarget(0)==static_cast<IATDebugTarget *>(&d) && !d.GetDebugTarget(1));
	return true;
}

bool ATTestAltirraPrinter820Firmware(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto& d=*f->device;
	AT_PORTABLE_TEST_ASSERT(context, d.GetFirmwareStatus()==ATDeviceFirmwareStatus::OK && !d.ReloadFirmware() && !d.GetWritableFirmwareDesc(0) && !d.IsWritableFirmwareDirty(0));
	Code c; c.Write(0x80,0x67); c.Halt(); f->Program(c); f->Run(200);
	AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x80)==0x67);
	VDRemoveFileEx(f->files.File(L"820.ROM").c_str()); d.ReloadFirmware();
	AT_PORTABLE_TEST_ASSERT(context, d.GetFirmwareStatus()==ATDeviceFirmwareStatus::Missing);
	return true;
}

bool ATTestAltirraPrinter820CPU(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.Emit({0xA9,0x37,0x18,0x69,5,0x85,0x80,0xA2,0x67,0xA0,0x68}); c.Halt(); f->Program(c); f->Run(200);
	const auto s=f->State();
	AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x80)==0x3C && s.m6502.mA==0x3C && s.m6502.mX==0x67 && s.m6502.mY==0x68);
	return true;
}

bool ATTestAltirraPrinter820Memory(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto& d=*f->device; d.WriteByte(0x80,0x37);
	for(uint16 a:{0x80,0x180,0x480,0x580,0x1080,0xF080}) AT_PORTABLE_TEST_ASSERT(context, d.ReadByte(a)==0x37);
	for(uint16 a:{0,0x7F,0x100,0x17F,0x400,0x47F}) { d.WriteByte(a,0x67); AT_PORTABLE_TEST_ASSERT(context, d.ReadByte(a)==0xFF); }
	const uint8 op=d.ReadByte(0x800); d.WriteByte(0x800,0x12);
	for(uint16 a:{0x800,0x1800,0x8800,0xF800}) AT_PORTABLE_TEST_ASSERT(context, d.ReadByte(a)==op);
	return true;
}

bool ATTestAltirraPrinter820ROMAliases(ATPortableTestContext& context) {
	for(uint16 base:{0x800,0xF800}) {
		auto f=std::make_unique<Machine>(); Code c; c.Write(0x80,0x79); c.Halt(); f->Program(c,base); f->Run(200);
		AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x80)==0x79 && f->State().m6502.mPC==base+5);
	}
	return true;
}

bool ATTestAltirraPrinter820PrinterSpec(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();
	AT_PORTABLE_TEST_ASSERT(context, f->output.GetGraphicalOutputCount()==1 && f->mixer.actual.adds==1);
	const auto& out=f->output.GetGraphicalOutput(0); const auto& g=out.GetGraphicsSpec();
	AT_PORTABLE_TEST_ASSERT(context, std::wstring(out.GetName())==L"820 40-Column Printer (full emulation)" && Near(g.mPageWidthMM,98.425f) && Near(g.mPageVBorderMM,8) && Near(g.mDotRadiusMM,0.22f) && Near(g.mVerticalDotPitchMM,0.44704f) && g.mNumPins==7 && g.mbBit0Top && f->Columns().empty());
	return true;
}

bool ATTestAltirraPrinter820Pins(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); const uint64 start=f->Time(); Code c; SetupPins(c);
	for(unsigned bit=0;bit<7;++bit) Pins(c,uint8(1U<<bit)); Pins(c,0x7F); c.Halt(); f->Program(c); f->Run(1000);
	const auto dots=f->Columns();
	AT_PORTABLE_TEST_ASSERT(context, dots.size()==8 && f->mixer.probe.Count(kATAudioSampleId_Printer1029Pin)==8 && f->mixer.actual.Audible(start));
	for(unsigned i=0;i<8;++i) AT_PORTABLE_TEST_ASSERT(context, dots[i].pins==(i<7 ? 1U<<i : 0x7F) && Near(dots[i].x,39.59225f) && Near(dots[i].y,8));
	return true;
}

bool ATTestAltirraPrinter820PinEdges(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.Write(0x200,0xFD); c.Write(0x201,2); c.Write(0x201,2); c.Write(0x200,0xFD); c.Write(0x201,0); c.Write(0x201,2); c.Halt(); f->Program(c); f->Run(300);
	const auto dots=f->Columns();
	AT_PORTABLE_TEST_ASSERT(context, dots.size()==2 && dots[0].pins==1 && dots[1].pins==1);
	return true;
}

bool ATTestAltirraPrinter820PortAliases(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto& d=*f->device; f->SetupPins();
	d.WriteByte(0x680,0xFD); d.WriteByte(0x682,0xA6); d.WriteByte(0x683,0xFF);
	AT_PORTABLE_TEST_ASSERT(context, d.ReadByte(0x200)==0xFD && d.ReadByte(0x202)==0xA6 && d.DebugReadByte(0xF683)==0xFF && f->Columns().size()==1);
	return true;
}

bool ATTestAltirraPrinter820HeadPositions(ATPortableTestContext& context) {
	const uint32 phases[]={145000,245000,545000,645000}; const float expected[]={0,27.305f,109.22f,81.915f};
	for(unsigned i=0;i<4;++i) {
		auto f=std::make_unique<Machine>(); f->SetupPins(); f->Motor(true); f->DriveCycles(phases[i]); f->Pin(1,true);
		const auto dots=f->Columns();
		AT_PORTABLE_TEST_ASSERT(context, dots.size()==1 && Near(dots[0].x,expected[i],0.002f) && Near(dots[0].y,8));
	}
	return true;
}

bool ATTestAltirraPrinter820MotorHold(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->SetupPins(); f->Motor(true); f->DriveCycles(245000); f->Motor(false); f->DriveCycles(900000); f->Pin();
	const auto dots=f->Columns();
	AT_PORTABLE_TEST_ASSERT(context, dots.size()==1 && Near(dots[0].x,27.305f,0.002f) && Near(dots[0].y,8));
	return true;
}

bool ATTestAltirraPrinter820MotorResume(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->SetupPins(); f->Motor(true); f->DriveCycles(145000); f->Motor(false); f->DriveCycles(300000); f->Motor(true); f->DriveCycles(100000); f->Pin(1,true);
	const auto dots=f->Columns();
	AT_PORTABLE_TEST_ASSERT(context, dots.size()==1 && Near(dots[0].x,27.305f,0.002f) && Near(dots[0].y,8));
	return true;
}

bool ATTestAltirraPrinter820PrintReady(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();
	AT_PORTABLE_TEST_ASSERT(context, !(f->device->ReadByte(0x202)&1));
	f->SetupPins(); f->Motor(true); f->DriveCycles(174999);
	AT_PORTABLE_TEST_ASSERT(context, !(f->device->ReadByte(0x202)&1));
	f->DriveCycles(1); AT_PORTABLE_TEST_ASSERT(context, f->device->ReadByte(0x202)&1);
	f->DriveCycles(624999); AT_PORTABLE_TEST_ASSERT(context, f->device->ReadByte(0x202)&1);
	f->DriveCycles(1); AT_PORTABLE_TEST_ASSERT(context, !(f->device->ReadByte(0x202)&1));
	return true;
}

bool ATTestAltirraPrinter820PaperFeed(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->SetupPins(); f->Motor(true); f->DriveCycles(245000); f->Pin(1,true);
	for(unsigned i=0;i<3;++i) { f->DriveCycles(800000); f->Pin(1,true); }
	const auto dots=f->Columns(); AT_PORTABLE_TEST_ASSERT(context, dots.size()==4);
	for(unsigned i=0;i<4;++i) AT_PORTABLE_TEST_ASSERT(context, Near(dots[i].x,27.305f,0.002f) && Near(dots[i].y,8+4.23333f*i,0.002f));
	return true;
}

bool ATTestAltirraPrinter820ResetMotor(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->SetupPins(); f->Motor(true); f->DriveCycles(100000); f->device->PeripheralColdReset(); f->DriveCycles(900000); f->SetupPins(); f->Pin();
	const auto dots=f->Columns();
	AT_PORTABLE_TEST_ASSERT(context, dots.size()==1 && Near(dots[0].x,39.59225f,0.002f) && Near(dots[0].y,8) && !(f->device->ReadByte(0x202)&1));
	return true;
}

bool ATTestAltirraPrinter820RIOTTimer(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();
	Code c; c.Write(0x214,20); c.Label("wait"); c.Emit({0xAD,0x05,0x02}); c.Branch(0x10,"wait"); c.Write(0x80,0x67); c.Halt(); f->Program(c); f->Run(300);
	AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x80)==0x67);
	return true;
}
