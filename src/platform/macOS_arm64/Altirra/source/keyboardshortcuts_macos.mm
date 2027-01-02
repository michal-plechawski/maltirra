#include <keyboardshortcuts_macos.h>
#include <keyboardinput_macos.h>
#include <algorithm>
#include <string>
#include <vector>

namespace {
bool HasCommandModifier(const ATNativeInputEvent& event) {
	return (event.mModifiers&kATNativeInputCommand)!=0;
}
}

class ATMacKeyboardShortcutsImpl final : public vdrefcounted<ATMacKeyboardShortcuts> {
public:
	void Attach(const ATMacKeyboardShortcutsHostServices& host) override {
		const vdrefptr<ATMacKeyboardShortcuts> pin(this);
		const uint64 generation=++mGeneration;
		mbAttached=false;
		ReleaseActive(generation);
		if(generation==mGeneration && !mbDetaching) { mHost=host; mbAttached=true; }
	}
	void Detach() override {
		const vdrefptr<ATMacKeyboardShortcuts> pin(this);
		if(mbDetaching) return;
		mbDetaching=true;
		mbAttached=false;
		const uint64 generation=++mGeneration;
		ReleaseActive(generation);
		mHost={};
		mbDetaching=false;
	}
	bool HandleInput(const ATNativeInputEvent& event,ATUIAccelContext context) override {
		const vdrefptr<ATMacKeyboardShortcuts> pin(this);
		if(!mbAttached || mbDetaching || (event.mType!=ATNativeInputType::KeyDown && event.mType!=ATNativeInputType::KeyUp)) return false;
		const ATMacKeyboardKey key=ATTranslateMacKeyboardKey(event.mNativeKeyCode);
		if(!key.mVirtualKey) return false;
		const auto active=std::find_if(mActive.begin(),mActive.end(),[&](const ActiveShortcut& item) { return item.mNativeCode==event.mNativeKeyCode; });
		if(event.mType==ATNativeInputType::KeyDown) {
			// Command belongs to AppKit's native key equivalents. Existing matched
			// downs are still consumed so a repeat cannot leak into guest input.
			if(HasCommandModifier(event)) return active!=mActive.end();
			const uint8 modifiers=ATGetKeyboardAcceleratorModifiers(
				(event.mModifiers&kATNativeInputAlt)!=0,
				(event.mModifiers&kATNativeInputControl)!=0,
				(event.mModifiers&kATNativeInputShift)!=0,
				key.mbExtended,false);
			const VDUIAccelerator accelerator { key.mVirtualKey,modifiers };
			const ATKeyboardAcceleratorMatch match=mAccelerators.Resolve(context,accelerator);
			if(!match.mpEntry) return match.mbConsumed || active!=mActive.end();
			if(match.mpEntry->mAccel.mModifiers&VDUIAccelerator::kModUp) return true;
			const std::string command=match.mpEntry->mpCommand ? match.mpEntry->mpCommand : "";
			std::string pairedUp;
			VDUIAccelerator upAccelerator=accelerator;
			upAccelerator.mModifiers|=VDUIAccelerator::kModUp;
			const ATKeyboardAcceleratorMatch upMatch=mAccelerators.Resolve(context,upAccelerator);
			if(upMatch.mpEntry && upMatch.mpEntry->mpCommand) pairedUp=upMatch.mpEntry->mpCommand;
			if(active==mActive.end()) mActive.push_back({event.mNativeKeyCode,context,modifiers,std::move(pairedUp)});
			const auto callback=mHost.mpExecuteCommand;
			if(callback && !command.empty()) callback(command.c_str());
			return true;
		}

		if(active!=mActive.end()) {
			std::string command=std::move(active->mUpCommand);
			mActive.erase(active);
			if(!command.empty()) Execute(command);
			return true;
		}

		// A Command-modified key-up without a matching down is left to Cocoa.
		if(HasCommandModifier(event)) return false;
		// Caps Lock is delivered as two latch transitions; the off transition may
		// release an active pair above, but must never trigger an up-only command.
		if(event.mNativeKeyCode==0x39) return false;
		const uint8 modifiers=ATGetKeyboardAcceleratorModifiers(
			(event.mModifiers&kATNativeInputAlt)!=0,
			(event.mModifiers&kATNativeInputControl)!=0,
			(event.mModifiers&kATNativeInputShift)!=0,
			key.mbExtended,true);
		const ATKeyboardAcceleratorMatch match=mAccelerators.Resolve(context,{key.mVirtualKey,modifiers});
		if(match.mpEntry && (match.mpEntry->mAccel.mModifiers&VDUIAccelerator::kModUp)) {
			Execute(match.mpEntry->mpCommand ? match.mpEntry->mpCommand : "");
			return true;
		}
		return match.mbConsumed;
	}
	void ReleaseAll() override {
		const vdrefptr<ATMacKeyboardShortcuts> pin(this);
		const uint64 generation=++mGeneration;
		ReleaseActive(generation);
	}
	const ATKeyboardAccelerators& GetAccelerators() const override { return mAccelerators; }
	void SetAccelerators(const ATKeyboardAccelerators& accelerators) override {
		const vdrefptr<ATMacKeyboardShortcuts> pin(this);
		ATKeyboardAccelerators copy=accelerators;
		const uint64 generation=++mGeneration;
		ReleaseActive(generation);
		if(generation==mGeneration) mAccelerators=copy;
	}
private:
	struct ActiveShortcut {
		uint32 mNativeCode=0;
		ATUIAccelContext mContext=kATUIAccelContext_Display;
		uint8 mModifiers=0;
		std::string mUpCommand;
	};
	void Execute(const std::string& command) {
		if(command.empty()) return;
		const auto callback=mHost.mpExecuteCommand;
		if(callback) callback(command.c_str());
	}
	void ReleaseActive(uint64 generation) {
		std::vector<ActiveShortcut> active=std::move(mActive);
		mActive.clear();
		const auto callback=mHost.mpExecuteCommand;
		if(!callback) return;
		for(const auto& item:active) {
			if(generation!=mGeneration) break;
			if(!item.mUpCommand.empty()) callback(item.mUpCommand.c_str());
		}
	}

	ATKeyboardAccelerators mAccelerators;
	ATMacKeyboardShortcutsHostServices mHost;
	std::vector<ActiveShortcut> mActive;
	uint64 mGeneration=0;
	bool mbAttached=false,mbDetaching=false;
};

vdrefptr<ATMacKeyboardShortcuts> ATCreateMacKeyboardShortcuts() {
	return vdmakerefptr(new ATMacKeyboardShortcutsImpl);
}
