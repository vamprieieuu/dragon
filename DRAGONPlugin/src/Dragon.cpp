#include "AEConfig.h"
#include "entry.h"
#include "AE_Effect.h"
#include "AE_EffectCB.h"
#include "AE_Macros.h"
#include "Param_Utils.h"
#include "dragon/engine.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
enum { DRAGON_INPUT=0, DRAGON_CELL, DRAGON_LEVELS, DRAGON_ALGO, DRAGON_INVERT, DRAGON_NUM_PARAMS };
enum { ID_CELL=1, ID_LEVELS, ID_ALGO, ID_INVERT };
static PF_Err About(PF_InData*in_data,PF_OutData*out_data,PF_ParamDef*[],PF_LayerDef*){PF_SPRINTF(out_data->return_msg,"DRAGON Native 1.0\rNative C++ image-to-dither engine");return PF_Err_NONE;}
static PF_Err GlobalSetup(PF_InData*,PF_OutData*out_data,PF_ParamDef*[],PF_LayerDef*){out_data->my_version=PF_VERSION(5,6,0,PF_Stage_DEVELOP,1);out_data->out_flags=0;out_data->out_flags2=PF_OutFlag2_SUPPORTS_THREADED_RENDERING;return PF_Err_NONE;}
static PF_Err ParamsSetup(PF_InData*in_data,PF_OutData*out_data,PF_ParamDef*[],PF_LayerDef*){PF_Err err=PF_Err_NONE;PF_ParamDef def;AEFX_CLR_STRUCT(def);PF_ADD_SLIDER("Cell Size",1,128,1,128,8,ID_CELL);AEFX_CLR_STRUCT(def);PF_ADD_SLIDER("Tonal Levels",2,16,2,16,4,ID_LEVELS);AEFX_CLR_STRUCT(def);PF_ADD_POPUP("Dither Algorithm",8,2,"Bayer 2|Bayer 4|Bayer 8|Bayer 16|Floyd-Steinberg|Atkinson|Stucki|Sierra Lite",ID_ALGO);AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Invert","Off",0,0,ID_INVERT);out_data->num_params=DRAGON_NUM_PARAMS;return err;}
static const char* algoName(A_long n){switch(n){case 1:return "bayer2";case 2:return "bayer4";case 3:return "bayer8";case 4:return "bayer16";case 5:return "floyd";case 6:return "atkinson";case 7:return "stucki";default:return "sierraLite";}}
static PF_Err Render(PF_InData*,PF_OutData*,PF_ParamDef*params[],PF_LayerDef*output){
 if(!params||!output||!output->data||!params[DRAGON_INPUT]||!params[DRAGON_INPUT]->u.ld.data)return PF_Err_BAD_CALLBACK_PARAM;
 const PF_EffectWorld*src=&params[DRAGON_INPUT]->u.ld;const int w=std::min<int>(src->width,output->width),h=std::min<int>(src->height,output->height);if(w<=0||h<=0)return PF_Err_NONE;
 dragon::Image image;image.width=w;image.height=h;image.pixels.resize(size_t(w)*h);
 for(int y=0;y<h;y++){const auto*row=reinterpret_cast<const PF_Pixel*>(reinterpret_cast<const A_u_char*>(src->data)+y*src->rowbytes);for(int x=0;x<w;x++){const auto&p=row[x];auto&q=image.pixels[size_t(y)*w+x];q.r=p.red;q.g=p.green;q.b=p.blue;q.a=p.alpha;}}
 dragon::Settings settings;settings.engine="dither";settings.algo=algoName(params[DRAGON_ALGO]->u.pd.value);settings.ditherStrength=1.0;settings.strength=1.0;settings.invert=params[DRAGON_INVERT]->u.bd.value?true:false;
 const int cell=std::max(1,int(params[DRAGON_CELL]->u.sd.value)),levels=std::max(2,std::min(16,int(params[DRAGON_LEVELS]->u.sd.value)));const double cw=double(cell),ch=double(cell)*0.8;
 dragon::Grid grid=dragon::sample(image,w,h,cw,ch,settings);std::vector<int>quant=dragon::quantize(grid.ink,grid.cols,grid.rows,levels,settings.algo,settings.ditherStrength,settings.seed);
 for(int y=0;y<h;y++){const auto*srcRow=reinterpret_cast<const PF_Pixel*>(reinterpret_cast<const A_u_char*>(src->data)+y*src->rowbytes);auto*outRow=reinterpret_cast<PF_Pixel*>(reinterpret_cast<A_u_char*>(output->data)+y*output->rowbytes);for(int x=0;x<w;x++){const PF_Pixel&original=srcRow[x];PF_Pixel&dst=outRow[x];const int gx=int(std::floor((x-grid.ox)/grid.cw)),gy=int(std::floor((y-grid.oy)/grid.ch));if(gx<0||gy<0||gx>=grid.cols||gy>=grid.rows){dst=original;continue;}const int q=quant[size_t(gy)*grid.cols+gx];if(q<0){dst=original;continue;}const A_u_char tone=static_cast<A_u_char>(std::max(0,std::min(255,int(std::lround(255.0*(1.0-double(q)/(levels-1)))))));dst.alpha=original.alpha;dst.red=tone;dst.green=tone;dst.blue=tone;}}
 return PF_Err_NONE;
}
extern "C" DllExport PF_Err PluginDataEntryFunction2(PF_PluginDataPtr inPtr,PF_PluginDataCB2 cb,SPBasicSuite*,const char*,const char*){return PF_REGISTER_EFFECT_EXT2(inPtr,cb,"DRAGON","DRAGON Native","Stylize",AE_RESERVED_INFO,"EffectMain","https://github.com/vamprieieuu/dragon");}
PF_Err EffectMain(PF_Cmd cmd,PF_InData*in_data,PF_OutData*out_data,PF_ParamDef*params[],PF_LayerDef*output,void*){switch(cmd){case PF_Cmd_ABOUT:return About(in_data,out_data,params,output);case PF_Cmd_GLOBAL_SETUP:return GlobalSetup(in_data,out_data,params,output);case PF_Cmd_PARAMS_SETUP:return ParamsSetup(in_data,out_data,params,output);case PF_Cmd_RENDER:return Render(in_data,out_data,params,output);default:return PF_Err_NONE;}}
