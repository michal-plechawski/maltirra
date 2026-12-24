// Shared device-indicator state for the Windows HUD and native macOS views.
#ifndef f_AT_UISTATUS_H
#define f_AT_UISTATUS_H
#include <array>
#include <vector>
#include <vd2/system/VDString.h>
#include "uirender.h"

struct ATUIStatusSnapshot {
	struct Disk { bool visible=false,active=false,counterVisible=false; uint32 counter=0,color=0; sint32 leds=-1; };
	struct Activity { bool visible=false; uint8 read=0,write=0; bool operator==(const Activity&) const = default; };
	struct Error { uint32 source=0,expires=0; VDStringW text; };
	std::array<Disk,15> disks;
	Activity host,pcLink;
	bool cassetteActive=false,cassetteVisible=false,cassetteRecord=false;
	VDStringW cassetteText;
	bool ideVisible=false,flashVisible=false,recordingVisible=false;
	VDStringW ideText,recordingText,message;
	std::array<sint32,2> cartridgeColors {-1,-1};
	int messagePriority=-1;
	std::vector<Error> errors;
};

// Machine/UI thread only. AdvanceFrame retains the original frame-based hold
// durations. Poll expires wall-clock notifications without advancing the machine.
class ATUIStatusModel final : public IATDeviceIndicatorManager {
public:
	explicit ATUIStatusModel(vdfunction<uint32()> clock={});
	const ATUIStatusSnapshot& GetSnapshot() const { return mView; }
	void AdvanceFrame();
	void Poll();
	void SetMessage(IATUIRenderer::StatusPriority priority,const wchar_t *text);
	void ClearMessage(IATUIRenderer::StatusPriority priority);

	void SetStatusFlags(uint32 flags) override;
	void ResetStatusFlags(uint32 flags,uint32 holdTime) override;
	void PulseStatusFlags(uint32 flags) override;
	void SetStatusCounter(uint32 index,uint32 value) override;
	void SetDiskLEDState(uint32 index,sint32 leds) override;
	void SetDiskMotorActivity(uint32 index,bool on) override;
	void SetDiskErrorState(uint32 index,bool on) override;
	void SetHActivity(bool write) override;
	void SetPCLinkActivity(bool write) override;
	void SetIDEActivity(bool write,uint32 lba) override;
	void SetFlashWriteActivity() override;
	void SetCartridgeActivity(sint32 color1,sint32 color2) override;
	void SetCassetteIndicatorVisible(bool visible) override;
	void SetCassettePosition(float position,float length,bool record,bool fsk) override;
	void SetRecordingPosition() override;
	void SetRecordingPositionPaused() override;
	void SetRecordingPosition(float time,sint64 bytes,bool paused) override;
	void SetModemConnection(const char *text) override;
	void SetStatusMessage(const wchar_t *text) override;
	uint32 AllocateErrorSourceId() override;
	void ClearErrors(uint32 source) override;
	void ReportError(uint32 source,const wchar_t *text) override;
private:
	void RefreshDisks();
	void RefreshMessage();
	void RefreshActivities();
	vdfunction<uint32()> mClock;
	ATUIStatusSnapshot mView;
	static constexpr uint32 kValidFlags=0x17FFF;
	uint32 mFlags=0,mHoldFlags=0,mShownFlags=0,mMotorFlags=0,mErrorFlags=0;
	std::array<uint32,17> mHolds {};
	uint8 mHRead=0,mHWrite=0,mPCRead=0,mPCWrite=0,mIDEHold=0,mFlashHold=0,mTapeHold=0;
	bool mIDERead=false,mIDEWrite=false,mTapeVisible=false;
	uint32 mLBA=0,mErrorSource=0,mStatusExpires=0;
	bool mStatusTimed=false;
	float mRecordingTime=0;
	sint64 mRecordingBytes=0;
	std::array<VDStringW,3> mMessages;
};
#endif
