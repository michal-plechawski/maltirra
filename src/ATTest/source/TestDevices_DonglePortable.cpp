#include <at/attest/portabletest.h>
#include <vd2/system/vdtypes.h>
#include <utility>
#include <memory>
#include <string>
#include <at/atcore/deviceport.h>
#include <at/atdevices/dongle.h>
#include <devicemanager.h>
#include <at/atcore/propertyset.h>
#include "portmanagerportablefixture.h"
#include "simulatorportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefDongle;

namespace {
struct DongleMachine {
	DongleMachine() {
		manager.Init();
		manager.RegisterService<IATDevicePortManager>(&ports.mPorts);
		manager.AddDeviceDefinition(&g_ATDeviceDefDongle);
	}
	ATPropertySet Settings(uint32 port, const wchar_t *mapping) {
		ATPropertySet p;
		p.SetUint32("port", port);
		if (mapping)
			p.SetString("mapping", mapping);
		return p;
	}
	void SelectPort(uint32 port, uint8 value) {
		if (port < 2) {
			const uint8 shift = port ? 4 : 0;
			ports.mPIA.WriteByte(2, 0);
			ports.mPIA.WriteByte(0, (uint8)(0x0F << shift));
			ports.mPIA.WriteByte(2, 4);
			ports.mPIA.WriteByte(0, (uint8)(value << shift));
		} else {
			const uint8 shift = port == 3 ? 4 : 0;
			ports.mPorts.SetPorts34Enabled(true);
			ports.mPIA.WriteByte(3, 0);
			ports.mPIA.WriteByte(1, (uint8)(0x0F << shift));
			ports.mPIA.WriteByte(3, 4);
			ports.mPIA.WriteByte(1, (uint8)(value << shift));
		}
	}
	uint8 ReadPort(uint32 port) {
		if (port < 2)
			return (uint8)((ports.mPIA.ReadByte(0) >> (port ? 4 : 0)) & 15);
		// PORTB reads its output latch on output pins; select inputs to read
		// the attached dongle. PORTA instead reads the actual pin levels.
		ports.mPIA.WriteByte(3,0); ports.mPIA.WriteByte(1,0); ports.mPIA.WriteByte(3,4);
		return (uint8)((ports.mPIA.ReadByte(1) >> (port == 3 ? 4 : 0)) & 15);
	}
	PortManagerPortableFixture ports;
	ATDeviceManager manager;
};
}

bool ATTestAltirraDongleFactorySettings(ATPortableTestContext& context) {
	auto storage=std::make_unique<DongleMachine>(); auto& f=*storage;
	auto *device = f.manager.AddDevice("dongle", f.Settings(99, L"123xABC"));
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	ATDeviceInfo info {};
	device->GetDeviceInfo(info);
	ATPropertySet actual;
	device->GetSettings(actual);
	AT_PORTABLE_TEST_ASSERT(context, info.mpDef == &g_ATDeviceDefDongle && actual.GetUint32("port") == 0);
	AT_PORTABLE_TEST_ASSERT(context, std::wstring(actual.GetString("mapping", L"")) == L"123FFFFFFFFFFFFF");
	return true;
}

bool ATTestAltirraDongleMappingThroughRealPIA(ATPortableTestContext& context) {
	auto storage=std::make_unique<DongleMachine>(); auto& f=*storage;
	constexpr wchar_t mapping[] = L"0123012301230123";
	auto *device = f.manager.AddDevice("dongle", f.Settings(0, mapping));
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	for (uint8 select = 0; select < 16; ++select) {
		f.SelectPort(0, select);
		AT_PORTABLE_TEST_ASSERT(context, f.ReadPort(0) == (uint8)(select & (select & 3)));
	}
	return true;
}

bool ATTestAltirraDonglePortSelection(ATPortableTestContext& context) {
	auto storage=std::make_unique<DongleMachine>(); auto& f=*storage;
	// Each chosen port receives the same selector nibble through its real PIA bank.
	for (uint32 port = 0; port < 4; ++port) {
		auto *device = f.manager.AddDevice("dongle", f.Settings(port, L"0000000000000000"));
		AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
		f.SelectPort(port, 15);
		AT_PORTABLE_TEST_ASSERT(context, f.ReadPort(port) == 0);
		f.manager.RemoveDevice(device);
	}
	return true;
}

