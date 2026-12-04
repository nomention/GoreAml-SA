#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

MYMODCFG(net.nomention.zonedamage, ZoneDamage, 1.0.0, nomention)

#define BASE "/storage/emulated/0/Android_unprotected/data/com.rockstargames.gtasa/files/"
#define LOGPATH BASE "ZoneDamage.log"
#define INIPATH BASE "configs/ZoneDamage.ini"

uintptr_t pGTASA = 0;
void* hGTASA = NULL;

static float g_head = 2.0f, g_torso = 1.0f, g_arms = 0.6f, g_legs = 0.6f;
static int g_applyToPlayer = 0, g_logHits = 1, g_logCount = 0;

static void* (*FindPlayerPed)(int) = NULL;
static void (*GenDamage_orig)(void*, void*, int, int, int, int) = NULL;

static void LogF(const char* fmt, ...)
{
    FILE* f = fopen(LOGPATH, "a");
    if (!f) return;
    va_list ap;
    va_start(ap, fmt);
    vfprintf(f, fmt, ap);
    va_end(ap);
    fputc('\n', f);
    fclose(f);
}

static void* FindSym(const char* name)
{
    void* p = (void*)aml->GetSym(hGTASA, name);
    LogF("%s -> %s", name, p ? "FOUND" : "NOT FOUND");
    return p;
}

static void LoadIni()
{
    FILE* f = fopen(INIPATH, "r");
    if (!f)
    {
        f = fopen(INIPATH, "w");
        if (f)
        {
            fprintf(f, "[ZoneDamage]\n");
            fprintf(f, "; Multiplicadores de dano por zona (1.0 = normal)\n");
            fprintf(f, "Head=2.0\nTorso=1.0\nArms=0.6\nLegs=0.6\n");
            fprintf(f, "; 1 = tambien aplica al jugador\nApplyToPlayer=0\n");
            fprintf(f, "; 1 = escribe los primeros golpes en ZoneDamage.log\nLogHits=1\n");
            fclose(f);
            LogF("Creado ZoneDamage.ini con valores por defecto");
        }
        else LogF("No pude crear ZoneDamage.ini en configs/");
        return;
    }
    char line[256];
    while (fgets(line, sizeof(line), f))
    {
        if (line[0] == ';' || line[0] == '[') continue;
        char* eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        float v = (float)atof(eq + 1);
        if (!strcmp(line, "Head")) g_head = v;
        else if (!strcmp(line, "Torso")) g_torso = v;
        else if (!strcmp(line, "Arms")) g_arms = v;
        else if (!strcmp(line, "Legs")) g_legs = v;
        else if (!strcmp(line, "ApplyToPlayer")) g_applyToPlayer = (int)v;
        else if (!strcmp(line, "LogHits")) g_logHits = (int)v;
    }
    fclose(f);
}

static void GenDamage_hook(void* victim, void* creator, int weapon, int dmg, int piece, int dir)
{
    float mult = 1.0f;
    bool isPlayer = FindPlayerPed && victim == FindPlayerPed(-1);

    if ((!isPlayer || g_applyToPlayer) && weapon >= 22 && weapon <= 34)
    {
        switch (piece)
        {
            case 3: case 4: mult = g_torso; break;
            case 5: case 6: mult = g_arms; break;
            case 7: case 8: mult = g_legs; break;
            case 9: mult = g_head; break;
            default: break;
        }
    }

    int newDmg = (int)(dmg * mult + 0.5f);
    if (newDmg < 1 && dmg > 0 && mult > 0.0f) newDmg = 1;

    if (g_logHits && g_logCount < 40)
    {
        g_logCount++;
        LogF("GOLPE arma=%d zona=%d dano %d -> %d (x%.2f) jugador=%d", weapon, piece, dmg, newDmg, mult, (int)isPlayer);
    }

    GenDamage_orig(victim, creator, weapon, newDmg, piece, dir);
}

extern "C" void OnModLoad()
{
    logger->SetTag("ZoneDamage");
    pGTASA = aml->GetLib("libGTASA.so");
    hGTASA = aml->GetLibHandle("libGTASA.so");
    LogF("=== ZoneDamage v1 cargado ===");
    LoadIni();
    LogF("Head=%.2f Torso=%.2f Arms=%.2f Legs=%.2f Player=%d", g_head, g_torso, g_arms, g_legs, g_applyToPlayer);

    FindPlayerPed = (void* (*)(int))FindSym("_Z13FindPlayerPedi");

    void* gde = FindSym("_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypei14ePedPieceTypesi");
    if (!gde) gde = FindSym("_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypeiii");

    if (gde) aml->Hook(gde, (void*)GenDamage_hook, (void**)&GenDamage_orig);
    else LogF("No encontre GenerateDamageEvent, el plugin no hara nada");
}
