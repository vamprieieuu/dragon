#define NOMINMAX
#include "AEConfig.h"
#include "entry.h"
#include "AE_Effect.h"
#include "AE_EffectCB.h"
#include "AE_EffectSuites.h"
#include "AE_EffectUI.h"
#include "AE_Macros.h"
#include "Param_Utils.h"
#include "GradientStudioStandalone.h"
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstring>

enum {
    INPUT_LAYER=0,
    GRADIENT_UI=1, IMPORT_GRD=2, IMPORT_MORE_GRD=3, STOP_COLOR=4,
    REMOVE_GRADIENT=5, GRADIENT_LIBRARY=6, GRADIENT_SMOOTHNESS=7,
    GRADIENT_OPACITY=8, GRADIENT_REVERSE=9, GRADIENT_DITHER=10,
    GRADIENT_ENABLED=11, REMOVE_ALL_IMPORTED=12, MAIN_COLORS_ENABLED=13,
    RANDOM_GRADIENT=14, GRADIENT_TARGET=15, MAP_CHANNEL=16, MAP_MODE=17,
    MAP_HARDNESS=18, MAP_NONLINEARITY=19, MAP_CLAMP=20,
    MAP_SYMMETRY=21, MAP_ORIGIN_OFFSET=22, MAP_MIRROR_CYCLE=23,
    MAP_CYCLE=24, MAP_SYMMETRICAL_OFFSET=25, MAP_OFFSET=26,
    MAP_BLEND_ORIGINAL=27, MAP_BLEND_ALPHA=28, MAP_STOP_OPACITY=29,
    MAP_BLEND_IN=30, NUM_PARAMS=31
};

#define F(n,a,b,d,id) do{AEFX_CLR_STRUCT(def);PF_ADD_FLOAT_SLIDERX(n,a,b,a,b,d,2,0,PF_ParamFlag_SUPERVISE,id);}while(0)
#define P(n,c,d,s,id) do{AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;PF_ADD_POPUP(n,c,d,s,id);}while(0)
#define B(n,d,id) do{AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX(n,"On",d,PF_ParamFlag_SUPERVISE,id);}while(0)

static PF_Err About(PF_InData*in_data,PF_OutData*out) { PF_STRCPY(out->return_msg,"Gradient Studio\\rNative After Effects gradient mapping effect."); return PF_Err_NONE; }

static PF_Err GlobalSetup(PF_InData*,PF_OutData*out,PF_ParamDef*[],PF_LayerDef*) {
    out->my_version=PF_VERSION(1,0,0,PF_Stage_DEVELOP,1);
    out->out_flags=PF_OutFlag_SEND_UPDATE_PARAMS_UI|PF_OutFlag_NON_PARAM_VARY|PF_OutFlag_CUSTOM_UI;
    out->out_flags2=PF_OutFlag2_PARAM_GROUP_START_COLLAPSED_FLAG;
    return PF_Err_NONE;
}

