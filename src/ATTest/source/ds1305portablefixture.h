// Bit-level SPI host for the production DS1305; no clock emulation here.
#ifndef f_ATTEST_DS1305PORTABLEFIXTURE_H
#define f_ATTEST_DS1305PORTABLEFIXTURE_H
#include <algorithm>
#include <array>
#include <string>
#include <vector>
#include <at/atcore/consoleoutput.h>
#include <at/atemulation/rtcds1305.h>
namespace DS1305Portable {
using Bytes = std::vector<uint8>;
struct Bus {
	explicit Bus(bool high=false) : idle(high) {
		rtc.Init(); now.tm_year=124; now.tm_mon=1; now.tm_mday=29; now.tm_wday=4; now.tm_hour=23; now.tm_min=58; now.tm_sec=47;
		rtc.SetTimeProvider([this] { ++calendarReads; return now; });
	}
	void Begin(uint8 address) { End(); rtc.WriteState(true,idle,false); Send(address); }
	void End() { rtc.WriteState(false,idle,false); }
	void Bit(bool v) { rtc.WriteState(true,!idle,v); rtc.WriteState(true,idle,v); }
	void Send(uint8 v) { for(unsigned b=0;b<8;++b) Bit((v&(0x80>>b))!=0); }
	uint8 Receive() { uint8 v=0; for(unsigned b=0;b<8;++b) { rtc.WriteState(true,!idle,false); v=uint8((v<<1)|(rtc.ReadState()?1:0)); rtc.WriteState(true,idle,false); } return v; }
	void Write(uint8 address,const Bytes& bytes) { Begin(uint8(address|0x80)); for(auto v:bytes) Send(v); End(); }
	void Write(uint8 address,uint8 v) { Write(address,Bytes{v}); }
	Bytes Read(uint8 address,unsigned count) { Begin(address); Bytes v(count); for(auto& c:v) c=Receive(); End(); return v; }
	uint8 Read(uint8 address) { return Read(address,1)[0]; }
	std::array<uint8,0x72> Save() const { std::array<uint8,0x72> v {}; rtc.Save(v.data()); return v; }
	ATRTCDS1305Emulator rtc; std::tm now {}; unsigned calendarReads=0; bool idle=false;
};
struct Text final : ATConsoleOutput { std::string value; void WriteLine(const char *s) override { value+=s; value+='\n'; } };
}
#endif
