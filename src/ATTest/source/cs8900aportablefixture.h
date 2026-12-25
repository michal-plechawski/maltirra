// Test-only hosts around the complete CS8900A and production Ethernet bus.
#ifndef f_ATTEST_CS8900APORTABLEFIXTURE_H
#define f_ATTEST_CS8900APORTABLEFIXTURE_H
#include <cs8900a.h>
#include <vd2/system/vdstl_hashmap.h>
#include <at/atnetwork/ethernetbus.h>
#include <algorithm>
#include <cstring>
#include <map>
#include <vector>

namespace ATCS8900ATest {
struct Frame {
	ATEthernetAddr src {{0x02,0x10,0x20,0x30,0x40,0x50}};
	ATEthernetAddr dst {{0x02,0x60,0x70,0x80,0x90,0xa0}};
	std::vector<uint8> body;
	explicit Frame(size_t length=48,uint8 seed=0x5a) : body(length) { for(size_t i=0;i<length;++i) body[i]=uint8(seed+i); }
	ATEthernetPacket Packet() const { return {0,0,src,dst,body.data(),uint32(body.size())}; }
	std::vector<uint8> Bytes() const {
		std::vector<uint8> bytes(dst.mAddr,dst.mAddr+6); bytes.insert(bytes.end(),src.mAddr,src.mAddr+6);
		bytes.insert(bytes.end(),body.begin(),body.end()); bytes.resize(std::max<size_t>(60,bytes.size()),0); return bytes;
	}
	// Retain the original receive-page layout (also DS271F5, table 24).
	std::vector<uint8> ReceiveBytes() const { auto bytes=Bytes(); std::copy(src.mAddr,src.mAddr+6,bytes.begin()); std::copy(dst.mAddr,dst.mAddr+6,bytes.begin()+6); return bytes; }
};
struct Segment final : IATEthernetSegment {
	uint32 next=1,removed=0,source=0,clockIndex=0;
	std::map<uint32,IATEthernetEndpoint *> endpoints;
	std::vector<Frame> frames;
	uint32 AddEndpoint(IATEthernetEndpoint *p) override { const uint32 id=next++; endpoints[id]=p; return id; }
	void RemoveEndpoint(uint32 id) override { removed+=uint32(endpoints.erase(id)); }
	IATEthernetClock *GetClock(uint32) const override { return nullptr; }
	uint32 AddClock(IATEthernetClock *) override { return 0; }
	void RemoveClock(uint32) override {}
	void TransmitFrame(uint32 id,const ATEthernetPacket& p) override {
		source=id; clockIndex=p.mClockIndex; Frame f(0); f.src=p.mSrcAddr; f.dst=p.mDstAddr;
		f.body.assign(p.mpData,p.mpData+p.mLength); frames.push_back(std::move(f));
	}
};
struct Clock final : IATEthernetClock {
	struct Event { uint32 time; IATEthernetClockEventSink *sink; uint32 user; };
	uint32 now=0,next=1;
	std::map<uint32,Event> events;
	uint32 GetTimestamp(sint32 offset) override { return now+uint32(offset); }
	sint32 SubtractTimestamps(uint32 a,uint32 b) override { return sint32(a-b); }
	uint32 AddClockEvent(uint32 time,IATEthernetClockEventSink *sink,uint32 user) override { const uint32 id=next++; events[id]={time,sink,user}; return id; }
	void RemoveClockEvent(uint32 id) override { events.erase(id); }
	void Drain() { for(unsigned limit=0;!events.empty() && limit<1000;++limit) { auto i=events.begin(); const auto id=i->first; const auto e=i->second; events.erase(i); now=e.time; e.sink->OnClockEvent(id,e.user); } }
};
inline void Select(ATCS8900AEmulator& chip,uint16 page) { chip.WriteByte(0x0a,uint8(page)); chip.WriteByte(0x0b,uint8(page>>8)); }
inline uint8 Peek(ATCS8900AEmulator& chip,uint16 page) { Select(chip,page); return chip.DebugReadByte(0x0c); }
inline uint16 PeekWord(ATCS8900AEmulator& chip,uint16 page) { return uint16(Peek(chip,page) | uint16(Peek(chip,page+1))<<8); }
inline void Write(ATCS8900AEmulator& chip,uint16 page,uint8 value) { Select(chip,page); chip.WriteByte(0x0c,value); }
inline void MAC(ATCS8900AEmulator& chip,const ATEthernetAddr& addr) { for(unsigned i=0;i<6;++i) Write(chip,uint16(0x158+i),addr.mAddr[i]); }
inline bool Pending(ATCS8900AEmulator& chip) { return (Peek(chip,0x125)&1)!=0; }
inline uint16 HeaderWord(ATCS8900AEmulator& chip) { const uint8 hi=chip.ReadByte(1); return uint16(chip.ReadByte(0) | uint16(hi)<<8); }
inline std::vector<uint8> ReadFrame(ATCS8900AEmulator& chip,uint16 *status=nullptr) {
	const uint16 st=HeaderWord(chip),length=HeaderWord(chip); if(status) *status=st;
	if(length>0x5fc) return {};
	std::vector<uint8> bytes;
	for(unsigned i=0;i<length;i+=2) { bytes.push_back(chip.ReadByte(0)); const uint8 hi=chip.ReadByte(1); if(i+1<length) bytes.push_back(hi); }
	return bytes;
}
inline void Send(ATCS8900AEmulator& chip,const std::vector<uint8>& bytes) {
	chip.WriteByte(4,0); chip.WriteByte(5,0); chip.WriteByte(6,uint8(bytes.size())); chip.WriteByte(7,uint8(bytes.size()>>8));
	for(size_t i=0;i<bytes.size();++i) chip.WriteByte(uint8(i&3),bytes[i]);
}
struct Fixture {
	Segment segment;
	ATCS8900AEmulator chip;
	Fixture() { chip.Init(&segment,7); }
	~Fixture() { chip.Shutdown(); }
	void Receive(const Frame& f) { const auto p=f.Packet(); chip.ReceiveFrame(p,kATEthernetFrameDecodedType_None,nullptr); }
};
}
#endif