static PF_Err ParamsSetup(PF_InData*in_data,PF_OutData*out,PF_ParamDef*[],PF_LayerDef*) {
    PF_Err e=PF_Err_NONE; PF_ParamDef def;
    AEFX_CLR_STRUCT(def);
    def.param_type=PF_Param_ARBITRARY_DATA; def.ui_flags=PF_PUI_CONTROL;
    def.ui_width=520; def.ui_height=560; def.u.arb_d.id=1;
    def.u.arb_d.refconPV=const_cast<void*>(dragon_ui::kArbRefcon);
    PF_STRCPY(def.name,"Gradient Studio");
    if((e=dragon_ui::CreateDefault(in_data,out,&def.u.arb_d.dephault))!=PF_Err_NONE)return e;
    def.uu.id=GRADIENT_UI;
    if((e=PF_ADD_PARAM(in_data,-1,&def))!=PF_Err_NONE)return e;
    PF_CustomUIInfo cui; AEFX_CLR_STRUCT(cui); cui.events=PF_CustomEFlag_EFFECT;
    if(in_data->inter.register_ui) (*(in_data->inter.register_ui))(in_data->effect_ref,&cui);

    AEFX_CLR_STRUCT(def);def.param_type=PF_Param_BUTTON;def.flags=PF_ParamFlag_SUPERVISE;
    PF_STRCPY(def.name,"Import Gradients");def.u.button_d.u.namesptr="Import GRD File";def.uu.id=IMPORT_GRD;
    if((e=PF_ADD_PARAM(in_data,-1,&def))!=PF_Err_NONE)return e;
    AEFX_CLR_STRUCT(def);def.param_type=PF_Param_BUTTON;def.flags=PF_ParamFlag_SUPERVISE;def.ui_flags=PF_PUI_INVISIBLE;
    PF_STRCPY(def.name,"Import Gradients");def.u.button_d.u.namesptr="Add Gradients from GRD Files";def.uu.id=IMPORT_MORE_GRD;
    if((e=PF_ADD_PARAM(in_data,-1,&def))!=PF_Err_NONE)return e;

    AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;def.ui_flags=PF_PUI_INVISIBLE;
    PF_ADD_COLOR("Selected Stop Color",9,5,31,STOP_COLOR);
    AEFX_CLR_STRUCT(def);def.param_type=PF_Param_BUTTON;def.flags=PF_ParamFlag_SUPERVISE;
    PF_STRCPY(def.name,"Remove Gradient");def.u.button_d.u.namesptr="Remove Selected Gradient";def.uu.id=REMOVE_GRADIENT;
    if((e=PF_ADD_PARAM(in_data,-1,&def))!=PF_Err_NONE)return e;

    P("Main Colors",21,1,"Off|Mono|Gray 4|Gray 8|Game Boy|CGA 0|CGA 1|Pico-8|RGB 3|Sepia|Risograph|Cyber|Monitor Glow|Game Boy DMG|Oil 6|Retrotronic|Gothic Bit|Curiosities|CGA Palette 1|CGA Palette 1 Bright|CGA Palette 0 Bright",GRADIENT_LIBRARY);
    F("Gradient Smoothness",0,100,100,GRADIENT_SMOOTHNESS);
    F("Gradient Opacity",0,100,100,GRADIENT_OPACITY);
    B("Gradient Reverse",0,GRADIENT_REVERSE);
    AEFX_CLR_STRUCT(def);def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_CHECKBOX("Gradient Dither","On",0,PF_ParamFlag_SUPERVISE,GRADIENT_DITHER);
    AEFX_CLR_STRUCT(def);def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_CHECKBOX("Use Gradient","On",0,PF_ParamFlag_SUPERVISE,GRADIENT_ENABLED);
    AEFX_CLR_STRUCT(def);def.param_type=PF_Param_BUTTON;def.flags=PF_ParamFlag_SUPERVISE;
    PF_STRCPY(def.name,"Remove All Imported");def.u.button_d.u.namesptr="Remove All Imported";def.uu.id=REMOVE_ALL_IMPORTED;
    if((e=PF_ADD_PARAM(in_data,-1,&def))!=PF_Err_NONE)return e;
    AEFX_CLR_STRUCT(def);def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_CHECKBOX("Main Colors Enabled","On",0,PF_ParamFlag_SUPERVISE,MAIN_COLORS_ENABLED);
    AEFX_CLR_STRUCT(def);def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_CHECKBOX("Random Gradient Enabled","On",0,PF_ParamFlag_SUPERVISE,RANDOM_GRADIENT);
    P("Gradient Applies To",2,1,"ASCII|Source Image",GRADIENT_TARGET);
    P("Map Channel",5,5,"Red|Green|Blue|Alpha|Lightness",MAP_CHANNEL);
    P("Interpolation Mode",4,1,"Linear|Variable|Bezier|B-Spline",MAP_MODE);
    F("Hardness",0,100,0,MAP_HARDNESS); F("Nonlinearity",-1,1,0,MAP_NONLINEARITY);
    B("Clamp",1,MAP_CLAMP); B("Symmetry",0,MAP_SYMMETRY);
    F("Origin Offset",-1,1,0,MAP_ORIGIN_OFFSET);
    B("Mirror Cycle",0,MAP_MIRROR_CYCLE); B("Cycle",0,MAP_CYCLE);
    F("Symmetrical Offset",-1,1,0,MAP_SYMMETRICAL_OFFSET); F("Offset",-1,1,0,MAP_OFFSET);
    F("Blend With Original",0,100,0,MAP_BLEND_ORIGINAL);
    B("Blend Alpha Also",0,MAP_BLEND_ALPHA);
    F("Selected Stop Opacity",0,100,100,MAP_STOP_OPACITY);
    B("Blend In",0,MAP_BLEND_IN);
    out->num_params=NUM_PARAMS;
    return e;
}

static PF_Err UpdateParamsUI(PF_InData*,PF_OutData*,PF_ParamDef*params[],PF_LayerDef*) {
    if(params&&params[GRADIENT_UI]){params[GRADIENT_UI]->ui_flags&=~PF_PUI_INVISIBLE;params[GRADIENT_UI]->ui_flags|=PF_PUI_CONTROL;}
    const int ids[]={IMPORT_GRD,IMPORT_MORE_GRD,REMOVE_GRADIENT,REMOVE_ALL_IMPORTED,GRADIENT_SMOOTHNESS,GRADIENT_OPACITY,GRADIENT_REVERSE,MAP_STOP_OPACITY};
    for(int id:ids)if(params&&params[id])params[id]->ui_flags&=~PF_PUI_DISABLED;
    return PF_Err_NONE;
}

