#include <at/attest/portabletest.h>
#include <inputmanager.h>
#include <inputmap.h>
#include <mouseinput.h>
#include <cmath>
#include <cwchar>
#include "simulatorportablefixture.h"

using ATSimulatorTest::Machine;

static vdrefptr<ATInputMap> MakeLightPenMap(bool beam, bool wheel, bool buttons) {
	vdrefptr<ATInputMap> map(new ATInputMap);
	map->SetName(L"Portable mouse router light pen");
	const uint32 controller = map->AddController(kATInputControllerType_LightPen, 0);
	if (beam) {
		map->AddMapping(kATInputCode_MouseBeamX, controller, kATInputTrigger_Axis0);
		map->AddMapping(kATInputCode_MouseBeamY, controller, kATInputTrigger_Axis0 + 1);
	}
	if (wheel) {
		map->AddMapping(kATInputCode_MouseWheelUp, controller, kATInputTrigger_Axis0);
		map->AddMapping(kATInputCode_MouseHWheelLeft, controller, kATInputTrigger_Axis0 + 1);
	}
	if (buttons) {
		map->AddMapping(kATInputCode_MouseLMB, controller, kATInputTrigger_Button0 + 2);
		map->AddMapping(kATInputCode_MouseRMB, controller, kATInputTrigger_Button0 + 2);
		map->AddMapping(kATInputCode_MouseMMB, controller, kATInputTrigger_Button0 + 2);
		map->AddMapping(kATInputCode_MouseX1B, controller, kATInputTrigger_Button0 + 2);
		map->AddMapping(kATInputCode_MouseX2B, controller, kATInputTrigger_Button0 + 2);
	}
	return map;
}

static bool GetSinglePointer(ATPortableTestContext& context,Machine& machine,ATInputPointerInfo& pointer) {
	vdfastvector<ATInputPointerInfo> pointers;
	machine.sim->GetInputManager()->GetPointers(pointers);
	AT_PORTABLE_TEST_ASSERT(context,pointers.size()==1);
	pointer=pointers.front();
	return true;
}

bool ATTestAltirraMouseInputGeometry(ATPortableTestContext& context) {
	const vdrect32 area(10,20,110,70);
	AT_PORTABLE_TEST_ASSERT(context,ATMapMousePadPosition(area,{10,20})==vdpoint32(-65536,-65536));
	AT_PORTABLE_TEST_ASSERT(context,ATMapMousePadPosition(area,{109,69})==vdpoint32(65536,65536));
	AT_PORTABLE_TEST_ASSERT(context,ATMapMousePadPosition(vdrect32(4,8,5,9),{4,8})==vdpoint32(0,0));
	AT_PORTABLE_TEST_ASSERT(context,ATMapMouseVirtualStickPosition(vdrect32(),{0,0})==vdpoint32(0,0));
	const vdrect32 square(10,20,110,120);
	AT_PORTABLE_TEST_ASSERT(context,ATMapMouseVirtualStickPosition(square,{10,20})==vdpoint32(-131072,-131072));
	AT_PORTABLE_TEST_ASSERT(context,ATMapMouseVirtualStickPosition(square,{109,119})==vdpoint32(131072,131072));
	// Pixel centers span 198 by 99 logical units, so the wide axis doubles.
	const vdpoint32 wide=ATMapMouseVirtualStickPosition(vdrect32(10,20,209,120),{208,119});
	AT_PORTABLE_TEST_ASSERT(context,wide.x==262144&&wide.y==131072);
	const vdpoint32 tall=ATMapMouseVirtualStickPosition(vdrect32(10,20,110,219),{109,218});
	AT_PORTABLE_TEST_ASSERT(context,tall.x==131072&&tall.y==262144);
	AT_PORTABLE_TEST_ASSERT(context,ATMapMouseVirtualStickPosition(vdrect32(4,8,5,108),{4,107})==vdpoint32(0,0));
	AT_PORTABLE_TEST_ASSERT(context,ATMapMouseVirtualStickPosition(vdrect32(4,8,104,9),{103,8})==vdpoint32(0,0));
	return true;
}

