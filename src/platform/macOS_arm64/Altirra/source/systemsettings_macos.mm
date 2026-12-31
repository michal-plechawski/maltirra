#import <AppKit/AppKit.h>
#include <systemsettings_macos.h>
#include <vd2/system/Error.h>
#include <algorithm>
#include <vector>

class ATMacSystemSettingsImpl;
@interface ATMacSystemSettingsActions : NSObject<NSWindowDelegate> {
@public
	ATMacSystemSettingsImpl *owner;
}
-(void)activate:(id)sender;
-(void)openSubmenu:(id)sender;
-(void)parentWillClose:(NSNotification *)notification;
@end
@interface ATMacSystemSettingsButton : NSButton {
	NSMenuItem *mSourceItem;
	id mRepresentedObject;
}
@property(nonatomic,retain) NSMenuItem *sourceItem;
@property(nonatomic,retain) id representedObject;
@end

namespace {
struct NSObjectPin {
	explicit NSObjectPin(id object) : mpObject([object retain]) {}
	~NSObjectPin() { [mpObject release]; }
	id mpObject;
};

NSButton *CreateMenuButton(NSView *parent,NSMenuItem *source,CGFloat x,CGFloat y,CGFloat width,CGFloat height,
	ATMacSystemSettingsActions *actions,SEL selector) {
	ATMacSystemSettingsButton *button=[[[ATMacSystemSettingsButton alloc] initWithFrame:NSMakeRect(x,y,width,height)] autorelease];
	button.title=source.title ?: @"";
	button.bezelStyle=NSBezelStyleRounded;
	button.identifier=source.identifier;
	button.tag=source.tag;
	button.state=source.state;
	button.enabled=source.enabled;
	button.sourceItem=source;
	button.representedObject=source.representedObject;
	button.target=actions;
	button.action=selector;
	[parent addSubview:button];
	return button;
}
}

class ATMacSystemSettingsImpl final : public vdrefcounted<ATMacSystemSettings> {
public:
	~ATMacSystemSettingsImpl() override { Detach(); }

	void Attach(void *parentWindow,void *settingsMenu) override {
		if(mParentWindow || mSettingsMenu) throw MyError("The system settings window is already attached.");
		NSWindow *parent=(NSWindow *)parentWindow;
		NSMenu *menu=(NSMenu *)settingsMenu;
		if(!parent || ![parent isKindOfClass:NSWindow.class] || !menu || ![menu isKindOfClass:NSMenu.class])
			throw MyError("The system settings window requires a parent window and a settings menu.");
		mParentWindow=[parent retain];
		mSettingsMenu=[menu retain];
		try {
			mActions=[[ATMacSystemSettingsActions alloc] init];
			if(!mActions) throw MyError("Cannot create the system settings window controller.");
			mActions->owner=this;
			[[NSNotificationCenter defaultCenter] addObserver:mActions selector:@selector(parentWillClose:) name:NSWindowWillCloseNotification object:parent];
		} catch(...) {
			[mActions release]; mActions=nil;
			[mSettingsMenu release]; mSettingsMenu=nil;
			[mParentWindow release]; mParentWindow=nil;
			throw;
		}
	}

	void Detach() override {
		if(mDetaching) return;
		mDetaching=true;
		if(mActions) {
			[[NSNotificationCenter defaultCenter] removeObserver:mActions name:NSWindowWillCloseNotification object:mParentWindow];
			mActions->owner=nullptr;
		}
		if(mWindow && mParentWindow) [mParentWindow removeChildWindow:mWindow];
		for(NSButton *button:mButtons) {
			button.enabled=NO;
			button.target=nil;
			button.action=nil;
			if([button isKindOfClass:ATMacSystemSettingsButton.class]) {
				ATMacSystemSettingsButton *menuButton=(ATMacSystemSettingsButton *)button;
				menuButton.sourceItem=nil;
				menuButton.representedObject=nil;
			}
		}
		mButtons.clear();
		if(mWindow) {
			mWindow.delegate=nil;
			[mWindow orderOut:nil];
			[mWindow close];
			[mWindow release]; mWindow=nil;
		}
		[mDocumentView release]; mDocumentView=nil;
		[mScrollView release]; mScrollView=nil;
		[mActions release]; mActions=nil;
		[mSettingsMenu release]; mSettingsMenu=nil;
		[mParentWindow release]; mParentWindow=nil;
		mAttachedAsChild=false;
		mDetaching=false;
	}

