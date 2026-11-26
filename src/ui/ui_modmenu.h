#pragma once

// mod: the Mods menu - not part of the original game. See ui_modmenu.cpp.

// WinMain, first thing: true when the exe was started again with the saved mods' + commands (the caller returns)
bool Sys_ModMenu_RelaunchWithMods();
// Sys_Quit, last thing: starts the exe again when the menu's Apply asked for it
void UI_ModMenu_RelaunchAtExit();

// CL_DrawScreen: the "MODS" entry on the front end's main menu, and the menu itself while it is open
void UI_ModMenu_Draw(int localClientNum);
// CL_KeyEvent: true = the key was the menu's (its hotkey on the main menu, every key while it is open)
bool UI_ModMenu_KeyEvent(int localClientNum, int key, int down);

// with the menu's + commands (bo1_modargs 1) the manifests' map rules apply:
// false = the stacked mod does not list this map ("maps" in its mod.cfg): its hooks are left out (Scr_ReadFile)
bool UI_ModMenu_ModSupportsMap(const char *modName, const char *mapName);
// bo1_mod_zones "auto": the zones the stacked mods' manifests name for this map ("" = none)
const char *UI_ModMenu_ZonesForMap(const char *mapName);
