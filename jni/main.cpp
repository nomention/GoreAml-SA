#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

MYMODCFG(net.nomention.goreaml, GoreAML, 1.0.0, nomention)

#define LOGPATH "/storage/emulated/0/Android_unprotected/data/com.rockstargames.gtasa/files/GoreAML.log"
#define CHANCE_PERCENT 100

uintptr_t pGTASA = 0;
void* hGTASA = NULL;

static void (*RemoveBodyPart)(void*, int, signed char) = NULL;
static void* (*FindPlayerPed)(int) = NULL;
static void (*ComputeDamageAnim_orig)(void*, void*, bool) = NULL;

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

static void* g_donePed[16];
static int g_doneNode[16];
static int g_doneIdx = 0;

static bool AlreadyDone(void* ped, int node)
{
    for (int i = 0; i < 16; i++)
        if (g_donePed[i] == ped && g_doneNode[i] == node) return true;
    return false;
}

static void MarkDone(void* ped, int node)
{
    g_donePed[g_doneIdx] = ped;
    g_doneNode[g_doneIdx] = node;
    g_doneIdx = (g_doneIdx + 1) % 16;
}

static void ComputeDamageAnim_hook(void* ev, void* ped, bool b)
{
    ComputeDamageAnim_orig(ev, ped, b);

    unsigned* w = (unsigned*)ev;
    int weapon = (int)w[0x18 / 4];
    int piece = (int)w[0x1C / 4];

    if (!ped || !RemoveBodyPart) return;
    if (piece != 5 && piece != 6) return;
    if (weapon < 22 || weapon > 34) return;
    if (FindPlayerPed && ped == FindPlayerPed(-1)) return;
    if ((rand() % 100) >= CHANCE_PERCENT) return;

    int node = (piece == 5) ? 2 : 3;
    if (AlreadyDone(ped, node)) return;
    MarkDone(ped, node);

    LogF("Quitando brazo: ped=%p pieza=%d arma=%d nodo=%d", ped, piece, weapon, node);
    RemoveBodyPart(ped, node, 0);
}

extern "C" void OnModLoad()
{
    logger->SetTag("GoreAML");
    pGTASA = aml->GetLib("libGTASA.so");
    hGTASA = aml->GetLibHandle("libGTASA.so");
    LogF("=== GoreAML v3 cargado ===");

    RemoveBodyPart = (void (*)(void*, int, signed char))FindSym("_ZN4CPed14RemoveBodyPartEia");
    FindPlayerPed = (void* (*)(int))FindSym("_Z13FindPlayerPedi");
    void* cda = FindSym("_ZN12CEventDamage17ComputeDamageAnimEP4CPedb");
    if (cda) aml->Hook(cda, (void*)ComputeDamageAnim_hook, (void**)&ComputeDamageAnim_orig);
}
