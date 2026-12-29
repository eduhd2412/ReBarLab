#include "SDK/ADLXHelper/Windows/Cpp/ADLXHelper.h"
#include "SDK/Include/IGPUTuning.h"
#include "SDK/Include/IGPUManualGFXTuning.h"
#include "SDK/Include/IGPUManualVRAMTuning.h"
#include "SDK/Include/IGPUManualFanTuning.h"
#include "SDK/Include/IGPUManualPowerTuning.h"
#include <cstdio>
#include <string>
#include <fstream>
#include <sstream>
#include <map>
#include <cstring>
using namespace adlx;

static std::map<int, std::map<int,int>> P;
static std::string Attr(const std::string& t, const char* n) {
    std::string k = std::string(" ") + n + "=\""; size_t a = t.find(k);
    if (a == std::string::npos) return "";
    a += k.size(); return t.substr(a, t.find('"', a) - a);
}
static bool Leer(const std::string& ruta, std::string& dev, std::string& rev) {
    std::ifstream f(ruta); if (!f) return false;
    std::stringstream s; s << f.rdbuf(); std::string x = s.str();
    size_t p = 0; int feat = -1;
    while ((p = x.find('<', p)) != std::string::npos) {
        size_t e = x.find('>', p); if (e == std::string::npos) break;
        std::string t = x.substr(p, e - p); p = e;
        if (t.rfind("<GPU ", 0) == 0) { dev = Attr(t, "DevID"); rev = Attr(t, "RevID"); }
        else if (t.rfind("<FEATURE ", 0) == 0) feat = atoi(Attr(t, "ID").c_str());
        else if (t.rfind("<STATE ", 0) == 0) P[feat][atoi(Attr(t, "ID").c_str())] = atoi(Attr(t, "Value").c_str());
    }
    return P[4].size() == 8 && P[12].size() == 8 && P[5].count(2) && P[8].count(2) && P[22].size() == 10;
}

static int fallos = 0;
static void Res(const char* que, bool ok) { printf("  %-34s %s\n", que, ok ? "OK" : "NO SE PUDO"); if (!ok) fallos++; }

static void Nucleo(IADLXGPUTuningServicesPtr s, IADLXGPUPtr g, bool escribir) {
    IADLXInterfacePtr i; s->GetManualGFXTuning(g, &i);
    IADLXManualGraphicsTuning1Ptr t(i);
    if (!t) { Res("Nucleo: interfaz no disponible", false); return; }
    IADLXManualTuningStateListPtr l; t->GetGPUTuningStates(&l);
    if (!l || l->Size() != 8) { Res("Nucleo: 8 estados", false); return; }
    ADLX_IntRange fr, vr; t->GetGPUTuningRanges(&fr, &vr);
    printf("Nucleo (rango %d-%d MHz, %d-%d mV)\n", fr.minValue, fr.maxValue, vr.minValue, vr.maxValue);
    bool igual = true;
    for (adlx_uint k = 0; k < 8; k++) {
        IADLXManualTuningStatePtr e; l->At(k, &e); int f = 0, v = 0; e->GetFrequency(&f); e->GetVoltage(&v);
        printf("  estado %u: actual %4d MHz %4d mV | perfil %4d MHz %4d mV\n", k, f, v, P[4][k], P[12][k]);
        if (f != P[4][k] || v != P[12][k]) igual = false;
        if (escribir) { e->SetFrequency(P[4][k]); e->SetVoltage(P[12][k]); }
    }
    if (!escribir) { Res(igual ? "Nucleo coincide" : "Nucleo distinto del perfil", true); return; }
    adlx_int malo = -1;
    if (ADLX_FAILED(t->IsValidGPUTuningStates(l, &malo)) || malo >= 0) { Res("Nucleo: valores aceptados", false); return; }
    Res("Nucleo aplicado", ADLX_SUCCEEDED(t->SetGPUTuningStates(l)));
}

