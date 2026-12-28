#include <atomic>
#include <cstdio>
#include <cstring>
#include <functional>

#include <at/atcore/deviceimpl.h>
#include <at/atcore/deviceparent.h>
#include <at/atcore/propertyset.h>
#include <at/attest/portabletest.h>
#include <devicecatalog.h>
#include <deviceconfiguration.h>
#include <devicemanager.h>
#include <rverter.h>
#include <simulator.h>
#include <vd2/system/Error.h>
#include <vd2/system/time.h>

#include "simulatorportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefPipeSerial;

namespace {
	VDStringW NewPipeName() {
		static std::atomic<uint32> sequence { 0 };
		VDStringW name;
		name.sprintf(L"ATDeviceConfig_%u_%llu_%u",
			(unsigned)VDGetCurrentProcessId(),
			(unsigned long long)VDGetCurrentTick64(),
			(unsigned)++sequence);
		return name;
	}

	void AddCatalog(ATSimulatorTest::Machine& machine) {
		ATRegisterDeviceDefinitions(*machine.sim->GetDeviceManager());
	}

	IATDevice *AddSerialTree(ATDeviceConfiguration& configuration, VDStringW& name) {
		name = NewPipeName();
		auto *parent = configuration.Add("rverter", ATPropertySet()).get();
		ATPropertySet properties;
		properties.SetString("pipe_name", name.c_str());
		properties.SetUint32("baud_rate", 19200);
		configuration.Add("pipeserial", properties, parent, 0);
		return parent;
	}

	const ATDeviceDefinition *gCurrentConfigFailDef = nullptr;
	extern ATDeviceDefinition gFailingConfigDef;
	class FailingConfigDevice final : public ATDevice {
	public:
		void GetDeviceInfo(ATDeviceInfo& info) override { info.mpDef = gCurrentConfigFailDef; }
		void Init() override { throw MyError("Portable construction failure"); }
	};
	void CreateFailingConfigDevice(const ATPropertySet&, IATDevice **out) {
		gCurrentConfigFailDef = &gFailingConfigDef;
		vdrefptr<FailingConfigDevice> device(new FailingConfigDevice);
		*out = device;
		(*out)->AddRef();
	}
	ATDeviceDefinition gFailingConfigDef { "configfail", "configfail", L"Failing test device", CreateFailingConfigDevice, 0 };

	class FlagConfigDevice final : public ATDevice {
	public:
		explicit FlagConfigDevice(const ATDeviceDefinition *def) : mpDef(def) {}
		void GetDeviceInfo(ATDeviceInfo& info) override { info.mpDef = mpDef; }
		void GetSettings(ATPropertySet& props) override { props = mProperties; }
		bool SetSettings(const ATPropertySet& props) override { mProperties = props; return true; }
	private:
		const ATDeviceDefinition *mpDef;
		ATPropertySet mProperties;
	};
	void CreateInternalConfigDevice(const ATPropertySet&, IATDevice **out);
	void CreateHiddenConfigDevice(const ATPropertySet&, IATDevice **out);
	ATDeviceDefinition gInternalConfigDef { "configinternal", "configinternal", L"Internal test device", CreateInternalConfigDevice, kATDeviceDefFlag_Internal };
	ATDeviceDefinition gHiddenConfigDef { "confighidden", "confighidden", L"Hidden test device", CreateHiddenConfigDevice, kATDeviceDefFlag_Hidden };
	void CreateFlagConfigDevice(const ATDeviceDefinition& def, IATDevice **out) {
		vdrefptr<FlagConfigDevice> device(new FlagConfigDevice(&def));
		*out = device;
		(*out)->AddRef();
	}
	void CreateInternalConfigDevice(const ATPropertySet&, IATDevice **out) { CreateFlagConfigDevice(gInternalConfigDef, out); }
	void CreateHiddenConfigDevice(const ATPropertySet&, IATDevice **out) { CreateFlagConfigDevice(gHiddenConfigDef, out); }

	bool HasMyError(const std::function<void()>& fn) {
		try { fn(); } catch (const MyError&) { return true; }
		return false;
	}
}

