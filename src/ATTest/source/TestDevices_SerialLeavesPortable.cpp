#include <at/attest/portabletest.h>
#include <vd2/system/vdtypes.h>
#include <at/atcore/asyncdispatcherimpl.h>
#include <at/atcore/deviceimpl.h>
#include <at/atcore/deviceparent.h>
#include <at/atcore/deviceserial.h>
#include <at/atcore/propertyset.h>
#include <devicemanager.h>
#include <string>
#include "simulatorportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefLoopback;
extern const ATDeviceDefinition g_ATDeviceDefSerialSplitter;

namespace {
struct SerialLeavesMachine {
	SerialLeavesMachine() {
		manager.Init();
		manager.RegisterService<IATAsyncDispatcher>(&dispatcher);
		manager.AddDeviceDefinition(&g_ATDeviceDefLoopback);
		manager.AddDeviceDefinition(&g_ATDeviceDefSerialSplitter);
	}
	IATDeviceSerial *Serial(IATDevice *device) {
		return static_cast<IATDeviceSerial *>(device->AsInterface(IATDeviceSerial::kTypeID));
	}
	IATDeviceBus *Bus(IATDevice *device, uint32 index) {
		auto *parent = static_cast<IATDeviceParent *>(device->AsInterface(IATDeviceParent::kTypeID));
		return parent ? parent->GetDeviceBus(index) : nullptr;
	}
	ATAsyncDispatcher dispatcher;
	ATDeviceManager manager;
};
}

bool ATTestAltirraSerialLeavesDefinitionsAndIdleStatus(ATPortableTestContext& context) {
	SerialLeavesMachine f;
	auto *loopback = f.manager.AddDevice("loopback", {});
	auto *splitter = f.manager.AddDevice("serialsplitter", {});
	ATDeviceInfo loopInfo {}, splitInfo {};
	loopback->GetDeviceInfo(loopInfo);
	splitter->GetDeviceInfo(splitInfo);
	ATPropertySet loopSettings, splitSettings;
	loopback->GetSettings(loopSettings);
	splitter->GetSettings(splitSettings);
	auto *loopSerial = f.Serial(loopback);
	auto *splitSerial = f.Serial(splitter);
	auto loopStatus = loopSerial->GetStatus();
	auto splitStatus = splitSerial->GetStatus();
	AT_PORTABLE_TEST_ASSERT(context, loopInfo.mpDef == &g_ATDeviceDefLoopback && splitInfo.mpDef == &g_ATDeviceDefSerialSplitter);
	AT_PORTABLE_TEST_ASSERT(context, !loopSettings.GetString("mapping") && !splitSettings.GetString("mapping"));
	AT_PORTABLE_TEST_ASSERT(context, !loopStatus.mbCarrierDetect && !loopStatus.mbClearToSend && !loopStatus.mbDataSetReady && !loopStatus.mbHighSpeed && !loopStatus.mbRinging);
	AT_PORTABLE_TEST_ASSERT(context, !splitStatus.mbCarrierDetect && !splitStatus.mbClearToSend && !splitStatus.mbDataSetReady && !splitStatus.mbHighSpeed && !splitStatus.mbRinging);
	return true;
}

bool ATTestAltirraLoopbackDeferredLatestByte(ATPortableTestContext& context) {
	SerialLeavesMachine f;
	auto *device = f.manager.AddDevice("loopback", {});
	auto *serial = f.Serial(device);
	AT_PORTABLE_TEST_ASSERT(context, serial != nullptr);
	uint32 callbacks = 0;
	serial->SetOnReadReady([&] { ++callbacks; });
	serial->Write(9600, 0x31);
	serial->Write(19200, 0xA6);
	AT_PORTABLE_TEST_ASSERT(context, callbacks == 0);
	f.dispatcher.RunCallbacks();
	uint32 rate = 0;
	uint8 byte = 0;
	AT_PORTABLE_TEST_ASSERT(context, callbacks == 1 && serial->Read(rate, byte) && rate == 19200 && byte == 0xA6);
	AT_PORTABLE_TEST_ASSERT(context, !serial->Read(rate, byte));
	return true;
}

