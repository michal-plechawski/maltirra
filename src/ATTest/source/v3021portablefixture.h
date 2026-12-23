// Production 4-bit-address/8-bit-data V3021 bus; a deterministic host calendar.
#ifndef f_ATTEST_V3021PORTABLEFIXTURE_H
#define f_ATTEST_V3021PORTABLEFIXTURE_H
#include <algorithm>
#include <array>
#include <vector>
#include <at/atemulation/rtcv3021.h>
namespace V3021Portable {
using Bytes=std::vector<uint8>;
struct Bus {
	Bus() { rtc.Init(); now.tm_year=124; now.tm_mon=1; now.tm_mday=29; now.tm_hour=23; now.tm_min=58; now.tm_sec=47; now.tm_wday=4; now.tm_yday=59; rtc.SetTimeProvider([this] { ++calendarReads; return now; }); }
	void Address(uint8 a) { for(unsigned b=0;b<4;++b) rtc.WriteBit((a&(1U<<b))!=0); }
	void Send(uint8 v) { for(unsigned b=0;b<8;++b) rtc.WriteBit((v&(1U<<b))!=0); }
	uint8 Receive() { uint8 v=0; for(unsigned b=0;b<8;++b) if(rtc.ReadBit()) v|=uint8(1U<<b); return v; }
	void Write(uint8 a,uint8 v) { Address(a); Send(v); }
	uint8 Read(uint8 a) { Address(a); return Receive(); }
	void Command(uint8 a) { Address(a); }
	void Sync() { for(unsigned i=0;i<8;++i) rtc.ReadBit(); }
	Bytes Save(bool shadow=false) { ATRTCV3021Emulator::NVState s {}; rtc.Save(s,shadow); return Bytes(std::begin(s.mData),std::end(s.mData)); }
	void Load(const Bytes& b) { ATRTCV3021Emulator::NVState s {}; std::copy_n(b.begin(),10,s.mData); rtc.Load(s); }
	Bytes Registers() { Bytes b; for(unsigned i=0;i<10;++i) b.push_back(Read(uint8(i))); return b; }
	ATRTCV3021Emulator rtc; std::tm now {}; unsigned calendarReads=0;
};
}
#endif
