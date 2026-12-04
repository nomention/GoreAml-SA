#include <stdio.h>
#include <stdarg.h>
#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

MYMODCFG(net.nomention.goreaml, GoreAML, 1.0.0, nomention)

#define LOGPATH "/storage/emulated/0/Android_unprotected/data/com.rockstargames.gtasa/files/GoreAML.log"

uintptr_t pGTASA = 0;
void* hGTASA = NULL;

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

static void (*ComputeDamageAnim_orig)(void*, void*, bool) = NULL;
static void ComputeDamageAnim_hook(void* ev, void* ped, bool b)
{
    unsigned* w = (unsigned*)ev;
    LogF("--- DANO ped=%p flag=%d", ped, (int)b);
    for (int i = 3; i < 15; i++) LogF("  +0x%02X = %u", i * 4, w[i]);
    ComputeDamageAnim_orig(ev, ped, b);
}

extern "C" void OnModLoad()
{
    logger->SetTag("GoreAML");
    pGTASA = aml->GetLib("libGTASA.so");
    hGTASA = aml->GetLibHandle("libGTASA.so");
    LogF("=== GoreAML v2 cargado ===");

    FindSym("_ZN4CPed14RemoveBodyPartEia");
    void* cda = FindSym("_ZN12CEventDamage17ComputeDamageAnimEP4CPedb");
    if (cda) aml->Hook(cda, (void*)ComputeDamageAnim_hook, (void**)&ComputeDamageAnim_orig);
}
