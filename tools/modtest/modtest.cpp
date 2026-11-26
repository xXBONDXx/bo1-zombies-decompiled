// Native test driver for src/qcommon/mod_manifest.cpp (the Mods menu's manifest code has no engine includes, so it
// builds anywhere). Used by tools/modtest/check.mjs; see tools/modtest/README.md.
//
//   modtest <mods dir> list                       the mods found, in menu order
//   modtest <mods dir> args <state file>          the + commands for a saved selection
//   modtest <mods dir> zones <map> <state file>   bo1_mod_zones for a map with that selection
//   modtest <mods dir> state <state file>         the selection written back (round trip)
#include "../../src/qcommon/mod_manifest.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

static ModInfo g_mods[MODM_MAX_MODS];
static int g_count;
static std::string g_args;

static std::string ReadFile(const std::string &path)
{
    std::ifstream f(path, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

// a dvar's value as the composed command line sets it ("+set <dvar> <value>"), like the engine after start-up
static int ArgOn(const char *dvar)
{
    const std::string key = std::string("+set ") + dvar + " ";
    size_t at = g_args.rfind(key);
    if ( at == std::string::npos )
        return -1;
    const std::string value = g_args.substr(at + key.size(), g_args.find(" +", at + 1) - at - key.size());
    if ( value.empty() )
        return -1;
    return value != "0";
}

int main(int argc, char **argv)
{
    char err[256];
    static char out[4096];

    if ( argc < 3 )
    {
        fprintf(stderr, "usage: modtest <mods dir> list | args <state> | zones <map> <state> | state <state>\n");
        return 2;
    }
    for ( const auto &entry : std::filesystem::directory_iterator(argv[1]) )
    {
        const std::string name = entry.path().filename().string();
        const std::string cfg = (entry.path() / "mod.cfg").string();
        if ( !entry.is_directory() || !std::filesystem::exists(cfg) )
            continue;
        if ( !ModManifest_ValidName(name.c_str()) || g_count == MODM_MAX_MODS )
        {
            fprintf(stderr, "skipped %s\n", name.c_str());
            continue;
        }
        ModManifest_Init(&g_mods[g_count], name.c_str());
        if ( !ModManifest_Parse(&g_mods[g_count], ReadFile(cfg).c_str(), err, sizeof(err)) )
        {
            fprintf(stderr, "%s: %s\n", cfg.c_str(), err);
            return 1;
        }
        ++g_count;
    }
    ModManifest_Sort(g_mods, g_count);
    const std::string cmd = argv[2];
    if ( cmd == "list" )
    {
        for ( int m = 0; m < g_count; ++m )
            printf("%s|%s|%d options|%s\n", g_mods[m].name, g_mods[m].title, g_mods[m].optionCount, g_mods[m].mapsLabel);
        return 0;
    }
    const char *stateFile = cmd == "zones" ? (argc > 4 ? argv[4] : 0) : (argc > 3 ? argv[3] : 0);
    if ( !stateFile )
        return 2;
    ModManifest_ApplyState(g_mods, g_count, ReadFile(stateFile).c_str());
    if ( cmd == "state" )
    {
        ModManifest_WriteState(g_mods, g_count, out, sizeof(out));
        fputs(out, stdout);
        return 0;
    }
    if ( !ModManifest_BuildArgs(g_mods, g_count, out, sizeof(out), err, sizeof(err)) )
    {
        printf("ERROR %s\n", err);
        return 0;
    }
    g_args = out;
    if ( cmd == "args" )
    {
        printf("%s\n", out);
        return 0;
    }
    if ( cmd == "zones" )
    {
        // the stack as the engine reads it back from fs_mods
        char stack[16][MODM_NAME];
        int stackCount = 0;
        size_t at = g_args.find("+set fs_mods ");
        if ( at != std::string::npos )
        {
            std::stringstream names(g_args.substr(at + 13, g_args.find(" +", at + 1) - at - 13));
            std::string name;
            while ( names >> name && stackCount < 16 )
                snprintf(stack[stackCount++], MODM_NAME, "%s", name.c_str());
        }
        char zones[256];
        ModManifest_ZonesForMap(g_mods, g_count, stack, stackCount, argv[3], ArgOn, zones, sizeof(zones));
        printf("%s\n", zones);
        return 0;
    }
    return 2;
}