bool ATTestAltirraLoopbackFramingFlushAndShutdown(ATPortableTestContext& context) {
	SerialLeavesMachine f;
	auto *device = f.manager.AddDevice("loopback", {});
	auto *serial = f.Serial(device);
	uint32 callbacks = 0;
	serial->SetOnReadReady([&] { ++callbacks; });
	serial->Write(19200, 0x42);
	uint8 byte = 0;
	bool framingError = false;
	AT_PORTABLE_TEST_ASSERT(context, serial->Read(9600, byte, framingError) && byte == 'U' && framingError);
	serial->Write(9600, 0x55);
	serial->FlushBuffers();
	f.dispatcher.RunCallbacks();
	uint32 rate = 0;
	AT_PORTABLE_TEST_ASSERT(context, callbacks == 1 && !serial->Read(rate, byte));
	serial->Write(9600, 0x77);
	device->ColdReset();
	f.dispatcher.RunCallbacks();
	AT_PORTABLE_TEST_ASSERT(context, callbacks == 2 && !serial->Read(rate, byte));
	serial->Write(9600, 0x66);
	device->Shutdown();
	f.dispatcher.RunCallbacks();
	AT_PORTABLE_TEST_ASSERT(context, callbacks == 2);
	device->Init(); device->ColdReset(); serial->Write(9600,0x88); f.dispatcher.RunCallbacks();
	AT_PORTABLE_TEST_ASSERT(context,callbacks==3 && serial->Read(rate,byte) && rate==9600 && byte==0x88);
	return true;
}

bool ATTestAltirraSerialSplitterRoutesAndDrains(ATPortableTestContext& context) {
	SerialLeavesMachine f;
	auto *splitter = f.manager.AddDevice("serialsplitter", {});
	auto *inDevice = f.manager.AddDevice("loopback", {}, true);
	auto *outDevice = f.manager.AddDevice("loopback", {}, true);
	auto *input = f.Serial(inDevice);
	auto *output = f.Serial(outDevice);
	auto *split = f.Serial(splitter);
	auto *inBus = f.Bus(splitter, 0);
	auto *outBus = f.Bus(splitter, 1);
	AT_PORTABLE_TEST_ASSERT(context, split && inBus && outBus && !f.Bus(splitter, 2));
	AT_PORTABLE_TEST_ASSERT(context, std::string(inBus->GetBusTag()) == "serial_in" && std::string(outBus->GetBusTag()) == "serial_out");
	AT_PORTABLE_TEST_ASSERT(context, std::string(inBus->GetSupportedType(0)) == "serial" && !inBus->GetSupportedType(1));
	uint32 ready = 0;
	split->SetOnReadReady([&] { ++ready; });
	inBus->AddChildDevice(inDevice);
	outBus->AddChildDevice(outDevice);
	AT_PORTABLE_TEST_ASSERT(context, inDevice->GetParentBusIndex() == 0 && outDevice->GetParentBusIndex() == 1 && ready == 1);
	input->Write(1200, 0xA6);
	f.dispatcher.RunCallbacks();
	uint32 rate = 0;
	uint8 byte = 0;
	AT_PORTABLE_TEST_ASSERT(context, ready == 2 && split->Read(rate, byte) && rate == 1200 && byte == 0xA6);
	split->Write(2400, 0x5C);
	AT_PORTABLE_TEST_ASSERT(context,output->Read(rate,byte) && rate==2400 && byte==0x5C);
	split->Write(2400,0x6D);
	f.dispatcher.RunCallbacks();
	AT_PORTABLE_TEST_ASSERT(context, !output->Read(rate, byte));
	return true;
}

bool ATTestAltirraLoopbackFramingThresholds(ATPortableTestContext& context) {
	SerialLeavesMachine f; auto *serial=f.Serial(f.manager.AddDevice("loopback",{}));
	for(uint32 receive:{0U,9500U,10500U,9499U,10501U}) {
		serial->Write(10000,0xA6); uint8 byte=0; bool framing=false;
		AT_PORTABLE_TEST_ASSERT(context,serial->Read(receive,byte,framing));
		const bool expected=receive==9499 || receive==10501;
		AT_PORTABLE_TEST_ASSERT(context,framing==expected && byte==(expected ? uint8('U') : uint8(0xA6)));
	}
	serial->Write(0,0x5A); uint8 byte=0; bool framing=true;
	AT_PORTABLE_TEST_ASSERT(context,serial->Read(19200,byte,framing) && byte==0x5A && !framing);
	return true;
}