bool ATTestAltirraDongleRemovalDetachesPIAInput(ATPortableTestContext& context) {
	auto storage=std::make_unique<DongleMachine>(); auto& f=*storage;
	auto *device = f.manager.AddDevice("dongle", f.Settings(0, L"0000000000000000"));
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	f.SelectPort(0, 15);
	AT_PORTABLE_TEST_ASSERT(context, f.ReadPort(0) == 0);
	f.manager.RemoveDevice(device);
	AT_PORTABLE_TEST_ASSERT(context, f.ReadPort(0) == 15);
	return true;
}

bool ATTestAltirraDongleSettingsUpdateRefreshesPort(ATPortableTestContext& context) {
	auto storage=std::make_unique<DongleMachine>(); auto& f=*storage;
	auto *device = f.manager.AddDevice("dongle", f.Settings(0, L"0000000000000000"));
	AT_PORTABLE_TEST_ASSERT(context, device != nullptr);
	f.SelectPort(0, 15);
	AT_PORTABLE_TEST_ASSERT(context, f.ReadPort(0) == 0);
	ATPropertySet resetToDefault;
	resetToDefault.SetUint32("port", 0);
	AT_PORTABLE_TEST_ASSERT(context, device->SetSettings(resetToDefault));
	// Missing mapping releases all four input lines (all F).
	AT_PORTABLE_TEST_ASSERT(context, f.ReadPort(0) == 15);
	return true;
}

bool ATTestAltirraDongleLiveRebind(ATPortableTestContext& context) {
	auto storage=std::make_unique<DongleMachine>(); auto& f=*storage;
	auto *device=f.manager.AddDevice("dongle",f.Settings(0,L"0000000000000000"));
	f.SelectPort(0,15); AT_PORTABLE_TEST_ASSERT(context,f.ReadPort(0)==0);
	AT_PORTABLE_TEST_ASSERT(context,device->SetSettings(f.Settings(1,nullptr)));
	f.SelectPort(1,15); AT_PORTABLE_TEST_ASSERT(context,f.ReadPort(0)==15 && f.ReadPort(1)==15);
	AT_PORTABLE_TEST_ASSERT(context,device->SetSettings(f.Settings(1,L"0000000000000000")) && f.ReadPort(1)==0);
	AT_PORTABLE_TEST_ASSERT(context,device->SetSettings(f.Settings(99,nullptr)));
	f.SelectPort(0,15); AT_PORTABLE_TEST_ASSERT(context,f.ReadPort(0)==15 && f.ReadPort(1)==15);
	return true;
}

bool ATTestAltirraDongleFullMachine(ATPortableTestContext& context) {
	auto machine=std::make_unique<ATSimulatorTest::Machine>(); AT_PORTABLE_TEST_ASSERT(context,machine->BootReady());
	auto& sim=*machine->sim; sim.Suspend(); ATPropertySet settings; settings.SetString("mapping",L"0000000000000000");
	auto *device=sim.GetDeviceManager()->AddDevice(&g_ATDeviceDefDongle,settings);
	auto& pia=sim.GetPIA(); pia.WriteByte(2,0); pia.WriteByte(0,0x0F); pia.WriteByte(2,4); pia.WriteByte(0,0xFF);
	const uint8 code[] {0xAD,0,0xD3,0x29,0x0F,0x8D,0,0x70,0xA9,0xA5,0x8D,1,0x70,0x4C,0x0D,0x20};
	for(size_t i=0;i<sizeof code;++i) sim.DebugGlobalWriteByte(0x2000+uint32(i),code[i]);
	auto run=[&] {
		sim.DebugGlobalWriteByte(0xD40E,0); sim.GetCPU().WarmReset(); sim.GetCPU().SetP(0x24); sim.GetCPU().SetPC(0x2000); sim.DebugGlobalWriteByte(0x7001,0); sim.Resume();
		for(unsigned i=0;i<10 && sim.DebugReadByte(0x7001)!=0xA5;++i) if(!machine->Frames(1)) return false;
		sim.Suspend(); return sim.DebugReadByte(0x7001)==0xA5;
	};
	AT_PORTABLE_TEST_ASSERT(context,run() && sim.DebugReadByte(0x7000)==0);
	sim.GetDeviceManager()->RemoveDevice(device);
	AT_PORTABLE_TEST_ASSERT(context,run() && sim.DebugReadByte(0x7000)==15);
	return true;
}
