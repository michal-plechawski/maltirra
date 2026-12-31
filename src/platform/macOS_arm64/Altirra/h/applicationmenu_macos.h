#ifndef f_AT_APPLICATIONMENU_MACOS_H
#define f_AT_APPLICATIONMENU_MACOS_H

#include <menudefinition.h>
#include <vd2/system/function.h>

void *ATCreateMacApplicationMenuBar(
	const ATMenuDefinition& definition,
	const vdfunction<bool(const ATMenuDefinitionItem&, void *menuItem)>& resolver);
void *ATFindMacMenuCommand(void *menuBar, const char *command);

#endif