static PF_Err UserChanged(PF_InData*in_data,PF_OutData*out,PF_ParamDef**p,const PF_UserChangedParamExtra*extra) {
    if(!extra||!p)return PF_Err_NONE;
    PF_Err e=PF_Err_NONE;
    switch(extra->param_index){
        case IMPORT_GRD: case IMPORT_MORE_GRD: e=dragon_ui::ImportGrd(in_data,out,p,true); break;
        case REMOVE_GRADIENT: e=dragon_ui::RemoveImported(in_data,out,p); break;
        case REMOVE_ALL_IMPORTED: e=dragon_ui::RemoveAllImported(in_data,out,p); break;
        case GRADIENT_SMOOTHNESS: e=dragon_ui::SetGradientSmoothness(in_data,p,int(p[GRADIENT_SMOOTHNESS]->u.fs_d.value+.5)); break;
        case MAP_STOP_OPACITY: e=dragon_ui::SetSelectedOpacity(in_data,p,int(p[MAP_STOP_OPACITY]->u.fs_d.value+.5)); break;
        case STOP_COLOR: e=dragon_ui::SetSelectedStopColor(in_data,p,p[STOP_COLOR]); break;
        case GRADIENT_LIBRARY: {
            int family=p[GRADIENT_LIBRARY]->u.pd.value-2;
            if(family>=0){p[MAIN_COLORS_ENABLED]->u.bd.value=1;p[GRADIENT_ENABLED]->u.bd.value=0;dragon_ui::ApplyMainColorPalette(in_data,p,family);}
            else{p[MAIN_COLORS_ENABLED]->u.bd.value=0;dragon_ui::DisableMainPalette(in_data,p);dragon_ui::SetLibraryGroup(-1);}
            break;
        }
        case GRADIENT_ENABLED:
            if(p[GRADIENT_ENABLED]->u.bd.value){dragon_ui::DisableMainPalette(in_data,p);p[MAIN_COLORS_ENABLED]->u.bd.value=0;}
            break;
        default: break;
    }
    out->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;
    return e;
}

