// "BO1 Zombies.exe" - the launcher: what the installer's shortcut starts (not part of the original game).
//
// It finds the game folder (the folder BO1Zombies.exe is in):
//   1. next to itself (the installed game, and build\Release),
//   2. in build\Release next to itself (a copy in the project folder),
//   3. in the folder it remembers (HKCU\Software\BO1Zombies, GameDir: saved whenever it found the game),
//   4. else it asks for the folder once.
// First start (no setup marker in the game folder): the game needs the original Call of Duty: Black Ops files
// (zone\, main\*.iwd, video\, ... about 11 GB). The launcher finds the Steam install (Steam's uninstall entry for
// app 42700, then every Steam library in libraryfolders.vdf), or asks for the folder, copies the files next to the game
// with a progress window (resumable: a file already there with the same size is skipped), unpacks DirectX 9's
// d3dx9_43.dll and xinput1_3.dll from the install's own Redist\DirectX, and writes the marker. The Steam install is only
// read. Then, and on every later start, it starts the game the way Play.bat does.
// Mods are not this program's business: the game's own Mods menu saves them and the game applies them at start-up
// (src/ui/ui_modmenu.cpp). Anything on this program's command line is passed on to the game.
#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>

#include <string>
#include <vector>

static const wchar_t *const kTitle = L"BO1 Zombies";
static const wchar_t *const kRegKey = L"Software\\BO1Zombies";
static const wchar_t *const kGameExe = L"BO1Zombies.exe";
static const wchar_t *const kSetupMarker = L"bo1zombies_setup.txt";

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


// ---------------------------------------------------------------------------------------------------------------
// first start: the original game's files
// ---------------------------------------------------------------------------------------------------------------

static bool DirExists(const std::wstring &path)
{
    const DWORD attr = GetFileAttributesW(path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY);
}

static bool IsBlackOpsDir(const std::wstring &dir)
{
    return !dir.empty() && DirExists(dir + L"\\zone") && DirExists(dir + L"\\main");
}

static std::wstring RegString(HKEY root, const wchar_t *key, const wchar_t *value, DWORD flags)
{
    wchar_t buf[MAX_PATH * 2];
    DWORD size = sizeof(buf);
    if ( RegGetValueW(root, key, value, RRF_RT_REG_SZ | flags, NULL, buf, &size) != ERROR_SUCCESS )
        return L"";
    std::wstring s = buf;
    for ( size_t i = 0; i < s.size(); ++i )
        if ( s[i] == L'/' )
            s[i] = L'\\';
    while ( s.size() > 3 && s[s.size() - 1] == L'\\' )
        s.erase(s.size() - 1);
    return s;
}

// the "path" entries of steamapps\libraryfolders.vdf (UTF-8; "D:\\SteamLibrary" with doubled backslashes)
static void AddSteamLibraries(const std::wstring &steam, std::vector<std::wstring> &out)
{
    out.push_back(steam);
    HANDLE f = CreateFileW((steam + L"\\steamapps\\libraryfolders.vdf").c_str(), GENERIC_READ, FILE_SHARE_READ, NULL,
        OPEN_EXISTING, 0, NULL);
    if ( f == INVALID_HANDLE_VALUE )
        return;
    std::string text;
    char buf[4096];
    DWORD got;
    while ( ReadFile(f, buf, sizeof(buf), &got, NULL) && got )
        text.append(buf, got);
    CloseHandle(f);
    for ( size_t at = text.find("\"path\""); at != std::string::npos; at = text.find("\"path\"", at + 6) )
    {
        size_t open = text.find('"', at + 6);
        size_t close = open == std::string::npos ? open : text.find('"', open + 1);
        if ( close == std::string::npos )
            break;
        std::string path;
        for ( size_t i = open + 1; i < close; ++i )
        {
            if ( text[i] == '\\' && i + 1 < close && text[i + 1] == '\\' )
                ++i;
            path += text[i];
        }
        wchar_t wide[MAX_PATH * 2];
        const int n = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), (int)path.size(), wide, MAX_PATH * 2 - 1);
        if ( n > 0 )
        {
            wide[n] = 0;
            out.push_back(wide);
        }
    }
}

