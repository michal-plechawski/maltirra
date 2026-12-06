#include "interface850portablefixture.h"
using namespace Interface850Portable;

bool ATTestAltirraInterface850SerialStatus(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>();
	auto s0=f->Attach(0), s1=f->Attach(1), s2=f->Attach(2), s3=f->Attach(3);
	AT_PORTABLE_TEST_ASSERT(context, s0->onStatus && s1->onStatus && s2->onStatus && !s3->onStatus);
	for(unsigned bits=0; bits<8; ++bits) {
		ATDeviceSerialStatus status {}; status.mbDataSetReady=bits&1; status.mbCarrierDetect=bits&2; status.mbClearToSend=bits&4;
		s0->Status(status); s1->Status(status); s2->Status(status); f->Run(100);
		const uint8 input=f->Sample(0x180);
		const uint8 expected=uint8((bits&1 ? 0 : 0x0E)|(bits&2 ? 0 : 0x10)|(bits&4 ? 0 : 0x20));
		AT_PORTABLE_TEST_ASSERT(context, (input&0x3E)==expected && !(input&0x40));
	}
	return true;
}

bool ATTestAltirraInterface850ControlLines(ATPortableTestContext& context) {
	auto f = std::make_unique<Machine>();
	std::array<vdrefptr<Serial>,4> ports; for(unsigned i=0;i<4;++i) ports[i]=f->Attach(i);
	f->device->WriteByte(3,0x1E);
	for(uint8 value=0; value<32; ++value) {
		f->device->WriteByte(2,value);
		for(unsigned i=0;i<4;++i) {
			AT_PORTABLE_TEST_ASSERT(context, !ports[i]->controls.empty());
			const auto& state=ports[i]->controls.back();
			AT_PORTABLE_TEST_ASSERT(context, state.mbDataTerminalReady==(i==3 || !(value&(2U<<i))));
			AT_PORTABLE_TEST_ASSERT(context, state.mbRequestToSend==(i!=0 || !(value&0x10)));
		}
	}
	return true;
}

bool ATTestAltirraInterface850Parallel(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto printer=f->AttachPrinter();
	AT_PORTABLE_TEST_ASSERT(context, !(f->Sample(0)&0x40) && (f->Sample(2)&0x40));
	f->device->WriteByte(0x183,0xFF); f->device->WriteByte(2,0); f->device->WriteByte(3,0x20);
	for(unsigned i=0;i<256;++i) {
		f->device->WriteByte(0x182,uint8(~i)); f->device->WriteByte(2,0x20); f->device->WriteByte(2,0x20); f->device->WriteByte(2,0);
	}
	AT_PORTABLE_TEST_ASSERT(context, printer->printed.size()==256);
	for(unsigned i=0;i<256;++i) AT_PORTABLE_TEST_ASSERT(context, printer->printed[i]==i);
	f->device->GetDeviceBus(4)->RemoveChildDevice(printer); f->Run(100);
	AT_PORTABLE_TEST_ASSERT(context, !printer->GetParent() && (f->Sample(0)&0x40));
	f->device->WriteByte(2,0x20); AT_PORTABLE_TEST_ASSERT(context, printer->printed.size()==256);
	return true;
}

bool ATTestAltirraInterface850SerialTransmit(ATPortableTestContext& context) {
	for(unsigned port=0;port<4;++port) for(uint8 byte : {uint8(0),uint8(0xA6),uint8(0xFF)}) {
		auto f=std::make_unique<Machine>(); auto s=f->Attach(port); f->Settings(port,15);
		Code c; TX(c,port,byte,115); c.Halt(); f->Program(c); f->Run(4000);
		AT_PORTABLE_TEST_ASSERT(context, s->sent==(std::vector<std::pair<uint32,uint8>>{{9600,byte}}));
	}
	return true;
}