bool ATTestAltirraMouseInputCaptureAndActiveMap(ATPortableTestContext& context) {
	Machine machine;
	ATInputManager *manager=machine.sim->GetInputManager();
	manager->RemoveAllInputMaps();
	ATMouseInput mouse;
	mouse.Attach(manager);
	ATMouseInputGeometry geometry;
	geometry.mPadArea=vdrect32(0,0,320,240);
	ATNativeInputEvent down;
	down.mType=ATNativeInputType::PointerDown;
	down.mButton=0;
	AT_PORTABLE_TEST_ASSERT(context,!manager->IsMouseMapped()&&!mouse.HandleEvent(down,true,geometry).mbHandled);
	manager->ResetToDefaults();
	AT_PORTABLE_TEST_ASSERT(context,!manager->IsMouseMapped());
	vdrefptr<ATInputMap> stMouse;
	for(uint32 i=0;i<manager->GetInputMapCount();++i) {
		vdrefptr<ATInputMap> candidate;
		if(manager->GetInputMapByIndex(i,~candidate)&&!std::wcscmp(candidate->GetName(),L"Mouse -> ST Mouse (port 1)")) { stMouse=candidate; break; }
	}
	AT_PORTABLE_TEST_ASSERT(context,stMouse!=nullptr);
	manager->ActivateInputMap(stMouse,true);
	AT_PORTABLE_TEST_ASSERT(context,manager->IsMouseMapped()&&mouse.IsAutoCapture());
	const ATMouseInputResult capture=mouse.HandleEvent(down,true,geometry);
	AT_PORTABLE_TEST_ASSERT(context,capture.mbHandled&&capture.mbCapture&&!mouse.IsCaptured());
	mouse.SetCaptured(true);
	AT_PORTABLE_TEST_ASSERT(context,mouse.IsCaptured());
	AT_PORTABLE_TEST_ASSERT(context,mouse.HandleEvent(down,true,geometry).mbHandled);
	ATNativeInputEvent up=down;
	up.mType=ATNativeInputType::PointerUp;
	up.mModifiers=kATNativeInputAlt;
	up.mPosition={900,900};
	AT_PORTABLE_TEST_ASSERT(context,mouse.HandleEvent(up,false,geometry).mbHandled);
	AT_PORTABLE_TEST_ASSERT(context,mouse.HandleEvent(down,true,geometry).mbHandled);
	ATNativeInputEvent middle=down;
	middle.mButton=2;
	const ATMouseInputResult release=mouse.HandleEvent(middle,false,geometry);
	AT_PORTABLE_TEST_ASSERT(context,release.mbHandled&&release.mbRelease&&!mouse.IsCaptured());
	mouse.SetCaptured(false);
	AT_PORTABLE_TEST_ASSERT(context,!mouse.IsCaptured());
	return true;
}

bool ATTestAltirraMouseInputAbsoluteButtonsAndRelease(ATPortableTestContext& context) {
	Machine machine;
	ATInputManager *manager=machine.sim->GetInputManager();
	manager->RemoveAllInputMaps();
	vdrefptr<ATInputMap> map=MakeLightPenMap(true,false,true);
	manager->AddInputMap(map);
	manager->ActivateInputMap(map,true);
	ATMouseInput mouse;
	mouse.Attach(manager);
	mouse.SetAutoCapture(false);
	ATMouseInputGeometry geometry;
	geometry.mPadArea=vdrect32(20,30,220,130);
	geometry.mpMapToBeam=[](vdfloat2& point) {
		point={128.0f+(point.x-20)*0.4f,128.0f+(point.y-30)*0.4f};
		return true;
	};
	ATNativeInputEvent move;
	move.mType=ATNativeInputType::PointerMove;
	move.mPosition={120,80};
	AT_PORTABLE_TEST_ASSERT(context,mouse.HandleEvent(move,true,geometry).mbHandled);
	ATInputPointerInfo pointer;
	AT_PORTABLE_TEST_ASSERT(context,GetSinglePointer(context,machine,pointer));
	AT_PORTABLE_TEST_ASSERT(context,std::abs(pointer.mPos.x-168.0f)<0.02f&&std::abs(pointer.mPos.y-148.0f)<0.02f&&!pointer.mbPressed);
	for(uint32 button=0;button<5;++button) {
		ATNativeInputEvent down;
		down.mType=ATNativeInputType::PointerDown;
		down.mButton=button;
		down.mPosition=move.mPosition;
		AT_PORTABLE_TEST_ASSERT(context,mouse.HandleEvent(down,true,geometry).mbHandled);
	}
	AT_PORTABLE_TEST_ASSERT(context,GetSinglePointer(context,machine,pointer)&&pointer.mbPressed);
	mouse.ReleaseButtons();
	AT_PORTABLE_TEST_ASSERT(context,GetSinglePointer(context,machine,pointer)&&!pointer.mbPressed);
	return true;
}

