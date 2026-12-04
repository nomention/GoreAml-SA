#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

MYMODCFG(net.nomention.goreaml, GoreAML, 1.0.0, nomention)

uintptr_t pGTASA = 0;
void* hGTASA = NULL;

static void* FindSym(const char* name)
{
    void* p = (void*)aml->GetSym(hGTASA, name);
    logger->Info("%s -> %s", name, p ? "FOUND" : "NOT FOUND");
    return p;
}

extern "C" void OnModLoad()
{
    logger->SetTag("GoreAML");
    pGTASA = aml->GetLib("libGTASA.so");
    hGTASA = aml->GetLibHandle("libGTASA.so");
    logger->Info("GoreAML cargado, libGTASA en 0x%X", (unsigned)pGTASA);

    FindSym("_ZN4CPed14RemoveBodyPartEia");
    FindSym("_ZN12CEventDamage17ComputeDamageAnimEP4CPedb");
}