bool ATTestAltirraInterface850BaudRates(ATPortableTestContext& context) {
	constexpr double rates[]={300,45.5,50,56.875,75,110,134.5,150,300,600,1200,1800,2400,4800,9600,9600};
	constexpr uint32 reported[]={300,46,50,57,75,110,135,150,300,600,1200,1800,2400,4800,9600,9600};
	for(unsigned index=0;index<16;++index) {
		auto f=std::make_unique<Machine>(); auto s=f->Attach(0); f->Settings(0,index+1);
		const unsigned cpb=unsigned(1108404.5/rates[index]+0.5); Code c; TX(c,0,0x5A,cpb); c.Halt(); f->Program(c);
		f->Run(uint32(1789772.5/rates[index]*12+1000));
		AT_PORTABLE_TEST_ASSERT(context, s->sent==(std::vector<std::pair<uint32,uint8>>{{reported[index],0x5A}}));
	}
	return true;
}

bool ATTestAltirraInterface850AutoBaud(ATPortableTestContext& context) {
	for(auto example : {std::pair<unsigned,unsigned>{600,1847},{2400,462},{9600,115}}) {
		auto f=std::make_unique<Machine>(); auto s=f->Attach(0);
		Code c; TX(c,0,0x69,example.second); c.Halt(); f->Program(c);
		f->Begin(0xFF,uint32(1789772.5/example.first+0.5)); f->Run(45000);
		AT_PORTABLE_TEST_ASSERT(context, s->sent==(std::vector<std::pair<uint32,uint8>>{{example.first,0x69}}));
	}
	return true;
}

bool ATTestAltirraInterface850Framing(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto s=f->Attach(0); f->Settings(0,15);
	Code bad; TX(bad,0,0xA6,115,false); bad.Halt(); f->Program(bad); f->Run(4000);
	AT_PORTABLE_TEST_ASSERT(context, s->sent.empty());
	Code good; TX(good,0,0x37,115); good.Halt(); f->Program(good); f->Run(4000);
	AT_PORTABLE_TEST_ASSERT(context, s->sent==(std::vector<std::pair<uint32,uint8>>{{9600,0x37}}));
	return true;
}

bool ATTestAltirraInterface850ShortStart(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto s=f->Attach(0); f->Settings(0,15);
	Code c; c.Write(0,0xFF); c.Write(1,0x22); c.Write(0,0xFD); c.Write(0,0xFF); c.DelayCycles(200);
	TX(c,0,0xA6,115); c.Halt(); f->Program(c); f->Run(5000);
	AT_PORTABLE_TEST_ASSERT(context, s->sent==(std::vector<std::pair<uint32,uint8>>{{9600,0xA6}}));
	return true;
}

bool ATTestAltirraInterface850SerialReceive(ATPortableTestContext& context) {
	constexpr uint16 addresses[]={0x180,2,0,2}; constexpr uint8 masks[]={1,0x80,0x80,1};
	for(unsigned port=0;port<4;++port) {
		auto f=std::make_unique<Machine>(); auto s=f->Attach(port); s->Queue(300,0xA6); const uint64 start=f->Time();
		for(unsigned bit=0;bit<10;++bit) {
			f->Until(start+uint64((bit+0.5)*1789772.5/300));
			const bool high=bit==0 ? false : bit==9 ? true : ((0xA6>>(bit-1))&1)!=0;
			AT_PORTABLE_TEST_ASSERT(context, bool(f->Sample(addresses[port])&masks[port])==high);
		}
		f->Run(10000); AT_PORTABLE_TEST_ASSERT(context, s->reads==1);
	}
	return true;
}

bool ATTestAltirraInterface850ReceiveQueue(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto s=f->Attach(1);
	s->Queue(300,0); s->Queue(300,0xFF); s->Queue(300,0xA6); f->Run(100);
	AT_PORTABLE_TEST_ASSERT(context, s->reads==1 && s->receive.size()==2);
	f->Run(200000); AT_PORTABLE_TEST_ASSERT(context, s->reads==3 && s->receive.empty() && (f->Sample(2)&0x80));
	return true;
}

