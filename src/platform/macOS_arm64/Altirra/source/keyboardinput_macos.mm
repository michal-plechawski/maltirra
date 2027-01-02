#include <keyboardinput_macos.h>
#include <keyboardlayout.h>
#include <inputdefs.h>
#include <inputmanager.h>
#include <simulator.h>
#include <at/ataudio/pokey.h>
#include <at/atnativeui/nativeinput.h>
#include <keyboardmap.h>
#include <algorithm>
#include <array>
#include <set>
#include <vector>

ATMacKeyboardKey ATTranslateMacKeyboardKey(uint32 code) {
	ATMacKeyboardKey key;
	const auto set=[&](uint32 input,uint32 vk,bool extended=false) { key={input,vk,extended}; };
	switch(code) {
		case 0x00:set('A','A'); break; case 0x01:set('S','S'); break; case 0x02:set('D','D'); break; case 0x03:set('F','F'); break; case 0x04:set('H','H'); break; case 0x05:set('G','G'); break; case 0x06:set('Z','Z'); break; case 0x07:set('X','X'); break; case 0x08:set('C','C'); break; case 0x09:set('V','V'); break; case 0x0B:set('B','B'); break;
		case 0x0C:set('Q','Q'); break; case 0x0D:set('W','W'); break; case 0x0E:set('E','E'); break; case 0x0F:set('R','R'); break; case 0x10:set('Y','Y'); break; case 0x11:set('T','T'); break; case 0x1F:set('O','O'); break; case 0x20:set('U','U'); break; case 0x22:set('I','I'); break; case 0x23:set('P','P'); break; case 0x25:set('L','L'); break; case 0x26:set('J','J'); break; case 0x28:set('K','K'); break; case 0x2D:set('N','N'); break; case 0x2E:set('M','M'); break;
		case 0x12:set('1','1'); break; case 0x13:set('2','2'); break; case 0x14:set('3','3'); break; case 0x15:set('4','4'); break; case 0x16:set('6','6'); break; case 0x17:set('5','5'); break; case 0x19:set('9','9'); break; case 0x1A:set('7','7'); break; case 0x1C:set('8','8'); break; case 0x1D:set('0','0'); break;
		case 0x18:set(kATInputCode_KeyOemPlus,kATInputCode_KeyOemPlus); break; case 0x1B:set(kATInputCode_KeyOemMinus,kATInputCode_KeyOemMinus); break; case 0x1E:set(kATInputCode_KeyOem6,kATInputCode_KeyOem6); break; case 0x21:set(kATInputCode_KeyOem4,kATInputCode_KeyOem4); break; case 0x27:set(kATInputCode_KeyOem7,kATInputCode_KeyOem7); break; case 0x29:set(kATInputCode_KeyOem1,kATInputCode_KeyOem1); break; case 0x2A:set(kATInputCode_KeyOem5,kATInputCode_KeyOem5); break; case 0x2B:set(kATInputCode_KeyOemComma,kATInputCode_KeyOemComma); break; case 0x2C:set(kATInputCode_KeyOem2,kATInputCode_KeyOem2); break; case 0x2F:set(kATInputCode_KeyOemPeriod,kATInputCode_KeyOemPeriod); break; case 0x32:set(kATInputCode_KeyOem3,kATInputCode_KeyOem3); break;
		case 0x0A:set(0xE2,0xE2); break; // ISO section key (VK_OEM_102).
		case 0x5D:set(kATInputCode_KeyOem5,kATInputCode_KeyOem5); break; // JIS Yen.
		case 0x5E:set(0xE2,0xE2); break; // JIS Underscore (VK_OEM_102).
		case 0x5F:set(0x6C,0x6C); break; // JIS keypad comma (VK_SEPARATOR).
		case 0x24:set(kATInputCode_KeyReturn,kATInputCode_KeyReturn); break; case 0x30:set(kATInputCode_KeyTab,kATInputCode_KeyTab); break; case 0x31:set(kATInputCode_KeySpace,kATInputCode_KeySpace); break; case 0x33:set(kATInputCode_KeyBack,kATInputCode_KeyBack); break; case 0x35:set(kATInputCode_KeyEscape,kATInputCode_KeyEscape); break;
		case 0x38:set(kATInputCode_KeyLShift,0x10); break; case 0x3C:set(kATInputCode_KeyRShift,0x10); break;
		case 0x3B:set(kATInputCode_KeyLControl,0x11); break; case 0x3E:set(kATInputCode_KeyRControl,0x11,true); break;
		case 0x3A:set(0x12,0x12); break; case 0x3D:set(0xA5,0x12,true); break;
		case 0x37:set(0x5B,0x5B); break; case 0x36:set(0x5C,0x5C,true); break;
		case 0x39:set(0x14,0x14); break; // Caps Lock latch.
		case 0x66:set(0x19,0x19); break; // JIS Eisu (VK_KANJI).
		case 0x68:set(0x15,0x15); break; // JIS Kana (VK_KANA).
		case 0x7A:set(kATInputCode_KeyF1,kATInputCode_KeyF1); break; case 0x78:set(kATInputCode_KeyF2,kATInputCode_KeyF2); break; case 0x63:set(kATInputCode_KeyF3,kATInputCode_KeyF3); break; case 0x76:set(kATInputCode_KeyF4,kATInputCode_KeyF4); break; case 0x60:set(kATInputCode_KeyF5,kATInputCode_KeyF5); break; case 0x61:set(kATInputCode_KeyF6,kATInputCode_KeyF6); break; case 0x62:set(kATInputCode_KeyF7,kATInputCode_KeyF7); break; case 0x64:set(kATInputCode_KeyF8,kATInputCode_KeyF8); break; case 0x65:set(kATInputCode_KeyF9,kATInputCode_KeyF9); break; case 0x6D:set(kATInputCode_KeyF10,kATInputCode_KeyF10); break; case 0x67:set(kATInputCode_KeyF11,kATInputCode_KeyF11); break; case 0x6F:set(kATInputCode_KeyF12,kATInputCode_KeyF12); break;
		case 0x69:set(0x7C,0x7C); break; // F13.
		case 0x6B:set(0x7D,0x7D); break; // F14.
		case 0x71:set(0x7E,0x7E); break; // F15.
		case 0x6A:set(0x7F,0x7F); break; // F16.
		case 0x40:set(0x80,0x80); break; // F17.
		case 0x4F:set(0x81,0x81); break; // F18.
		case 0x50:set(0x82,0x82); break; // F19.
		case 0x5A:set(0x83,0x83); break; // F20.
		case 0x7B:set(kATInputCode_KeyLeft,kATInputCode_KeyLeft,true); break; case 0x7C:set(kATInputCode_KeyRight,kATInputCode_KeyRight,true); break; case 0x7D:set(kATInputCode_KeyDown,kATInputCode_KeyDown,true); break; case 0x7E:set(kATInputCode_KeyUp,kATInputCode_KeyUp,true); break;
		case 0x73:set(kATInputCode_KeyHome,kATInputCode_KeyHome,true); break; case 0x77:set(kATInputCode_KeyEnd,kATInputCode_KeyEnd,true); break; case 0x74:set(kATInputCode_KeyPrior,kATInputCode_KeyPrior,true); break; case 0x79:set(kATInputCode_KeyNext,kATInputCode_KeyNext,true); break; case 0x72:set(kATInputCode_KeyInsert,kATInputCode_KeyInsert,true); break; case 0x75:set(kATInputCode_KeyDelete,kATInputCode_KeyDelete,true); break;
		case 0x4C:set(kATInputCode_KeyNumpadEnter,kATInputCode_KeyReturn,true); break;
		case 0x41:set(kATInputCode_KeyDecimal,kATInputCode_KeyDecimal); break; case 0x43:set(kATInputCode_KeyMultiply,kATInputCode_KeyMultiply); break; case 0x45:set(kATInputCode_KeyAdd,kATInputCode_KeyAdd); break; case 0x4B:set(kATInputCode_KeyDivide,kATInputCode_KeyDivide); break; case 0x4E:set(kATInputCode_KeySubtract,kATInputCode_KeySubtract); break;
		case 0x52:set(kATInputCode_KeyNumpad0,kATInputCode_KeyNumpad0); break; case 0x53:set(kATInputCode_KeyNumpad1,kATInputCode_KeyNumpad1); break; case 0x54:set(kATInputCode_KeyNumpad2,kATInputCode_KeyNumpad2); break; case 0x55:set(kATInputCode_KeyNumpad3,kATInputCode_KeyNumpad3); break; case 0x56:set(kATInputCode_KeyNumpad4,kATInputCode_KeyNumpad4); break; case 0x57:set(kATInputCode_KeyNumpad5,kATInputCode_KeyNumpad5); break; case 0x58:set(kATInputCode_KeyNumpad6,kATInputCode_KeyNumpad6); break; case 0x59:set(kATInputCode_KeyNumpad7,kATInputCode_KeyNumpad7); break; case 0x5B:set(kATInputCode_KeyNumpad8,kATInputCode_KeyNumpad8); break; case 0x5C:set(kATInputCode_KeyNumpad9,kATInputCode_KeyNumpad9); break;
		case 0x47:set(0x0C,0x0C); break; // Clear.
		default:break;
	}
	return key;
}