	void Show() override {
		if(!mParentWindow || !mSettingsMenu || !mActions || mDetaching) return;
		vdrefptr<ATMacSystemSettingsImpl> pin(this);
		EnsureWindow();
		RebuildControls();
		if(mDetaching || !mWindow || !mParentWindow) return;
		if(!mAttachedAsChild) {
			[mParentWindow addChildWindow:mWindow ordered:NSWindowAbove];
			mAttachedAsChild=true;
		}
		[mWindow makeKeyAndOrderFront:nil];
	}

	void Hide() override {
		if(mWindow) [mWindow orderOut:nil];
	}

	bool IsVisible() const override { return mWindow && mWindow.visible; }
	void *GetWindowHandle() const override { return mWindow; }
	void *GetSettingsMenu() const override { return mSettingsMenu; }

	void Activate(NSButton *button) {
		if(mDetaching || !mSettingsMenu || !button || !button.enabled || !ContainsButton(button)) return;
		vdrefptr<ATMacSystemSettingsImpl> pin(this);
		NSObjectPin buttonPin(button);
		ATMacSystemSettingsButton *menuButton=(ATMacSystemSettingsButton *)button;
		NSObjectPin sourcePin(menuButton.sourceItem);
		NSMenuItem *source=(NSMenuItem *)sourcePin.mpObject;
		if(!source || !source.action) return;
		id target=source.target;
		NSObjectPin targetPin(target);
		[NSApp sendAction:source.action to:target from:button];
	}

	void OpenSubmenu(NSButton *button) {
		if(mDetaching || !mSettingsMenu || !button || !button.enabled || !ContainsButton(button)) return;
		vdrefptr<ATMacSystemSettingsImpl> pin(this);
		NSObjectPin buttonPin(button);
		ATMacSystemSettingsButton *menuButton=(ATMacSystemSettingsButton *)button;
		NSObjectPin sourcePin(menuButton.sourceItem);
		NSMenuItem *source=(NSMenuItem *)sourcePin.mpObject;
		if(!source || !source.submenu) return;
		NSObjectPin submenuPin(source.submenu);
		NSMenu *submenu=(NSMenu *)submenuPin.mpObject;
		[submenu popUpMenuPositioningItem:nil atLocation:NSMakePoint(0,button.bounds.size.height) inView:button];
	}

	void ParentWillClose() {
		vdrefptr<ATMacSystemSettingsImpl> pin(this);
		Detach();
	}

private:
	bool ContainsButton(NSButton *button) const {
		return std::find(mButtons.begin(),mButtons.end(),button)!=mButtons.end();
	}