bool ATTestAltirraInterface850ReceiveReset(ATPortableTestContext& context) {
	for(bool computer : {false,true}) {
		auto f=std::make_unique<Machine>(); auto s=f->Attach(1); s->Queue(300,0); s->Queue(300,0xA6); f->Run(100);
		if(computer) f->device->ComputerColdReset(); else f->device->PeripheralColdReset();
		f->Run(100); AT_PORTABLE_TEST_ASSERT(context, s->reads==2);
		f->Run(80000); AT_PORTABLE_TEST_ASSERT(context, f->Sample(2)&0x80);
	}
	return true;
}

bool ATTestAltirraInterface850Detach(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto s=f->Attach(0); s->Queue(300,0); f->Run(100);
	f->device->GetDeviceBus(0)->RemoveChildDevice(s); f->Run(100);
	AT_PORTABLE_TEST_ASSERT(context, !s->onRead && !s->onStatus && !s->GetParent());
	f->Run(70000); AT_PORTABLE_TEST_ASSERT(context, (f->Sample(0x180)&0x33)==0x33);
	auto replacement=f->Attach(0); replacement->Queue(300,0xFF); f->Run(70000);
	AT_PORTABLE_TEST_ASSERT(context, replacement->reads==1 && (f->Sample(0x180)&1));
	return true;
}

bool ATTestAltirraInterface850SIOReceive(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Begin(0xA6,1000); const uint64 start=f->Time();
	for(unsigned bit=0;bit<10;++bit) {
		f->Until(start+500+bit*1000); const bool high=bit==0 ? true : bit==9 ? false : ((0xA6>>(bit-1))&1)==0;
		AT_PORTABLE_TEST_ASSERT(context, bool(f->Sample(0)&1)==high);
	}
	return true;
}

bool ATTestAltirraInterface850SIOReset(ATPortableTestContext& context) {
	for(unsigned reset=0;reset<3;++reset) {
		auto f=std::make_unique<Machine>(true); f->Begin(0x00,1000); f->Run(100);
		if(reset==0) f->device->WarmReset(); else if(reset==1) f->device->PeripheralColdReset(); else f->device->ComputerColdReset();
		f->Run(2000); AT_PORTABLE_TEST_ASSERT(context, !(f->Sample(0)&1) && (f->Sample(0x180)&0x80));
		f->Command(false); f->Run(100); AT_PORTABLE_TEST_ASSERT(context, !(f->Sample(0x180)&0x80));
	}
	return true;
}

bool ATTestAltirraInterface850SIOTransmit(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->host->ReceiveClock(); Code c; SIOTransmit(c,0xA6); c.Halt(); f->Program(c);
	AT_PORTABLE_TEST_ASSERT(context, f->host->Collect(4000)==Bytes{0xA6});
	return true;
}

bool ATTestAltirraInterface850RoundTrip(ATPortableTestContext& context) {
	for(uint8 input : {uint8(0xA6),uint8(0x37)}) {
		auto f=std::make_unique<Machine>(); auto printer=f->AttachPrinter(); auto serial=f->Attach(0); f->Settings(0,15); f->host->ReceiveClock();
		Code c; c.Label("wait"); c.Emit({0xAD,0,0,0x29,1}); c.Branch(0xF0,"wait");
		c.DelayCycles(78); c.Emit({0xA9,0,0x85,0x90});
		for(unsigned bit=0;bit<8;++bit) {
			c.Emit({0xAD,0,0,0x29,1,0x49,1,0xC9,1,0x66,0x90}); c.DelayCycles(43);
		}
		c.Emit({0xA5,0x90,0xC9,0xA6}); c.Branch(0xF0,"accept"); c.Halt(); c.Label("accept");
		c.Write(0x183,0xFF); c.Emit({0xA5,0x90,0x49,0xFF,0x8D,0x82,1}); c.Write(2,0); c.Write(3,0x20); c.Write(2,0x20);
		TX(c,0,0xA6,115); SIOTransmit(c,0x41); c.Jump("halt"); f->Program(c); f->Run(100); f->Begin(input,94);
		const auto reply=f->host->Collect(8000);
		AT_PORTABLE_TEST_ASSERT(context, f->RAM(0x90)==input);
		if(input==0xA6) {
			AT_PORTABLE_TEST_ASSERT(context, printer->printed==Bytes{0xA6} && reply==Bytes{0x41});
			AT_PORTABLE_TEST_ASSERT(context, serial->sent==(std::vector<std::pair<uint32,uint8>>{{9600,0xA6}}));
		} else AT_PORTABLE_TEST_ASSERT(context, printer->printed.empty() && serial->sent.empty() && reply.empty());
	}
	return true;
}