namespace {
bool Has(uint32 flags,uint32 bit) { return (flags&bit)!=0; }
}

class ATMacKeyboardInputImpl final : public vdrefcounted<ATMacKeyboardInput>, public IATSchedulerCallback {
public:
	~ATMacKeyboardInputImpl() override { mbDetaching=true; ++mGeneration; ReleaseAllInternal(); mpSimulator=nullptr; mpScheduler=nullptr; mHost={}; }
	void Attach(ATSimulator& simulator,const ATMacKeyboardHostServices& host) override {
		const vdrefptr<ATMacKeyboardInput> pin(this);
		const uint64 generation=++mGeneration;
		ReleaseAllInternal();
		if(generation!=mGeneration || mbDetaching) return;
		mpSimulator=&simulator; mpScheduler=simulator.GetScheduler(); mHost=host; mOptions=ATGetDefaultKeyboardOptions(); mLayout.Rebuild(mOptions);
	}
	void Detach() override {
		const vdrefptr<ATMacKeyboardInput> pin(this);
		if(mbDetaching) return;
		mbDetaching=true; ++mGeneration; ReleaseAllInternal(); mpSimulator=nullptr; mpScheduler=nullptr; mHost={}; mbDetaching=false;
	}
	bool HandleInput(const ATNativeInputEvent& event,bool enableKeyInput) override {
		const vdrefptr<ATMacKeyboardInput> pin(this);
		if(!mpSimulator) return false;
		switch(event.mType) {
			case ATNativeInputType::KeyDown: case ATNativeInputType::KeyUp:
				if(event.mNativeKeyCode==0x39) return CapsLockTransition(event,enableKeyInput);
				return event.mType==ATNativeInputType::KeyDown?KeyDown(event,enableKeyInput):KeyUp(event);
			case ATNativeInputType::Text: return Text(event);
			default:return false;
		}
	}
	void ReleaseAll() override {
		const vdrefptr<ATMacKeyboardInput> pin(this);
		ReleaseAllInternal();
	}
	void OnScheduledEvent(uint32 id) override {
		const vdrefptr<ATMacKeyboardInput> pin(this);
		if(!id || id>mCapsPulseEvents.size()) return;
		--id;
		const uint64 generation=mCapsPulseGenerations[id];
		mCapsPulseEvents[id]=nullptr; mCapsPulseGenerations[id]=0;
		if(generation==mGeneration && mpSimulator) {
			mCapsPulseActive[id]=false;
			UpdateSpecialOutput(id);
		}
		Release(); // Release the reference owned by the now-fired scheduler event.
	}
	ATUIKeyboardOptions GetOptions() const override { return mOptions; }
	bool SetOptions(const ATUIKeyboardOptions& options) override {
		const vdrefptr<ATMacKeyboardInput> pin(this);
		if(!ATIsValidKeyboardOptions(options)) return false;
		ReleaseAll(); mOptions=options; mLayout.Rebuild(options);
		// ReleaseAll() used the old full-scan setting. Re-establish POKEY's
		// keyboard mode after changing options so full-scan special keys such
		// as Break can be observed by the guest immediately.
		if(mpSimulator) mpSimulator->GetPokey().ReleaseAllRawKeys(!mOptions.mbFullRawKeys);
		return true;
	}
	bool SetCustomMap(const uint32 *mappings,size_t count) override {
		const vdrefptr<ATMacKeyboardInput> pin(this);
		if(!mLayout.SetCustomMap(mappings,count)) return false;
		ReleaseAll(); return true;
	}
	void GetCustomMap(vdfastvector<uint32>& mappings) const override {
		mLayout.GetCustomMap(mappings);
	}
	bool CopyToCustom() override {
		const vdrefptr<ATMacKeyboardInput> pin(this);
		const auto& current=mLayout.GetCurrentMap();
		vdfastvector<uint32> copy=current;
		if(!mLayout.SetCustomMap(copy.data(),copy.size())) return false;
		ReleaseAll(); mOptions.mLayoutMode=ATUIKeyboardOptions::kLM_Custom; mLayout.Rebuild(mOptions); return true;
	}
	bool IsShiftDepressed() const override { return mbShiftDepressed; }
private:
	bool DispatchShortcut(const ATNativeInputEvent& event,uint64 generation) {
		const auto callback=mHost.mpHandleShortcut;
		if(!callback) return false;
		const bool handled=callback(event);
		return handled || generation!=mGeneration || !mpSimulator;
	}
	void ReleaseAllInternal() {
		ATSimulator *const simulator=mpSimulator;
		const uint64 generation=mGeneration;
		CancelCapsSpecialPulses();
		const auto active=std::move(mActiveKeys);
		const auto inputDowns=std::move(mInputDowns);
		const bool notifyConsole=mConsoleButtons!=0;
		mActiveKeys.clear(); mInputDowns.clear(); mPressedKeys.clear(); mShortcutSuppressedKeys.clear(); mHeldSpecialCounts={};
		mbShiftDepressed=false; mbShiftToggledPostKeyDown=false; mConsoleButtons=0;
		mbLastCR=false;
		if(simulator) {
			auto *im=simulator->GetInputManager();
			for(uint32 code:inputDowns) {
				if(mpSimulator!=simulator || generation!=mGeneration) return;
				im->OnButtonUp(0,(int)code);
			}
			if(mpSimulator!=simulator || generation!=mGeneration) return;
			auto& pokey=simulator->GetPokey();
			for(const auto& key:active) if(key.mSpecial && key.mScanCode==kATUIKeyScanCode_Break) pokey.SetBreakKeyState(false,!mOptions.mbFullRawKeys);
			pokey.SetBreakKeyState(false,!mOptions.mbFullRawKeys);
			pokey.ReleaseAllRawKeys(!mOptions.mbFullRawKeys);
			pokey.SetControlKeyState(false); pokey.SetShiftKeyState(false,!mOptions.mbFullRawKeys);
		}
		if(notifyConsole) {
			const auto callback=mHost.mpSetConsoleButtons;
			if(callback) callback(0);
		}
	}
	struct ActiveKey { uint32 mNativeCode=0,mVirtualKey=0,mScanCode=0; bool mRaw=false,mSpecial=false; };
	void SetConsoleButtons(uint8 buttons) {
		if(buttons==mConsoleButtons) return;
		mConsoleButtons=buttons;
		const auto callback=mHost.mpSetConsoleButtons;
		if(callback) callback(buttons);
	}
	void UpdateSpecialOutput(uint32 index) {
		const bool down=mHeldSpecialCounts[index] || mCapsPulseActive[index];
		if(index<3) {
			const uint8 bit=(uint8)(1u<<index);
			SetConsoleButtons(down?(mConsoleButtons|bit):(mConsoleButtons&~bit));
		} else if(mpSimulator) mpSimulator->GetPokey().SetBreakKeyState(down,!mOptions.mbFullRawKeys);
	}
	void ProcessSpecial(uint32 scanCode,bool down) {
		if(scanCode<kATUIKeyScanCode_Start || scanCode>kATUIKeyScanCode_Break || !mpSimulator) return;
		const uint32 index=scanCode-kATUIKeyScanCode_Start;
		if(down) {
			if(mHeldSpecialCounts[index]!=UINT8_MAX) ++mHeldSpecialCounts[index];
		} else if(mHeldSpecialCounts[index]) --mHeldSpecialCounts[index];
		UpdateSpecialOutput(index);
	}
	void StartCapsSpecialPulse(uint32 scanCode) {
		if(scanCode<kATUIKeyScanCode_Start || scanCode>kATUIKeyScanCode_Break || !mpSimulator || !mpScheduler) return;
		const uint32 index=scanCode-kATUIKeyScanCode_Start;
		const uint32 ticks=std::max<uint32>(1,(uint32)(mpScheduler->GetRate().asDouble()*0.035+0.5));
		if(mCapsPulseEvents[index]) mpScheduler->SetEvent(ticks,this,index+1,mCapsPulseEvents[index]);
		else {
			AddRef();
			mCapsPulseEvents[index]=mpScheduler->AddEvent(ticks,this,index+1);
			if(!mCapsPulseEvents[index]) { Release(); return; }
		}
		mCapsPulseGenerations[index]=mGeneration;
		if(!mCapsPulseActive[index]) {
			mCapsPulseActive[index]=true;
			UpdateSpecialOutput(index);
		}
	}
	void CancelCapsSpecialPulses() {
		for(size_t i=0;i<mCapsPulseEvents.size();++i) {
			ATEvent *event=mCapsPulseEvents[i];
			mCapsPulseEvents[i]=nullptr; mCapsPulseGenerations[i]=0; mCapsPulseActive[i]=false;
			if(event && mpScheduler) { mpScheduler->UnsetEvent(event); Release(); }
		}
	}
	bool CapsLockTransition(const ATNativeInputEvent& event,bool enableKeyInput) {
		const uint64 generation=mGeneration;
		const ATMacKeyboardKey key=ATTranslateMacKeyboardKey(event.mNativeKeyCode);
		const bool command=Has(event.mModifiers,kATNativeInputCommand);
		const bool alt=Has(event.mModifiers,kATNativeInputAlt);
		if(command) {
			if(event.mType==ATNativeInputType::KeyUp && !mShortcutSuppressedKeys.erase(event.mNativeKeyCode)) DispatchShortcut(event,generation);
			return true;
		}
		if(!enableKeyInput) return event.mType==ATNativeInputType::KeyUp && DispatchShortcut(event,generation);
		const bool shortcutSuppressed=event.mType==ATNativeInputType::KeyUp && mShortcutSuppressedKeys.erase(event.mNativeKeyCode)!=0;
		auto *im=mpSimulator->GetInputManager();
		const bool inputMapped=!alt && im->IsInputMapped(0,key.mInputCode);
		if(inputMapped) {
			mInputDowns.push_back(key.mInputCode);
			im->OnButtonDown(0,(int)key.mInputCode);
			if(!mpSimulator || generation!=mGeneration) return true;
			const auto down=std::find(mInputDowns.begin(),mInputDowns.end(),key.mInputCode);
			if(down!=mInputDowns.end()) mInputDowns.erase(down);
			im->OnButtonUp(0,(int)key.mInputCode);
			if(generation!=mGeneration || !mpSimulator) return true;
			if(!mOptions.mbAllowInputMapOverlap) {
				if(event.mType==ATNativeInputType::KeyDown) mShortcutSuppressedKeys.insert(event.mNativeKeyCode);
				return true;
			}
		}
		// Caps Lock is a latch pulse. Route its on transition through shortcuts,
		// but leave the second host transition (off) to the existing pulse path.
		if(!shortcutSuppressed && DispatchShortcut(event,generation)) return true;
		bool ctrl=Has(event.mModifiers,kATNativeInputControl),shift=Has(event.mModifiers,kATNativeInputShift);
		ExcludeMappedModifiers(ctrl,shift);
		uint32 scanCode=0;
		if(!mLayout.GetScanCodeForVirtualKey(key.mVirtualKey,alt,ctrl,shift,key.mbExtended,scanCode)) return true;
		if(scanCode>=kATUIKeyScanCodeFirst && scanCode<=kATUIKeyScanCodeLast) {
			StartCapsSpecialPulse(scanCode);
		} else mpSimulator->GetPokey().PushKey((uint8)scanCode,false,true,true,true);
		return true;
	}
	void UpdateCtrlShiftState() {
		if(!mpSimulator || mpSimulator->GetInputManager()->Is5200Mode()) return;
		uint8 value=0;
		for(const auto& key:mActiveKeys) if(key.mRaw && !key.mSpecial) value|=(uint8)key.mScanCode;
		const bool hasRawKey=std::any_of(mActiveKeys.begin(),mActiveKeys.end(),[](const ActiveKey& key){return key.mRaw;});
		const bool effectiveShift=GetEffectiveShiftState();
		if(!hasRawKey && effectiveShift) value=0x40;
		auto& pokey=mpSimulator->GetPokey(); pokey.SetControlKeyState((value&0x80)!=0);
		if(mOptions.mbRawKeys && !mbShiftToggledPostKeyDown) pokey.SetShiftKeyState((value&0x40)!=0,!mOptions.mbFullRawKeys);
		else pokey.SetShiftKeyState(effectiveShift,true);
	}
	bool GetEffectiveShiftState() const {
		if(!mbShiftDepressed || mOptions.mbAllowInputMapModifierOverlap || !mpSimulator) return mbShiftDepressed;
		auto *im=mpSimulator->GetInputManager();
		const bool leftMapped=im->IsInputMapped(0,kATInputCode_KeyLShift);
		const bool rightMapped=im->IsInputMapped(0,kATInputCode_KeyRShift);
		if(!leftMapped && !rightMapped) return true;
		return (!leftMapped && mPressedKeys.contains(kATInputCode_KeyLShift))
			|| (!rightMapped && mPressedKeys.contains(kATInputCode_KeyRShift));
	}
	void ExcludeMappedModifiers(bool& ctrl,bool& shift) const {
		if(mOptions.mbAllowInputMapModifierOverlap || !mpSimulator) return;
		auto *im=mpSimulator->GetInputManager();
		const auto down=[&](uint32 code) { return mPressedKeys.find(code)!=mPressedKeys.end(); };
		const bool ls=im->IsInputMapped(0,kATInputCode_KeyLShift),rs=im->IsInputMapped(0,kATInputCode_KeyRShift);
		if(shift && (ls||rs)) { shift=!ls&&down(kATInputCode_KeyLShift); if(!shift) shift=!rs&&down(kATInputCode_KeyRShift); }
		const bool lc=im->IsInputMapped(0,kATInputCode_KeyLControl),rc=im->IsInputMapped(0,kATInputCode_KeyRControl);
		if(ctrl && (lc||rc)) { ctrl=!lc&&down(kATInputCode_KeyLControl); if(!ctrl) ctrl=!rc&&down(kATInputCode_KeyRControl); }
	}
	void PushScanCode(uint32 scanCode,uint32 nativeCode,uint32 virtualKey,bool repeat) {
		// A physical key owns one held mapping until its key-up. AppKit can
		// deliver another commit for the same key; it must not leave a second
		// modifier-bearing entry behind after the one physical release.
		if((mOptions.mbRawKeys || scanCode>=kATUIKeyScanCodeFirst)
			&& std::any_of(mActiveKeys.begin(),mActiveKeys.end(),[&](const ActiveKey& key) { return key.mNativeCode==nativeCode; })) return;
		if(scanCode>=kATUIKeyScanCodeFirst && scanCode<=kATUIKeyScanCodeLast) {
			if(!repeat) { mActiveKeys.push_back({nativeCode,virtualKey,scanCode,false,true}); ProcessSpecial(scanCode,true); }
			return;
		}
		if(mOptions.mbRawKeys) {
			if(repeat) return;
			mbShiftToggledPostKeyDown=false;
			mActiveKeys.push_back({nativeCode,virtualKey,scanCode,true,false}); UpdateCtrlShiftState();
			mpSimulator->GetPokey().PushRawKey((uint8)scanCode,!mOptions.mbFullRawKeys);
		} else mpSimulator->GetPokey().PushKey((uint8)scanCode,repeat);
	}
	bool KeyDown(const ATNativeInputEvent& event,bool enableKeyInput) {
		const uint64 generation=mGeneration;
		const ATMacKeyboardKey key=ATTranslateMacKeyboardKey(event.mNativeKeyCode);
		const uint32 vk=key.mInputCode; if(!vk) return false;
		mPressedKeys.insert(vk);
		const bool isShift=vk==kATInputCode_KeyLShift || vk==kATInputCode_KeyRShift;
		if(isShift && !mbShiftDepressed) { mbShiftDepressed=true; mbShiftToggledPostKeyDown=true; UpdateCtrlShiftState(); }
		const bool alt=Has(event.mModifiers,kATNativeInputAlt|kATNativeInputCommand);
		const bool command=Has(event.mModifiers,kATNativeInputCommand);
		auto *im=mpSimulator->GetInputManager();
		if(!alt && im->IsInputMapped(0,vk)) {
			if(std::find(mInputDowns.begin(),mInputDowns.end(),vk)==mInputDowns.end()) mInputDowns.push_back(vk);
			im->OnButtonDown(0,(int)vk);
			if(!mpSimulator || generation!=mGeneration) return true;
			if(!mOptions.mbAllowInputMapOverlap) {
				mShortcutSuppressedKeys.insert(event.mNativeKeyCode);
				return true;
			}
		}
		if(mShortcutSuppressedKeys.contains(event.mNativeKeyCode)) return true;
		if(DispatchShortcut(event,generation)) return true;
		if(command || !enableKeyInput) return command;
		bool ctrl=Has(event.mModifiers,kATNativeInputControl),shift=Has(event.mModifiers,kATNativeInputShift);
		ExcludeMappedModifiers(ctrl,shift);
		uint32 scanCode=0;
		const bool mapped=mLayout.GetScanCodeForVirtualKey(key.mVirtualKey,Has(event.mModifiers,kATNativeInputAlt),ctrl,shift,key.mbExtended,scanCode);
		if(mapped) {
			PushScanCode(scanCode,event.mNativeKeyCode,vk,event.mbRepeat);
			return true;
		}
		return mOptions.mLayoutMode==ATUIKeyboardOptions::kLM_Raw;
	}
	bool KeyUp(const ATNativeInputEvent& event) {
		const uint64 generation=mGeneration;
		const ATMacKeyboardKey key=ATTranslateMacKeyboardKey(event.mNativeKeyCode);
		const uint32 vk=key.mInputCode; if(!vk) return false;
		const auto active=std::find_if(mActiveKeys.begin(),mActiveKeys.end(),[&](const ActiveKey& key){return key.mNativeCode==event.mNativeKeyCode;});
		const bool hadActive=active!=mActiveKeys.end();
		if(hadActive) {
			const ActiveKey key=*active;
			mActiveKeys.erase(active);
			if(key.mRaw && mpSimulator) mpSimulator->GetPokey().ReleaseRawKey((uint8)key.mScanCode,!mOptions.mbFullRawKeys);
			if(key.mSpecial && mpSimulator) ProcessSpecial(key.mScanCode,false);
			if(generation!=mGeneration) return true;
			UpdateCtrlShiftState();
		}
		if(!mpSimulator) return true;
		auto *im=mpSimulator->GetInputManager();
		const bool mappedInput=im->IsInputMapped(0,vk);
		if(mappedInput) {
			auto it=std::find(mInputDowns.begin(),mInputDowns.end(),vk); if(it!=mInputDowns.end()) mInputDowns.erase(it);
			im->OnButtonUp(0,(int)vk);
			if(generation!=mGeneration || !mpSimulator) return true;
		}
		mPressedKeys.erase(vk);
		if(vk==kATInputCode_KeyLShift || vk==kATInputCode_KeyRShift) { mbShiftDepressed=mPressedKeys.contains(kATInputCode_KeyLShift)||mPressedKeys.contains(kATInputCode_KeyRShift); mbShiftToggledPostKeyDown=true; UpdateCtrlShiftState(); }
		if(mShortcutSuppressedKeys.erase(event.mNativeKeyCode)) return true;
		if(DispatchShortcut(event,generation)) return true;
		const bool alt=Has(event.mModifiers,kATNativeInputAlt|kATNativeInputCommand);
		if(alt && !mOptions.mbAllowInputMapOverlap && mappedInput) return true;
		if(Has(event.mModifiers,kATNativeInputCommand)) return true;
		return hadActive;
	}
	bool Text(const ATNativeInputEvent& event) {
		if(!event.mbHasKeyOrigin) {
			if(event.mbIsTextInputCommit) {
				uint32 scanCode=0;
				if(mLayout.GetScanCodeForCharacter32(event.mCodePoint,scanCode)) {
					mbLastCR=false;
					if(scanCode>=kATUIKeyScanCodeFirst && scanCode<=kATUIKeyScanCodeLast) StartCapsSpecialPulse(scanCode);
					else mpSimulator->GetPokey().PushKey((uint8)scanCode,false,true,true,true);
					return true;
				}
				if(mOptions.mLayoutMode==ATUIKeyboardOptions::kLM_Custom) return true;
			}
			if(event.mCodePoint=='\n' && mbLastCR) { mbLastCR=false; return true; }
			mbLastCR=event.mCodePoint=='\r';
			uint8 textScanCode=0;
			if(ATUIGetTextScanCode(event.mCodePoint,false,textScanCode)) mpSimulator->GetPokey().PushKey(textScanCode,false,true,false,true);
			else {
				const auto callback=mHost.mpStatusMessage;
				if(callback) callback(L"This character is not available on the Atari keyboard.");
			}
			return true;
		}
		mbLastCR=false;
		uint32 scanCode=0; if(!mLayout.GetScanCodeForCharacter32(event.mCodePoint,scanCode)) return true;
		if(scanCode>=kATUIKeyScanCodeFirst && scanCode<=kATUIKeyScanCodeLast) {
			PushScanCode(scanCode,event.mNativeKeyCode,0,event.mbRepeat);
			return true;
		}
		if(mOptions.mbRawKeys) {
			PushScanCode(scanCode,event.mNativeKeyCode,0,event.mbRepeat); return true;
		}
		mpSimulator->GetPokey().PushKey((uint8)scanCode,event.mbRepeat,true,true,true); return true;
	}
	ATSimulator *mpSimulator=nullptr;
	ATScheduler *mpScheduler=nullptr;
	ATMacKeyboardHostServices mHost;
	ATUIKeyboardOptions mOptions=ATGetDefaultKeyboardOptions();
	ATKeyboardLayout mLayout;
	std::vector<ActiveKey> mActiveKeys;
	std::vector<uint32> mInputDowns;
	std::set<uint32> mPressedKeys;
	std::set<uint32> mShortcutSuppressedKeys;
	uint8 mConsoleButtons=0;
	std::array<ATEvent *,4> mCapsPulseEvents {};
	std::array<uint64,4> mCapsPulseGenerations {};
	std::array<bool,4> mCapsPulseActive {};
	std::array<uint8,4> mHeldSpecialCounts {};
	uint64 mGeneration=0;
	bool mbShiftDepressed=false,mbShiftToggledPostKeyDown=false;
	bool mbDetaching=false;
	bool mbLastCR=false;
};

vdrefptr<ATMacKeyboardInput> ATCreateMacKeyboardInput() { return vdrefptr<ATMacKeyboardInput>(new ATMacKeyboardInputImpl); }