bool ATTestAltirraSerialLeavesFullMachine(ATPortableTestContext& context) {
	auto machine=std::make_unique<ATSimulatorTest::Machine>(); AT_PORTABLE_TEST_ASSERT(context,machine->BootReady());
	auto& manager=*machine->sim->GetDeviceManager();
	auto *splitter=manager.AddDevice(&g_ATDeviceDefSerialSplitter,{});
	auto *inDevice=manager.AddDevice(&g_ATDeviceDefLoopback,{},true);
	auto *outDevice=manager.AddDevice(&g_ATDeviceDefLoopback,{},true);
	auto *split=static_cast<IATDeviceSerial *>(splitter->AsInterface(IATDeviceSerial::kTypeID));
	auto *input=static_cast<IATDeviceSerial *>(inDevice->AsInterface(IATDeviceSerial::kTypeID));
	auto *output=static_cast<IATDeviceSerial *>(outDevice->AsInterface(IATDeviceSerial::kTypeID));
	auto *parent=static_cast<IATDeviceParent *>(splitter->AsInterface(IATDeviceParent::kTypeID));
	parent->GetDeviceBus(0)->AddChildDevice(inDevice); parent->GetDeviceBus(1)->AddChildDevice(outDevice);
	unsigned ready=0; split->SetOnReadReady([&] { ++ready; });
	input->Write(9600,0xA5); AT_PORTABLE_TEST_ASSERT(context,ready==0 && machine->Frames(1) && ready==1);
	uint32 rate=0; uint8 byte=0;
	AT_PORTABLE_TEST_ASSERT(context,split->Read(rate,byte) && rate==9600 && byte==0xA5);
	split->Write(19200,0x3C); AT_PORTABLE_TEST_ASSERT(context,output->Read(rate,byte) && rate==19200 && byte==0x3C);
	split->Write(19200,0x4D); AT_PORTABLE_TEST_ASSERT(context,machine->Frames(1) && !output->Read(rate,byte));
	input->Write(9600,0xA7); manager.RemoveDevice(splitter);
	AT_PORTABLE_TEST_ASSERT(context,machine->Frames(1) && ready==1 && !inDevice->GetParent() && !outDevice->GetParent());
	AT_PORTABLE_TEST_ASSERT(context,input->Read(rate,byte) && byte==0xA7);
	output->Write(19200,0x84); AT_PORTABLE_TEST_ASSERT(context,machine->Frames(1) && output->Read(rate,byte) && byte==0x84);
	return true;
}

bool ATTestAltirraSerialSplitterDetachFlushAndSettings(ATPortableTestContext& context) {
	SerialLeavesMachine f;
	auto *splitter = f.manager.AddDevice("serialsplitter", {});
	auto *child = f.manager.AddDevice("loopback", {}, true);
	auto *split = f.Serial(splitter);
	auto *childSerial = f.Serial(child);
	auto *bus = f.Bus(splitter, 0);
	AT_PORTABLE_TEST_ASSERT(context, split && bus);
	ATPropertySet settings;
	AT_PORTABLE_TEST_ASSERT(context, splitter->SetSettings(settings));
	bus->AddChildDevice(child);
	uint32 ready = 0;
	split->SetOnReadReady([&] { ++ready; });
	childSerial->Write(9600, 0x21);
	uint32 rate = 0;
	uint8 byte = 0;
	AT_PORTABLE_TEST_ASSERT(context, split->Read(rate, byte) && byte == 0x21);
	childSerial->Write(9600, 0x22);
	split->FlushBuffers();
	AT_PORTABLE_TEST_ASSERT(context, !split->Read(rate, byte));
	bus->RemoveChildDevice(child);
	const uint32 detachedReady = ready;
	childSerial->Write(9600, 0x23);
	f.dispatcher.RunCallbacks();
	AT_PORTABLE_TEST_ASSERT(context, !child->GetParent() && !split->Read(rate, byte) && ready == detachedReady);
	return true;
}
