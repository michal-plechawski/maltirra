#include "printer1025portablefixture.h"
using namespace Printer1025Portable;

bool ATTestAltirraPrinter1025Interfaces(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto& d=*f->device; ATDeviceInfo info {}; d.GetDeviceInfo(info);
	AT_PORTABLE_TEST_ASSERT(context, !strcmp(info.mpDef->mpTag,"1025full") && d.AsInterface(IATDeviceFirmware::kTypeID) && d.AsInterface(IATDeviceSIO::kTypeID) && d.AsInterface(IATDeviceScheduling::kTypeID) && !d.AsInterface(0));
	AT_PORTABLE_TEST_ASSERT(context, d.GetDisasmMode()==kATDebugDisasmMode_8051 && d.GetDisplayCPUClock()==7370000 && d.GetDebugTarget(0)==static_cast<IATDebugTarget *>(&d) && !d.GetDebugTarget(1) && f->manager.GetDeviceCount()==1); return true;
}
bool ATTestAltirraPrinter1025Firmware(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto& d=*f->device; AT_PORTABLE_TEST_ASSERT(context, d.GetFirmwareStatus()==ATDeviceFirmwareStatus::OK && !d.ReloadFirmware() && !d.GetWritableFirmwareDesc(0) && !d.IsWritableFirmwareDirty(0)); Code c; c.Direct(0x30,0x67); c.Halt(); f->Program(c); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30)==0x67); VDRemoveFileEx(f->files.File(L"1025.ROM").c_str()); d.ReloadFirmware(); AT_PORTABLE_TEST_ASSERT(context, d.GetFirmwareStatus()==ATDeviceFirmwareStatus::Missing); return true;
}
bool ATTestAltirraPrinter1025CPU(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.Emit({0x74,0x37,0x24,5,0xF5,0x30,0x78,0x67}); c.Halt(); f->Program(c); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30)==0x3C && f->RAM(0)==0x67); auto s=f->State(); s.m8051.mPC=0x1100; s.m8051.mA=0x68; f->device->SetExecState(s); AT_PORTABLE_TEST_ASSERT(context, f->State().m8051.mPC==0x1100 && f->State().m8051.mA==0x68); return true;
}
bool ATTestAltirraPrinter1025ROMMirrors(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.Direct(0x30,0x37); c.Halt(); f->Program(c); auto s=f->State(); s.m8051.mPC=0xF100; f->device->SetExecState(s); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30)==0x37 && f->State().m8051.mPC>=0xF100 && f->device->ReadByte(0xF100)==0x75); f->device->WriteByte(0x100,0x12); AT_PORTABLE_TEST_ASSERT(context, f->device->ReadByte(0x100)==0x75); return true;
}
bool ATTestAltirraPrinter1025ExternalRAM(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.WriteXRAM(0x0037,0x68); c.ReadXRAM(0x0137,0x30); c.ReadXRAM(0x3F37,0x31); c.WriteXRAM(0x8037,0x79); c.ReadXRAM(0x0037,0x32); c.ReadXRAM(0x8037,0x33); c.WriteXRAM(0x4001,0xF1); c.ReadXRAM(0x7FF9,0x34); c.WriteXRAM(0x4002,0xE1); c.ReadXRAM(0x400A,0x35); c.ReadXRAM(0x4000,0x36); c.ReadXRAM(0xC001,0x37); c.Halt(); f->Program(c); f->Run(300); AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30)==0x68 && f->RAM(0x31)==0x68 && f->RAM(0x32)==0x68 && f->RAM(0x33)==0xFF && f->RAM(0x34)==0xF1 && f->RAM(0x35)==0xE1 && f->RAM(0x36)==0xFF && f->RAM(0x37)==0xFF); return true;
}
bool ATTestAltirraPrinter1025Ports(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.Direct(0x80,0x37); c.ReadDirect(0x80,0x30); c.Direct(0x90,0xFE); c.ReadDirect(0x90,0x31); c.Halt(); f->Program(c); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30)==0x37 && f->RAM(0x31)==0xFE); return true;
}
bool ATTestAltirraPrinter1025PrinterSpec(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); AT_PORTABLE_TEST_ASSERT(context, f->output.GetGraphicalOutputCount()==1 && f->mixer.adds==1); auto& out=f->output.GetGraphicalOutput(0); const auto& g=out.GetGraphicsSpec(); AT_PORTABLE_TEST_ASSERT(context, std::wstring(out.GetName())==L"1025 80-Column Printer (full emulation)" && Near(g.mPageWidthMM,215.9f) && Near(g.mPageVBorderMM,8) && Near(g.mDotRadiusMM,0.28f) && Near(g.mVerticalDotPitchMM,0.44704f) && g.mNumPins==7 && g.mbBit0Top && f->Columns().empty()); return true;
}
bool ATTestAltirraPrinter1025Pins(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); const uint64 start=f->scheduling.GetMachineScheduler()->GetTick64(); Code c; for(uint8 v:{0xFE,0xFE,0xFC,0xFD,0xF9,0xF9,0x79}) c.Direct(0x90,v); c.Halt(); f->Program(c); f->Run(100); const auto dots=f->Columns(); AT_PORTABLE_TEST_ASSERT(context, dots.size()==3 && dots[0].pins==1 && dots[1].pins==2 && dots[2].pins==4); for(const auto& d:dots) AT_PORTABLE_TEST_ASSERT(context, Near(d.x,2.5f) && Near(d.y,8)); AT_PORTABLE_TEST_ASSERT(context, f->mixer.Audible(start)); return true;
}
bool ATTestAltirraPrinter1025HeadSteps(ATPortableTestContext& context) {
	for(bool half:{false,true}) { auto f=std::make_unique<Machine>(); Code c; c.WriteXRAM(0x4001,half ? 0xE0 : 0x60); c.Delay(); c.Direct(0x90,0xFE); c.Halt(); f->Program(c); f->Run(40000); const auto dots=f->Columns(); AT_PORTABLE_TEST_ASSERT(context, dots.size()==1 && Near(dots[0].x,2.5f+0.635f*(half ? 0.697f : 1.0f))); } return true;
}
bool ATTestAltirraPrinter1025HeadInterpolation(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.WriteXRAM(0x4001,0x60); c.data.insert(c.data.end(),2000,0); c.Direct(0x90,0xFE); c.Halt(); f->Program(c); f->Run(10000); const auto dots=f->Columns(); AT_PORTABLE_TEST_ASSERT(context, dots.size()==1 && Near(dots[0].x,2.5f+0.635f*(2002.0f/4060.0f),0.002f)); return true;
}
bool ATTestAltirraPrinter1025HeadHome(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.ReadXRAM(0x4003,0x30); c.WriteXRAM(0x4001,0x61); c.ReadXRAM(0x4003,0x31); c.WriteXRAM(0x4001,0x60); c.ReadXRAM(0x4003,0x32); c.WriteXRAM(0x4001,0xC0); c.ReadXRAM(0x4003,0x33); c.Delay(); c.WriteXRAM(0x4001,0x90); c.WriteXRAM(0x4001,0xF0); c.ReadXRAM(0x4003,0x34); c.Direct(0x90,0xFE); c.Halt(); f->Program(c); f->Run(40000); AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x30)==0xFF && f->RAM(0x31)==0xFF && f->RAM(0x32)==0xFE && f->RAM(0x33)==0xFF && f->RAM(0x34)==0xFF); const auto dots=f->Columns(); AT_PORTABLE_TEST_ASSERT(context, dots.size()==1 && Near(dots[0].x,2.5f)); return true;
}
bool ATTestAltirraPrinter1025PaperFeed(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); const uint64 start=f->scheduling.GetMachineScheduler()->GetTick64(); Code c; c.Direct(0x90,0xFE); c.WriteXRAM(0x4002,0x61); c.WriteXRAM(0x4002,0xF0); for(uint8 v:{0x60,0x30,0x90,0xC0}) c.WriteXRAM(0x4002,v); c.Direct(0x90,0xFF); c.Direct(0x90,0xFD); c.Halt(); f->Program(c); f->Run(1000); const auto dots=f->Columns(); AT_PORTABLE_TEST_ASSERT(context, dots.size()==2 && Near(dots[0].y,8) && Near(dots[1].y,8+4*4.33f/24) && dots[1].pins==2 && f->mixer.Audible(start)); return true;
}
bool ATTestAltirraPrinter1025FeedWrap(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); Code c; c.Emit({0x7D,65}); const size_t loop=c.data.size(); for(uint8 v:{0x60,0x30,0x90,0xC0}) c.WriteXRAM(0x4002,v); c.Emit({0xDD,uint8(ptrdiff_t(loop)-ptrdiff_t(c.data.size())-2)}); c.Direct(0x90,0xFE); c.Halt(); f->Program(c); f->Run(10000); const auto dots=f->Columns(); AT_PORTABLE_TEST_ASSERT(context, dots.size()==1 && Near(dots[0].y,8+260*4.33f/24,0.002f)); return true;
}
