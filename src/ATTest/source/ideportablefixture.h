// Real IDE task file and PIO data latches, backed by a production VHD image.
#ifndef f_ATTEST_IDEPORTABLEFIXTURE_H
#define f_ATTEST_IDEPORTABLEFIXTURE_H
#include <chrono>
#include <vd2/system/binary.h>
#include <vd2/system/zip.h>
#include <at/atcore/deviceindicators.h>
#include <at/atcore/scheduler.h>
#include <ide.h>
#include <idevhdimage.h>
#include "devicemanagerportablefixture.h"
#include "hostdeviceportablefixture.h"
namespace IDEPortable {
using Bytes=std::vector<uint8>;
constexpr uint8 kBusy=0x80,kReady=0x40,kDRQ=8,kError=1;
struct Indicators final : IATDeviceIndicatorManager {
	void SetStatusFlags(uint32) override {}
	void ResetStatusFlags(uint32,uint32) override {}
	void PulseStatusFlags(uint32) override {}
	void SetStatusCounter(uint32,uint32) override {}
	void SetDiskLEDState(uint32,sint32) override {}
	void SetDiskMotorActivity(uint32,bool) override {}
	void SetDiskErrorState(uint32,bool) override {}
	void SetHActivity(bool) override {}
	void SetIDEActivity(bool write,uint32 lba) override { activity.emplace_back(write,lba); }
	void SetPCLinkActivity(bool) override {}
	void SetFlashWriteActivity() override {}
	void SetCartridgeActivity(sint32,sint32) override {}
	void SetCassetteIndicatorVisible(bool) override {}
	void SetCassettePosition(float,float,bool,bool) override {}
	void SetRecordingPosition() override {}
	void SetRecordingPositionPaused() override {}
	void SetRecordingPosition(float,sint64,bool) override {}
	void SetModemConnection(const char *) override {}
	void SetStatusMessage(const wchar_t *) override {}
	uint32 AllocateErrorSourceId() override { return 1; }
	void ClearErrors(uint32) override {}
	void ReportError(uint32,const wchar_t *) override {}
	std::vector<std::pair<bool,uint32>> activity;
};
// Host endpoint adapter: actual disk IO, with observable calls and injectable failures.
struct Disk final : vdrefcounted<IATBlockDevice> {
	void *AsInterface(uint32 iid) override { return iid==IATBlockDevice::kTypeID?static_cast<IATBlockDevice *>(this):nullptr; }
	bool IsReadOnly() const override { return image->IsReadOnly(); }
	uint32 GetSectorCount() const override { return logicalSectors?logicalSectors:image->GetSectorCount(); }
	ATBlockDeviceGeometry GetGeometry() const override {
		auto g=image->GetGeometry(); g.mbSolidState=fast;
		if(reportGeometry) { g.mHeads=image->GetVHDHeads(); g.mSectorsPerTrack=image->GetVHDSectorsPerTrack(); if(g.mHeads && g.mSectorsPerTrack) g.mCylinders=image->GetSectorCount()/(g.mHeads*g.mSectorsPerTrack); }
		return g;
	}
	uint32 GetSerialNumber() const override { return 1234567890; }
	void Flush() override { ++flushes; if(failFlush) throw MyError("Injected host flush failure"); image->Flush(); }
	void ReadSectors(void *p,uint32 lba,uint32 n) override { ++reads; if(failRead) throw MyError("Injected host read failure"); image->ReadSectors(p,lba,n); }
	void WriteSectors(const void *p,uint32 lba,uint32 n) override { ++writes; if(failWrite) throw MyError("Injected host write failure"); image->WriteSectors(p,lba,n); }
	vdrefptr<ATIDEVHDImage> image {new ATIDEVHDImage};
	unsigned reads=0,writes=0,flushes=0; uint32 logicalSectors=0;
	bool failRead=false,failWrite=false,failFlush=false,fast=true,reportGeometry=true;
};
struct Config { uint32 sectors=1024,logicalSectors=0; bool readOnly=false,fast=true,single=true,slave=false,indicators=true; };
struct Machine {
	explicit Machine(const Config& c=Config{}) : config(c) {
		scheduler.SetRate(VDFraction(17897725,10));
		const auto path=files.File(L"IDE.vhd"); disk->image->InitNew(path.c_str(),4,8,c.sectors,false,nullptr);
		Bytes bytes(c.sectors*512); for(size_t i=0;i<bytes.size();++i) bytes[i]=Pattern(i);
		disk->image->WriteSectors(bytes.data(),0,c.sectors); disk->image->Flush(); disk->image->Shutdown();
		disk->image->Init(path.c_str(),!c.readOnly,c.fast); disk->fast=c.fast; disk->logicalSectors=c.logicalSectors;
		ide.Init(&scheduler,c.indicators?&indicators:nullptr,c.single,c.slave); ide.OpenImage(disk);
	}
	~Machine() { ide.Shutdown(); }
	static uint8 Pattern(size_t i) { return uint8(0x37+i*13+i/512); }
	void Advance(uint32 n) { while(n--) ATSCHEDULER_ADVANCE(&scheduler); }
	uint8 Status() { return ide.ReadByte(7); }
	uint8 Wait(uint32 max=200001) { while(max--) { const auto s=Status(); if(!(s&kBusy)) return s; Advance(1); } return Status(); }
	void LBA(uint32 lba,uint8 count=1) { ide.WriteByte(6,uint8(0xE0|(config.slave?0x10:0)|((lba>>24)&15))); ide.WriteByte(2,count); ide.WriteByte(3,uint8(lba)); ide.WriteByte(4,uint8(lba>>8)); ide.WriteByte(5,uint8(lba>>16)); }
	uint8 Command(uint8 cmd) { ide.WriteByte(7,cmd); return Wait(); }
	uint8 Feature(uint8 feature,uint8 mode=0) { ide.WriteByte(1,feature); ide.WriteByte(2,mode); return Command(0xEF); }
	Bytes Data(size_t n,bool eight=false) { Bytes result; result.reserve(n); while(result.size()<n) { auto word=ide.ReadDataLatch(true); result.push_back(uint8(word)); if(!eight && result.size()<n) result.push_back(uint8(word>>8)); } return result; }
	void Data(const Bytes& data,bool eight=false) { for(size_t i=0;i<data.size();i+=eight?1:2) ide.WriteDataLatch(data[i],eight||i+1==data.size()?0xFF:data[i+1]); }
	Bytes Identify() { if(!(Command(0xEC)&kDRQ)) return {}; return Data(512); }
	Bytes Stored(uint32 lba,unsigned count=1) { Bytes result(count*512); disk->image->ReadSectors(result.data(),lba,count); return result; }
	vdrefptr<IATObjectState> Save(const vdfunction<void(std::string&)>& mutate={}) {
		auto state=ide.SaveState(); VDMemoryBufferStream stream;
		std::unique_ptr<IVDZipArchiveWriter> zip(VDCreateZipArchiveWriter(stream));
		std::unique_ptr<IATSaveStateSerializer> w(ATCreateSaveStateSerializer(L"state.json")); w->Serialize(*zip,*state); zip->Finalize(); zip.reset(); stream.Seek(0);
		VDZipArchive archive; archive.Init(&stream); VDMemoryBufferStream edited;
		if(mutate) {
			std::unique_ptr<IVDZipArchiveWriter> replacement(VDCreateZipArchiveWriter(edited));
			for(sint32 i=0;i<archive.GetFileCount();++i) {
				const auto& info=archive.GetFileInfo(i); Bytes bytes(info.mUncompressedSize);
				std::unique_ptr<IVDInflateStream> input(archive.OpenDecodedStream(i)); input->Read(bytes.data(),uint32(bytes.size())); input.reset();
				if(info.mDecodedFileName==L"state.json") { std::string json(bytes.begin(),bytes.end()); mutate(json); bytes.assign(json.begin(),json.end()); }
				auto& output=replacement->BeginFile(info.mDecodedFileName.c_str()); output.Write(bytes.data(),uint32(bytes.size())); replacement->EndFile();
			}
			replacement->Finalize(); replacement.reset(); edited.Seek(0); archive.Init(&edited);
		}
		std::unique_ptr<IATSaveStateDeserializer> r(ATCreateSaveStateDeserializer(L"state.json"));
		vdrefptr<IATSerializable> result; r->Deserialize(archive,~result); return vdrefptr<IATObjectState>(static_cast<IATObjectState *>(result.get()));
	}
	static void Pump(unsigned ms) { const auto end=std::chrono::steady_clock::now()+std::chrono::milliseconds(ms); do { ATPortableTestPumpMessages(); VDThreadSleep(2); } while(std::chrono::steady_clock::now()<end); }
	Config config; DeviceManagerPortable::Registry registry; HostDevicePortable::Sandbox files;
	ATScheduler scheduler; Indicators indicators; vdrefptr<Disk> disk {new Disk}; ATIDEEmulator ide;
};
inline uint16 Word(const Bytes& b,unsigned index) { return b.size()>=2*index+2?VDReadUnalignedLEU16(b.data()+2*index):0; }
inline uint32 DWord(const Bytes& b,unsigned index) { return b.size()>=2*index+4?VDReadUnalignedLEU32(b.data()+2*index):0; }
inline Bytes Pattern(uint32 lba,unsigned n=1) { Bytes b(n*512); for(size_t i=0;i<b.size();++i) b[i]=Machine::Pattern(lba*size_t(512)+i); return b; }
inline Bytes Output(unsigned n=1) { Bytes b(n*512); for(size_t i=0;i<b.size();++i) b[i]=uint8(i*17+i/512+0xA6); return b; }
}
#endif
