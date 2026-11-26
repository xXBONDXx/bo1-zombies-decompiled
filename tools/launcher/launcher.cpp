// "BO1 Zombies.exe" - the launcher that goes on the desktop (not part of the original game).
//
// Starts the built game (BO1Zombies.exe) the way Play.bat does. It finds the game folder:
//   1. next to itself (it is built into build\Release),
//   2. in build\Release next to itself (a copy in the project folder),
//   3. in the folder it remembers (HKCU\Software\BO1Zombies, GameDir: saved whenever it found the game, and by
//      install-desktop.ps1), which is how the copy on the desktop works,
//   4. else it asks for the folder once.
// Mods are not this program's business: the game's own Mods menu saves them and the game applies them at start-up
// (src/ui/ui_modmenu.cpp). Anything on this program's command line is passed on to the game.
#include <windows.h>
#include <shlobj.h>

static const wchar_t *const kTitle = L"BO1 Zombies";
static const wchar_t *const kRegKey = L"Software\\BO1Zombies";
static const wchar_t *const kGameExe = L"BO1Zombies.exe";

static bool FileExists(const wchar_t *path)
{
    const DWORD attr = GetFileAttributesW(path);
    return attr != INVALID_FILE_ATTRIBUTES;
}

static bool HasGame(const wchar_t *dir)
{
    wchar_t path[MAX_PATH * 2];
    if ( !dir[0] || lstrlenW(dir) > MAX_PATH )
        return false;
    wsprintfW(path, L"%s\\%s", dir, kGameExe);
    return FileExists(path);
}

static void TrimSlash(wchar_t *dir)
{
    int len = lstrlenW(dir);
    while ( len > 3 && (dir[len - 1] == L'\\' || dir[len - 1] == L'/') )
        dir[--len] = 0;
}

static bool ReadSavedDir(wchar_t *dir)
{
    DWORD size = MAX_PATH * sizeof(wchar_t);
    dir[0] = 0;
    return RegGetValueW(HKEY_CURRENT_USER, kRegKey, L"GameDir", RRF_RT_REG_SZ, NULL, dir, &size) == ERROR_SUCCESS;
}

static void SaveDir(const wchar_t *dir)
{
    HKEY key;
    if ( RegCreateKeyExW(HKEY_CURRENT_USER, kRegKey, 0, NULL, 0, KEY_SET_VALUE, NULL, &key, NULL) != ERROR_SUCCESS )
        return;
    RegSetValueExW(key, L"GameDir", 0, REG_SZ, (const BYTE *)dir, (lstrlenW(dir) + 1) * sizeof(wchar_t));
    RegCloseKey(key);
}

// dir itself, or its build\Release (the project folder was picked)
static bool ResolveGameDir(const wchar_t *dir, wchar_t *out)
{
    wchar_t sub[MAX_PATH * 2];
    if ( HasGame(dir) )
    {
        lstrcpynW(out, dir, MAX_PATH);
        return true;
    }
    if ( lstrlenW(dir) > MAX_PATH - 20 )
        return false;
    wsprintfW(sub, L"%s\\build\\Release", dir);
    if ( HasGame(sub) )
    {
        lstrcpynW(out, sub, MAX_PATH);
        return true;
    }
    return false;
}

static bool AskForDir(wchar_t *out)
{
    for ( ;; )
    {
        BROWSEINFOW info;
        wchar_t picked[MAX_PATH];

        ZeroMemory(&info, sizeof(info));
        info.lpszTitle = L"Where is the game? Pick the project folder, or the folder that holds BO1Zombies.exe (build\\Release).";
        info.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
        LPITEMIDLIST item = SHBrowseForFolderW(&info);
        if ( !item )
            return false;
        const BOOL ok = SHGetPathFromIDListW(item, picked);
        CoTaskMemFree(item);
        if ( ok )
        {
            TrimSlash(picked);
            if ( ResolveGameDir(picked, out) )
                return true;
        }
        if ( MessageBoxW(NULL, L"BO1Zombies.exe is not in that folder (nor in its build\\Release).\n\n"
                               L"The game has to be built first. Pick another folder?", kTitle, MB_RETRYCANCEL | MB_ICONWARNING) != IDRETRY )
            return false;
    }
}

static bool FindGame(wchar_t *out)
{
    wchar_t own[MAX_PATH];
    wchar_t saved[MAX_PATH];

    const DWORD len = GetModuleFileNameW(NULL, own, MAX_PATH);
    if ( len > 0 && len < MAX_PATH )
    {
        wchar_t *slash = own + len;
        while ( slash > own && *slash != L'\\' )
            --slash;
        *slash = 0;
        if ( ResolveGameDir(own, out) )
            return true;
    }
    if ( ReadSavedDir(saved) )
    {
        TrimSlash(saved);
        if ( ResolveGameDir(saved, out) )
            return true;
    }
    return AskForDir(out);
}

// the part of this program's command line after its own name
static const wchar_t *OwnArguments()
{
    const wchar_t *p = GetCommandLineW();
    if ( *p == L'"' )
    {
        ++p;
        while ( *p && *p != L'"' )
            ++p;
        if ( *p == L'"' )
            ++p;
    }
    else
    {
        while ( *p && *p != L' ' && *p != L'\t' )
            ++p;
    }
    while ( *p == L' ' || *p == L'\t' )
        ++p;
    return p;
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    static wchar_t dir[MAX_PATH];
    static wchar_t exe[MAX_PATH * 2];
    static wchar_t zone[MAX_PATH * 2];
    static wchar_t cmd[4096];
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;

    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if ( !FindGame(dir) )
        return 1;
    SaveDir(dir);
    wsprintfW(exe, L"%s\\%s", dir, kGameExe);
    wsprintfW(zone, L"%s\\zone", dir);
    if ( !FileExists(zone) )
    {
        MessageBoxW(NULL, L"The game is built, but the original game's files are not next to it yet.\n\n"
                          L"Run setup.ps1 in the project folder once (it copies them from your Call of Duty: Black Ops install).",
            kTitle, MB_OK | MB_ICONINFORMATION);
        return 1;
    }
    const wchar_t *extra = OwnArguments();
    if ( lstrlenW(exe) + 2 * lstrlenW(dir) + lstrlenW(extra) + 256 > 4096 )
        return 1;
    // Play.bat's line (lstrcat, not wsprintf: wsprintf stops at 1024 characters)
    lstrcpyW(cmd, L"\"");
    lstrcatW(cmd, exe);
    lstrcatW(cmd, L"\" +set bo1_zombies 1 +set fs_b \"");
    lstrcatW(cmd, dir);
    lstrcatW(cmd, L"\" +set fs_h \"");
    lstrcatW(cmd, dir);
    lstrcatW(cmd, L"\" +set logfile 2 +set net_ip 127.0.0.1 +set r_fullscreen 0 +set r_borderless 1 +set vid_xpos 0 +set vid_ypos 0");
    if ( *extra )
    {
        lstrcatW(cmd, L" ");
        lstrcatW(cmd, extra);
    }
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));
    if ( !CreateProcessW(exe, cmd, NULL, NULL, FALSE, 0, NULL, dir, &si, &pi) )
    {
        wchar_t msg[MAX_PATH * 2 + 96];
        wsprintfW(msg, L"Could not start\n%s\n(Windows error %lu).", exe, GetLastError());
        MessageBoxW(NULL, msg, kTitle, MB_OK | MB_ICONERROR);
        return 1;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return 0;
}
