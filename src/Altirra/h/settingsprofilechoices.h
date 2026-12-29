// Owned, sorted choices for machine profile menus.
#ifndef f_AT_SETTINGSPROFILECHOICES_H
#define f_AT_SETTINGSPROFILECHOICES_H
#include <vd2/system/vdstl.h>
#include <vd2/system/VDString.h>
struct ATSettingsProfileChoice {
	uint32 mId = 0;
	VDStringW mName;
};
void ATBuildSettingsProfileChoices(vdvector<ATSettingsProfileChoice>& choices);
#endif
