// Portable CS8900A bus/register and complete Ethernet delivery contracts.
#include <at/attest/portabletest.h>
#include "cs8900aportablefixture.h"
using namespace ATCS8900ATest;

bool ATTestAltirraCS8900ALifecycle(ATPortableTestContext& context) {
	Segment a,b;
	{ ATCS8900AEmulator chip; chip.Init(&a,1); AT_PORTABLE_TEST_ASSERT(context,a.endpoints.size()==1);
		chip.Init(&b,2); AT_PORTABLE_TEST_ASSERT(context,a.endpoints.empty() && b.endpoints.size()==1);
		chip.Shutdown(); chip.Shutdown(); AT_PORTABLE_TEST_ASSERT(context,b.endpoints.empty() && b.removed==1);
		chip.Init(&a,3);
	}
	AT_PORTABLE_TEST_ASSERT(context,a.endpoints.empty() && a.removed==2);
	return true;
}
bool ATTestAltirraCS8900AProduct(ATPortableTestContext& context) {
	Fixture f;
	AT_PORTABLE_TEST_ASSERT(context,PeekWord(f.chip,0)==0x630e && PeekWord(f.chip,2)==0x0a00);
	Write(f.chip,0,0xff); Write(f.chip,1,0);
	AT_PORTABLE_TEST_ASSERT(context,PeekWord(f.chip,0)==0x630e && PeekWord(f.chip,0x20)==0x300);
	for(uint8 a=4;a<10;++a) AT_PORTABLE_TEST_ASSERT(context,f.chip.DebugReadByte(a)==0);
	return true;
}
bool ATTestAltirraCS8900AResetRegisters(ATPortableTestContext& context) {
	Fixture f;
	AT_PORTABLE_TEST_ASSERT(context,PeekWord(f.chip,0x112)==0x13 && PeekWord(f.chip,0x114)==0x15 && PeekWord(f.chip,0x116)==0x17);
	AT_PORTABLE_TEST_ASSERT(context,PeekWord(f.chip,0x124)==4 && PeekWord(f.chip,0x128)==8 && PeekWord(f.chip,0x12c)==12 && PeekWord(f.chip,0x130)==0x10 && PeekWord(f.chip,0x132)==0x12);
	return true;
}
bool ATTestAltirraCS8900APageRegisters(ATPortableTestContext& context) {
	Fixture f; Frame p; MAC(f.chip,p.dst);
	for(unsigned i=0;i<6;++i) AT_PORTABLE_TEST_ASSERT(context,Peek(f.chip,uint16(0x158+i))==p.dst.mAddr[i]);
	Write(f.chip,0x104,0xff); Write(f.chip,0x105,0x91); Write(f.chip,0x108,0xff);
	AT_PORTABLE_TEST_ASSERT(context,PeekWord(f.chip,0x104)==0x91c5 && Peek(f.chip,0x108)==9);
	Write(f.chip,0x22,3); AT_PORTABLE_TEST_ASSERT(context,Peek(f.chip,0x22)==3);
	f.chip.WarmReset(); AT_PORTABLE_TEST_ASSERT(context,Peek(f.chip,0x105)==0x91);
	f.chip.ColdReset(); AT_PORTABLE_TEST_ASSERT(context,Peek(f.chip,0x105)==0 && Peek(f.chip,0x158)==0 && Peek(f.chip,0x22)==4);
	return true;
}
bool ATTestAltirraCS8900APointer(ATPortableTestContext& context) {
	Fixture f; Select(f.chip,0x8158);
	AT_PORTABLE_TEST_ASSERT(context,f.chip.DebugReadByte(0x0a)==0x58 && f.chip.DebugReadByte(0x0b)==0xe1 && f.chip.ReadByte(0x0b)==0xe1);
	AT_PORTABLE_TEST_ASSERT(context,f.chip.DebugReadByte(0x0c)==0 && f.chip.DebugReadByte(0x0a)==0x58);
	Select(f.chip,0x1158); f.chip.WriteByte(0x1e,0x75); AT_PORTABLE_TEST_ASSERT(context,Peek(f.chip,0x158)==0x75);
	return true;
}
bool ATTestAltirraCS8900AAutoIncrement(ATPortableTestContext& context) {
	Fixture f; Write(f.chip,0x150,0x11); Write(f.chip,0x151,0x22); Write(f.chip,0x152,0x33); Write(f.chip,0x153,0x44);
	Select(f.chip,0x8150);
	AT_PORTABLE_TEST_ASSERT(context,f.chip.ReadByte(0x0d)==0x22 && f.chip.ReadByte(0x0c)==0x11 && f.chip.ReadByte(0x0a)==0x52);
	AT_PORTABLE_TEST_ASSERT(context,f.chip.ReadByte(0x0f)==0x44 && f.chip.ReadByte(0x0e)==0x33 && f.chip.ReadByte(0x0a)==0x54);
	Select(f.chip,0x8150); f.chip.WriteByte(0x0c,0x55); f.chip.WriteByte(0x0d,0x66);
	AT_PORTABLE_TEST_ASSERT(context,f.chip.ReadByte(0x0a)==0x52 && PeekWord(f.chip,0x150)==0x6655);
	Select(f.chip,0x8ffe); f.chip.WriteByte(0x0e,0x77); f.chip.WriteByte(0x0f,0x88);
	AT_PORTABLE_TEST_ASSERT(context,f.chip.ReadByte(0x0a)==0 && f.chip.ReadByte(0x0b)==0xe0 && PeekWord(f.chip,0xffe)==0x8877);
	return true;
}
bool ATTestAltirraCS8900AUnicast(ATPortableTestContext& context) {
	Fixture f; Frame p; MAC(f.chip,p.dst); f.Receive(p); uint16 status=0;
	AT_PORTABLE_TEST_ASSERT(context,Pending(f.chip) && ReadFrame(f.chip,&status)==p.ReceiveBytes() && status==0x0504 && !Pending(f.chip));
	return true;
}
bool ATTestAltirraCS8900ABroadcast(ATPortableTestContext& context) {
	Fixture f; Frame p; std::memset(p.dst.mAddr,0xff,6); f.Receive(p); uint16 status=0;
	AT_PORTABLE_TEST_ASSERT(context,ReadFrame(f.chip,&status)==p.ReceiveBytes() && status==0x0904);
	return true;
}
bool ATTestAltirraCS8900AFilter(ATPortableTestContext& context) {
	Fixture f; Frame p; f.Receive(p); AT_PORTABLE_TEST_ASSERT(context,!Pending(f.chip) && f.chip.ReadByte(0)==0);
	MAC(f.chip,p.dst); p.dst.mAddr[5]^=1; f.Receive(p); AT_PORTABLE_TEST_ASSERT(context,!Pending(f.chip));
	p.dst.mAddr[5]^=1; f.Receive(p); AT_PORTABLE_TEST_ASSERT(context,Pending(f.chip));
	return true;
}
bool ATTestAltirraCS8900AReceiveQueue(ATPortableTestContext& context) {
	Fixture f; Frame p(48,0x11),q(64,0x70); MAC(f.chip,p.dst); f.Receive(p); f.Receive(q);
	AT_PORTABLE_TEST_ASSERT(context,ReadFrame(f.chip)==p.ReceiveBytes() && ReadFrame(f.chip)==q.ReceiveBytes() && !Pending(f.chip));
	return true;
}
bool ATTestAltirraCS8900AReceiveSkip(ATPortableTestContext& context) {
	Fixture f; Frame p(48,0x11),q(48,0x70); MAC(f.chip,p.dst); f.Receive(p); f.Receive(q); Write(f.chip,0x102,0x40);
	AT_PORTABLE_TEST_ASSERT(context,Peek(f.chip,0x102)==3 && ReadFrame(f.chip)==q.ReceiveBytes() && !Pending(f.chip));
	return true;
}
bool ATTestAltirraCS8900AReceiveEvent(ATPortableTestContext& context) {
	Fixture f; Frame p(48,0x11),q(48,0x70); MAC(f.chip,p.dst); f.Receive(p); f.Receive(q);
	AT_PORTABLE_TEST_ASSERT(context,PeekWord(f.chip,0x124)==0x504 && PeekWord(f.chip,0x124)==0x504);
	Select(f.chip,0x124); AT_PORTABLE_TEST_ASSERT(context,f.chip.ReadByte(0x0d)==5 && f.chip.ReadByte(0x0c)==4);
	AT_PORTABLE_TEST_ASSERT(context,ReadFrame(f.chip)==q.ReceiveBytes() && PeekWord(f.chip,0x124)==4);
	return true;
}
bool ATTestAltirraCS8900AReceiveOdd(ATPortableTestContext& context) {
	Fixture f; Frame p; MAC(f.chip,p.dst);
	for(unsigned round=0;round<100;++round) { Frame odd(49+round%13,uint8(round)); f.Receive(odd); AT_PORTABLE_TEST_ASSERT(context,ReadFrame(f.chip)==odd.ReceiveBytes() && !Pending(f.chip)); }
	return true;
}
bool ATTestAltirraCS8900AReceivePadding(ATPortableTestContext& context) {
	Fixture f; Frame p; MAC(f.chip,p.dst);
	for(unsigned length:{0U,1U,2U,47U,48U}) { Frame shortFrame(length); f.Receive(shortFrame); AT_PORTABLE_TEST_ASSERT(context,ReadFrame(f.chip)==shortFrame.ReceiveBytes()); }
	return true;
}
bool ATTestAltirraCS8900AReceiveBounds(ATPortableTestContext& context) {
	Fixture f; Frame p(3500); MAC(f.chip,p.dst); f.Receive(p); AT_PORTABLE_TEST_ASSERT(context,!Pending(f.chip));
	Frame valid(1502); f.Receive(valid); AT_PORTABLE_TEST_ASSERT(context,ReadFrame(f.chip)==valid.ReceiveBytes());
	return true;
}
bool ATTestAltirraCS8900AQueueCapacity(ATPortableTestContext& context) {
	Fixture f; Frame large(484),small(2); MAC(f.chip,large.dst);
	for(unsigned i=0;i<9;++i) f.Receive(large); for(unsigned i=0;i<3;++i) f.Receive(small);
	for(unsigned i=0;i<9;++i) AT_PORTABLE_TEST_ASSERT(context,ReadFrame(f.chip)==large.ReceiveBytes());
	AT_PORTABLE_TEST_ASSERT(context,ReadFrame(f.chip)==small.ReceiveBytes() && !Pending(f.chip));
	return true;
}
bool ATTestAltirraCS8900ATransmit(ATPortableTestContext& context) {
	Fixture f; Frame p; const auto bytes=p.Bytes(); f.chip.WriteByte(4,0); f.chip.WriteByte(5,0); f.chip.WriteByte(6,uint8(bytes.size())); f.chip.WriteByte(7,0);
	AT_PORTABLE_TEST_ASSERT(context,(Peek(f.chip,0x139)&1)!=0);
	for(size_t i=0;i+1<bytes.size();++i) f.chip.WriteByte(uint8(i&3),bytes[i]);
	AT_PORTABLE_TEST_ASSERT(context,f.segment.frames.empty()); f.chip.WriteByte(0,bytes.back());
	AT_PORTABLE_TEST_ASSERT(context,f.segment.frames.size()==1 && f.segment.source==1 && f.segment.clockIndex==7 && f.segment.frames[0].Bytes()==bytes);
	f.chip.WriteByte(0,0xff); AT_PORTABLE_TEST_ASSERT(context,f.segment.frames.size()==1);
	return true;
}
bool ATTestAltirraCS8900ATransmitBounds(ATPortableTestContext& context) {
	Fixture f; Send(f.chip,std::vector<uint8>(1537,0x11)); AT_PORTABLE_TEST_ASSERT(context,f.segment.frames.empty());
	Frame p(1502); Send(f.chip,p.Bytes()); AT_PORTABLE_TEST_ASSERT(context,f.segment.frames.size()==1 && f.segment.frames[0].Bytes()==p.Bytes());
	Send(f.chip,std::vector<uint8>(5,0x11)); AT_PORTABLE_TEST_ASSERT(context,f.segment.frames.size()==1);
	return true;
}
bool ATTestAltirraCS8900AResetTransfer(ATPortableTestContext& context) {
	Fixture f; Frame p; MAC(f.chip,p.dst); f.Receive(p); f.Receive(p);
	f.chip.WriteByte(4,0); f.chip.WriteByte(5,0); f.chip.WriteByte(6,60); f.chip.WriteByte(7,0); f.chip.WriteByte(0,0x23);
	f.chip.ColdReset(); for(unsigned i=0;i<70;++i) f.chip.WriteByte(0,0x11);
	AT_PORTABLE_TEST_ASSERT(context,!Pending(f.chip) && f.segment.frames.empty() && PeekWord(f.chip,0)==0x630e);
	MAC(f.chip,p.dst); f.Receive(p); Send(f.chip,p.Bytes()); AT_PORTABLE_TEST_ASSERT(context,ReadFrame(f.chip)==p.ReceiveBytes() && f.segment.frames.size()==1);
	return true;
}
bool ATTestAltirraCS8900AEthernetBus(ATPortableTestContext& context) {
	Clock clock; ATEthernetBus bus; const uint32 id=bus.AddClock(&clock); ATCS8900AEmulator a,b; a.Init(&bus,id); b.Init(&bus,id);
	Frame p; MAC(a,p.src); MAC(b,p.dst); Send(a,p.Bytes());
	AT_PORTABLE_TEST_ASSERT(context,!Pending(b) && !clock.events.empty()); clock.Drain();
	AT_PORTABLE_TEST_ASSERT(context,ReadFrame(b)==p.ReceiveBytes() && !Pending(a) && clock.events.empty());
	a.Shutdown(); b.Shutdown(); bus.RemoveClock(id); return true;
}
