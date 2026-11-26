// mod: mod manifests (mods/<name>/mod.cfg) - not part of the original game. See mod_manifest.h and mods/README.md.
// Plain C++ without engine includes: tools/modtest builds this file natively and checks it.

#include "mod_manifest.h"

#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void Modm_Copy(char *dst, int size, const char *src)
{
    int n = 0;
    while ( src[n] && n < size - 1 )
    {
        dst[n] = src[n];
        ++n;
    }
    dst[n] = 0;
}

static int Modm_Icmp(const char *a, const char *b)
{
    for ( ;; ++a, ++b )
    {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if ( ca != cb )
            return ca < cb ? -1 : 1;
        if ( !ca )
            return 0;
    }
}

// appends to a string of at most size - 1 characters; false when it did not fit (the string is then unchanged)
static bool Modm_Append(char *out, int size, const char *fmt, ...)
{
    char text[512];
    va_list va;
    va_start(va, fmt);
    int n = vsnprintf(text, sizeof(text), fmt, va);
    va_end(va);
    int len = (int)strlen(out);
    if ( n < 0 || n >= (int)sizeof(text) || len + n >= size )
        return false;
    memcpy(out + len, text, n + 1);
    return true;
}

// a dvar name or value that goes on the command line unquoted: no spaces, quotes, '+' (a new command) or ';'
static bool Modm_SafeWord(const char *s)
{
    if ( !*s )
        return false;
    for ( ; *s; ++s )
    {
        if ( !isalnum((unsigned char)*s) && *s != '_' && *s != '.' && *s != '-' && *s != '/' )
            return false;
    }
    return true;
}

bool ModManifest_ValidName(const char *name)
{
    // what fs_mods takes (FS_ModStackParse): letters, digits, '_'; a leading '_' is the engine's own (mods/_stack)
    if ( !*name || *name == '_' || strlen(name) >= MODM_NAME )
        return false;
    for ( ; *name; ++name )
    {
        if ( !isalnum((unsigned char)*name) && *name != '_' )
            return false;
    }
    return true;
}

void ModManifest_Init(ModInfo *mod, const char *name)
{
    memset(mod, 0, sizeof(*mod));
    Modm_Copy(mod->name, sizeof(mod->name), name);
    Modm_Copy(mod->title, sizeof(mod->title), name);
    mod->order = 50;
}

// one line of a manifest or of the state file split into words; "quoted words" may hold spaces; // starts a comment
struct ModmLine
{
    int count;
    char words[24][256];
};