bool ATTestAltirraInterface850ResetInputs(ATPortableTestContext& context) {
	for(bool command : {false,true}) {
		auto f=std::make_unique<Machine>(command); auto serial=f->Attach(0); auto printer=f->AttachPrinter();
		ATDeviceSerialStatus status {}; status.mbDataSetReady=true; status.mbClearToSend=true; serial->Status(status); f->Run(100);
		f->device->PeripheralColdReset();
		AT_PORTABLE_TEST_ASSERT(context, !f->device->DebugReadByte(0x185) && !f->device->DebugReadByte(5));
		f->Run(100); const uint8 a=f->Sample(0x180);
		AT_PORTABLE_TEST_ASSERT(context, !(a&0x62) && (a&0x10) && bool(a&0x80)==command && !(f->Sample(0)&0x40));
		AT_PORTABLE_TEST_ASSERT(context, !serial->controls.empty() && !serial->controls.back().mbDataTerminalReady && !serial->controls.back().mbRequestToSend);
	}
	return true;
}

bool ATTestAltirraInterface850ConcurrentReceive(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); std::array<vdrefptr<Serial>,4> ports;
	constexpr uint16 addresses[]={0x180,2,0,2}; constexpr uint8 masks[]={1,0x80,0x80,1}; constexpr uint8 values[]={0x3C,0xA6,0xF0,0x0F};
	for(unsigned i=0;i<4;++i) ports[i]=f->Attach(i);
	const uint64 start=f->Time(); for(unsigned i=0;i<4;++i) ports[i]->Queue(300,values[i]); f->Begin(0x5A,5966);
	for(unsigned bit=0;bit<10;++bit) {
		f->Until(start+uint64((bit+0.5)*1789772.5/300));
		for(unsigned port=0;port<4;++port) {
			const bool high=bit==0 ? false : bit==9 ? true : ((values[port]>>(bit-1))&1)!=0;
			AT_PORTABLE_TEST_ASSERT(context, bool(f->Sample(addresses[port])&masks[port])==high);
		}
		const bool sio=bit==0 ? true : bit==9 ? false : ((0x5A>>(bit-1))&1)==0;
		AT_PORTABLE_TEST_ASSERT(context, bool(f->Sample(0)&1)==sio);
	}
	return true;
}

bool ATTestAltirraInterface850ZeroRate(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); f->Begin(0,0); f->Run(2000);
	AT_PORTABLE_TEST_ASSERT(context, !(f->Sample(0)&1));
	auto serial=f->Attach(0); serial->Queue(0,0); f->Run(2000);
	AT_PORTABLE_TEST_ASSERT(context, serial->reads==1 && (f->Sample(0x180)&1));
	vdrefptr<ATDevice850Full> uninitialized {new ATDevice850Full}; uninitialized->Shutdown(); uninitialized=nullptr;
	return true;
}

bool ATTestAltirraInterface850Shutdown(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); auto serial=f->Attach(0); auto printer=f->AttachPrinter();
	serial->Queue(300,0); f->Begin(0,1000); f->Run(100); f->device->SetHistoryEnabled(true); f->Stop();
	AT_PORTABLE_TEST_ASSERT(context, !serial->onRead && !serial->onStatus && !serial->GetParent() && !printer->GetParent() && !f->device->GetHistoryEnabled());
	f->device->Shutdown(); f->host->Tick(100000); serial->Queue(300,0xA6); f->device=nullptr; f->host->Tick(10000);
	AT_PORTABLE_TEST_ASSERT(context, serial->reads==1 && serial->sent.empty() && printer->printed.empty());
	return true;
}