static double clamp01(double x){return std::max(0.0,std::min(1.0,x));}
static double mappedPosition(double t,PF_ParamDef**p) {
    t+=p[MAP_ORIGIN_OFFSET]->u.fs_d.value;
    if(p[MAP_MIRROR_CYCLE]->u.bd.value){double q=t-std::floor(t/2.0)*2.0;t=q<=1.0?q:2.0-q;}
    else if(p[MAP_CYCLE]->u.bd.value)t-=std::floor(t);
    if(p[MAP_SYMMETRY]->u.bd.value)t=1.0-std::fabs(2.0*t-1.0);
    if(p[MAP_SYMMETRICAL_OFFSET]->u.fs_d.value!=0.0)t+=(t<.5?-1.0:1.0)*p[MAP_SYMMETRICAL_OFFSET]->u.fs_d.value;
    t+=p[MAP_OFFSET]->u.fs_d.value;
    if(p[MAP_CLAMP]->u.bd.value)t=clamp01(t);else if(t<0.0||t>1.0)return -1.0;
    return clamp01(t);
}
static PF_Err Render(PF_InData*in_data,PF_OutData*,PF_ParamDef*params[],PF_LayerDef*out) {
    if(!params||!params[INPUT_LAYER]||!out||!out->data)return PF_Err_BAD_CALLBACK_PARAM;
    PF_LayerDef*src=&params[INPUT_LAYER]->u.ld;
    if(!src->data||src->width<=0||src->height<=0||out->width<=0||out->height<=0)return PF_Err_BAD_CALLBACK_PARAM;
    int w=std::min<int>(src->width,out->width),h=std::min<int>(src->height,out->height);
    for(int y=0;y<h;++y){const char*srow=(const char*)src->data+y*src->rowbytes;char*drow=(char*)out->data+y*out->rowbytes;std::memmove(drow,srow,size_t(w)*sizeof(PF_Pixel));}
    if(!params[GRADIENT_UI]||!params[GRADIENT_UI]->u.arb_d.value)return PF_Err_NONE;
    const bool active=(params[GRADIENT_ENABLED]&&params[GRADIENT_ENABLED]->u.bd.value)||(params[MAIN_COLORS_ENABLED]&&params[MAIN_COLORS_ENABLED]->u.bd.value);
    if(!active)return PF_Err_NONE;
    auto*g=static_cast<dragon_ui::GradientData*>(PF_LOCK_HANDLE(params[GRADIENT_UI]->u.arb_d.value));
    if(!g)return PF_Err_OUT_OF_MEMORY;
    const int channel=std::max(1,std::min(5,params[MAP_CHANNEL]->u.pd.value));
    const int mode=std::max(1,std::min(4,params[MAP_MODE]->u.pd.value));
    const float hardness=float(params[MAP_HARDNESS]->u.fs_d.value);
    const float nonlinearity=float(params[MAP_NONLINEARITY]->u.fs_d.value);
    const bool reverse=params[GRADIENT_REVERSE]->u.bd.value!=0;
    const double opacity=clamp01(params[GRADIENT_OPACITY]->u.fs_d.value/100.0);
    const double originalMix=clamp01(params[MAP_BLEND_ORIGINAL]->u.fs_d.value/100.0);
    const bool blendAlpha=params[MAP_BLEND_ALPHA]->u.bd.value!=0;
    const bool blendIn=params[MAP_BLEND_IN]->u.bd.value!=0;
    for(int y=0;y<h;++y){
        const PF_Pixel*inrow=(const PF_Pixel*)((const char*)src->data+y*src->rowbytes);
        PF_Pixel*outrow=(PF_Pixel*)((char*)out->data+y*out->rowbytes);
        for(int x=0;x<w;++x){
            const PF_Pixel px=inrow[x];
            double t=channel==1?px.red/255.0:channel==2?px.green/255.0:channel==3?px.blue/255.0:channel==4?px.alpha/255.0:(.2126*px.red+.7152*px.green+.0722*px.blue)/255.0;
            t=mappedPosition(t,params);if(t<0)continue;if(reverse)t=1.0-t;
            float rr=0,gg=0,bb=0;
            dragon_ui::SampleMapRamp(g,float(t),mode,hardness,nonlinearity,&rr,&gg,&bb);
            double stopAlpha=dragon_ui::SampleMapRampOpacity(g,float(t),mode,hardness,nonlinearity);
            double adjustedOriginal=originalMix;
            if(blendIn)adjustedOriginal=1.0-(1.0-adjustedOriginal)*.65;
            double mix=opacity*(blendAlpha?stopAlpha:1.0)*(1.0-adjustedOriginal);
            mix=clamp01(mix);
            outrow[x].red=(A_u_char)std::lround(rr*255.0*mix+px.red*(1.0-mix));
            outrow[x].green=(A_u_char)std::lround(gg*255.0*mix+px.green*(1.0-mix));
            outrow[x].blue=(A_u_char)std::lround(bb*255.0*mix+px.blue*(1.0-mix));
            outrow[x].alpha=px.alpha;
        }
    }
    PF_UNLOCK_HANDLE(params[GRADIENT_UI]->u.arb_d.value);
    return PF_Err_NONE;
}

extern "C" DllExport PF_Err PluginDataEntryFunction2(PF_PluginDataPtr in,PF_PluginDataCB2 cb,SPBasicSuite*,const char*,const char*) {
    return PF_REGISTER_EFFECT_EXT2(in,cb,"Gradient Studio","Gradient Studio","Stylize",AE_RESERVED_INFO,"EffectMain","https://github.com/vamprieieuu/dragon");
}
extern "C" DllExport PF_Err EffectMain(PF_Cmd cmd,PF_InData*i,PF_OutData*o,PF_ParamDef*p[],PF_LayerDef*l,void*extra) {
    switch(cmd){
        case PF_Cmd_ABOUT: return About(i,o);
        case PF_Cmd_GLOBAL_SETUP: return GlobalSetup(i,o,p,l);
        case PF_Cmd_PARAMS_SETUP: return ParamsSetup(i,o,p,l);
        case PF_Cmd_UPDATE_PARAMS_UI: return UpdateParamsUI(i,o,p,l);
        case PF_Cmd_USER_CHANGED_PARAM: return UserChanged(i,o,p,reinterpret_cast<const PF_UserChangedParamExtra*>(extra));
        case PF_Cmd_ARBITRARY_CALLBACK: return dragon_ui::HandleArbitrary(i,o,p,l,reinterpret_cast<PF_ArbParamsExtra*>(extra));
        case PF_Cmd_EVENT: return dragon_ui::HandleEvent(i,o,p,l,reinterpret_cast<PF_EventExtra*>(extra));
        case PF_Cmd_RENDER: return Render(i,o,p,l);
        default: return PF_Err_NONE;
    }
}
