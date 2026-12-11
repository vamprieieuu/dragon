#pragma once
#include "AEConfig.h"
#include "AE_Effect.h"
#include "AE_EffectUI.h"
#include <adobesdk/DrawbotSuite.h>
#include "AE_EffectSuites.h"
#include "AE_EffectCB.h"
#include "AE_Macros.h"
#include "AEFX_SuiteHelper.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace dragon_ui {
constexpr int kGradientUiParam = 104;
constexpr int kImportGrdParam = 105;
constexpr int kStopColorParam = 103;
constexpr int kGradientSmoothnessParam = 109;
constexpr int kGradientOpacityParam = 110;
constexpr int kGradientReverseParam = 111;
constexpr int kGradientDitherParam = 112;
constexpr int kGradientEnableParam = 113;
constexpr int kGradientPresetParam = 1;
constexpr int kRemoveGradientParam = 107;
constexpr int kRemoveAllImportedParam = 114;
constexpr int kMainColorsEnabledParam = 115;
constexpr int kRandomGradientEnabledParam = 117;
constexpr int kGradientTargetParam = 118;
constexpr int kGradientLibraryParam = 108;
constexpr int kMaxStops = 32;
constexpr int kMinStops = 2;
constexpr A_long kArbVersion = 1;
static const void* const kArbRefcon = reinterpret_cast<void*>(0xD6A601);

struct Stop {
    float position;
    float midpoint;
    float r, g, b, a;
};
struct OpacityStop {
    float position;
    float midpoint;
    float opacity;
};
struct GradientData {
    A_long version;
    A_long geometry;
    A_long smoothness;
    A_long count;
    A_long opacityCount;
    A_long selected;
    Stop stops[kMaxStops];
    OpacityStop opacity[kMaxStops];
};

PF_Err CreateDefault(PF_InData*, PF_OutData*, PF_ArbitraryH*);
PF_Err HandleArbitrary(PF_InData*, PF_OutData*, PF_ParamDef**, PF_LayerDef*, PF_ArbParamsExtra*);
PF_Err HandleEvent(PF_InData*, PF_OutData*, PF_ParamDef**, PF_LayerDef*, PF_EventExtra*);
std::string PaletteHex(PF_InData*,PF_ParamDef**,bool allowGradient);
PF_Err RandomizeGradient(PF_InData*,PF_ParamDef**);
PF_Err ImportGrd(PF_InData*,PF_OutData*,PF_ParamDef**,bool append=false);
PF_Err RemoveImported(PF_InData*,PF_OutData*,PF_ParamDef**);
PF_Err RemoveAllImported(PF_InData*,PF_OutData*,PF_ParamDef**);
void SetLibraryGroup(int group);
PF_Err DisableMainPalette(PF_InData*,PF_ParamDef**);
PF_Err ApplyMainColorPalette(PF_InData* in_data,PF_ParamDef** params,int group);
PF_Err SetSelectedStopColor(PF_InData*, PF_ParamDef**, const PF_ParamDef*);
PF_Err SetGradientSmoothness(PF_InData*,PF_ParamDef**,int);
PF_Err SetSelectedOpacity(PF_InData*,PF_ParamDef**,int);

inline float Clamp01(float v) { return std::max(0.0f, std::min(1.0f, v)); }
inline float SampleOpacity(const GradientData* g,float t){
    if(!g||g->opacityCount<=0)return 1.f;t=Clamp01(t);
    if(t<=g->opacity[0].position)return Clamp01(g->opacity[0].opacity);
    if(t>=g->opacity[g->opacityCount-1].position)return Clamp01(g->opacity[g->opacityCount-1].opacity);
    for(int i=1;i<g->opacityCount;++i)if(t<=g->opacity[i].position){const auto&a=g->opacity[i-1];const auto&z=g->opacity[i];const float span=z.position-a.position;float u=span>1e-6f?(t-a.position)/span:0.f;const float m=std::max(.00001f,std::min(.99999f,a.midpoint));u=u<=m?.5f*u/m:.5f+.5f*(u-m)/(1.f-m);return Clamp01(a.opacity+(z.opacity-a.opacity)*u);}return 1.f;
}
inline void Sample(const GradientData* g, float t, float* r, float* gg, float* b) {
    if (!g || g->count <= 0) { *r=*gg=*b=0; return; }
    t=Clamp01(t);
    if (t<=g->stops[0].position) { *r=g->stops[0].r; *gg=g->stops[0].g; *b=g->stops[0].b; return; }
    if (t>=g->stops[g->count-1].position) { const auto& s=g->stops[g->count-1]; *r=s.r; *gg=s.g; *b=s.b; return; }
    for (int i=1;i<g->count;++i) if (t<=g->stops[i].position) {
        const auto& a=g->stops[i-1]; const auto& z=g->stops[i];
        float span=z.position-a.position;
        float u=span>1e-6f?(t-a.position)/span:0.0f;
        float m=std::max(1e-5f,std::min(.99999f,a.midpoint));
        u=u<=m?.5f*u/m:.5f+.5f*(u-m)/(1.0f-m);
        const float smooth=Clamp01(float(g->smoothness)/100.f);const float eased=u*u*(3.f-2.f*u);u=u+(eased-u)*smooth;
        *r=a.r+(z.r-a.r)*u; *gg=a.g+(z.g-a.g)*u; *b=a.b+(z.b-a.b)*u; return;
    }
}
}