static std::wstring FindBlackOps()
{
    // Steam's own uninstall entry for Call of Duty: Black Ops (app 42700)
    const wchar_t *uninstall = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Steam App 42700";
    std::wstring dir = RegString(HKEY_LOCAL_MACHINE, uninstall, L"InstallLocation", RRF_SUBKEY_WOW6432KEY);
    if ( IsBlackOpsDir(dir) )
        return dir;
    dir = RegString(HKEY_LOCAL_MACHINE, uninstall, L"InstallLocation", RRF_SUBKEY_WOW6464KEY);
    if ( IsBlackOpsDir(dir) )
        return dir;
    // every Steam library
    std::vector<std::wstring> steams, libraries;
    steams.push_back(RegString(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", 0));
    steams.push_back(RegString(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Valve\\Steam", L"InstallPath", RRF_SUBKEY_WOW6432KEY));
    steams.push_back(L"C:\\Program Files (x86)\\Steam");
    steams.push_back(L"C:\\Program Files\\Steam");
    for ( size_t i = 0; i < steams.size(); ++i )
        if ( !steams[i].empty() )
            AddSteamLibraries(steams[i], libraries);
    for ( size_t i = 0; i < libraries.size(); ++i )
    {
        dir = libraries[i] + L"\\steamapps\\common\\Call of Duty Black Ops";
        if ( IsBlackOpsDir(dir) )
            return dir;
    }
    return L"";
}

static std::wstring AskForBlackOps()
{
    for ( ;; )
    {
        BROWSEINFOW info;
        wchar_t picked[MAX_PATH];

        ZeroMemory(&info, sizeof(info));
        info.lpszTitle = L"Where is Call of Duty: Black Ops installed? Pick the folder that holds BlackOps.exe.";
        info.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
        LPITEMIDLIST item = SHBrowseForFolderW(&info);
        if ( !item )
            return L"";
        const BOOL ok = SHGetPathFromIDListW(item, picked);
        CoTaskMemFree(item);
        if ( ok )
        {
            TrimSlash(picked);
            if ( IsBlackOpsDir(picked) )
                return picked;
        }
        if ( MessageBoxW(NULL, L"That folder has no zone and main folders: it is not the Black Ops folder.\n\n"
                               L"Pick another folder?", kTitle, MB_RETRYCANCEL | MB_ICONWARNING) != IDRETRY )
            return L"";
    }
}

// the copy, run on a worker thread while the progress window shows it
struct CopyJob
{
    std::wstring src;
    std::wstring dst;
    std::vector<std::wstring> files; // relative to src
    std::vector<ULONGLONG> sizes;
    ULONGLONG total;
    volatile ULONGLONG done;
    ULONGLONG fileBase;
    volatile LONG cancel;
    volatile LONG finished;
    bool ok;
    wchar_t error[600];
};
static CopyJob g_job;

// the files to copy: everything but the launchers Steam starts and the players\ folder (the player's own profile and
// settings: the game makes a fresh one)
static void ListFiles(const std::wstring &rel)
{
    WIN32_FIND_DATAW find;
    HANDLE h = FindFirstFileW((g_job.src + rel + L"\\*").c_str(), &find);
    if ( h == INVALID_HANDLE_VALUE )
        return;
    do
    {
        const std::wstring name = find.cFileName;
        if ( name == L"." || name == L".." )
            continue;
        const std::wstring child = rel + L"\\" + name;
        if ( find.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY )
        {
            if ( rel.empty() && !lstrcmpiW(name.c_str(), L"players") )
                continue;
            ListFiles(child);
            continue;
        }
        if ( rel.empty() && (!lstrcmpiW(name.c_str(), L"BlackOps.exe") || !lstrcmpiW(name.c_str(), L"BlackOpsMP.exe")) )
            continue;
        g_job.files.push_back(child);
        g_job.sizes.push_back(((ULONGLONG)find.nFileSizeHigh << 32) | find.nFileSizeLow);
    }
    while ( FindNextFileW(h, &find) );
    FindClose(h);
}

static DWORD CALLBACK CopyProgress(LARGE_INTEGER, LARGE_INTEGER transferred, LARGE_INTEGER, LARGE_INTEGER, DWORD, DWORD,
    HANDLE, HANDLE, LPVOID)
{
    g_job.done = g_job.fileBase + (ULONGLONG)transferred.QuadPart;
    return g_job.cancel ? PROGRESS_CANCEL : PROGRESS_CONTINUE;
}

static ULONGLONG FileSize(const std::wstring &path, bool *exists)
{
    WIN32_FILE_ATTRIBUTE_DATA data;
    *exists = GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data) != 0;
    return *exists ? (((ULONGLONG)data.nFileSizeHigh << 32) | data.nFileSizeLow) : 0;
}

static DWORD WINAPI CopyThread(LPVOID)
{
    g_job.ok = true;
    for ( size_t i = 0; i < g_job.files.size() && !g_job.cancel; ++i )
    {
        const std::wstring &rel = g_job.files[i];
        const std::wstring from = g_job.src + rel;
        const std::wstring to = g_job.dst + rel;
        g_job.fileBase = g_job.done;
        bool exists;
        const ULONGLONG have = FileSize(to, &exists);
        // the game folder's own files (the game, the launcher, the engine's DLLs, the mods) are never replaced;
        // deeper down, a file of the same size is one an earlier, interrupted setup already copied
        const bool topLevel = rel.find(L'\\', 1) == std::wstring::npos;
        if ( exists && (topLevel || have == g_job.sizes[i]) )
        {
            g_job.done = g_job.fileBase + g_job.sizes[i];
            continue;
        }
        const size_t slash = to.find_last_of(L'\\');
        SHCreateDirectoryExW(NULL, to.substr(0, slash).c_str(), NULL);
        BOOL cancelFlag = FALSE;
        if ( !CopyFileExW(from.c_str(), to.c_str(), CopyProgress, NULL, &cancelFlag, 0) )
        {
            if ( !g_job.cancel )
            {
                wsprintfW(g_job.error, L"Could not copy\n%.250s\n(Windows error %lu).", from.c_str(), GetLastError());
                g_job.ok = false;
            }
            break;
        }
        SetFileAttributesW(to.c_str(), FILE_ATTRIBUTE_NORMAL); // a read-only file in the install stays writable here
        g_job.done = g_job.fileBase + g_job.sizes[i];
    }
    if ( g_job.cancel )
        g_job.ok = false;
    InterlockedExchange(&g_job.finished, 1);
    return 0;
}

static HWND g_bar;
static HWND g_text;

static LRESULT CALLBACK ProgressProc(HWND wnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch ( msg )
    {
    case WM_TIMER:
    {
        const ULONGLONG done = g_job.done;
        const int permille = g_job.total ? (int)(done * 1000 / g_job.total) : 1000;
        SendMessageW(g_bar, PBM_SETPOS, permille, 0);
        wchar_t text[300];
        wsprintfW(text, L"Copying the game files from your Black Ops install (one time only)...\n%lu.%lu GB of %lu.%lu GB",
            (unsigned long)(done / 1073741824ull), (unsigned long)(done % 1073741824ull * 10 / 1073741824ull),
            (unsigned long)(g_job.total / 1073741824ull), (unsigned long)(g_job.total % 1073741824ull * 10 / 1073741824ull));
        SetWindowTextW(g_text, text);
        if ( g_job.finished )
            DestroyWindow(wnd);
        return 0;
    }
    case WM_COMMAND:
        if ( LOWORD(wp) == IDCANCEL )
            InterlockedExchange(&g_job.cancel, 1);
        return 0;
    case WM_CLOSE:
        InterlockedExchange(&g_job.cancel, 1);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(wnd, msg, wp, lp);
}

// copies with a progress window; false: cancelled or failed (g_job.error says why when it failed)
static bool CopyWithProgress()
{
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_PROGRESS_CLASS };
    InitCommonControlsEx(&icc);
    HINSTANCE inst = GetModuleHandleW(NULL);
    WNDCLASSW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = ProgressProc;
    wc.hInstance = inst;
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"BO1ZombiesSetup";
    RegisterClassW(&wc);
    const int w = 520, h = 190;
    HWND wnd = CreateWindowExW(0, wc.lpszClassName, L"BO1 Zombies - first start", WS_CAPTION | WS_SYSMENU,
        (GetSystemMetrics(SM_CXSCREEN) - w) / 2, (GetSystemMetrics(SM_CYSCREEN) - h) / 2, w, h, NULL, NULL, inst, NULL);
    HFONT font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    g_text = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE, 16, 14, w - 48, 40, wnd, NULL, inst, NULL);
    g_bar = CreateWindowExW(0, PROGRESS_CLASSW, NULL, WS_CHILD | WS_VISIBLE, 16, 64, w - 48, 22, wnd, NULL, inst, NULL);
    HWND cancel = CreateWindowExW(0, L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, w - 132, 100, 100, 28,
        wnd, (HMENU)IDCANCEL, inst, NULL);
    SendMessageW(g_text, WM_SETFONT, (WPARAM)font, TRUE);
    SendMessageW(cancel, WM_SETFONT, (WPARAM)font, TRUE);
    SendMessageW(g_bar, PBM_SETRANGE, 0, MAKELPARAM(0, 1000));
    ShowWindow(wnd, SW_SHOW);
    SetTimer(wnd, 1, 200, NULL);
    HANDLE thread = CreateThread(NULL, 0, CopyThread, NULL, 0, NULL);
    MSG m;
    while ( GetMessageW(&m, NULL, 0, 0) > 0 )
    {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    return g_job.ok;
}

// expand.exe (part of Windows) unpacks one file of a cab
static bool ExpandCab(const std::wstring &cab, const wchar_t *file, const std::wstring &dir)
{
    wchar_t sys[MAX_PATH];
    GetSystemDirectoryW(sys, MAX_PATH);
    std::wstring cmd = std::wstring(L"\"") + sys + L"\\expand.exe\" \"" + cab + L"\" -F:" + file + L" \"" + dir + L"\"";
    std::vector<wchar_t> line(cmd.begin(), cmd.end());
    line.push_back(0);
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    if ( !CreateProcessW(NULL, &line[0], NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi) )
        return false;
    WaitForSingleObject(pi.hProcess, 60000);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return FileExists((dir + L"\\" + file).c_str());
}

// true when the game folder has everything; false: the player cancelled, or it failed (and was told)
static bool FirstStartSetup(const std::wstring &game)
{
    if ( FileExists((game + L"\\" + kSetupMarker).c_str()) )
        return true;
    std::wstring src = FindBlackOps();
    for ( ;; )
    {
        if ( src.empty() )
        {
            MessageBoxW(NULL, L"BO1 Zombies runs on the files of Call of Duty: Black Ops, and needs them once.\n\n"
                              L"Black Ops was not found in your Steam libraries. Pick the folder it is installed in (the one "
                              L"with BlackOps.exe) on the next screen.", kTitle, MB_OK | MB_ICONINFORMATION);
            src = AskForBlackOps();
            if ( src.empty() )
                return false;
        }
        std::wstring ask = L"First start: BO1 Zombies makes its own copy of the Call of Duty: Black Ops files it needs "
                           L"(about 11 GB), once. After that it is a separate game in its own folder: it does not use Steam "
                           L"or your Black Ops install, which is only read now, never changed. You could even uninstall "
                           L"Black Ops from Steam afterwards.\n\nBlack Ops found in:\n"
                           + src + L"\n\nYes: copy from there.  No: pick another folder (any copy of Black Ops works, not "
                           L"only Steam's).  Cancel: not now.";
        const int answer = MessageBoxW(NULL, ask.c_str(), kTitle, MB_YESNOCANCEL | MB_ICONQUESTION);
        if ( answer == IDCANCEL )
            return false;
        if ( answer == IDYES )
            break;
        src.clear();
        src = AskForBlackOps();
        if ( src.empty() )
            return false;
    }
    g_job.src = src;
    g_job.dst = game;
    ListFiles(L"");
    g_job.total = 0;
    for ( size_t i = 0; i < g_job.sizes.size(); ++i )
        g_job.total += g_job.sizes[i];
    ULARGE_INTEGER freeBytes;
    if ( GetDiskFreeSpaceExW(game.c_str(), &freeBytes, NULL, NULL) && freeBytes.QuadPart < g_job.total + 536870912ull )
    {
        wchar_t msg[700];
        wsprintfW(msg, L"There is not enough free space on the drive of\n%.300s\n\nThe game files need about %lu GB. "
                       L"Free some space, or install BO1 Zombies on another drive.", game.c_str(),
            (unsigned long)(g_job.total / 1073741824ull + 1));
        MessageBoxW(NULL, msg, kTitle, MB_OK | MB_ICONWARNING);
        return false;
    }
    if ( !CopyWithProgress() )
    {
        if ( g_job.error[0] )
            MessageBoxW(NULL, g_job.error, kTitle, MB_OK | MB_ICONERROR);
        return false;
    }
    // DirectX 9 and XInput, out of the game's own Redist (a fresh Windows lacks them)
    const std::wstring dx = game + L"\\Redist\\DirectX";
    if ( !FileExists((game + L"\\d3dx9_43.dll").c_str()) && !ExpandCab(dx + L"\\Jun2010_d3dx9_43_x86.cab", L"d3dx9_43.dll", game) )
    {
        MessageBoxW(NULL, L"Could not unpack d3dx9_43.dll from the game's Redist\\DirectX folder.", kTitle, MB_OK | MB_ICONERROR);
        return false;
    }
    if ( !FileExists((game + L"\\xinput1_3.dll").c_str()) && !ExpandCab(dx + L"\\APR2007_xinput_x86.cab", L"xinput1_3.dll", game) )
    {
        MessageBoxW(NULL, L"Could not unpack xinput1_3.dll from the game's Redist\\DirectX folder.", kTitle, MB_OK | MB_ICONERROR);
        return false;
    }
    HANDLE marker = CreateFileW((game + L"\\" + kSetupMarker).c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    if ( marker != INVALID_HANDLE_VALUE )
    {
        const char text[] = "BO1 Zombies: the game files were copied from the Black Ops install. Delete this file to copy them again.\r\n";
        DWORD written;
        WriteFile(marker, text, sizeof(text) - 1, &written, NULL);
        CloseHandle(marker);
    }
    return true;
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    static wchar_t dir[MAX_PATH];
    static wchar_t exe[MAX_PATH * 2];
    static wchar_t cmd[4096];
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;

    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if ( !FindGame(dir) )
        return 1;
    SaveDir(dir);
    wsprintfW(exe, L"%s\\%s", dir, kGameExe);
    if ( !FirstStartSetup(dir) )
        return 1;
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