bool ATTestAltirraMouseInputRelativeAndAlt(ATPortableTestContext& context) {
	Machine machine;
	ATInputManager *manager=machine.sim->GetInputManager();
	manager->RemoveAllInputMaps();
	vdrefptr<ATInputMap> map=MakeLightPenMap(false,false,true);
	map->AddMapping(kATInputCode_MouseHoriz,0,kATInputTrigger_Axis0);
	manager->AddInputMap(map);
	manager->ActivateInputMap(map,true);
	ATMouseInput mouse;
	mouse.Attach(manager);
	mouse.SetCaptured(true);
	ATMouseInputGeometry geometry;
	geometry.mPadArea=vdrect32(0,0,100,100);
	ATNativeInputEvent move;
	move.mType=ATNativeInputType::PointerMove;
	move.mModifiers=kATNativeInputAlt;
	move.mPosition={50,50};
	move.mbHasRelativeMotion=true;
	move.mDeltaX=2.5f;
	AT_PORTABLE_TEST_ASSERT(context,!mouse.HandleEvent(move,true,geometry).mbHandled);
	move.mModifiers=0;
	AT_PORTABLE_TEST_ASSERT(context,mouse.HandleEvent(move,true,geometry).mbHandled);
	ATInputPointerInfo pointer;
	AT_PORTABLE_TEST_ASSERT(context,GetSinglePointer(context,machine,pointer));
	const float first=pointer.mPos.x;
	move.mDeltaX=0.5f;
	AT_PORTABLE_TEST_ASSERT(context,mouse.HandleEvent(move,true,geometry).mbHandled);
	AT_PORTABLE_TEST_ASSERT(context,GetSinglePointer(context,machine,pointer)&&pointer.mPos.x>first);
	ATNativeInputEvent leave;
	leave.mType=ATNativeInputType::PointerLeave;
	AT_PORTABLE_TEST_ASSERT(context,mouse.HandleEvent(leave,true,geometry).mbHandled==false&&mouse.IsCaptured());
	return true;
}

bool ATTestAltirraMouseInputWheelFractions(ATPortableTestContext& context) {
	Machine machine;
	ATInputManager *manager=machine.sim->GetInputManager();
	manager->RemoveAllInputMaps();
	vdrefptr<ATInputMap> map=MakeLightPenMap(false,true,false);
	manager->AddInputMap(map);
	manager->ActivateInputMap(map,true);
	ATMouseInput mouse;
	mouse.Attach(manager);
	ATMouseInputGeometry geometry;
	ATInputPointerInfo pointer;
	AT_PORTABLE_TEST_ASSERT(context,GetSinglePointer(context,machine,pointer));
	const float initialX=pointer.mPos.x,initialY=pointer.mPos.y;
	ATNativeInputEvent scroll;
	scroll.mType=ATNativeInputType::Scroll;
	AT_PORTABLE_TEST_ASSERT(context,!mouse.HandleEvent(scroll,true,geometry).mbHandled);
	scroll.mbPreciseScroll=true;
	// AppKit raw positive on both axes is physical up/left; Core uses negative
	// for those directions. A half-notch should deliver a real half-step.
	scroll.mScrollX=5.0f;
	scroll.mScrollY=5.0f;
	AT_PORTABLE_TEST_ASSERT(context,mouse.HandleEvent(scroll,true,geometry).mbHandled);
	AT_PORTABLE_TEST_ASSERT(context,GetSinglePointer(context,machine,pointer)&&pointer.mPos.x>initialX&&pointer.mPos.y>initialY);
	const float halfStepX=pointer.mPos.x,halfStepY=pointer.mPos.y;
	AT_PORTABLE_TEST_ASSERT(context,mouse.HandleEvent(scroll,true,geometry).mbHandled);
	AT_PORTABLE_TEST_ASSERT(context,GetSinglePointer(context,machine,pointer)&&pointer.mPos.x>halfStepX&&pointer.mPos.y>halfStepY);
	const float finalX=pointer.mPos.x,finalY=pointer.mPos.y;
	scroll.mbScrollDirectionInverted=true;
	// A mapped wheel consumes either direction; only the bound up/left impulses
	// move this controller, so the inverted event must leave its axes unchanged.
	AT_PORTABLE_TEST_ASSERT(context,mouse.HandleEvent(scroll,true,geometry).mbHandled);
	AT_PORTABLE_TEST_ASSERT(context,GetSinglePointer(context,machine,pointer)&&std::abs(pointer.mPos.x-finalX)<0.02f&&std::abs(pointer.mPos.y-finalY)<0.02f);
	scroll.mbScrollDirectionInverted=false;
	AT_PORTABLE_TEST_ASSERT(context,!mouse.HandleEvent(scroll,false,geometry).mbHandled);
	scroll.mModifiers=kATNativeInputControl;
	AT_PORTABLE_TEST_ASSERT(context,!mouse.HandleEvent(scroll,true,geometry).mbHandled);
	manager->Poll(0);
	AT_PORTABLE_TEST_ASSERT(context,GetSinglePointer(context,machine,pointer)&&std::abs(pointer.mPos.x-finalX)<0.02f&&std::abs(pointer.mPos.y-finalY)<0.02f);
	return true;
}
