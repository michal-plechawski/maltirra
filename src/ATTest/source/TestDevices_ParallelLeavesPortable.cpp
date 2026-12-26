#include <at/attest/portabletest.h>
#include <vd2/system/vdtypes.h>
#include <vd2/system/function.h>
#include <at/atcore/deviceimpl.h>
#include <at/atcore/deviceparent.h>
#include <at/atcore/deviceprinter.h>
#include <at/atcore/deviceserial.h>
#include <at/atcore/propertyset.h>
#include <devicemanager.h>
#include <at/atdevices/parfilewriter.h>
#include "hostdeviceportablefixture.h"

extern const ATDeviceDefinition g_ATDeviceDefParallelToSerial;
extern const ATDeviceDefinition g_ATDeviceDefFileWriter;

namespace {
using HostDevicePortable::Bytes;
struct ParallelLeavesMachine {
	ParallelLeavesMachine() {
		manager.Init();
		manager.AddDeviceDefinition(&g_ATDeviceDefParallelToSerial);
		manager.AddDeviceDefinition(&g_ATDeviceDefFileWriter);
	}
	ATPropertySet WriterSettings(const wchar_t *path, bool text = false) {
		ATPropertySet p;
		p.SetString("path", path);
		p.SetBool("text_mode", text);
		return p;
	}
	IATDeviceBus *Bus(IATDevice *device) {
		auto *parent = static_cast<IATDeviceParent *>(device->AsInterface(IATDeviceParent::kTypeID));
		return parent ? parent->GetDeviceBus(0) : nullptr;
	}
	HostDevicePortable::Sandbox files;
	ATDeviceManager manager;
};
}

bool ATTestAltirraParFileWriterBinaryAppendAndSettings(ATPortableTestContext& context) {
	ParallelLeavesMachine f;
	const auto path = f.files.File(L"output.bin");
	auto *device = f.manager.AddDevice("parfilewriter", f.WriterSettings(path.c_str()));
	auto *writer = static_cast<ATDeviceFileWriter *>(device);
	AT_PORTABLE_TEST_ASSERT(context, writer != nullptr);
	ATPropertySet settings;
	writer->GetSettings(settings);
	AT_PORTABLE_TEST_ASSERT(context, std::wstring(settings.GetString("path", L"")) == path.c_str() && !settings.GetBool("text_mode"));
	Bytes data(300);
	for (size_t i = 0; i < data.size(); ++i)
		data[i] = uint8(i * 19 + 7);
	writer->WriteRaw(data.data(), data.size());
	AT_PORTABLE_TEST_ASSERT(context, f.files.Read(L"output.bin") == data);
	writer->ColdReset();
	const Bytes tail {0xA6, 0x00, 0x9B};
	writer->WriteRaw(tail.data(), tail.size());
	Bytes expected = data;
	expected.insert(expected.end(), tail.begin(), tail.end());
	AT_PORTABLE_TEST_ASSERT(context, f.files.Read(L"output.bin") == expected);
	return true;
}

bool ATTestAltirraParFileWriterTextTranslation(ATPortableTestContext& context) {
	ParallelLeavesMachine f;
	const auto path = f.files.File(L"translated.txt");
	auto *writer = static_cast<ATDeviceFileWriter *>(f.manager.AddDevice("parfilewriter", f.WriterSettings(path.c_str(), true)));
	AT_PORTABLE_TEST_ASSERT(context, writer != nullptr && writer->WantUnicode() == false);
	const Bytes first {'A', '\r'};
	const Bytes second {'\n', 'B', '\n', 'C', 0x9B, 'D'};
	writer->WriteRaw(first.data(), first.size());
	writer->WriteRaw(second.data(), second.size());
	AT_PORTABLE_TEST_ASSERT(context, f.files.Read(L"translated.txt") == (Bytes{'A','\r','\n','B','\r','\n','C','\r','\n','D'}));
	return true;
}

bool ATTestAltirraParFileWriterSerialAndErrorRecovery(ATPortableTestContext& context) {
	ParallelLeavesMachine f;
	const auto badPath = f.files.File(L"absent-dir/output.bin");
	ATPropertySet badSettings = f.WriterSettings(badPath.c_str());
	auto *device = f.manager.AddDevice("parfilewriter", badSettings);
	auto *writer = static_cast<ATDeviceFileWriter *>(device);
	VDStringW error;
	AT_PORTABLE_TEST_ASSERT(context, writer && writer->GetErrorStatus(0, error) && !writer->GetErrorStatus(1, error));
	const auto validPath = f.files.File(L"serial.bin");
	AT_PORTABLE_TEST_ASSERT(context, writer->SetSettings(f.WriterSettings(validPath.c_str())) && !writer->GetErrorStatus(0, error));
	auto *serial = static_cast<IATDeviceSerial *>(writer->AsInterface(IATDeviceSerial::kTypeID));
	AT_PORTABLE_TEST_ASSERT(context, serial != nullptr);
	serial->Write(19200, 0x31);
	serial->Write(0, 0xA6);
	uint32 rate = 123;
	uint8 byte = 0xFF;
	bool framing = true;
	AT_PORTABLE_TEST_ASSERT(context, !serial->Read(rate, byte) && !serial->Read(9600, byte, framing));
	serial->FlushBuffers();
	AT_PORTABLE_TEST_ASSERT(context, f.files.Read(L"serial.bin") == (Bytes{0x31, 0xA6}));
	return true;
}