static void Memoria(IADLXGPUTuningServicesPtr s, IADLXGPUPtr g, bool escribir) {
    IADLXInterfacePtr i; s->GetManualVRAMTuning(g, &i);
    IADLXManualVRAMTuning2Ptr t2(i); IADLXManualVRAMTuning1Ptr t1(i);
    int quiero = P[5][2], act = 0;
    if (t2) {
        t2->GetMaxVRAMFrequency(&act); printf("Memoria: actual %d MHz | perfil %d MHz\n", act, quiero);
        if (escribir) Res("Memoria aplicada", ADLX_SUCCEEDED(t2->SetMaxVRAMFrequency(quiero)));
    } else if (t1) {
        IADLXManualTuningStateListPtr l; t1->GetVRAMTuningStates(&l);
        if (!l || l->Size() == 0) { Res("Memoria: estados", false); return; }
        IADLXManualTuningStatePtr e; l->At(l->Size() - 1, &e); e->GetFrequency(&act);
        printf("Memoria: actual %d MHz | perfil %d MHz\n", act, quiero);
        if (escribir) { e->SetFrequency(quiero); Res("Memoria aplicada", ADLX_SUCCEEDED(t1->SetVRAMTuningStates(l))); }
    } else Res("Memoria: interfaz no disponible", false);
}

static void Potencia(IADLXGPUTuningServicesPtr s, IADLXGPUPtr g, bool escribir) {
    IADLXInterfacePtr i; s->GetManualPowerTuning(g, &i);
    IADLXManualPowerTuningPtr t(i);
    if (!t) { Res("Potencia: interfaz no disponible", false); return; }
    int act = 0; t->GetPowerLimit(&act); printf("Potencia: actual %+d %% | perfil %+d %%\n", act, P[8][2]);
    if (escribir) Res("Potencia aplicada", ADLX_SUCCEEDED(t->SetPowerLimit(P[8][2])));
}

static void Ventilador(IADLXGPUTuningServicesPtr s, IADLXGPUPtr g, bool escribir) {
    IADLXInterfacePtr i; s->GetManualFanTuning(g, &i);
    IADLXManualFanTuningPtr t(i);
    if (!t) { Res("Ventilador: interfaz no disponible", false); return; }
    IADLXManualFanTuningStateListPtr l; t->GetFanTuningStates(&l);
    if (!l || l->Size() != 5) { Res("Ventilador: 5 puntos", false); return; }
    printf("Ventilador\n");
    for (adlx_uint k = 0; k < 5; k++) {
        IADLXManualFanTuningStatePtr e; l->At(k, &e); int c = 0, v = 0; e->GetTemperature(&c); e->GetFanSpeed(&v);
        int qc = P[22][2 * k], qv = P[22][2 * k + 1];
        printf("  punto %u: actual %d C %d %% | perfil %d C %d %%\n", k + 1, c, v, qc, qv);
        if (escribir) { e->SetTemperature(qc); e->SetFanSpeed(qv); }
    }
    if (!escribir) return;
    Res("Curva del ventilador aplicada", ADLX_SUCCEEDED(t->SetFanTuningStates(l)));
    adlx_bool hay = false;
    if (P[9].count(2) && ADLX_SUCCEEDED(t->IsSupportedMinAcousticLimit(&hay)) && hay)
        Res("Limite acustico aplicado", ADLX_SUCCEEDED(t->SetMinAcousticLimit(P[9][2])));
}

int main(int argc, char** argv) {
    bool escribir = argc > 1 && !strcmp(argv[1], "--aplicar");
    char yo[MAX_PATH]; GetModuleFileNameA(NULL, yo, MAX_PATH);
    std::string dir(yo); dir = dir.substr(0, dir.find_last_of("\\/") + 1);
    std::string dev, rev;
    if (!Leer(dir + "perfil.xml", dev, rev)) { printf("perfil.xml falta o no tiene el formato esperado.\n"); return 2; }
    if (ADLX_FAILED(g_ADLX.Initialize())) { printf("No pude iniciar ADLX (driver de AMD).\n"); return 3; }
    int salida = 4;
    {
        IADLXGPUTuningServicesPtr s; IADLXGPUListPtr lista;
        g_ADLX.GetSystemServices()->GetGPUTuningServices(&s);
        g_ADLX.GetSystemServices()->GetGPUs(&lista);
        for (adlx_uint n = 0; s && lista && n < lista->Size(); n++) {
            IADLXGPUPtr g; lista->At(n, &g);
            const char* d = ""; const char* r = ""; g->DeviceId(&d); g->RevisionId(&r);
            if (_stricmp(d, dev.c_str()) || _stricmp(r, rev.c_str())) { printf("Tarjeta %s rev %s: no es la del perfil.\n", d, r); continue; }
            Nucleo(s, g, escribir); Memoria(s, g, escribir); Potencia(s, g, escribir); Ventilador(s, g, escribir);
            salida = fallos ? 1 : 0;
        }
    }
    g_ADLX.Terminate();
    return salida;
}
