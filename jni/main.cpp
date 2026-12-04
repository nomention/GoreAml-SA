#include <stdio.h>
#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

MYMODCFG(net.nomention.goreaml, GoreAML, 1.0.0, nomention)

uintptr_t pGTASA = 0;
void* hGTASA = NULL;

static void Log(const char* fmt, const char* a, const char* b)
{
    FILE* f = fopen("/storage/emulated/0/Android_unprotected/data/com.rockstargames.gtasa/files/GoreAML.log", "a");
    if (f) { fprintf(f, fmt, a, b); fprintf(f, "\n"); fclose(f); }
}

static void* FindSym(const char* name)
{
    void* p = (void*)aml->GetSym(hGTASA, name);
    Log("%s -> %s", name, p ? "FOUND" : "NOT FOUND");
    return p;
}

extern "C" void OnModLoad()
{
    logger->SetTag("GoreAML");
    pGTASA = aml->GetLib("libGTASA.so");
    hGTASA = aml->GetLibHandle("libGTASA.so");
    Log("%s %s", "GoreAML cargado", pGTASA ? "(libGTASA OK)" : "(libGTASA NO encontrada)");

    FindSym("_ZN4CPed14RemoveBodyPartEia");
    FindSym("_ZN12CEventDamage17ComputeDamageAnimEP4CPedb");
}