bool ATTestAltirraParallelToSerialUsesAttachedWriter(ATPortableTestContext& context) {
	ParallelLeavesMachine f;
	auto *adapter = f.manager.AddDevice("par2ser", {});
	const auto path = f.files.File(L"adapter.bin");
	auto *writer = f.manager.AddDevice("parfilewriter", f.WriterSettings(path.c_str()), true);
	auto *bus = f.Bus(adapter);
	AT_PORTABLE_TEST_ASSERT(context, bus && std::string(bus->GetBusTag()) == "serial" && std::string(bus->GetSupportedType(0)) == "serial" && !bus->GetSupportedType(1));
	AT_PORTABLE_TEST_ASSERT(context, !f.Bus(writer));
	bus->AddChildDevice(writer);
	AT_PORTABLE_TEST_ASSERT(context, writer->GetParent() == static_cast<IATDeviceParent *>(adapter->AsInterface(IATDeviceParent::kTypeID)) && writer->GetParentBusIndex() == 0);
	auto *printer = static_cast<IATPrinterOutput *>(adapter->AsInterface(IATPrinterOutput::kTypeID));
	const Bytes payload {0x00, 0x41, 0x9B, 0xFF};
	printer->WriteRaw(payload.data(), payload.size());
	AT_PORTABLE_TEST_ASSERT(context, f.files.Read(L"adapter.bin") == payload);
	bus->RemoveChildDevice(writer);
	printer->WriteRaw(payload.data(), payload.size());
	AT_PORTABLE_TEST_ASSERT(context, !writer->GetParent() && f.files.Read(L"adapter.bin") == payload);
	return true;
}

bool ATTestAltirraParFileWriterTextSessionBoundaries(ATPortableTestContext& context) {
	ParallelLeavesMachine f; const auto first=f.files.File(L"first.txt"),second=f.files.File(L"second.txt");
	auto *writer=static_cast<ATDeviceFileWriter *>(f.manager.AddDevice("parfilewriter",f.WriterSettings(first.c_str(),true)));
	const Bytes initial {'A','\r'},lf {'\n'},cr {'\r'}; writer->WriteRaw(initial.data(),initial.size());
	AT_PORTABLE_TEST_ASSERT(context,writer->SetSettings(f.WriterSettings(second.c_str(),true)));
	writer->WriteRaw(lf.data(),lf.size());
	AT_PORTABLE_TEST_ASSERT(context,f.files.Read(L"first.txt")==Bytes({'A','\r','\n'}) && f.files.Read(L"second.txt")==Bytes({'\r','\n'}));
	writer->WriteRaw(cr.data(),cr.size()); writer->Shutdown(); writer->Init(); writer->WriteRaw(lf.data(),lf.size());
	AT_PORTABLE_TEST_ASSERT(context,f.files.Read(L"second.txt")==Bytes({'\r','\n','\r','\n','\r','\n'}));
	return true;
}

bool ATTestAltirraParFileWriterTextModeBoundaries(ATPortableTestContext& context) {
	ParallelLeavesMachine f; const auto path=f.files.File(L"mode.txt");
	auto *writer=static_cast<ATDeviceFileWriter *>(f.manager.AddDevice("parfilewriter",f.WriterSettings(path.c_str(),true)));
	const Bytes initial {'A','\r'},raw {'X'},lf {'\n'},cr {'\r'}; writer->WriteRaw(initial.data(),initial.size());
	AT_PORTABLE_TEST_ASSERT(context,writer->SetSettings(f.WriterSettings(path.c_str(),false))); writer->WriteRaw(raw.data(),raw.size());
	AT_PORTABLE_TEST_ASSERT(context,writer->SetSettings(f.WriterSettings(path.c_str(),true))); writer->WriteRaw(lf.data(),lf.size());
	AT_PORTABLE_TEST_ASSERT(context,f.files.Read(L"mode.txt")==Bytes({'A','\r','\n','X','\r','\n'}));
	// A cold reset keeps the same open stream, so a CR/LF split still coalesces.
	writer->WriteRaw(cr.data(),cr.size()); writer->ColdReset(); writer->WriteRaw(lf.data(),lf.size());
	AT_PORTABLE_TEST_ASSERT(context,f.files.Read(L"mode.txt")==Bytes({'A','\r','\n','X','\r','\n','\r','\n'}));
	return true;
}