	void EnsureWindow() {
		if(mWindow) return;
		mWindow=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,520,430)
			styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable
			backing:NSBackingStoreBuffered defer:NO];
		if(!mWindow) throw MyError("Cannot create the system settings window.");
		mWindow.title=@"Configure System";
		mWindow.identifier=@"altirra.system.settings";
		mWindow.releasedWhenClosed=NO;
		mWindow.delegate=mActions;
		mScrollView=[[NSScrollView alloc] initWithFrame:NSMakeRect(0,0,520,430)];
		mScrollView.hasVerticalScroller=YES;
		mScrollView.autohidesScrollers=YES;
		mScrollView.borderType=NSNoBorder;
		mDocumentView=[[NSView alloc] initWithFrame:NSMakeRect(0,0,500,120)];
		mScrollView.documentView=mDocumentView;
		mWindow.contentView=mScrollView;
	}

	void RebuildControls() {
		if(!mWindow || !mSettingsMenu) return;
		for(NSButton *button:mButtons) {
			button.enabled=NO;
			button.target=nil;
			button.action=nil;
			if([button isKindOfClass:ATMacSystemSettingsButton.class]) {
				ATMacSystemSettingsButton *menuButton=(ATMacSystemSettingsButton *)button;
				menuButton.sourceItem=nil;
				menuButton.representedObject=nil;
			}
		}
		mButtons.clear();
		NSArray *oldViews=[mDocumentView.subviews copy];
		for(NSView *view in oldViews) [view removeFromSuperview];
		[oldViews release];
		NSUInteger visibleCount=0;
		for(NSMenuItem *item in mSettingsMenu.itemArray) if(!item.hidden) ++visibleCount;
		const CGFloat rowHeight=34,topPadding=12,bottomPadding=12;
		const CGFloat documentHeight=std::max<CGFloat>(120,topPadding+bottomPadding+visibleCount*rowHeight);
		mDocumentView.frame=NSMakeRect(0,0,500,documentHeight);
		CGFloat y=documentHeight-topPadding-rowHeight;
		for(NSMenuItem *item in mSettingsMenu.itemArray) {
			if(item.hidden) continue;
			if(item.isSeparatorItem) {
				NSBox *line=[[[NSBox alloc] initWithFrame:NSMakeRect(14,y+rowHeight/2,472,1)] autorelease];
				line.boxType=NSBoxSeparator;
				[mDocumentView addSubview:line];
			} else if(item.submenu) {
				NSButton *button=CreateMenuButton(mDocumentView,item,14,y,472,27,mActions,@selector(openSubmenu:));
				button.title=[item.title stringByAppendingString:@"…"];
				mButtons.push_back(button);
			} else {
				NSButton *button=CreateMenuButton(mDocumentView,item,14,y,472,27,mActions,@selector(activate:));
				mButtons.push_back(button);
			}
			y-=rowHeight;
		}
	}

	bool mDetaching=false;
	bool mAttachedAsChild=false;
	NSWindow *mParentWindow=nil;
	NSWindow *mWindow=nil;
	NSMenu *mSettingsMenu=nil;
	NSScrollView *mScrollView=nil;
	NSView *mDocumentView=nil;
	ATMacSystemSettingsActions *mActions=nil;
	std::vector<NSButton *> mButtons;
};

@implementation ATMacSystemSettingsButton
@synthesize sourceItem=mSourceItem;
@synthesize representedObject=mRepresentedObject;
-(void)dealloc { [mSourceItem release]; [mRepresentedObject release]; [super dealloc]; }
@end

@implementation ATMacSystemSettingsActions
-(void)activate:(id)sender {
	NSObjectPin selfPin(self);
	if(owner) { vdrefptr<ATMacSystemSettingsImpl> pin(owner); pin->Activate((NSButton *)sender); }
}
-(void)openSubmenu:(id)sender {
	NSObjectPin selfPin(self);
	if(owner) { vdrefptr<ATMacSystemSettingsImpl> pin(owner); pin->OpenSubmenu((NSButton *)sender); }
}
-(void)parentWillClose:(NSNotification *)notification {
	NSObjectPin selfPin(self);
	if(owner) { vdrefptr<ATMacSystemSettingsImpl> pin(owner); pin->ParentWillClose(); }
}
-(BOOL)windowShouldClose:(NSWindow *)sender {
	NSObjectPin selfPin(self);
	if(owner) { vdrefptr<ATMacSystemSettingsImpl> pin(owner); pin->Hide(); }
	return NO;
}
@end

vdrefptr<ATMacSystemSettings> ATCreateMacSystemSettings() {
	return vdmakerefptr(new ATMacSystemSettingsImpl);
}
