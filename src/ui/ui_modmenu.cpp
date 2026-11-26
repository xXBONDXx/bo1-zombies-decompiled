// mod: the Mods menu - not part of the original game.
//
// The front end's main menu gets a "MODS" entry (drawn by the engine at the bottom left; key M). It opens a list of
// the mods found in mods\<name>\mod.cfg (format: mods/README.md, parsed by qcommon/mod_manifest.cpp): tick mods, set
// their options, Apply. The selection is saved in players\bo1_mods.cfg and the game starts again with the mods'
// + commands, because several of them are read before any dvar exists (GetCommandLineA scans in db_registry.cpp,
// physicalmemory.cpp, r_stream.cpp) and the search path is built once (FS_Startup).
//
// Every later start does the same by itself: WinMain calls Sys_ModMenu_RelaunchWithMods, and a command line without
// the mods' part (Play.bat, the desktop launcher) is started again with it. A command line that names its own mods or
// map (tools\mod-launcher.hta, tools\headless.ps1) is left alone.
//
// The front end's menus are drawn on an in-world screen and have no cursor (UI_IsFocusedMenu3D), so this menu is
// keyboard driven like them: wheel / arrows, Enter / mouse 1, Escape / mouse 2.
//
// Files are read with plain CRT calls relative to the working directory (the game folder for every launcher): the
// start-up part runs before the engine's file system exists.

#include "ui_modmenu.h"

#include <qcommon/mod_manifest.h>
#include <qcommon/common.h>
#include <qcommon/cmd.h>
#include <universal/q_shared.h>
#include <universal/dvar.h>
#include <universal/com_files.h>
#include <client/screen_placement.h>
#include <client_mp/cl_main_mp.h>
#include <ui/ui_main.h>
#include <ui/ui_atoms.h>
#include <ui/ui_shared.h>
#include <ui/keycodes.h>
#include <gfx_d3d/r_font.h>
#include <win32/win_main.h>
#include <database/db_registry.h>
#include <qcommon/threads.h>
#include <win32/win_shared.h>

#define MODMENU_STATE_FILE "players\\bo1_mods.cfg"
#define MODMENU_MARKER "+set bo1_modargs"
// WinMain copies at most 1023 characters of the command line (sys_cmdline)
#define MODMENU_CMDLINE_MAX 1000

// the mods as they were when the exe started: what runs now. Read only after start-up (the server thread asks it for
// map rules while a map loads).
static ModInfo s_bootMods[MODM_MAX_MODS];
static int s_bootCount;
static bool s_bootLoaded;
// the menu's working copy, read again each time the menu opens
static ModInfo s_menuMods[MODM_MAX_MODS];
static int s_menuCount;

static bool s_open;
static int s_sel;
static int s_top;
static char s_savedState[4096]; // the selection when the menu opened
static char s_message[256]; // an error under the list
static char s_missing[MODM_MAX_MODS][192]; // the menu's mods: the packs a mod needs that are not installed ("needs")
static char s_relaunch[2048]; // the command line Apply starts at exit ("" = none)
static bool s_notRunning; // the saved selection is not what this exe was started with: Apply restarts even unchanged

// ---------------------------------------------------------------------------------------------------------------
// files
// ---------------------------------------------------------------------------------------------------------------

static bool ModMenu_ReadTextFile(const char *path, char *buf, int size)
{
    FILE *f = fopen(path, "rb");
    if ( !f )
    {
        buf[0] = 0;
        return false;
    }
    size_t len = fread(buf, 1, size - 1, f);
    fclose(f);
    buf[len] = 0;
    return true;
}

