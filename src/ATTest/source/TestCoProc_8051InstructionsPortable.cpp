#include "8051portablefixture.h"
using namespace MCS51Portable;
namespace {
	struct Oracle {
		uint8 a=0,b=1,psw=0,sp=0x60; uint16 pc=0x100,dp=0; std::array<uint8,128> ram {}; std::array<uint8,4> ports {255,255,255,255}; std::vector<std::pair<uint16,uint8>> writes;
		uint8& R(unsigned n) { return ram[(psw&0x18)+n]; }
		bool Carry() const { return psw&128; }
		void Carry(bool c) { psw=(psw&127)|(c?128:0); }
		uint8 Direct(uint8 addr) const { if(addr<128) return ram[addr]; switch(addr) { case 0x81:return sp; case 0x82:return uint8(dp); case 0x83:return uint8(dp>>8); case 0xD0:return psw; case 0xE0:return a; case 0xF0:return b; default:return ports[(addr>>4)&3]; } }
		void Direct(uint8 addr,uint8 v) { if(addr<128) ram[addr]=v; else switch(addr) { case 0x81:sp=v; break; case 0xD0:psw=v; break; case 0xE0:a=v; break; case 0xF0:b=v; break; default:ports[(addr>>4)&3]=v; break; } }
		bool Bit(uint8 bit) const { return Direct(bit<128 ? uint8(0x20+bit/8) : bit&0xF8)&(1<<(bit&7)); }
		void Bit(uint8 bit,bool v) { const uint8 addr=bit<128 ? uint8(0x20+bit/8) : bit&0xF8,mask=1<<(bit&7); Direct(addr,(Direct(addr)&~mask)|(v?mask:0)); }
		void Push(uint8 v) { if(++sp<128) ram[sp]=v; }
		uint8 Pop() { const uint8 v=sp<128 ? ram[sp] : 0; --sp; return v; }
		void Arithmetic(uint8 value,unsigned operation) {
			const int carry=operation ? Carry() : 0, left=a;
			const int total=operation==2 ? left-value-carry : left+value+carry;
			const int signedTotal=operation==2 ? int(sint8(a))-int(sint8(value))-carry : int(sint8(a))+int(sint8(value))+carry;
			const bool ac=operation==2 ? (left&15)<(value&15)+carry : (left&15)+(value&15)+carry>15;
			psw=(psw&0x3A)|((total<0||total>255)?128:0)|(ac?64:0)|((signedTotal<-128||signedTotal>127)?4:0); a=uint8(total);
		}
		bool Step(uint8 op,uint8 x,uint8 y,const std::array<uint8,65536>& rom) {
			pc+=Lengths[op]; const unsigned low=op&15;
			if((op&31)==1 || (op&31)==17) { if((op&31)==17) { Push(uint8(pc)); Push(uint8(pc>>8)); } pc=(pc&0xF800)|((op&0xE0)<<3)|x; }
			else if((op>=0x24&&op<=0x2F)||(op>=0x34&&op<=0x3F)||(op>=0x94&&op<=0x9F)) { const uint8 value=low==4 ? x : low==5 ? Direct(x) : low<8 ? ram[R(op&1)] : R(op&7); Arithmetic(value,op>=0x94?2:op>=0x34?1:0); }
			else if(op>=0x44&&op<=0x6F&&(op&15)>=4) { const uint8 value=low==4?x:low==5?Direct(x):low<8?ram[R(op&1)]:R(op&7); if(op<0x50) a|=value; else if(op<0x60) a&=value; else a^=value; }
			else if(op>=8&&op<=15) ++R(op&7);
			else if(op>=0x18&&op<=0x1F) --R(op&7);
			else if(op>=0x78&&op<=0x7F) R(op&7)=x;
			else if(op>=0x88&&op<=0x8F) Direct(x,R(op&7));
			else if(op>=0xA8&&op<=0xAF) R(op&7)=Direct(x);
			else if(op>=0xB8&&op<=0xBF) { if(R(op&7)!=x) pc+=sint8(y); Carry(R(op&7)<x); }
			else if(op>=0xC8&&op<=0xCF) std::swap(a,R(op&7));
			else if(op>=0xD8&&op<=0xDF) { if(--R(op&7)) pc+=sint8(x); }
			else if(op>=0xE8&&op<=0xEF) a=R(op&7);
			else if(op>=0xF8) R(op&7)=a;
			else switch(op) {
			case 0: break;
			case 2: pc=uint16(x*256+y); break;
			case 3:a=uint8((a>>1)|(a<<7)); break;
			case 4:++a;break;
			case 5:Direct(x,Direct(x)+1);break;
			case 6:case 7:++ram[R(op&1)];break;
			case 0x10:if(Bit(x)) { Bit(x,false);pc+=sint8(y); }break;
			case 0x12:Push(uint8(pc));Push(uint8(pc>>8));pc=uint16(x*256+y);break;
			case 0x13:{const bool c=Carry();Carry(a&1);a=uint8((a>>1)|(c?128:0));}break;
			case 0x14:--a;break;
			case 0x15:Direct(x,Direct(x)-1);break;
			case 0x16:case 0x17:--ram[R(op&1)];break;
			case 0x20:if(Bit(x))pc+=sint8(y);break;
			case 0x22:case 0x32:{const uint8 high=Pop();pc=uint16(high*256+Pop());}break;
			case 0x23:a=uint8((a<<1)|(a>>7));break;
			case 0x30:if(!Bit(x))pc+=sint8(y);break;
			case 0x33:{const bool c=Carry();Carry(a&128);a=uint8((a<<1)|c);}break;
			case 0x40:if(Carry())pc+=sint8(x);break;
			case 0x42:Direct(x,Direct(x)|a);break;
			case 0x43:Direct(x,Direct(x)|y);break;
			case 0x50:if(!Carry())pc+=sint8(x);break;
			case 0x52:Direct(x,Direct(x)&a);break;
			case 0x53:Direct(x,Direct(x)&y);break;
			case 0x60:if(!a)pc+=sint8(x);break;
			case 0x62:Direct(x,Direct(x)^a);break;
			case 0x63:Direct(x,Direct(x)^y);break;
			case 0x70:if(a)pc+=sint8(x);break;
			case 0x72:Carry(Carry()||Bit(x));break;
			case 0x73:pc=uint16(dp+a);break;
			case 0x74:a=x;break;
			case 0x75:Direct(x,y);break;
			case 0x76:case 0x77:ram[R(op&1)]=x;break;
			case 0x80:pc+=sint8(x);break;
			case 0x82:Carry(Carry()&&Bit(x));break;
			case 0x83:a=rom[uint16(pc+a)];break;
			case 0x84:{const uint8 old=a;a=old/b;b=old%b;psw&=0x7B;}break;
			case 0x85:Direct(y,Direct(x));break;
			case 0x86:case 0x87:Direct(x,ram[R(op&1)]);break;
			case 0x90:dp=uint16(x*256+y);break;
			case 0x92:Bit(x,Carry());break;
			case 0x93:a=rom[uint16(dp+a)];break;
			case 0xA0:Carry(Carry()||!Bit(x));break;
			case 0xA2:Carry(Bit(x));break;
			case 0xA3:++dp;break;
			case 0xA4:{const unsigned value=a*b;a=uint8(value);b=uint8(value/256);psw=(psw&0x7B)|(value>255?4:0);}break;
			case 0xA6:case 0xA7:ram[R(op&1)]=Direct(x);break;
			case 0xB0:Carry(Carry()&&!Bit(x));break;
			case 0xB2:Bit(x,!Bit(x));break;
			case 0xB3:Carry(!Carry());break;
			case 0xB4:case 0xB5:{const uint8 value=op==0xB4?x:Direct(x);if(a!=value)pc+=sint8(y);Carry(a<value);}break;
			case 0xB6:case 0xB7:{const uint8 value=ram[R(op&1)];if(value!=x)pc+=sint8(y);Carry(value<x);}break;
			case 0xC0:Push(Direct(x));break;
			case 0xC2:Bit(x,false);break;
			case 0xC3:Carry(false);break;
			case 0xC4:a=uint8((a%16)*16+a/16);break;
			case 0xC5:{const uint8 value=Direct(x);Direct(x,a);a=value;}break;
			case 0xC6:case 0xC7:std::swap(a,ram[R(op&1)]);break;
			case 0xD0:{const uint8 value=Pop();Direct(x,value);}break;
			case 0xD2:Bit(x,true);break;
			case 0xD3:Carry(true);break;
			case 0xD4:{const unsigned lowFix=((a&15)>9||(psw&64))?6:0;const unsigned highFix=(Carry()||a+lowFix>0x9F)?0x60:0;const unsigned value=a+lowFix+highFix;Carry(Carry()||value>255);a=uint8(value);}break;
			case 0xD5:{const uint8 value=Direct(x)-1;Direct(x,value);if(value)pc+=sint8(y);}break;
			case 0xD6:case 0xD7:{uint8& value=ram[R(op&1)];const uint8 low=value&15;value=(value&0xF0)|(a&15);a=(a&0xF0)|low;}break;
			case 0xE0:a=Machine::External(dp);break;
			case 0xE2:case 0xE3:a=Machine::External(uint16(ports[2]*256+R(op&1)));break;
			case 0xE4:a=0;break;
			case 0xE5:a=Direct(x);break;
			case 0xE6:case 0xE7:a=ram[R(op&1)];break;
			case 0xF0:writes.emplace_back(dp,a);break;
			case 0xF2:case 0xF3:writes.emplace_back(uint16(ports[2]*256+R(op&1)),a);break;
			case 0xF4:a=~a;break;
			case 0xF5:Direct(x,a);break;
			case 0xF6:case 0xF7:ram[R(op&1)]=a;break;
			default:return false;
			}
			psw=(psw&0xFE)|Parity(a);return true;
		}
	};
	bool Matrix(ATPortableTestContext& context,bool wrap) {
		auto f=std::make_unique<Machine>(); for(unsigned i=0;i<65536;++i) f->rom[i]=uint8((i*37)^(i>>8));
		for(unsigned op=0;op<256;++op) if(op!=0xA5) for(unsigned sample=0;sample<(wrap?3:64);++sample) {
			Oracle expected; expected.pc=wrap?uint16(0xFFFF-sample):uint16(0x7F0+sample); expected.a=uint8(sample*53+op); expected.b=uint8(sample*7+1); if(!expected.b) expected.b=1; expected.dp=uint16(0xFF80+sample*7); expected.psw=uint8((sample*11)&0xFE); expected.psw|=Parity(expected.a);
			for(unsigned i=0;i<128;++i) expected.ram[i]=uint8(i*13+sample*17); for(unsigned bank=0;bank<4;++bank) { expected.ram[bank*8]=0x50;expected.ram[bank*8+1]=0x51; } expected.ports[2]=uint8(sample*9);
			f->cpu.ColdReset(); for(unsigned i=0;i<128;++i) f->cpu.WriteByte(uint8(i),expected.ram[i]); ATCPUExecState s {}; s.m8051.mPC=expected.pc;s.m8051.mA=expected.a;s.m8051.mB=expected.b;s.m8051.mPSW=expected.psw;s.m8051.mSP=expected.sp;s.m8051.mDPTR=expected.dp;s.m8051.mP0=255;s.m8051.mP1=255;s.m8051.mP2=expected.ports[2];s.m8051.mP3=255; for(unsigned bank=0;bank<4;++bank) std::copy_n(expected.ram.begin()+bank*8,8,s.m8051.mReg[bank]); f->cpu.SetExecState(s); f->writes.clear();
			uint8 x=0x40,y=uint8(sample*19+5);
			if((op&31)==1||(op&31)==17||op==0x74||(op>=0x78&&op<=0x7F)||op==0x76||op==0x77||op==0x24||op==0x34||op==0x94||op==0x44||op==0x54||op==0x64||op==0xB4||(op>=0xB6&&op<=0xBF)) x=uint8(sample*29+op*17);
			if(op==2||op==0x12||op==0x90) {x=0x81;y=0x45;} if(op==0x85)y=0x41;
			if(op==0x10||op==0x20||op==0x30||op==0xB4||op==0xB5||(op>=0xB6&&op<=0xBF)||op==0xD5)y=0xF9;
			if(op==0x40||op==0x50||op==0x60||op==0x70||op==0x80||(op>=0xD8&&op<=0xDF))x=0xF9;
			if(op==0x10||op==0x20||op==0x30||op==0x72||op==0x82||op==0x92||op==0xA0||op==0xA2||op==0xB0||op==0xB2||op==0xC2||op==0xD2)x=uint8(sample*9)&127;
			f->Put(expected.pc,{uint8(op),x,y}); const uint32 start=f->cpu.GetTime(); const uint16 pc=expected.pc;
			if(Cycles[op]>1) {f->Run(Cycles[op]-1);AT_PORTABLE_TEST_ASSERT(context,f->State().m8051.mPC==pc);f->Run(1);}else f->Run(1);
			AT_PORTABLE_TEST_ASSERT(context,expected.Step(uint8(op),x,y,f->rom)); const auto actual=f->State().m8051;
			const bool ok=actual.mPC==expected.pc&&actual.mA==expected.a&&actual.mB==expected.b&&actual.mPSW==expected.psw&&actual.mSP==expected.sp&&actual.mDPTR==expected.dp&&f->writes==expected.writes&&std::equal(expected.ram.begin(),expected.ram.end(),f->cpu.GetInternalRAM())&&f->cpu.GetTime()-start==Cycles[op];
			if(!ok)printf("8051 opcode %02X sample %u PC %04X/%04X A %02X/%02X B %02X/%02X PSW %02X/%02X\n",op,sample,actual.mPC,expected.pc,actual.mA,expected.a,actual.mB,expected.b,actual.mPSW,expected.psw);
			AT_PORTABLE_TEST_ASSERT(context,ok);
		} return true;
	}
}
bool ATTestCoProc8051OpcodeMatrix(ATPortableTestContext& c) { return Matrix(c,false); }
bool ATTestCoProc8051PCWrap(ATPortableTestContext& c) { return Matrix(c,true); }
bool ATTestCoProc8051Arithmetic(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>(); for(unsigned kind=0;kind<3;++kind) for(unsigned a=0;a<256;++a)for(unsigned b=0;b<256;++b)for(unsigned carry=0;carry<2;++carry) {
		Oracle e;e.a=uint8(a);e.psw=uint8(0x3A|(carry<<7)|Parity(e.a)); ATCPUExecState s{};s.m8051.mPC=0x100;s.m8051.mA=e.a;s.m8051.mPSW=e.psw;f->cpu.SetExecState(s);f->Put(0x100,{uint8(kind==0?0x24:kind==1?0x34:0x94),uint8(b)});f->Run(1);e.Arithmetic(uint8(b),kind);e.psw=(e.psw&0xFE)|Parity(e.a);const auto out=f->State().m8051;AT_PORTABLE_TEST_ASSERT(context,out.mA==e.a&&out.mPSW==e.psw);
	} return true;
}
bool ATTestCoProc8051Decimal(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();for(unsigned a=0;a<100;++a)for(unsigned b=0;b<100;++b)for(unsigned carry=0;carry<2;++carry) {ATCPUExecState s{};s.m8051.mPC=0x100;s.m8051.mA=uint8((a/10)*16+a%10);s.m8051.mPSW=uint8(carry<<7);f->cpu.SetExecState(s);f->Put(0x100,{0x34,uint8((b/10)*16+b%10),0xD4});f->Run(2);const auto out=f->State().m8051;const unsigned sum=a+b+carry,value=sum%100;AT_PORTABLE_TEST_ASSERT(context,out.mA==(value/10)*16+value%10&&bool(out.mPSW&128)==(sum>=100));}return true;
}
bool ATTestCoProc8051MulDiv(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();for(unsigned a=0;a<256;++a)for(unsigned b=0;b<256;++b)for(bool divide:{false,true}) {ATCPUExecState s{};s.m8051.mPC=0x100;s.m8051.mA=uint8(a);s.m8051.mB=uint8(b);s.m8051.mPSW=0xC4;f->cpu.SetExecState(s);f->Put(0x100,{uint8(divide?0x84:0xA4)});f->Run(3);AT_PORTABLE_TEST_ASSERT(context,f->State().m8051.mPC==0x100);f->Run(1);const auto out=f->State().m8051;AT_PORTABLE_TEST_ASSERT(context,!(out.mPSW&128)&&bool(out.mPSW&4)==(divide?!b:a*b>255));if(!divide)AT_PORTABLE_TEST_ASSERT(context,out.mA==uint8(a*b)&&out.mB==(a*b)/256);else if(b)AT_PORTABLE_TEST_ASSERT(context,out.mA==a/b&&out.mB==a%b);}return true;
}
bool ATTestCoProc8051StackEdges(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();f->WriteSFR(0x81,0x30);f->cpu.WriteByte(0x30,0x20);f->Program({0xD0,0x81});f->Run(2);AT_PORTABLE_TEST_ASSERT(context,f->cpu.GetSP()==0x20);f->Program({0xC0,0x81});f->Run(2);AT_PORTABLE_TEST_ASSERT(context,f->cpu.GetSP()==0x21&&f->cpu.ReadByte(0x21)==0x20);f->WriteSFR(0x81,0x20);f->Program({0x12,0x12,0x34},0xFFFE);f->Run(2);AT_PORTABLE_TEST_ASSERT(context,f->State().m8051.mPC==0x1234&&f->cpu.GetInternalRAM()[0x21]==1&&f->cpu.GetInternalRAM()[0x22]==0);f->Program({0x22},0x1234);f->Run(2);AT_PORTABLE_TEST_ASSERT(context,f->State().m8051.mPC==1&&f->cpu.GetSP()==0x20);return true;
}
bool ATTestCoProc8051PortPins(ATPortableTestContext& context) {
	auto f=std::make_unique<Machine>();for(unsigned port=0;port<4;++port) {const uint8 addr=uint8(0x80+16*port);f->pins[port]=0;f->WriteSFR(addr,0xFF);f->Program({0x85,addr,0x40,0xD5,addr,0,0xC2,addr,0xE5,addr,0xF5,0x41});f->Run(6);AT_PORTABLE_TEST_ASSERT(context,f->cpu.GetInternalRAM()[0x40]==0&&f->ReadSFR(addr)==0);const auto s=f->State().m8051;const uint8 latch=port==0?s.mP0:port==1?s.mP1:port==2?s.mP2:s.mP3;AT_PORTABLE_TEST_ASSERT(context,latch==0xFE);f->pins[port]=255;}return true;
}
bool ATTestCoProc8051Reserved(ATPortableTestContext& context) { auto f=std::make_unique<Machine>();f->Program({0xA5});f->Run(1);AT_PORTABLE_TEST_ASSERT(context,f->State().m8051.mPC==0x101);return true; }