bool ATTestAltirraDeviceConfigurationAddUpdateRemove(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	AddCatalog(machine);
	ATDeviceManager& manager = *machine.sim->GetDeviceManager();
	ATDeviceConfiguration configuration(manager);
	VDStringW pipeName;
	IATDevice *parent = AddSerialTree(configuration, pipeName);
	IATDevice *pipe = manager.GetDeviceByTag("pipeserial");
	AT_PORTABLE_TEST_ASSERT(context, parent && pipe && pipe->GetParent() == parent->AsInterface(IATDeviceParent::kTypeID));
	AT_PORTABLE_TEST_ASSERT(context, pipe->GetParentBusIndex() == 0);

	ATPropertySet updated;
	updated.SetString("pipe_name", NewPipeName().c_str());
	updated.SetUint32("baud_rate", 38400);
	configuration.Update(*pipe, updated);
	ATPropertySet actual;
	pipe->GetSettings(actual);
	AT_PORTABLE_TEST_ASSERT(context, actual.GetUint32("baud_rate", 0) == 38400);
	AT_PORTABLE_TEST_ASSERT(context, !wcscmp(actual.GetString("pipe_name", L""), updated.GetString("pipe_name", L"")));

	AT_PORTABLE_TEST_ASSERT(context, HasMyError([&] {
		configuration.Add("rverter", ATPropertySet(), parent, 0);
	}));
	AT_PORTABLE_TEST_ASSERT(context, manager.GetDeviceByTag("rverter") == parent && manager.GetDeviceByTag("pipeserial") == pipe);
	configuration.Remove(*parent);
	AT_PORTABLE_TEST_ASSERT(context, !manager.GetDeviceByTag("rverter") && !manager.GetDeviceByTag("pipeserial"));
	return true;
}

bool ATTestAltirraDeviceConfigurationExportImportRoundTrip(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	AddCatalog(machine);
	ATDeviceManager& manager = *machine.sim->GetDeviceManager();
	ATDeviceConfiguration configuration(manager);
	VDStringW pipeName;
	IATDevice *parent = AddSerialTree(configuration, pipeName);
	const VDStringW document = configuration.Export();
	AT_PORTABLE_TEST_ASSERT(context, document.find(L"\"buses\"") != VDStringW::npos);
	configuration.Remove(*parent);
	AT_PORTABLE_TEST_ASSERT(context, !manager.GetDeviceByTag("rverter"));
	configuration.Import(document.c_str());
	AT_PORTABLE_TEST_ASSERT(context, configuration.Export() == document);
	parent = manager.GetDeviceByTag("rverter");
	IATDevice *pipe = manager.GetDeviceByTag("pipeserial");
	AT_PORTABLE_TEST_ASSERT(context, parent && pipe && pipe->GetParent() == parent->AsInterface(IATDeviceParent::kTypeID));
	AT_PORTABLE_TEST_ASSERT(context, pipe->GetParentBusIndex() == 0);
	return true;
}

bool ATTestAltirraDeviceConfigurationRejectsBeforeReplace(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	AddCatalog(machine);
	ATDeviceManager& manager = *machine.sim->GetDeviceManager();
	manager.AddDeviceDefinition(&gFailingConfigDef);
	ATDeviceConfiguration configuration(manager);
	VDStringW pipeName;
	IATDevice *parent = AddSerialTree(configuration, pipeName);
	vdrefptr<IATDevice> originalParent(parent);
	const VDStringW original = configuration.Export();

	AT_PORTABLE_TEST_ASSERT(context, HasMyError([&] {
		configuration.Import(LR"([{"tag":"rverter"},{"tag":"not_registered"}])");
	}));
	AT_PORTABLE_TEST_ASSERT(context, configuration.Export() == original);
	AT_PORTABLE_TEST_ASSERT(context, manager.GetDeviceByTag("rverter") == originalParent.get());
	AT_PORTABLE_TEST_ASSERT(context, HasMyError([&] { configuration.Import(L"{"); }));
	AT_PORTABLE_TEST_ASSERT(context, configuration.Export() == original);
	AT_PORTABLE_TEST_ASSERT(context, manager.GetDeviceByTag("rverter") == originalParent.get());

	AT_PORTABLE_TEST_ASSERT(context, HasMyError([&] {
		configuration.Import(LR"([{"tag":"rverter"},{"tag":"configfail"}])");
	}));
	AT_PORTABLE_TEST_ASSERT(context, configuration.Export() == original);
	// A factory failure restores the configuration by recreating its devices.
	IATDevice *restoredParent = manager.GetDeviceByTag("rverter");
	IATDevice *restoredPipe = manager.GetDeviceByTag("pipeserial");
	AT_PORTABLE_TEST_ASSERT(context, restoredParent && restoredPipe);
	AT_PORTABLE_TEST_ASSERT(context, restoredPipe->GetParent() == restoredParent->AsInterface(IATDeviceParent::kTypeID));
	AT_PORTABLE_TEST_ASSERT(context, restoredPipe->GetParentBusIndex() == 0);
	return true;
}