static int ModMenu_LoadMods(ModInfo *mods)
{
    static char text[16384];
    WIN32_FIND_DATAA find;
    char path[MAX_PATH];
    char err[256];
    int count = 0;

    HANDLE h = FindFirstFileA("mods\\*", &find);
    if ( h == INVALID_HANDLE_VALUE )
        return 0;
    do
    {
        if ( !(find.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || !ModManifest_ValidName(find.cFileName) )
            continue;
        _snprintf(path, sizeof(path), "mods\\%s\\mod.cfg", find.cFileName);
        path[sizeof(path) - 1] = 0;
        if ( !ModMenu_ReadTextFile(path, text, sizeof(text)) )
            continue; // a mod folder without a manifest: not in the menu
        if ( count == MODM_MAX_MODS )
            break;
        ModManifest_Init(&mods[count], find.cFileName);
        if ( ModManifest_Parse(&mods[count], text, err, sizeof(err)) )
            ++count;
        else if ( s_bootLoaded ) // the console exists (the start-up read is silent; the menu's read reports)
            Com_PrintWarning(13, "mods menu: %s: %s\n", path, err);
    }
    while ( FindNextFileA(h, &find) );
    FindClose(h);
    ModManifest_Sort(mods, count);
    return count;
}

static void ModMenu_LoadState(ModInfo *mods, int count)
{
    static char text[8192];
    if ( ModMenu_ReadTextFile(MODMENU_STATE_FILE, text, sizeof(text)) )
        ModManifest_ApplyState(mods, count, text);
}

// a map's zone file is in the game's zone folder (zone\<language>\<name>.ff, or zone\<name>.ff): a DLC map pack the
// player does not have is not. Plain file checks next to the exe: this also runs before the engine is up.
static bool ModMenu_ZoneInstalled(const char *zone)
{
    char exe[MAX_PATH];
    char base[MAX_PATH];
    char path[MAX_PATH * 2];
    WIN32_FIND_DATAA find;

    const DWORD len = GetModuleFileNameA(NULL, exe, MAX_PATH);
    if ( !len || len >= MAX_PATH )
        return true;
    char *slash = strrchr(exe, '\\');
    if ( slash )
        *slash = 0;
    _snprintf(base, sizeof(base), "%s\\zone", exe);
    base[sizeof(base) - 1] = 0;
    _snprintf(path, sizeof(path), "%s\\%s.ff", base, zone);
    path[sizeof(path) - 1] = 0;
    if ( GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES )
        return true;
    _snprintf(path, sizeof(path), "%s\\*", base);
    path[sizeof(path) - 1] = 0;
    HANDLE h = FindFirstFileA(path, &find);
    if ( h == INVALID_HANDLE_VALUE )
        return false;
    bool found = false;
    do
    {
        if ( !(find.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || find.cFileName[0] == '.' )
            continue;
        _snprintf(path, sizeof(path), "%s\\%s\\%s.ff", base, find.cFileName, zone);
        path[sizeof(path) - 1] = 0;
        found = GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES;
    }
    while ( !found && FindNextFileA(h, &find) );
    FindClose(h);
    return found;
}

static void ModMenu_LoadBoot()
{
    if ( s_bootLoaded )
        return;
    ModManifest_SetZoneInstalled(ModMenu_ZoneInstalled);
    s_bootCount = ModMenu_LoadMods(s_bootMods);
    ModMenu_LoadState(s_bootMods, s_bootCount);
    s_bootLoaded = true;
}

// ---------------------------------------------------------------------------------------------------------------
// the command line
// ---------------------------------------------------------------------------------------------------------------

static const char *ModMenu_FindNoCase(const char *text, const char *word)
{
    const size_t len = strlen(word);
    for ( ; *text; ++text )
    {
        if ( !_strnicmp(text, word, len) )
            return text;
    }
    return 0;
}

// a + command of the command line ("+set fs_game", "+devmap"), not text inside a quoted value such as a folder path
static const char *ModMenu_FindCommand(const char *args, const char *command)
{
    const size_t len = strlen(command);
    bool quoted = false;
    for ( ; *args; ++args )
    {
        if ( *args == '"' )
            quoted = !quoted;
        else if ( !quoted && *args == '+' && !_strnicmp(args, command, len)
                  && (args[len] == ' ' || args[len] == '\t' || !args[len]) )
            return args;
    }
    return 0;
}

// a command line's own mods or map: the Mods menu's part (bo1_modargs first), or a launcher's (tools\mod-launcher.hta)
static const char *const s_ownModCommands[] = { MODMENU_MARKER, "+set fs_game", "+set fs_mods", "+devmap", "+map" };

// where the mods' part of a command line starts (the first of the commands above), or its end
static const char *ModMenu_FindModPart(const char *args)
{
    const char *first = args + strlen(args);
    for ( const char *command : s_ownModCommands )
    {
        const char *at = ModMenu_FindCommand(args, command);
        if ( at && at < first )
            first = at;
    }
    return first;
}

// the part of a full command line after the program name
static const char *ModMenu_SkipProgram(const char *cmdLine)
{
    if ( *cmdLine == '"' )
    {
        ++cmdLine;
        while ( *cmdLine && *cmdLine != '"' )
            ++cmdLine;
        if ( *cmdLine == '"' )
            ++cmdLine;
    }
    else
    {
        while ( *cmdLine && *cmdLine != ' ' && *cmdLine != '\t' )
            ++cmdLine;
    }
    while ( *cmdLine == ' ' || *cmdLine == '\t' )
        ++cmdLine;
    return cmdLine;
}

// takes '+set <dvar> <value>' out of a command line when the value is the working directory (fs_b and fs_h default
// to it, FS_RegisterDvars): room for the mods' part under a long install path
static void ModMenu_DropDefaultPath(char *args, const char *dvar)
{
    char key[64];
    char cwd[MAX_PATH];
    char value[MAX_PATH];

    _snprintf(key, sizeof(key), "+set %s ", dvar);
    key[sizeof(key) - 1] = 0;
    char *at = (char *)ModMenu_FindNoCase(args, key);
    if ( !at || !GetCurrentDirectoryA(sizeof(cwd), cwd) )
        return;
    const char *p = at + strlen(key);
    while ( *p == ' ' )
        ++p;
    int n = 0;
    if ( *p == '"' )
    {
        ++p;
        while ( *p && *p != '"' && n < (int)sizeof(value) - 1 )
            value[n++] = *p++;
        if ( *p != '"' )
            return;
        ++p;
    }
    else
    {
        while ( *p && *p != ' ' && n < (int)sizeof(value) - 1 )
            value[n++] = *p++;
    }
    while ( n > 0 && (value[n - 1] == '\\' || value[n - 1] == '/') )
        --n;
    value[n] = 0;
    size_t cwdLen = strlen(cwd);
    while ( cwdLen > 0 && (cwd[cwdLen - 1] == '\\' || cwd[cwdLen - 1] == '/') )
        cwd[--cwdLen] = 0;
    if ( _stricmp(value, cwd) )
        return;
    while ( *p == ' ' )
        ++p;
    memmove(at, p, strlen(p) + 1);
}

// out: this process's command line with the mods' part replaced by modArgs ("" = none). false: it does not fit.
static bool ModMenu_ComposeCommandLine(const char *modArgs, char *out, int size)
{
    static char base[2048];
    const char *full = GetCommandLineA();
    const char *args = ModMenu_SkipProgram(full);
    const int programLen = (int)(args - full);

    strncpy(base, args, sizeof(base) - 1); // plain CRT here: this also runs before the engine is up
    base[sizeof(base) - 1] = 0;
    // everything from the first mod or map command on goes (a launcher's own mods and +devmap too)
    *(char *)ModMenu_FindModPart(base) = 0;
    size_t len = strlen(base);
    while ( len > 0 && base[len - 1] == ' ' )
        base[--len] = 0;
    if ( len + 1 + strlen(modArgs) > MODMENU_CMDLINE_MAX )
    {
        ModMenu_DropDefaultPath(base, "fs_b");
        ModMenu_DropDefaultPath(base, "fs_h");
        len = strlen(base);
        while ( len > 0 && base[len - 1] == ' ' )
            base[--len] = 0;
    }
    if ( len + 1 + strlen(modArgs) > MODMENU_CMDLINE_MAX || programLen + (int)len + (int)strlen(modArgs) + 4 > size )
        return false;
    memcpy(out, full, programLen);
    out[programLen] = 0;
    while ( programLen && out[strlen(out) - 1] == ' ' )
        out[strlen(out) - 1] = 0;
    strcat(out, " ");
    strcat(out, base);
    if ( *modArgs )
    {
        strcat(out, " ");
        strcat(out, modArgs);
    }
    return true;
}

static bool ModMenu_StartProcess(char *cmdLine)
{
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;

    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    memset(&pi, 0, sizeof(pi));
    if ( !CreateProcessA(NULL, cmdLine, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi) )
        return false;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}

bool Sys_ModMenu_RelaunchWithMods()
{
    static char modArgs[1024];
    static char cmdLine[2048];
    char err[128];
    char once[8];
    const char *args = ModMenu_SkipProgram(GetCommandLineA());

    ModMenu_LoadBoot(); // also when nothing is relaunched: the manifests are what the map rules read
    // a command line that names its own mods or map, a dedicated or headless (test) run: as started
    if ( *ModMenu_FindModPart(args) || ModMenu_FindCommand(args, "+set bo1_headless") || ModMenu_FindCommand(args, "+set dedicated") )
        return false;
    // one relaunch per start, whatever happens: the started exe carries bo1_modargs, and this is the second lock
    if ( GetEnvironmentVariableA("BO1_MODS_RELAUNCH", once, sizeof(once)) )
        return false;
    if ( !ModManifest_BuildArgs(s_bootMods, s_bootCount, modArgs, sizeof(modArgs), err, sizeof(err)) || !modArgs[0] )
        return false; // no mods picked: the original game
    if ( !ModMenu_ComposeCommandLine(modArgs, cmdLine, sizeof(cmdLine)) )
        return false; // does not fit (the Mods menu says so when Apply is used): start without mods
    SetEnvironmentVariableA("BO1_MODS_RELAUNCH", "1");
    return ModMenu_StartProcess(cmdLine);
}

void UI_ModMenu_RelaunchAtExit()
{
    if ( !s_relaunch[0] || Sys_IsHeadless() )
        return;
    // the new exe may relaunch itself once more (a selection edited by hand); let it
    SetEnvironmentVariableA("BO1_MODS_RELAUNCH", NULL);
    ModMenu_StartProcess(s_relaunch);
    s_relaunch[0] = 0;
}

// ---------------------------------------------------------------------------------------------------------------
// map rules (with the menu's + commands only: bo1_modargs 1)
// ---------------------------------------------------------------------------------------------------------------

static bool ModMenu_Managed()
{
    const char *value = Dvar_GetVariantString("bo1_modargs");
    return value && *value && strcmp(value, "0");
}

bool UI_ModMenu_ModSupportsMap(const char *modName, const char *mapName)
{
    if ( !s_bootLoaded || !ModMenu_Managed() )
        return true;
    const ModInfo *mod = ModManifest_Find(s_bootMods, s_bootCount, modName);
    return !mod || ModManifest_SupportsMap(mod, mapName);
}

static int ModMenu_DvarOn(const char *dvar)
{
    const char *value = Dvar_GetVariantString(dvar);
    if ( !value || !*value )
        return -1; // not set: the manifest's default (an option at its default is not on the command line)
    return strcmp(value, "0") != 0;
}

const char *UI_ModMenu_ZonesForMap(const char *mapName)
{
    static char zones[256];
    char names[16][64];

    zones[0] = 0;
    if ( !s_bootLoaded )
        return zones;
    const int count = FS_ModStackNames(names, 16);
    ModManifest_ZonesForMap(s_bootMods, s_bootCount, names, count, mapName, ModMenu_DvarOn, zones, sizeof(zones));
    return zones;
}

// ---------------------------------------------------------------------------------------------------------------
// the menu
// ---------------------------------------------------------------------------------------------------------------

enum ModMenuRowType
{
    MODROW_MOD,
    MODROW_OPTION,
    MODROW_APPLY,
    MODROW_BACK,
};

struct ModMenuRow
{
    int type;
    int mod;
    int option;
};

#define MODMENU_MAX_ROWS (MODM_MAX_MODS * (MODM_MAX_OPTIONS + 1) + 2)
#define MODMENU_VISIBLE_ROWS 13

static ModMenuRow s_rows[MODMENU_MAX_ROWS];
static int s_rowCount;

static void ModMenu_BuildRows()
{
    s_rowCount = 0;
    for ( int m = 0; m < s_menuCount; ++m )
    {
        s_rows[s_rowCount].type = MODROW_MOD;
        s_rows[s_rowCount].mod = m;
        s_rows[s_rowCount++].option = 0;
        if ( !s_menuMods[m].enabled )
            continue;
        for ( int o = 0; o < s_menuMods[m].optionCount; ++o )
        {
            s_rows[s_rowCount].type = MODROW_OPTION;
            s_rows[s_rowCount].mod = m;
            s_rows[s_rowCount++].option = o;
        }
    }
    s_rows[s_rowCount].type = MODROW_APPLY;
    s_rows[s_rowCount].mod = 0;
    s_rows[s_rowCount++].option = 0;
    s_rows[s_rowCount].type = MODROW_BACK;
    s_rows[s_rowCount].mod = 0;
    s_rows[s_rowCount++].option = 0;
    if ( s_sel >= s_rowCount )
        s_sel = s_rowCount - 1;
    if ( s_sel < 0 )
        s_sel = 0;
    if ( s_sel < s_top )
        s_top = s_sel;
    if ( s_sel >= s_top + MODMENU_VISIBLE_ROWS )
        s_top = s_sel - MODMENU_VISIBLE_ROWS + 1;
    if ( s_top > s_rowCount - MODMENU_VISIBLE_ROWS )
        s_top = s_rowCount - MODMENU_VISIBLE_ROWS;
    if ( s_top < 0 )
        s_top = 0;
}

static bool ModMenu_Dirty()
{
    static char now[4096];
    ModManifest_WriteState(s_menuMods, s_menuCount, now, sizeof(now));
    return strcmp(now, s_savedState) != 0;
}

// the front end's main menu is on top: main.menu opens "main_text" (the list) over "main" (common.cpp, ui_skipMainLockout)
static bool ModMenu_OnMainMenu(int localClientNum)
{
    static char lastTop[64];

    if ( !Com_IsSPFrontEndRunning() )
        return false;
    const char *top = UI_GetTopActiveMenuName(localClientNum);
    if ( !top )
        return false;
    if ( I_stricmp(top, lastTop) ) // one console line per menu change: which front end menus there are
    {
        I_strncpyz(lastTop, top, sizeof(lastTop));
        Com_Printf(13, "mods menu: front end menu '%s'\n", top);
    }
    return !I_stricmp(top, "main_text") || !I_stricmp(top, "main");
}

static void ModMenu_Open()
{
    s_menuCount = ModMenu_LoadMods(s_menuMods);
    ModMenu_LoadState(s_menuMods, s_menuCount);
    ModManifest_WriteState(s_menuMods, s_menuCount, s_savedState, sizeof(s_savedState));
    // is the saved selection what this exe runs? (not after a start with a launcher's own mods, or a skipped relaunch)
    static char savedArgs[1024];
    char err[128];
    const char *running = ModMenu_FindModPart(ModMenu_SkipProgram(GetCommandLineA()));
    size_t runningLen = strlen(running);
    while ( runningLen > 0 && running[runningLen - 1] == ' ' )
        --runningLen;
    s_notRunning = !ModManifest_BuildArgs(s_menuMods, s_menuCount, savedArgs, sizeof(savedArgs), err, sizeof(err))
        || strlen(savedArgs) != runningLen || strncmp(savedArgs, running, runningLen) != 0;
    s_sel = 0;
    s_top = 0;
    s_message[0] = 0;
    // the maps ("needs <zone>") a mod cannot run without: a DLC map pack the player does not have. Such a mod cannot be
    // ticked; one the saved selection has is unticked (Apply then saves that).
    for ( int m = 0; m < s_menuCount; ++m )
    {
        s_missing[m][0] = 0;
        for ( int z = 0; z < s_menuMods[m].needCount; ++z )
        {
            if ( ModMenu_ZoneInstalled(s_menuMods[m].needZones[z]) || strstr(s_missing[m], s_menuMods[m].needPacks[z]) )
                continue;
            if ( s_missing[m][0] )
                I_strncat(s_missing[m], sizeof(s_missing[m]), ", ");
            I_strncat(s_missing[m], sizeof(s_missing[m]), s_menuMods[m].needPacks[z]);
        }
        if ( s_missing[m][0] && s_menuMods[m].enabled )
        {
            ModManifest_SetEnabled(s_menuMods, s_menuCount, m, false);
            Com_sprintf(s_message, sizeof(s_message), "%s was turned off: it needs %s.", s_menuMods[m].title, s_missing[m]);
        }
    }
    ModMenu_BuildRows();
    s_open = true;
}

static void ModMenu_OpenCmd_f()
{
    if ( Com_IsSPFrontEndRunning() )
        ModMenu_Open();
    else
        Com_Printf(13, "bo1_mods: the Mods menu opens from the main menu\n");
}

static void ModMenu_Apply()
{
    static char state[4096];
    static char modArgs[1024];
    char err[128];

    s_message[0] = 0;
    if ( !ModMenu_Dirty() && !s_notRunning )
    {
        s_open = false;
        return;
    }
    if ( !ModManifest_BuildArgs(s_menuMods, s_menuCount, modArgs, sizeof(modArgs), err, sizeof(err)) )
    {
        I_strncpyz(s_message, err, sizeof(s_message));
        return;
    }
    if ( !ModMenu_ComposeCommandLine(modArgs, s_relaunch, sizeof(s_relaunch)) )
    {
        s_relaunch[0] = 0;
        I_strncpyz(s_message, "The command line gets too long. Turn a mod off, or move the game to a shorter folder path.", sizeof(s_message));
        return;
    }
    const int len = ModManifest_WriteState(s_menuMods, s_menuCount, state, sizeof(state));
    CreateDirectoryA("players", NULL);
    FILE *f = fopen(MODMENU_STATE_FILE, "wb");
    if ( !f || fwrite(state, 1, len, f) != (size_t)len )
    {
        if ( f )
            fclose(f);
        s_relaunch[0] = 0;
        I_strncpyz(s_message, "Could not write players\\bo1_mods.cfg.", sizeof(s_message));
        return;
    }
    fclose(f);
    Com_Printf(13, "mods menu: restarting with: %s\n", *modArgs ? modArgs : "(no mods)");
    s_open = false;
    Cbuf_AddText(0, "quit\n"); // Sys_Quit -> UI_ModMenu_RelaunchAtExit
}

static void ModMenu_ChangeOption(ModOption *opt, int dir, int scale)
{
    if ( opt->type == MODOPT_CHOICE )
    {
        opt->value = (opt->value + dir + opt->choiceCount) % opt->choiceCount;
        return;
    }
    if ( opt->type == MODOPT_BOOL )
    {
        opt->value = !opt->value;
        return;
    }
    int value = opt->value + dir * opt->step * scale;
    if ( value < opt->min )
        value = opt->min;
    if ( value > opt->max )
        value = opt->max;
    opt->value = value;
}

bool UI_ModMenu_KeyEvent(int localClientNum, int key, int down)
{
    if ( !s_open )
    {
        if ( down && (key == 'm' || key == 'M') && ModMenu_OnMainMenu(localClientNum) )
        {
            ModMenu_Open();
            return true;
        }
        return false;
    }
    if ( !down ) // a key held since before the menu opened still gets its release
        return false;
    ModMenu_BuildRows();
    const ModMenuRow *row = &s_rows[s_sel];
    ModOption *opt = row->type == MODROW_OPTION ? &s_menuMods[row->mod].options[row->option] : 0;
    switch ( key )
    {
    case K_UPARROW:
    case K_KP_UPARROW:
    case K_MWHEELUP:
        s_sel = s_sel > 0 ? s_sel - 1 : s_rowCount - 1;
        break;
    case K_DOWNARROW:
    case K_KP_DOWNARROW:
    case K_MWHEELDOWN:
    case K_TAB:
        s_sel = s_sel < s_rowCount - 1 ? s_sel + 1 : 0;
        break;
    case K_LEFTARROW:
    case K_KP_LEFTARROW:
    case K_RIGHTARROW:
    case K_KP_RIGHTARROW:
        if ( opt )
            ModMenu_ChangeOption(opt, key == K_LEFTARROW || key == K_KP_LEFTARROW ? -1 : 1, 1);
        break;
    case K_PGUP:
    case K_PGDN:
        if ( opt && opt->type == MODOPT_INT )
            ModMenu_ChangeOption(opt, key == K_PGDN ? -1 : 1, 10);
        break;
    case K_HOME:
    case K_END:
        if ( opt && opt->type == MODOPT_INT )
            opt->value = key == K_HOME ? opt->min : opt->max;
        break;
    case K_ENTER:
    case K_KP_ENTER:
    case K_SPACE:
    case K_MOUSE1:
        if ( row->type == MODROW_MOD )
        {
            // ticking a mod can untick one above it (conflicts), which moves the rows: stay on this mod's row
            const int mod = row->mod;
            if ( !s_menuMods[mod].enabled && s_missing[mod][0] )
            {
                Com_sprintf(s_message, sizeof(s_message), "%s needs %s (a map pack on Steam). Install it to use this mod.",
                    s_menuMods[mod].title, s_missing[mod]);
                break;
            }
            ModManifest_SetEnabled(s_menuMods, s_menuCount, mod, !s_menuMods[mod].enabled);
            ModMenu_BuildRows();
            for ( int i = 0; i < s_rowCount; ++i )
            {
                if ( s_rows[i].type == MODROW_MOD && s_rows[i].mod == mod )
                    s_sel = i;
            }
        }
        else if ( row->type == MODROW_OPTION && opt->type != MODOPT_INT )
            ModMenu_ChangeOption(opt, 1, 1);
        else if ( row->type == MODROW_APPLY )
            ModMenu_Apply();
        else if ( row->type == MODROW_BACK )
            s_open = false;
        break;
    case K_ESCAPE:
    case K_MOUSE2:
        s_open = false;
        break;
    default:
        break;
    }
    if ( key != K_ENTER && key != K_KP_ENTER && key != K_SPACE && key != K_MOUSE1 )
        s_message[0] = 0;
    return true;
}

// --- drawing: virtual 640x480 units around the screen centre (alignment 2, 2) ---

static Font_s *ModMenu_Font(const ScreenPlacement *scrPlace, float scale)
{
    Font_s *font = UI_GetFontHandle(scrPlace, 0, scale);
    return font ? font : cls.consoleFont;
}

// align: 0 = x is the left edge, 1 = the centre, 2 = the right edge; y is the baseline
static void ModMenu_Text(const ScreenPlacement *scrPlace, const char *text, float x, float y, float scale, const float *color, int align)
{
    Font_s *font = ModMenu_Font(scrPlace, scale);
    if ( !font || !*text )
        return;
    const float width = (float)UI_TextWidth(text, 0, font, scale);
    if ( align == 1 )
        x -= width * 0.5f;
    else if ( align == 2 )
        x -= width;
    UI_DrawText(scrPlace, (char *)text, 0x7FFFFFFF, font, x, y, 2, 2, scale, color, 3);
}

// word wrap; returns the y after the last line
static float ModMenu_Paragraph(const ScreenPlacement *scrPlace, const char *text, float x, float y, float width, float scale, const float *color, int maxLines)
{
    Font_s *font = ModMenu_Font(scrPlace, scale);
    if ( !font )
        return y;
    const float lineHeight = (float)UI_TextHeight(font, scale) + 2.0f;
    char line[256];
    int len = 0;
    line[0] = 0;
    while ( *text && maxLines > 0 )
    {
        char word[96];
        int n = 0;
        while ( *text == ' ' )
            ++text;
        while ( *text && *text != ' ' && n < (int)sizeof(word) - 1 )
            word[n++] = *text++;
        word[n] = 0;
        if ( !n )
            break;
        char tryLine[256];
        Com_sprintf(tryLine, sizeof(tryLine), len ? "%s %s" : "%s%s", line, word);
        if ( len && (float)UI_TextWidth(tryLine, 0, font, scale) > width )
        {
            ModMenu_Text(scrPlace, line, x, y, scale, color, 0);
            y += lineHeight;
            --maxLines;
            I_strncpyz(line, word, sizeof(line));
        }
        else
        {
            I_strncpyz(line, tryLine, sizeof(line));
        }
        len = (int)strlen(line);
    }
    if ( len && maxLines > 0 )
    {
        ModMenu_Text(scrPlace, line, x, y, scale, color, 0);
        y += lineHeight;
    }
    return y;
}

static void ModMenu_DrawMainMenuEntry(const ScreenPlacement *scrPlace)
{
    static const float white[4] = { 1.0f, 1.0f, 1.0f, 0.95f };
    static const float dim[4] = { 0.8f, 0.8f, 0.8f, 0.7f };
    static const float key[4] = { 0.95f, 0.75f, 0.25f, 1.0f };
    char active[160];
    const float scale = 0.4f;
    const float hintScale = 0.25f; // (not "small": a Windows header macro)
    Font_s *font = ModMenu_Font(scrPlace, scale);

    if ( !font )
        return;
    // bottom left of the 4:3 area
    const float x = -296.0f;
    const float y = 206.0f;
    ModMenu_Text(scrPlace, "MODS", x, y, scale, white, 0);
    const float width = (float)UI_TextWidth("MODS", 0, font, scale);
    ModMenu_Text(scrPlace, "[M]", x + width + 8.0f, y, hintScale, key, 0);
    active[0] = 0;
    for ( int m = 0; m < s_bootCount; ++m )
    {
        if ( !s_bootMods[m].enabled || strlen(active) + strlen(s_bootMods[m].title) + 3 >= sizeof(active) )
            continue;
        if ( active[0] )
            strcat(active, ", ");
        strcat(active, s_bootMods[m].title);
    }
    if ( active[0] && ModMenu_Managed() )
        ModMenu_Text(scrPlace, active, x, y + 14.0f, hintScale, dim, 0);
}

static void ModMenu_DrawMenu(const ScreenPlacement *scrPlace)
{
    static const float backdrop[4] = { 0.0f, 0.0f, 0.0f, 0.78f };
    static const float panel[4] = { 0.05f, 0.05f, 0.05f, 0.85f };
    static const float line[4] = { 1.0f, 1.0f, 1.0f, 0.25f };
    static const float highlight[4] = { 1.0f, 1.0f, 1.0f, 0.14f };
    static const float white[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    static const float text[4] = { 0.82f, 0.82f, 0.82f, 1.0f };
    static const float dim[4] = { 0.6f, 0.6f, 0.6f, 0.9f };
    static const float accent[4] = { 0.95f, 0.75f, 0.25f, 1.0f };
    static const float red[4] = { 1.0f, 0.35f, 0.3f, 1.0f };
    const float left = -230.0f;
    const float right = 230.0f;
    const float top = -212.0f;
    const float listTop = -168.0f;
    const float rowHeight = 19.0f;
    const float rowScale = 0.3f;
    const float smallScale = 0.24f;
    char value[96];

    ModMenu_BuildRows();
    UI_FillRect(scrPlace, 0.0f, 0.0f, 640.0f, 480.0f, 4, 4, backdrop);
    UI_FillRect(scrPlace, left - 14.0f, top - 12.0f, right - left + 28.0f, 436.0f, 2, 2, panel);
    ModMenu_Text(scrPlace, "MODS", left, top + 22.0f, 0.55f, white, 0);
    ModMenu_Text(scrPlace, "Changes need a restart of the game", right, top + 22.0f, smallScale, dim, 2);
    UI_FillRect(scrPlace, left, top + 30.0f, right - left, 1.0f, 2, 2, line);

    const bool dirty = ModMenu_Dirty();
    const bool canApply = dirty || s_notRunning;
    for ( int i = s_top; i < s_rowCount && i < s_top + MODMENU_VISIBLE_ROWS; ++i )
    {
        const ModMenuRow *row = &s_rows[i];
        const bool selected = i == s_sel;
        const float y = listTop + (float)(i - s_top) * rowHeight;
        const float baseline = y + 14.0f;
        const float *color = selected ? white : text;

        if ( selected )
            UI_FillRect(scrPlace, left - 6.0f, y, right - left + 12.0f, rowHeight - 1.0f, 2, 2, highlight);
        if ( row->type == MODROW_MOD )
        {
            const ModInfo *mod = &s_menuMods[row->mod];
            // the tick box
            UI_FillRect(scrPlace, left, y + 4.0f, 10.0f, 10.0f, 2, 2, line);
            if ( mod->enabled )
                UI_FillRect(scrPlace, left + 2.0f, y + 6.0f, 6.0f, 6.0f, 2, 2, accent);
            ModMenu_Text(scrPlace, mod->title, left + 18.0f, baseline, rowScale, mod->enabled ? white : color, 0);
            if ( s_missing[row->mod][0] )
                ModMenu_Text(scrPlace, "needs a DLC map pack", right, baseline, smallScale, red, 2);
            else
                ModMenu_Text(scrPlace, mod->mapCount ? mod->mapsLabel : "every map", right, baseline, smallScale, dim, 2);
        }
        else if ( row->type == MODROW_OPTION )
        {
            const ModOption *opt = &s_menuMods[row->mod].options[row->option];
            if ( opt->type == MODOPT_BOOL )
                I_strncpyz(value, opt->value ? "On" : "Off", sizeof(value));
            else if ( opt->type == MODOPT_INT )
                Com_sprintf(value, sizeof(value), "%d", opt->value);
            else
                I_strncpyz(value, opt->choices[opt->value].text, sizeof(value));
            ModMenu_Text(scrPlace, opt->label, left + 36.0f, baseline, rowScale, color, 0);
            if ( selected )
            {
                char arrows[112];
                Com_sprintf(arrows, sizeof(arrows), "<  %s  >", value);
                ModMenu_Text(scrPlace, arrows, right, baseline, rowScale, accent, 2);
            }
            else
            {
                ModMenu_Text(scrPlace, value, right - 12.0f, baseline, rowScale, color, 2);
            }
        }
        else if ( row->type == MODROW_APPLY )
        {
            ModMenu_Text(scrPlace, canApply ? "APPLY AND RESTART THE GAME" : "APPLY (nothing changed)", left, baseline, rowScale,
                canApply ? (selected ? white : accent) : dim, 0);
        }
        else
        {
            ModMenu_Text(scrPlace, dirty ? "BACK (drop the changes)" : "BACK", left, baseline, rowScale, color, 0);
        }
    }
    if ( s_top > 0 )
        ModMenu_Text(scrPlace, "more above", right, listTop - 4.0f, smallScale, dim, 2);
    const float listBottom = listTop + (float)MODMENU_VISIBLE_ROWS * rowHeight;
    if ( s_top + MODMENU_VISIBLE_ROWS < s_rowCount )
        ModMenu_Text(scrPlace, "more below", right, listBottom + 10.0f, smallScale, dim, 2);
    UI_FillRect(scrPlace, left, listBottom + 14.0f, right - left, 1.0f, 2, 2, line);

    // what the selected row is
    float y = listBottom + 32.0f;
    const ModMenuRow *row = &s_rows[s_sel];
    if ( !s_menuCount )
        y = ModMenu_Paragraph(scrPlace, "No mods found. A mod is a folder mods\\<name> next to the game with a mod.cfg in it.", left, y, right - left, smallScale, text, 2);
    // more other maps than the engine was measured with: allowed, but the player should know where a failure comes from
    {
        static char lastState[4096];
        static int zones;
        static char state[4096];
        ModManifest_WriteState(s_menuMods, s_menuCount, state, sizeof(state));
        if ( strcmp(state, lastState) )
        {
            static char args[1024];
            char err[128];
            I_strncpyz(lastState, state, sizeof(lastState));
            zones = ModManifest_BuildArgs(s_menuMods, s_menuCount, args, sizeof(args), err, sizeof(err))
                ? ModManifest_ArgsZoneCount(args) : 0;
        }
        if ( zones > MODM_TESTED_EXTRA_ZONES && row->type == MODROW_APPLY ) // under the Apply row's short text: room to spare
            y = ModMenu_Paragraph(scrPlace, va("Loads %d other maps at once: more than has been tested (6). If a map fails to "
                "load or the game runs out of memory, turn a mod or some of its options off.", zones),
                left, y, right - left, smallScale, accent, 3);
    }
    if ( s_notRunning && !dirty )
        y = ModMenu_Paragraph(scrPlace, "The game was not started with this selection. Apply restarts it with what is ticked here.", left, y, right - left, smallScale, accent, 2);
    if ( row->type == MODROW_MOD )
    {
        // the description, and the mods this one needs (ticking it ticks them: ModManifest_SetEnabled)
        const ModInfo *mod = &s_menuMods[row->mod];
        char about[512];
        I_strncpyz(about, mod->description, sizeof(about));
        for ( int r = 0; r < mod->requireCount; ++r )
        {
            const ModInfo *need = ModManifest_Find(s_menuMods, s_menuCount, mod->required[r]);
            I_strncat(about, sizeof(about), va(r ? ", %s" : " Needs: %s", need ? need->title : mod->required[r]));
            if ( r == mod->requireCount - 1 )
                I_strncat(about, sizeof(about), ".");
        }
        y = ModMenu_Paragraph(scrPlace, about, left, y, right - left, smallScale, text, 5);
    }
    else if ( row->type == MODROW_OPTION )
        y = ModMenu_Paragraph(scrPlace, s_menuMods[row->mod].options[row->option].hint, left, y, right - left, smallScale, text, 3);
    else if ( row->type == MODROW_APPLY )
        y = ModMenu_Paragraph(scrPlace, "Saves the selection and starts the game again with it. Mods stay on until you turn them off here.",
            left, y, right - left, smallScale, text, 3);
    if ( s_message[0] )
        ModMenu_Paragraph(scrPlace, s_message, left, y + 4.0f, right - left, smallScale, red, 3);

    ModMenu_Text(scrPlace, "Wheel / arrows: select      Enter / click: tick      Esc / right click: back", 0.0f, top + 408.0f, 0.2f, dim, 1);
    ModMenu_Text(scrPlace, "Left / Right: change a value      PgUp / PgDn: by 10      Home / End: lowest / highest", 0.0f, top + 419.0f, 0.2f, dim, 1);
}

void UI_ModMenu_Draw(int localClientNum)
{
    static cmd_function_s openCmd;
    static bool registered;

    if ( !registered && Sys_IsMainThread() ) // the screen is also drawn from the render thread while a map loads
    {
        registered = true;
        Cmd_AddCommandInternal("bo1_mods", ModMenu_OpenCmd_f, &openCmd);
        ModMenu_LoadBoot();
    }
    if ( Sys_IsHeadless() )
        return;
    const ScreenPlacement *scrPlace = &scrPlaceView[localClientNum];
    if ( s_open )
    {
        if ( !Com_IsSPFrontEndRunning() ) // a map was started some other way
        {
            s_open = false;
            return;
        }
        ModMenu_DrawMenu(scrPlace);
        return;
    }
    if ( ModMenu_OnMainMenu(localClientNum) )
        ModMenu_DrawMainMenuEntry(scrPlace);
}