static const char *Modm_ReadLine(const char *p, ModmLine *line)
{
    line->count = 0;
    while ( *p && *p != '\n' )
    {
        while ( *p == ' ' || *p == '\t' || *p == '\r' )
            ++p;
        if ( !*p || *p == '\n' )
            break;
        if ( p[0] == '/' && p[1] == '/' )
        {
            while ( *p && *p != '\n' )
                ++p;
            break;
        }
        char word[256];
        int n = 0;
        if ( *p == '"' )
        {
            ++p;
            while ( *p && *p != '"' && *p != '\n' )
            {
                if ( n < (int)sizeof(word) - 1 )
                    word[n++] = *p;
                ++p;
            }
            if ( *p == '"' )
                ++p;
        }
        else
        {
            while ( *p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n' )
            {
                if ( n < (int)sizeof(word) - 1 )
                    word[n++] = *p;
                ++p;
            }
        }
        word[n] = 0;
        if ( line->count < 24 )
            Modm_Copy(line->words[line->count++], 256, word);
    }
    if ( *p == '\n' )
        ++p;
    return p;
}

// a file saved as UTF-8 with a byte order mark (Notepad does that)
static const char *Modm_SkipBom(const char *text)
{
    if ( (unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF )
        return text + 3;
    return text;
}

static bool Modm_Fail(char *err, int errSize, int lineNum, const char *what)
{
    snprintf(err, errSize, "line %d: %s", lineNum, what);
    return false;
}

static bool Modm_ParseSet(ModSet *sets, int *count, const ModmLine *line)
{
    if ( line->count != 3 || *count >= MODM_MAX_SETS || !Modm_SafeWord(line->words[1]) || !Modm_SafeWord(line->words[2])
        || strlen(line->words[1]) >= MODM_DVAR || strlen(line->words[2]) >= sizeof(sets[0].value) )
        return false;
    Modm_Copy(sets[*count].dvar, MODM_DVAR, line->words[1]);
    Modm_Copy(sets[*count].value, sizeof(sets[0].value), line->words[2]);
    ++*count;
    return true;
}

bool ModManifest_Parse(ModInfo *mod, const char *text, char *err, int errSize)
{
    ModmLine line;
    int lineNum = 0;

    err[0] = 0;
    text = Modm_SkipBom(text);
    while ( *text )
    {
        text = Modm_ReadLine(text, &line);
        ++lineNum;
        if ( !line.count )
            continue;
        const char *key = line.words[0];
        const int args = line.count - 1;
        if ( !Modm_Icmp(key, "name") && args == 1 )
        {
            Modm_Copy(mod->title, sizeof(mod->title), line.words[1]);
        }
        else if ( !Modm_Icmp(key, "description") && args == 1 )
        {
            Modm_Copy(mod->description, sizeof(mod->description), line.words[1]);
        }
        else if ( !Modm_Icmp(key, "order") && args == 1 )
        {
            mod->order = atoi(line.words[1]);
        }
        else if ( !Modm_Icmp(key, "gamedir") && args == 1 )
        {
            mod->gamedir = atoi(line.words[1]);
        }
        else if ( !Modm_Icmp(key, "nostack") && args == 0 )
        {
            mod->nostack = true;
        }
        else if ( !Modm_Icmp(key, "maps") && args >= 1 )
        {
            // maps "<label>" <map> [<map> ...]
            Modm_Copy(mod->mapsLabel, sizeof(mod->mapsLabel), line.words[1]);
            for ( int i = 2; i < line.count; ++i )
            {
                if ( mod->mapCount >= MODM_MAX_MAPS || !Modm_SafeWord(line.words[i]) )
                    return Modm_Fail(err, errSize, lineNum, "maps: too many maps or a bad map name");
                Modm_Copy(mod->maps[mod->mapCount++], MODM_DVAR, line.words[i]);
            }
            if ( !mod->mapCount )
                return Modm_Fail(err, errSize, lineNum, "maps \"<label>\" <map> [<map> ...]");
        }
        else if ( !Modm_Icmp(key, "set") )
        {
            if ( !Modm_ParseSet(mod->sets, &mod->setCount, &line) )
                return Modm_Fail(err, errSize, lineNum, "set <dvar> <value> (one word each, at most 8)");
        }
        else if ( !Modm_Icmp(key, "set_off") )
        {
            if ( !Modm_ParseSet(mod->offSets, &mod->offSetCount, &line) )
                return Modm_Fail(err, errSize, lineNum, "set_off <dvar> <value> (one word each, at most 8)");
        }
        else if ( !Modm_Icmp(key, "stack") && args == 1 )
        {
            if ( mod->stackCount >= MODM_MAX_STACKS || !ModManifest_ValidName(line.words[1]) )
                return Modm_Fail(err, errSize, lineNum, "stack <mod>");
            Modm_Copy(mod->stacks[mod->stackCount++], MODM_NAME, line.words[1]);
        }
        else if ( !Modm_Icmp(key, "needs") && args == 2 )
        {
            // needs <zone> "<the pack that has it>"
            if ( mod->needCount >= MODM_MAX_STACKS || !Modm_SafeWord(line.words[1]) || strlen(line.words[1]) >= MODM_DVAR )
                return Modm_Fail(err, errSize, lineNum, "needs <zone> \"<pack name>\" (at most 4)");
            Modm_Copy(mod->needZones[mod->needCount], MODM_DVAR, line.words[1]);
            Modm_Copy(mod->needPacks[mod->needCount++], 64, line.words[2]);
        }
        else if ( !Modm_Icmp(key, "requires") && args == 1 )
        {
            if ( mod->requireCount >= MODM_MAX_STACKS || !ModManifest_ValidName(line.words[1]) )
                return Modm_Fail(err, errSize, lineNum, "requires <mod>");
            Modm_Copy(mod->required[mod->requireCount++], MODM_NAME, line.words[1]);
        }
        else if ( !Modm_Icmp(key, "conflicts") && args == 1 )
        {
            if ( mod->conflictCount >= MODM_MAX_STACKS || !ModManifest_ValidName(line.words[1]) )
                return Modm_Fail(err, errSize, lineNum, "conflicts <mod>");
            Modm_Copy(mod->conflicts[mod->conflictCount++], MODM_NAME, line.words[1]);
        }
        else if ( !Modm_Icmp(key, "option") )
        {
            // option <dvar> bool <default> "<label>" ["<hint>"] [always]
            // option <dvar> int <default> <min> <max> <step> "<label>" ["<hint>"] [always] [capacity]
            // option <dvar> choice <default value> "<label>" ["<hint>"]      followed by choice lines
            if ( mod->optionCount >= MODM_MAX_OPTIONS || args < 4 || !Modm_SafeWord(line.words[1])
                || strlen(line.words[1]) >= MODM_DVAR )
                return Modm_Fail(err, errSize, lineNum, "option: too many options or a bad dvar name");
            ModOption *opt = &mod->options[mod->optionCount];
            memset(opt, 0, sizeof(*opt));
            Modm_Copy(opt->dvar, sizeof(opt->dvar), line.words[1]);
            int next;
            if ( !Modm_Icmp(line.words[2], "bool") )
            {
                opt->type = MODOPT_BOOL;
                opt->def = atoi(line.words[3]) != 0;
                opt->min = 0;
                opt->max = 1;
                opt->step = 1;
                next = 4;
            }
            else if ( !Modm_Icmp(line.words[2], "int") && args >= 7 )
            {
                opt->type = MODOPT_INT;
                opt->def = atoi(line.words[3]);
                opt->min = atoi(line.words[4]);
                opt->max = atoi(line.words[5]);
                opt->step = atoi(line.words[6]);
                if ( opt->min > opt->max || opt->step < 1 || opt->def < opt->min || opt->def > opt->max )
                    return Modm_Fail(err, errSize, lineNum, "option int: need min <= default <= max and step >= 1");
                next = 7;
            }
            else if ( !Modm_Icmp(line.words[2], "choice") )
            {
                opt->type = MODOPT_CHOICE;
                Modm_Copy(opt->defValue, sizeof(opt->defValue), line.words[3]); // resolved when its choice lines are in
                next = 4;
            }
            else
                return Modm_Fail(err, errSize, lineNum, "option <dvar> bool|int|choice ...");
            if ( next >= line.count )
                return Modm_Fail(err, errSize, lineNum, "option: the label is missing");
            Modm_Copy(opt->label, sizeof(opt->label), line.words[next++]);
            for ( ; next < line.count; ++next )
            {
                if ( !Modm_Icmp(line.words[next], "always") )
                    opt->always = true;
                else if ( !Modm_Icmp(line.words[next], "capacity") && opt->type == MODOPT_INT )
                    opt->capacity = true;
                else
                    Modm_Copy(opt->hint, sizeof(opt->hint), line.words[next]);
            }
            opt->value = opt->def;
            ++mod->optionCount;
        }
        else if ( !Modm_Icmp(key, "choice") && args == 2 )
        {
            // choice <value> "<text>": one more value of the option above
            ModOption *opt = mod->optionCount ? &mod->options[mod->optionCount - 1] : 0;
            if ( !opt || opt->type != MODOPT_CHOICE || opt->choiceCount >= MODM_MAX_CHOICES || !Modm_SafeWord(line.words[1])
                || strlen(line.words[1]) >= MODM_DVAR )
                return Modm_Fail(err, errSize, lineNum, "choice <value> \"<text>\" goes under an option ... choice line (at most 12)");
            ModChoice *choice = &opt->choices[opt->choiceCount];
            Modm_Copy(choice->value, sizeof(choice->value), line.words[1]);
            Modm_Copy(choice->text, sizeof(choice->text), line.words[2]);
            ++opt->choiceCount;
        }
        else if ( !Modm_Icmp(key, "zones") && args >= 2 )
        {
            // zones <map|*> <zone> [<zone> ...] [if <dvar> [<dvar> ...]] [unless <dvar> [<dvar> ...]]
            if ( mod->zoneRuleCount >= MODM_MAX_ZONE_RULES || !(Modm_SafeWord(line.words[1]) || !strcmp(line.words[1], "*")) )
                return Modm_Fail(err, errSize, lineNum, "zones: too many rules or a bad map name");
            ModZoneRule *rule = &mod->zoneRules[mod->zoneRuleCount];
            memset(rule, 0, sizeof(*rule));
            Modm_Copy(rule->map, sizeof(rule->map), line.words[1]);
            int part = 0; // 0 zones, 1 if, 2 unless
            for ( int i = 2; i < line.count; ++i )
            {
                const char *word = line.words[i];
                if ( !Modm_Icmp(word, "if") && part == 0 )
                    part = 1;
                else if ( !Modm_Icmp(word, "unless") && part < 2 )
                    part = 2;
                else if ( !Modm_SafeWord(word) || strlen(word) >= MODM_DVAR )
                    return Modm_Fail(err, errSize, lineNum, "zones: a bad zone or dvar name");
                else if ( part == 0 )
                {
                    if ( !Modm_Append(rule->zones, sizeof(rule->zones), "%s%s", rule->zones[0] ? " " : "", word) )
                        return Modm_Fail(err, errSize, lineNum, "zones: too many zones");
                }
                else
                {
                    int *n = part == 1 ? &rule->ifCount : &rule->unlessCount;
                    if ( *n >= MODM_MAX_IFS )
                        return Modm_Fail(err, errSize, lineNum, "zones: at most 4 dvars after if and after unless");
                    Modm_Copy((part == 1 ? rule->ifDvars : rule->unlessDvars)[(*n)++], MODM_DVAR, word);
                }
            }
            if ( !rule->zones[0] )
                return Modm_Fail(err, errSize, lineNum, "zones <map|*> <zone> [<zone> ...]");
            ++mod->zoneRuleCount;
        }
        else
        {
            char what[320];
            snprintf(what, sizeof(what), "unknown or incomplete line '%s'", key);
            return Modm_Fail(err, errSize, lineNum, what);
        }
    }
    for ( int o = 0; o < mod->optionCount; ++o )
    {
        ModOption *opt = &mod->options[o];
        if ( opt->type != MODOPT_CHOICE )
            continue;
        if ( !opt->choiceCount )
        {
            snprintf(err, errSize, "option %s: a choice option needs choice lines", opt->dvar);
            return false;
        }
        // the default: the choice whose value the option line named, else the first one
        for ( int c = 0; c < opt->choiceCount; ++c )
        {
            if ( !Modm_Icmp(opt->choices[c].value, opt->defValue) )
                opt->def = c;
        }
        opt->value = opt->def;
    }
    return true;
}

void ModManifest_Sort(ModInfo *mods, int count)
{
    // insertion sort by order, then name. A ModInfo is large: sort indices, then permute once through a copy.
    int index[MODM_MAX_MODS];

    if ( count > MODM_MAX_MODS )
        count = MODM_MAX_MODS;
    if ( count < 2 )
        return;
    ModInfo *sorted = (ModInfo *)malloc(sizeof(ModInfo) * count);
    if ( !sorted )
        return;
    for ( int i = 0; i < count; ++i )
    {
        int j = i;
        while ( j > 0 && (mods[index[j - 1]].order > mods[i].order
                          || (mods[index[j - 1]].order == mods[i].order && Modm_Icmp(mods[index[j - 1]].name, mods[i].name) > 0)) )
        {
            index[j] = index[j - 1];
            --j;
        }
        index[j] = i;
    }
    for ( int i = 0; i < count; ++i )
        sorted[i] = mods[index[i]];
    for ( int i = 0; i < count; ++i )
        mods[i] = sorted[i];
    free(sorted);
}

const ModInfo *ModManifest_Find(const ModInfo *mods, int count, const char *name)
{
    for ( int i = 0; i < count; ++i )
    {
        if ( !Modm_Icmp(mods[i].name, name) )
            return &mods[i];
    }
    return 0;
}

bool ModManifest_SupportsMap(const ModInfo *mod, const char *mapName)
{
    if ( !mod->mapCount )
        return true;
    for ( int i = 0; i < mod->mapCount; ++i )
    {
        if ( !Modm_Icmp(mod->maps[i], mapName) )
            return true;
    }
    return false;
}

static bool Modm_Conflicts(const ModInfo *a, const ModInfo *b)
{
    for ( int i = 0; i < a->conflictCount; ++i )
    {
        if ( !Modm_Icmp(a->conflicts[i], b->name) )
            return true;
    }
    return false;
}

static bool Modm_Requires(const ModInfo *a, const ModInfo *b)
{
    for ( int i = 0; i < a->requireCount; ++i )
    {
        if ( !Modm_Icmp(a->required[i], b->name) )
            return true;
    }
    return false;
}

void ModManifest_SetEnabled(ModInfo *mods, int count, int index, bool enabled)
{
    bool set[MODM_MAX_MODS];

    if ( index < 0 || index >= count || count > MODM_MAX_MODS )
        return;
    for ( int m = 0; m < count; ++m )
        set[m] = m == index;
    // the closure: on = what it requires, and theirs; off = what requires it, and what requires those
    for ( bool grew = true; grew; )
    {
        grew = false;
        for ( int m = 0; m < count; ++m )
        {
            if ( set[m] )
                continue;
            for ( int s = 0; s < count && !set[m]; ++s )
            {
                if ( set[s] && (enabled ? Modm_Requires(&mods[s], &mods[m]) : Modm_Requires(&mods[m], &mods[s])) )
                {
                    set[m] = true;
                    grew = true;
                }
            }
        }
    }
    for ( int m = 0; m < count; ++m )
    {
        if ( set[m] )
            mods[m].enabled = enabled;
    }
    if ( !enabled )
        return;
    // what conflicts with any of them goes off, with what requires it
    for ( int m = 0; m < count; ++m )
    {
        if ( set[m] || !mods[m].enabled )
            continue;
        for ( int s = 0; s < count; ++s )
        {
            if ( set[s] && (Modm_Conflicts(&mods[s], &mods[m]) || Modm_Conflicts(&mods[m], &mods[s])) )
            {
                ModManifest_SetEnabled(mods, count, m, false);
                break;
            }
        }
    }
}

static const char *Modm_OptionValue(const ModOption *opt, char *buf, int size)
{
    if ( opt->type == MODOPT_CHOICE )
        return opt->choices[opt->value].value;
    snprintf(buf, size, "%d", opt->value);
    return buf;
}

static void Modm_SetOptionValue(ModOption *opt, const char *value)
{
    if ( opt->type == MODOPT_CHOICE )
    {
        for ( int c = 0; c < opt->choiceCount; ++c )
        {
            if ( !Modm_Icmp(opt->choices[c].value, value) )
                opt->value = c;
        }
        return;
    }
    int v = atoi(value);
    if ( opt->type == MODOPT_BOOL )
        v = v != 0;
    if ( v < opt->min )
        v = opt->min;
    if ( v > opt->max )
        v = opt->max;
    opt->value = v;
}

void ModManifest_ApplyState(ModInfo *mods, int count, const char *stateText)
{
    ModmLine line;

    stateText = Modm_SkipBom(stateText);
    while ( *stateText )
    {
        stateText = Modm_ReadLine(stateText, &line);
        if ( line.count < 2 )
            continue;
        ModInfo *mod = (ModInfo *)ModManifest_Find(mods, count, line.words[1]);
        if ( !mod )
            continue; // a mod that is gone
        if ( !Modm_Icmp(line.words[0], "on") && line.count == 2 )
        {
            ModManifest_SetEnabled(mods, count, (int)(mod - mods), true);
        }
        else if ( !Modm_Icmp(line.words[0], "opt") && line.count == 4 )
        {
            for ( int o = 0; o < mod->optionCount; ++o )
            {
                if ( !Modm_Icmp(mod->options[o].dvar, line.words[2]) )
                    Modm_SetOptionValue(&mod->options[o], line.words[3]);
            }
        }
    }
}

int ModManifest_WriteState(const ModInfo *mods, int count, char *out, int size)
{
    char buf[32];

    out[0] = 0;
    Modm_Append(out, size, "// BO1 Zombies: the mods picked in the main menu's Mods screen. Written by the game.\n");
    for ( int m = 0; m < count; ++m )
    {
        const ModInfo *mod = &mods[m];
        if ( mod->enabled )
            Modm_Append(out, size, "on %s\n", mod->name);
        for ( int o = 0; o < mod->optionCount; ++o )
        {
            const ModOption *opt = &mod->options[o];
            if ( opt->value != opt->def )
                Modm_Append(out, size, "opt %s %s %s\n", mod->name, opt->dvar, Modm_OptionValue(opt, buf, sizeof(buf)));
        }
    }
    return (int)strlen(out);
}

// the engine's limits for n zombies alive at once: tools/horde_flags.js's numbers (each measured, see the comments there)
static bool Modm_AppendCapacity(char *out, int size, const ModOption *opt)
{
    const int n = opt->value;
    bool ok = true;
    int v;

    v = n + 40; // +40 reserve, within MAX_ACTORS_CAP
    if ( v < 32 )
        v = 32;
    if ( v > 1024 )
        v = 1024;
    ok = ok && Modm_Append(out, size, " +set bo1_mod_maxactors %d", v);
    if ( n > 100 ) // renderer skinned-vertex cache (retail 8 MB)
    {
        v = 16 * (int)ceil(((double)n * 70.0 * 1.5 / 600.0 + 0.15625) / 16.0);
        if ( v < 32 )
            v = 32;
        ok = ok && Modm_Append(out, size, " +set r_mod_skinCacheMB %d", v);
    }
    if ( n > 150 ) // renderer special-model slots per frame (retail 256)
    {
        v = 256 * (int)ceil((double)(n + 128) / 256.0);
        if ( v > 2048 )
            v = 2048;
        ok = ok && Modm_Append(out, size, " +set r_mod_gfxEnts %d", v);
    }
    if ( n > 300 )
    {
        v = 32 * (int)ceil(3.0 * (double)(n + 128) / 32.0); // model lighting: three frames of moving models
        if ( v > 5120 )
            v = 5120;
        ok = ok && Modm_Append(out, size, " +set r_mod_modelLightingEntries %d", v);
        // script variable pool, networked entity numbers, shared shader constant sets, effect elements, animated models
        ok = ok && Modm_Append(out, size, " +set bo1_mod_scriptvars 2 +set bo1_mod_netents %d +set r_mod_scsShare 1"
            " +set r_mod_fxElems 4096 +set r_dobjLimit 1024", n >= 900 ? 2 : 1);
        // exact server options, and the client drawing while the listen server's frame still runs
        ok = ok && Modm_Append(out, size, " +set bo1_mod_svfast 1 +set cg_mod_asyncServer 1");
    }
    if ( n >= 900 && !strcmp(opt->dvar, "horde_max_zombies") ) // n / 60 spawns per second cannot refill a horde this size
        ok = ok && Modm_Append(out, size, " +set horde_fill_rate 30");
    return ok;
}

// a dvar as the selection would set it: on when an enabled mod's option or set gives it a value other than "0"
static bool Modm_SelectionDvarOn(const ModInfo *mods, int count, const char *dvar)
{
    char buf[32];
    for ( int m = 0; m < count; ++m )
    {
        if ( !mods[m].enabled )
            continue;
        for ( int o = 0; o < mods[m].optionCount; ++o )
        {
            const ModOption *opt = &mods[m].options[o];
            if ( !Modm_Icmp(opt->dvar, dvar) && strcmp(Modm_OptionValue(opt, buf, sizeof(buf)), "0") )
                return true;
        }
        for ( int s = 0; s < mods[m].setCount; ++s )
        {
            if ( !Modm_Icmp(mods[m].sets[s].dvar, dvar) && strcmp(mods[m].sets[s].value, "0") )
                return true;
        }
    }
    return false;
}

struct ModmSelection
{
    const ModInfo *mods;
    int count;
};
static ModmSelection s_selection; // for Modm_SelectionOn, which has ModDvarOnFn's shape

static int Modm_SelectionOn(const char *dvar)
{
    return Modm_SelectionDvarOn(s_selection.mods, s_selection.count, dvar);
}

// a zone rule's "if" / "unless"
// an option's default in the manifests of the stacked mods: on unless it is 0 ("0" for a choice); false for a dvar no
// stacked mod's option sets (a mod that is off sets nothing)
static const char (*s_ruleStack)[MODM_NAME];
static int s_ruleStackCount;

static bool Modm_DefaultOn(const ModInfo *mods, int count, const char *dvar)
{
    char buf[32];
    for ( int m = 0; m < count; ++m )
    {
        bool stacked = false;
        for ( int s = 0; s < s_ruleStackCount && !stacked; ++s )
            stacked = !Modm_Icmp(s_ruleStack[s], mods[m].name);
        if ( !stacked )
            continue;
        for ( int o = 0; o < mods[m].optionCount; ++o )
        {
            ModOption opt = mods[m].options[o];
            if ( Modm_Icmp(opt.dvar, dvar) )
                continue;
            opt.value = opt.def;
            return strcmp(Modm_OptionValue(&opt, buf, sizeof(buf)), "0") != 0;
        }
    }
    return false;
}

static const ModInfo *s_ruleMods;
static int s_ruleCount;

static bool Modm_On(ModDvarOnFn dvarOn, const char *dvar)
{
    const int state = dvarOn(dvar);
    if ( state < 0 )
        return s_ruleMods && Modm_DefaultOn(s_ruleMods, s_ruleCount, dvar);
    return state > 0;
}

static bool Modm_RulePasses(const ModZoneRule *rule, ModDvarOnFn dvarOn)
{
    bool pass = rule->ifCount == 0;
    for ( int i = 0; i < rule->ifCount && !pass; ++i )
        pass = Modm_On(dvarOn, rule->ifDvars[i]);
    for ( int i = 0; i < rule->unlessCount && pass; ++i )
        pass = !Modm_On(dvarOn, rule->unlessDvars[i]);
    return pass;
}

static int Modm_CountWords(const char *list)
{
    int words = 0;
    for ( const char *p = list; *p; )
    {
        while ( *p == ' ' )
            ++p;
        if ( !*p )
            break;
        ++words;
        while ( *p && *p != ' ' )
            ++p;
    }
    return words;
}

// The longest zone list any one map gets with this selection. It goes on the command line after "auto=": the engine
// sizes its memory from the number of zone names there before any dvar exists (PMem_Init, physicalmemory.cpp), and
// the map is only picked later.
static void Modm_MostZones(const ModInfo *mods, int count, const bool *stacked, char *out, int size)
{
    static char stack[MODM_MAX_MODS][MODM_NAME];
    char zones[256];
    int stackCount = 0;

    out[0] = 0;
    for ( int m = 0; m < count; ++m )
    {
        if ( stacked[m] )
            Modm_Copy(stack[stackCount++], MODM_NAME, mods[m].name);
    }
    s_selection.mods = mods;
    s_selection.count = count;
    for ( int m = 0; m < count; ++m )
    {
        if ( !stacked[m] )
            continue;
        for ( int z = 0; z < mods[m].zoneRuleCount; ++z )
        {
            // "*": a map no mod names, so only the rules for every map count
            const char *map = strcmp(mods[m].zoneRules[z].map, "*") ? mods[m].zoneRules[z].map : "_any_map";
            ModManifest_ZonesForMap(mods, count, stack, stackCount, map, Modm_SelectionOn, zones, sizeof(zones));
            if ( Modm_CountWords(zones) > Modm_CountWords(out) )
                Modm_Copy(out, size, zones);
        }
    }
}

bool ModManifest_BuildArgs(const ModInfo *mods, int count, char *out, int size, char *err, int errSize)
{
    bool stacked[MODM_MAX_MODS];
    char buf[32];
    bool any = false;
    bool ok = true;
    const ModInfo *gameDir = 0;

    out[0] = 0;
    err[0] = 0;
    if ( count > MODM_MAX_MODS )
        count = MODM_MAX_MODS;
    for ( int m = 0; m < count; ++m )
    {
        stacked[m] = mods[m].enabled && !mods[m].nostack;
        any = any || mods[m].enabled;
        if ( mods[m].enabled && mods[m].gamedir > 0 && (!gameDir || mods[m].gamedir < gameDir->gamedir) )
            gameDir = &mods[m];
    }
    if ( !any )
        return true;
    // "stack": a mod another enabled mod wants on the search path too
    for ( int m = 0; m < count; ++m )
    {
        if ( !mods[m].enabled )
            continue;
        for ( int s = 0; s < mods[m].stackCount; ++s )
        {
            const ModInfo *dep = ModManifest_Find(mods, count, mods[m].stacks[s]);
            if ( dep && !dep->nostack )
                stacked[dep - mods] = true;
        }
    }
    // bo1_modargs marks the mod part of the command line (the relaunch cuts there) and turns the manifests' map rules on
    ok = ok && Modm_Append(out, size, "+set bo1_modargs 1");
    if ( gameDir ) // logs and saves go to mods/<name>; one player config for every mod (binds, sensitivity)
        ok = ok && Modm_Append(out, size, " +set fs_game mods/%s +set bo1_mod_sharedconfig 1", gameDir->name);
    bool first = true;
    for ( int m = 0; m < count; ++m ) // mods[] is sorted by order: that is the stack order
    {
        if ( !stacked[m] )
            continue;
        ok = ok && Modm_Append(out, size, first ? " +set fs_mods %s" : " %s", mods[m].name);
        first = false;
    }
    for ( int m = 0; m < count; ++m )
    {
        const ModInfo *mod = &mods[m];
        if ( !mod->enabled )
        {
            if ( stacked[m] )
            {
                for ( int s = 0; s < mod->offSetCount; ++s )
                    ok = ok && Modm_Append(out, size, " +set %s %s", mod->offSets[s].dvar, mod->offSets[s].value);
            }
            continue;
        }
        for ( int s = 0; s < mod->setCount; ++s )
            ok = ok && Modm_Append(out, size, " +set %s %s", mod->sets[s].dvar, mod->sets[s].value);
        for ( int o = 0; o < mod->optionCount; ++o )
        {
            const ModOption *opt = &mod->options[o];
            if ( opt->always || opt->value != opt->def )
                ok = ok && Modm_Append(out, size, " +set %s %s", opt->dvar, Modm_OptionValue(opt, buf, sizeof(buf)));
            if ( opt->capacity )
                ok = ok && Modm_AppendCapacity(out, size, opt);
        }
    }
    // "auto=": each map load takes its zones from the manifests (ModManifest_ZonesForMap). The dvar's name and the
    // zone names must be on the command line itself: the engine sizes its asset pools and its memory from them before
    // any dvar exists (db_registry.cpp, physicalmemory.cpp).
    char mostZones[256];
    Modm_MostZones(mods, count, stacked, mostZones, sizeof(mostZones));
    if ( Modm_CountWords(mostZones) > MODM_MAX_EXTRA_ZONES )
    {
        snprintf(err, errSize, "These mods need %d other maps loaded at once (their weapons and enemies); the game can "
            "load %d. Turn a mod or some of its options off.", Modm_CountWords(mostZones), MODM_MAX_EXTRA_ZONES);
        out[0] = 0;
        return false;
    }
    if ( mostZones[0] )
        ok = ok && Modm_Append(out, size, " +set bo1_mod_zones auto=%s", mostZones);
    int lines = 0;
    for ( const char *p = out; *p; ++p )
        lines += *p == '+';
    if ( !ok || (int)strlen(out) > MODM_ARGS_MAX_CHARS || lines > MODM_ARGS_MAX_LINES )
    {
        snprintf(err, errSize, "Too many mods and options for one command line. Turn one off.");
        out[0] = 0;
        return false;
    }
    return true;
}

static ModZoneInstalledFn s_zoneInstalled;

void ModManifest_SetZoneInstalled(ModZoneInstalledFn fn)
{
    s_zoneInstalled = fn;
}

int ModManifest_ArgsZoneCount(const char *args)
{
    const char *at = strstr(args, "bo1_mod_zones auto=");
    if ( !at )
        return 0;
    at += strlen("bo1_mod_zones auto=");
    int words = 0;
    while ( *at && *at != '+' )
    {
        while ( *at == ' ' )
            ++at;
        if ( !*at || *at == '+' )
            break;
        ++words;
        while ( *at && *at != ' ' )
            ++at;
    }
    return words;
}

static bool Modm_HasWord(const char *list, const char *word)
{
    const size_t len = strlen(word);
    for ( const char *p = list; *p; )
    {
        while ( *p == ' ' )
            ++p;
        const char *end = p;
        while ( *end && *end != ' ' )
            ++end;
        if ( (size_t)(end - p) == len && !strncmp(p, word, len) )
            return true;
        p = end;
    }
    return false;
}

void ModManifest_ZonesForMap(const ModInfo *mods, int count, const char (*stack)[MODM_NAME], int stackCount,
    const char *mapName, ModDvarOnFn dvarOn, char *out, int size)
{
    out[0] = 0;
    s_ruleMods = mods;
    s_ruleCount = count;
    s_ruleStack = stack;
    s_ruleStackCount = stackCount;
    for ( int s = 0; s < stackCount; ++s )
    {
        const ModInfo *mod = ModManifest_Find(mods, count, stack[s]);
        if ( !mod || !ModManifest_SupportsMap(mod, mapName) )
            continue;
        for ( int z = 0; z < mod->zoneRuleCount; ++z )
        {
            const ModZoneRule *rule = &mod->zoneRules[z];
            if ( strcmp(rule->map, "*") && Modm_Icmp(rule->map, mapName) )
                continue;
            if ( !Modm_RulePasses(rule, dvarOn) )
                continue;
            for ( const char *p = rule->zones; *p; )
            {
                char zone[MODM_DVAR];
                int n = 0;
                while ( *p == ' ' )
                    ++p;
                while ( *p && *p != ' ' )
                {
                    if ( n < (int)sizeof(zone) - 1 )
                        zone[n++] = *p;
                    ++p;
                }
                zone[n] = 0;
                // the level's own zone is already loaded; a zone two mods ask for is loaded once; one that is not
                // installed is left out (the engine would skip it too)
                if ( n && Modm_Icmp(zone, mapName) && !Modm_HasWord(out, zone) && (!s_zoneInstalled || s_zoneInstalled(zone)) )
                    Modm_Append(out, size, "%s%s", out[0] ? " " : "", zone);
            }
        }
    }
}