bool ATTestAltirraDeviceConfigurationPreservesProtectedDevices(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	AddCatalog(machine);
	ATDeviceManager& manager = *machine.sim->GetDeviceManager();
	manager.AddDeviceDefinition(&gInternalConfigDef);
	manager.AddDeviceDefinition(&gHiddenConfigDef);
	vdrefptr<IATDevice> internal(manager.AddDevice(&gInternalConfigDef, ATPropertySet()));
	vdrefptr<IATDevice> hidden(manager.AddDevice(&gHiddenConfigDef, ATPropertySet()));
	AT_PORTABLE_TEST_ASSERT(context, internal && hidden);
	ATDeviceConfiguration configuration(manager);
	AT_PORTABLE_TEST_ASSERT(context, HasMyError([&] { configuration.Add("configinternal", ATPropertySet()); }));
	AT_PORTABLE_TEST_ASSERT(context, HasMyError([&] { configuration.Add("confighidden", ATPropertySet()); }));
	AT_PORTABLE_TEST_ASSERT(context, HasMyError([&] { configuration.Remove(*internal); }));
	AT_PORTABLE_TEST_ASSERT(context, HasMyError([&] { configuration.Remove(*hidden); }));

	configuration.Import(L"[]");
	AT_PORTABLE_TEST_ASSERT(context, manager.GetDeviceByTag("configinternal") == internal.get());
	AT_PORTABLE_TEST_ASSERT(context, manager.GetDeviceByTag("confighidden") == hidden.get());
	const VDStringW exported = configuration.Export();
	AT_PORTABLE_TEST_ASSERT(context, exported.find(L"configinternal") != VDStringW::npos);
	AT_PORTABLE_TEST_ASSERT(context, exported.find(L"confighidden") == VDStringW::npos);
	return true;
}

bool ATTestAltirraDeviceConfigurationAppendRollbackPreservesExistingTree(ATPortableTestContext& context) {
	ATSimulatorTest::Machine machine;
	AddCatalog(machine);
	ATDeviceManager& manager = *machine.sim->GetDeviceManager();
	manager.AddDeviceDefinition(&gFailingConfigDef);
	manager.AddDeviceDefinition(&gInternalConfigDef);
	vdrefptr<IATDevice> internal(manager.AddDevice(&gInternalConfigDef, ATPropertySet()));
	ATDeviceConfiguration configuration(manager);
	VDStringW pipeName;
	IATDevice *parent = AddSerialTree(configuration, pipeName);
	IATDevice *pipe = manager.GetDeviceByTag("pipeserial");
	ATPropertySet internalSettings;
	internalSettings.SetUint32("marker", 7);
	internal->SetSettings(internalSettings);
	const VDStringW original = configuration.Export();

	AT_PORTABLE_TEST_ASSERT(context, HasMyError([&] {
		configuration.Import(LR"([{"tag":"_configinternal","params":{"marker":9}},{"tag":"rverter"},{"tag":"configfail"}])", false);
	}));
	AT_PORTABLE_TEST_ASSERT(context, configuration.Export() == original);
	AT_PORTABLE_TEST_ASSERT(context, manager.GetDeviceByTag("rverter") == parent);
	AT_PORTABLE_TEST_ASSERT(context, manager.GetDeviceByTag("pipeserial") == pipe);
	uint32 rverterCount = 0;
	for (IATDevice *device : manager.GetDevices(false, false, false)) {
		ATDeviceInfo info {};
		device->GetDeviceInfo(info);
		if (info.mpDef && !strcmp(info.mpDef->mpTag, "rverter")) ++rverterCount;
	}
	AT_PORTABLE_TEST_ASSERT(context, rverterCount == 1);
	ATPropertySet restoredInternal;
	internal->GetSettings(restoredInternal);
	AT_PORTABLE_TEST_ASSERT(context, restoredInternal.GetUint32("marker", 0) == 7);
	return true;
}
