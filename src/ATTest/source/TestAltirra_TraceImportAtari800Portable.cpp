// Portable contracts for importing Atari800 CPU trace text.
#include <array>
#include <string>
#include <at/attest/portabletest.h>
#include <vd2/system/file.h>
#include <vd2/system/filesys.h>
#include <vd2/system/time.h>
#include <trace.h>
#include <tracecpu.h>

vdrefptr<ATTraceCollection> ATLoadTraceFromAtari800(const wchar_t *file);

namespace {
class TraceTextFile {
public:
	TraceTextFile(const char *text) {
		static uint32 sequence = 0;
		VDStringW name;
		name.sprintf(L"altirra-atari800-trace-%u-%llu-%u.txt",
			unsigned(VDGetCurrentProcessId()),
			static_cast<unsigned long long>(VDGetCurrentTick64()),
			unsigned(++sequence));
		mPath = VDGetFullPath(name.c_str());
		VDFile file(mPath.c_str(), nsVDFile::kWrite | nsVDFile::kCreateAlways);
		file.write(text, uint32(std::char_traits<char>::length(text)));
	}
	~TraceTextFile() { VDRemoveFile(mPath.c_str()); }
	const wchar_t *Path() const { return mPath.c_str(); }
private:
	VDStringW mPath;
};

ATTraceChannelCPUHistory *GetCPUHistory(const ATTraceCollection& trace) {
	ATTraceGroup *group = trace.GetGroupByType(kATTraceGroupType_CPUHistory);
	return group && group->GetChannelCount() == 1
		? static_cast<ATTraceChannelCPUHistory *>(group->GetChannel(0)->AsInterface(ATTraceChannelCPUHistory::kTypeID))
		: nullptr;
}
}

bool ATTestAltirraTraceImportAtari800WinPlus(ATPortableTestContext& context) {
	TraceTextFile file(
		"261 101 09B5 LDA $D20E ;IRQST      ; 4cyc ; A=ff S=e5 X=02 Y=00 P=NV*B-I--\n"
		"261 105 09B7 LDA $D20E ;IRQST      ; 4cyc ; A=fe S=e5 X=02 Y=00 P=NV*B-I--\n"
		"261 109 09B9 LDA $D20E ;IRQST      ; 4cyc ; A=fd S=e5 X=02 Y=00 P=NV*B-I--\n");
	vdrefptr<ATTraceCollection> trace = ATLoadTraceFromAtari800(file.Path());
	AT_PORTABLE_TEST_ASSERT(context, trace != nullptr);
	auto *history = GetCPUHistory(*trace);
	AT_PORTABLE_TEST_ASSERT(context, history && history->GetEventCount() == 2);
	const auto cursor = history->StartHistoryIteration(0, 0);
	std::array<const ATCPUHistoryEntry *, 2> entries {};
	AT_PORTABLE_TEST_ASSERT(context, history->ReadHistoryEvents(cursor, entries.data(), 0, 2) == 2);
	AT_PORTABLE_TEST_ASSERT(context, entries[0]->mPC == 0x09B5 && entries[0]->mA == 0xFF);
	AT_PORTABLE_TEST_ASSERT(context, entries[0]->mOpcode[0] == 0xAD && entries[0]->mOpcode[1] == 0x0E && entries[0]->mOpcode[2] == 0xD2);
	AT_PORTABLE_TEST_ASSERT(context, entries[1]->mPC == 0x09B7 && entries[1]->mA == 0xFE);
	return true;
}

bool ATTestAltirraTraceImportAtari800Five(ATPortableTestContext& context) {
	TraceTextFile file(
		"  0  52 A=F7 X=8B Y=FC S=FF P=N-*--I-- PC=C2AE: D0 FD     BNE $C2AD\n"
		"  0  56 A=F6 X=8B Y=FC S=FF P=N-*--I-- PC=C2AD: D0 FD     BNE $C2AD\n"
		"  0  60 A=F5 X=8B Y=FC S=FF P=N-*--I-- PC=C2AC: D0 FD     BNE $C2AD\n");
	vdrefptr<ATTraceCollection> trace = ATLoadTraceFromAtari800(file.Path());
	AT_PORTABLE_TEST_ASSERT(context, trace != nullptr);
	auto *history = GetCPUHistory(*trace);
	AT_PORTABLE_TEST_ASSERT(context, history && history->GetEventCount() == 2);
	const auto cursor = history->StartHistoryIteration(0, 0);
	std::array<const ATCPUHistoryEntry *, 2> entries {};
	AT_PORTABLE_TEST_ASSERT(context, history->ReadHistoryEvents(cursor, entries.data(), 0, 2) == 2);
	AT_PORTABLE_TEST_ASSERT(context, entries[0]->mPC == 0xC2AE && entries[0]->mA == 0xF7);
	AT_PORTABLE_TEST_ASSERT(context, entries[0]->mOpcode[0] == 0xD0 && entries[0]->mOpcode[1] == 0xFD);
	AT_PORTABLE_TEST_ASSERT(context, entries[1]->mPC == 0xC2AD && entries[1]->mA == 0xF6);
	return true;
}

bool ATTestAltirraTraceImportAtari800SkipsInvalidLines(ATPortableTestContext& context) {
	TraceTextFile file("Atari800 trace\n261 101 XXXX LDA $D20E ;IRQST      ; 4cyc ; A=ff S=e5 X=02 Y=00 P=NV*B-I--\n");
	vdrefptr<ATTraceCollection> trace = ATLoadTraceFromAtari800(file.Path());
	AT_PORTABLE_TEST_ASSERT(context, trace && !GetCPUHistory(*trace));
	AT_PORTABLE_TEST_ASSERT(context, trace->GetGroupCount() == 1 && trace->GetGroup(0)->GetChannelCount() == 3);
	return true;
}
