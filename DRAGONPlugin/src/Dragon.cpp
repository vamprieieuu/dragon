#define NOMINMAX
#include "AEConfig.h"
#include "entry.h"
#include "AE_Effect.h"
#include "AE_EffectCB.h"
#include "AE_EffectSuites.h"
#include "AE_EffectUI.h"
#include "AE_Macros.h"
#include "Param_Utils.h"
#include "dragon/engine.hpp"
#include "dragon/text_shaper.hpp"
#include "DragonAssets.h"
#include "GradientStudio.h"
#include <windows.h>
#include <gdiplus.h>
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <filesystem>
#include <regex>
#include <map>
#include <random>
#include <string>
#include <vector>
#include <unordered_map>
#include <map>
#include <mutex>
#include <sstream>
#include <memory>
#include <limits>
#include <chrono>
#include <atomic>
#pragma comment(lib,"gdiplus.lib")
enum{INPUT_LAYER=0,PRESET,RANDOMIZE,ENG,ASCII_ON,DITHER_ON,SHAPES_ON,PIXEL_ON,ASCII_START,CELL,ASPECT,CHARSET,INJECT,AUTOSORT,FIT,DETAIL,GLYPHSCALE,OFFSET,PIXELRES,JITTER,GLITCH,DEPTH,DITHER,DAMT,FONT_CATEGORY,ARABIC_FONT_START,FONT,ARABIC_FONT_END,ENGLISH_FONT_START,EN_FONT,ENGLISH_FONT_END,SYMBOL_FONT_START,SYMBOL_FONT,SYMBOL_FONT_END,ARABIC_JOIN,TEXT_MODE,REVERSE_ORDER,RANDOM_SHUFFLE,EDGE_MODE,EDGE_THRESHOLD,EDGE_STROKE,ASCII_END,DITHER_START,PIXEL,ALGO,PAL,CHROMA,THRESH,STR,DITHER_END,SHAPES_START,SHAPE,SHAPECELL,MINSZ,MAXSZ,STROKE,LEVELS,SHAPE_DITHER,SHAPE_DAMT,SHAPES_END,PIXEL_START,PXSIZE,PXPAL,COLORS,PXALGO,CLEAN,OUTLINE,OUTCOLOR,PIXEL_END,COLOR_START,CMODE,CPAL,FG,BGMODE,BGCOLOR,COLOR_END,DROP,BRIGHT,CONTRAST,GAMMA,EMPTY,ALPHACUT,INVERT,SEED,ANIM_SPEED,GRAIN,DISP,DISPAMT,DISPSCALE,ABER,ABEROP,BLOOM,BLOOMRAD,BLOOMINT,ABBLEND,BLEND,GRADIENT_UI,IMPORT_GRD,IMPORT_MORE_GRD,NP};

struct CharDialogState{std::wstring value;HWND edit=nullptr;bool accepted=false;};
static LRESULT CALLBACK charDialogProc(HWND h,UINT m,WPARAM w,LPARAM l){
 auto*st=reinterpret_cast<CharDialogState*>(GetWindowLongPtrW(h,GWLP_USERDATA));
 if(m==WM_NCCREATE){auto*cs=reinterpret_cast<CREATESTRUCTW*>(l);st=static_cast<CharDialogState*>(cs->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(st));}
 if(m==WM_CREATE&&st){st->edit=CreateWindowExW(WS_EX_CLIENTEDGE|WS_EX_RTLREADING,L"EDIT",st->value.c_str(),WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_RIGHT|ES_MULTILINE|ES_AUTOVSCROLL|WS_VSCROLL,12,12,410,82,h,(HMENU)101,GetModuleHandleW(nullptr),nullptr);SendMessageW(st->edit,WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE);HWND ok=CreateWindowExW(0,L"BUTTON",L"Apply",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_DEFPUSHBUTTON,250,106,80,26,h,(HMENU)IDOK,GetModuleHandleW(nullptr),nullptr);HWND cancel=CreateWindowExW(0,L"BUTTON",L"Cancel",WS_CHILD|WS_VISIBLE|WS_TABSTOP,342,106,80,26,h,(HMENU)IDCANCEL,GetModuleHandleW(nullptr),nullptr);SendMessageW(ok,WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE);SendMessageW(cancel,WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE);SetFocus(st->edit);return 0;}
 if(m==WM_COMMAND&&st){if(LOWORD(w)==IDOK){int n=GetWindowTextLengthW(st->edit);std::wstring v(size_t(n)+1,L'\0');GetWindowTextW(st->edit,v.data(),n+1);v.resize(n);st->value=v;st->accepted=true;DestroyWindow(h);return 0;}if(LOWORD(w)==IDCANCEL){DestroyWindow(h);return 0;}}
 if(m==WM_CLOSE){DestroyWindow(h);return 0;}if(m==WM_DESTROY)return 0;return DefWindowProcW(h,m,w,l);
}
static bool editCharsDialog(std::wstring&value){
 static bool registered=false;if(!registered){WNDCLASSW wc{};wc.lpfnWndProc=charDialogProc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"DRAGON_InjectChars_Dialog";wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32513));wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);RegisterClassW(&wc);registered=true;}
 HWND owner=GetForegroundWindow();CharDialogState st;st.value=value;HWND h=CreateWindowExW(WS_EX_DLGMODALFRAME,L"DRAGON_InjectChars_Dialog",L"DRAGON — Custom character set",WS_CAPTION|WS_SYSMENU|WS_POPUP, CW_USEDEFAULT,CW_USEDEFAULT,450,180,owner,nullptr,GetModuleHandleW(nullptr),&st);if(!h)return false;if(owner)EnableWindow(owner,FALSE);ShowWindow(h,SW_SHOW);UpdateWindow(h);MSG msg{};while(IsWindow(h)&&GetMessageW(&msg,nullptr,0,0)>0){if(!IsDialogMessageW(h,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}if(owner){EnableWindow(owner,TRUE);SetForegroundWindow(owner);}if(st.accepted)value=st.value;return st.accepted;
}
static std::map<PF_ProgPtr,std::wstring> customCharsByEffect;static std::map<PF_ProgPtr,bool> customTextOrderByEffect;static std::map<PF_ProgPtr,std::string> customPaletteByEffect;static std::mutex customCharsMutex;
static std::map<std::wstring,std::shared_ptr<const std::vector<dragon::Glyph>>> glyphCache;static std::mutex glyphCacheMutex;
static std::wstring utf8Wide(const std::string&v){if(v.empty())return L"";int n=MultiByteToWideChar(CP_UTF8,0,v.data(),int(v.size()),nullptr,0);if(n<=0)return std::wstring(v.begin(),v.end());std::wstring o(n,L'\0');MultiByteToWideChar(CP_UTF8,0,v.data(),int(v.size()),o.data(),n);return o;}

static std::wstring customCharsFile(){wchar_t app[MAX_PATH]={};DWORD n=GetEnvironmentVariableW(L"APPDATA",app,MAX_PATH);std::wstring dir=n&&n<MAX_PATH?std::wstring(app):L".";if(n&&n<MAX_PATH){dir+=L"\\DRAGON";CreateDirectoryW(dir.c_str(),nullptr);}return dir+L"\\DRAGON_CustomChars.txt";}
static std::wstring loadSavedCustomChars(){std::ifstream f(customCharsFile(),std::ios::binary);if(!f)return L"";std::string bytes((std::istreambuf_iterator<char>(f)),{});return utf8Wide(bytes);}
static void saveCustomChars(const std::wstring&v){int n=WideCharToMultiByte(CP_UTF8,0,v.data(),int(v.size()),nullptr,0,nullptr,nullptr);if(n<=0)return;std::string bytes(n,'\0');WideCharToMultiByte(CP_UTF8,0,v.data(),int(v.size()),bytes.data(),n,nullptr,nullptr);std::ofstream f(customCharsFile(),std::ios::binary|std::ios::trunc);if(f)f.write(bytes.data(),bytes.size());}
static std::string presetObject(const std::string&name);static std::map<std::string,std::string> parsePreset(const std::string&obj);static void applyPresetToParams(PF_InData*,PF_ParamDef**,int);static void randomizeNative(PF_InData*,PF_OutData*,PF_ParamDef**);static void updateEngineGroups(PF_ParamDef**);static PF_Err UpdateParamsUI(PF_InData*,PF_OutData*,PF_ParamDef**,PF_LayerDef*);
static void updateEngineGroups(PF_ParamDef**p){if(!p)return;auto set=[&](int id,bool collapsed){if(!p[id])return;if(collapsed)p[id]->flags|=PF_ParamFlag_COLLAPSE_TWIRLY;else p[id]->flags&=~PF_ParamFlag_COLLAPSE_TWIRLY;};set(ASCII_START,!(p[ASCII_ON]&&p[ASCII_ON]->u.bd.value));set(DITHER_START,!(p[DITHER_ON]&&p[DITHER_ON]->u.bd.value));set(SHAPES_START,!(p[SHAPES_ON]&&p[SHAPES_ON]->u.bd.value));set(PIXEL_START,!(p[PIXEL_ON]&&p[PIXEL_ON]->u.bd.value));bool colorRelevant=(p[ASCII_ON]&&p[ASCII_ON]->u.bd.value)||(p[DITHER_ON]&&p[DITHER_ON]->u.bd.value)||(p[SHAPES_ON]&&p[SHAPES_ON]->u.bd.value);set(COLOR_START,!colorRelevant);int fc=p[FONT_CATEGORY]?p[FONT_CATEGORY]->u.pd.value:1;set(ARABIC_FONT_START,fc!=1);set(ENGLISH_FONT_START,fc!=2);set(SYMBOL_FONT_START,fc!=3);}
static PF_Err UpdateParamsUI(PF_InData*,PF_OutData*,PF_ParamDef**p,PF_LayerDef*){updateEngineGroups(p);return PF_Err_NONE;}
static void resetEngineDefaults(PF_ParamDef**p,int engine){if(!p)return;auto n=[&](int id,double x){if(p[id]){p[id]->u.fs_d.value=x;p[id]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}};auto q=[&](int id,int x){if(p[id]){p[id]->u.pd.value=x;p[id]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}};auto b=[&](int id,bool x){if(p[id]){p[id]->u.bd.value=x;p[id]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}};auto col=[&](int id,int r,int g,int bl){if(p[id]){p[id]->u.cd.value.red=r;p[id]->u.cd.value.green=g;p[id]->u.cd.value.blue=bl;p[id]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}};q(PRESET,1);n(BRIGHT,0);n(CONTRAST,1);n(GAMMA,1);n(EMPTY,.05);n(ALPHACUT,.02);b(INVERT,false);n(SEED,7);n(ANIM_SPEED,1);n(GRAIN,0);q(DISP,1);n(DISPAMT,12);n(DISPSCALE,60);n(ABER,0);n(ABEROP,.8);b(BLOOM,false);n(BLOOMRAD,4);n(BLOOMINT,.8);q(ABBLEND,1);q(BLEND,1);q(CMODE,1);col(FG,238,55,69);q(BGMODE,1);col(BGCOLOR,255,255,255);q(DROP,1);q(CHARSET,1);n(CELL,6);n(ASPECT,.8);q(FIT,1);q(DETAIL,1);n(GLYPHSCALE,.96);n(OFFSET,0);n(PIXELRES,6);n(JITTER,0);n(GLITCH,0);n(DEPTH,1);q(DITHER,3);n(DAMT,.8);q(PAL,1);q(FONT_CATEGORY,2);q(FONT,2);q(EN_FONT,6);q(SYMBOL_FONT,6);q(ARABIC_JOIN,1);q(TEXT_MODE,1);b(REVERSE_ORDER,false);b(RANDOM_SHUFFLE,true);q(EDGE_MODE,1);n(EDGE_THRESHOLD,.25);n(EDGE_STROKE,1);q(ALGO,2);n(PIXEL,3);q(PAL,2);q(CHROMA,1);n(THRESH,0);n(STR,1);q(SHAPE,1);n(SHAPECELL,6);n(MINSZ,0);n(MAXSZ,1);n(STROKE,.18);n(LEVELS,0);q(SHAPE_DITHER,5);n(SHAPE_DAMT,.8);n(PXSIZE,10);q(PXPAL,1);n(COLORS,8);q(PXALGO,1);n(CLEAN,1);q(OUTLINE,1);col(OUTCOLOR,0,0,0);q(CPAL,2);q(ENG,engine);b(ASCII_ON,engine==1);b(DITHER_ON,engine==2);b(SHAPES_ON,engine==3);b(PIXEL_ON,engine==4);if(engine==2){q(ALGO,2);q(PAL,2);}if(engine==3){q(SHAPE,1);q(CMODE,1);}if(engine==4){q(PXPAL,1);q(PXALGO,1);}}
static PF_Err UserChanged(PF_InData*in_data,PF_OutData*out_data,PF_ParamDef**params,const PF_UserChangedParamExtra*extra){if(!extra)return PF_Err_NONE;if(extra->param_index==IMPORT_GRD||extra->param_index==IMPORT_MORE_GRD){PF_Err importErr=dragon_ui::ImportGrd(in_data,out_data,params,extra->param_index==IMPORT_MORE_GRD);if(importErr==PF_Err_NONE)out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return importErr;}if(extra->param_index==INJECT||(extra->param_index==CHARSET&&params&&params[CHARSET]&&params[CHARSET]->u.pd.value==10)){std::wstring value=loadSavedCustomChars();if(value.empty())value=L" .:-=+*#%@";{std::lock_guard<std::mutex>lock(customCharsMutex);auto it=customCharsByEffect.find(in_data->effect_ref);if(it!=customCharsByEffect.end())value=it->second;}if(editCharsDialog(value)){if(value.empty())value=L" .:-=+*#%@";saveCustomChars(value);{std::lock_guard<std::mutex>lock(customCharsMutex);customCharsByEffect[in_data->effect_ref]=value;customTextOrderByEffect[in_data->effect_ref]=true;}if(params&&params[CHARSET]){params[CHARSET]->u.pd.value=10;params[CHARSET]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}bool customTextHasArabic=std::any_of(value.begin(),value.end(),[](wchar_t ch){unsigned u=static_cast<unsigned>(ch);return (u>=0x0600&&u<=0x06FF)||(u>=0x0750&&u<=0x077F)||(u>=0x08A0&&u<=0x08FF)||(u>=0xFB50&&u<=0xFDFF)||(u>=0xFE70&&u<=0xFEFF)||(u>=0x1EE00&&u<=0x1EEFF);});if(customTextHasArabic&&params&&params[FONT_CATEGORY]&&params[FONT_CATEGORY]->u.pd.value!=1){params[FONT_CATEGORY]->u.pd.value=1;params[FONT_CATEGORY]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;}return PF_Err_NONE;}if(extra->param_index==RANDOMIZE){randomizeNative(in_data,out_data,params);updateEngineGroups(params);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return PF_Err_NONE;}if(extra->param_index==PRESET&&params){applyPresetToParams(in_data,params,params[PRESET]->u.pd.value);updateEngineGroups(params);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return PF_Err_NONE;}if(extra->param_index==ENG&&params){int selected=params[ENG]->u.pd.value;int target=selected==1?ASCII_ON:selected==2?DITHER_ON:selected==3?SHAPES_ON:PIXEL_ON;if(params[target]){params[target]->u.bd.value=1;params[target]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}if(params[RANDOM_SHUFFLE]){params[RANDOM_SHUFFLE]->u.bd.value=(selected==1);params[RANDOM_SHUFFLE]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}updateEngineGroups(params);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;}if(extra->param_index==ASCII_ON||extra->param_index==DITHER_ON||extra->param_index==SHAPES_ON||extra->param_index==PIXEL_ON){if(extra->param_index==ASCII_ON&&params&&params[RANDOM_SHUFFLE]&&params[ASCII_ON]){params[RANDOM_SHUFFLE]->u.bd.value=params[ASCII_ON]->u.bd.value!=0;params[RANDOM_SHUFFLE]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}updateEngineGroups(params);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;}if(extra->param_index==FONT_CATEGORY||extra->param_index==FONT||extra->param_index==EN_FONT||extra->param_index==SYMBOL_FONT||extra->param_index==ARABIC_JOIN||extra->param_index==TEXT_MODE){if(extra->param_index==TEXT_MODE&&params&&params[TEXT_MODE]&&params[TEXT_MODE]->u.pd.value==2&&params[CHARSET]){params[CHARSET]->u.pd.value=10;params[CHARSET]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}updateEngineGroups(params);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;}return PF_Err_NONE;}

static ULONG_PTR gt=0;static std::once_flag gdiOnce;static void initGdi(){std::call_once(gdiOnce,[]{Gdiplus::GdiplusStartupInput i;Gdiplus::GdiplusStartup(&gt,&i,nullptr);});}
static PF_Err About(PF_InData*in_data,PF_OutData*o,PF_ParamDef*[],PF_LayerDef*){PF_SPRINTF(o->return_msg,"DRAGON Native 2.0\rFour native image engines");return PF_Err_NONE;}
static PF_Err Setup(PF_InData*,PF_OutData*o,PF_ParamDef*[],PF_LayerDef*){o->my_version=PF_VERSION(5,6,0,PF_Stage_DEVELOP,2);o->out_flags=PF_OutFlag_SEND_UPDATE_PARAMS_UI|PF_OutFlag_NON_PARAM_VARY|PF_OutFlag_CUSTOM_UI;o->out_flags2=PF_OutFlag2_PARAM_GROUP_START_COLLAPSED_FLAG;return PF_Err_NONE;}
#define F(n,a,b,d,id) do{AEFX_CLR_STRUCT(def);PF_ADD_FLOAT_SLIDERX(n,a,b,a,b,d,2,0,PF_ParamFlag_SUPERVISE,id);}while(0)
#define P(n,c,d,s,id) do{AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;PF_ADD_POPUP(n,c,d,s,id);}while(0)
#define C(n,r,g,b,id) do{AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;PF_ADD_COLOR(n,r,g,b,id);}while(0)
static PF_Err Params(PF_InData*in_data,PF_OutData*out_data,PF_ParamDef*params[],PF_LayerDef*output){
 PF_Err e=PF_Err_NONE;PF_ParamDef def;(void)params;(void)output;
 P("Choose a spell",28,2,"Custom|Golden Grimoire|Pixel Crypt|Arcade Tomb|CRT Ghost|Blood Fraktur|Paper Fraktur|Green Terminal|Matrix Hex|VHS Blocks|Game Boy|Macintosh 1-bit|Synthwave|Riso Print|8-bit Hero|Game Boy Sprite|Pico Dungeon|Glitch Terminal|VHS Static|Newsprint|Braille Ghost|Crosshatch Crypt|Neon Rings|Engraving|Alien Signal|Crossword|Matrix 2|Motherboard",PRESET);
 AEFX_CLR_STRUCT(def);def.param_type=PF_Param_BUTTON;PF_STRCPY(def.name,"Randomize");def.flags=PF_ParamFlag_SUPERVISE;def.u.button_d.u.namesptr="RANDOMIZE";def.uu.id=RANDOMIZE;if((e=PF_ADD_PARAM(in_data,-1,&def))!=PF_Err_NONE)return e;
 P("Engine",4,1,"ASCII|Dither|Shapes|Pixel Art",ENG);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("ASCII","On",1,PF_ParamFlag_SUPERVISE,ASCII_ON);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Dither","On",0,PF_ParamFlag_SUPERVISE,DITHER_ON);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Shapes","On",0,PF_ParamFlag_SUPERVISE,SHAPES_ON);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Pixel Art","On",0,PF_ParamFlag_SUPERVISE,PIXEL_ON);

 AEFX_CLR_STRUCT(def);def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_COLOR("Ink Colour",238,55,69,FG);
 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_POPUP("Background",2,2,"Transparent|Colour",BGMODE);
 AEFX_CLR_STRUCT(def);def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_COLOR("Background Colour",5,3,4,BGCOLOR);
 AEFX_CLR_STRUCT(def);PF_END_TOPIC(COLOR_END);
 P("Empty colour",3,1,"None|Lightest|Darkest",DROP);
 F("Brightness",-.6,.6,0,BRIGHT);F("Contrast",.2,4,1,CONTRAST);F("Gamma",.3,3,1,GAMMA);F("Empty Below",0,.95,.06,EMPTY);F("Alpha Cut",0,1,.02,ALPHACUT);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Invert","On",1,PF_ParamFlag_SUPERVISE,INVERT);F("Seed",1,2147483647,7,SEED);F("Animation Speed",0,20,1,ANIM_SPEED);F("Grain",0,1,0,GRAIN);
 P("Displacement",4,1,"None|Noise|Wave|Disabled",DISP);F("Displace Amount",0,80,12,DISPAMT);F("Displace Scale",4,300,60,DISPSCALE);
 F("Chromatic Aberration",0,12,0,ABER);F("Aberration Opacity",0,1,.8,ABEROP);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Bloom","On",0,PF_ParamFlag_SUPERVISE,BLOOM);F("Bloom Radius",.5,30,4,BLOOMRAD);F("Bloom Intensity",0,2,.8,BLOOMINT);
 P("Aberration blend",3,1,"Screen|Multiply|Normal",ABBLEND);P("Bloom blend",3,1,"Screen|Lighten|Normal",BLEND);

 AEFX_CLR_STRUCT(def);
 def.param_type=PF_Param_ARBITRARY_DATA;
 def.ui_flags=PF_PUI_CONTROL|PF_PUI_DONT_ERASE_CONTROL;
 def.ui_width=520; def.ui_height=550;
 def.u.arb_d.id=1; def.u.arb_d.refconPV=const_cast<void*>(dragon_ui::kArbRefcon);
 std::strncpy(def.name,"Gradient Studio",sizeof(def.name)-1);
 if((e=dragon_ui::CreateDefault(in_data,out_data,&def.u.arb_d.dephault))!=PF_Err_NONE)return e;
 def.uu.id=GRADIENT_UI;
 if((e=PF_ADD_PARAM(in_data,-1,&def))!=PF_Err_NONE)return e;
 PF_CustomUIInfo cui; AEFX_CLR_STRUCT(cui); cui.events=PF_CustomEFlag_EFFECT;
 if(in_data->inter.register_ui) e=(*(in_data->inter.register_ui))(in_data->effect_ref,&cui);
 AEFX_CLR_STRUCT(def); def.param_type=PF_Param_BUTTON; PF_STRCPY(def.name,"More Presets"); def.flags=PF_ParamFlag_SUPERVISE;
 def.u.button_d.u.namesptr="Browse Presets (Load 500)"; def.uu.id=IMPORT_GRD;
 if((e=PF_ADD_PARAM(in_data,-1,&def))!=PF_Err_NONE)return e;
 AEFX_CLR_STRUCT(def); def.param_type=PF_Param_BUTTON; PF_STRCPY(def.name,"Import Gradients"); def.flags=PF_ParamFlag_SUPERVISE;
 def.u.button_d.u.namesptr="Add Gradients from GRD Files"; def.uu.id=IMPORT_MORE_GRD;
 if((e=PF_ADD_PARAM(in_data,-1,&def))!=PF_Err_NONE)return e;

 out_data->num_params=NP;return e;
}
static double v(PF_ParamDef**p,int i){return p[i]->u.fs_d.value;}static int pop(PF_ParamDef**p,int i){return p[i]->u.pd.value;}static bool ck(PF_ParamDef**p,int i){return p[i]->u.bd.value!=0;}
static std::string hex(PF_ParamDef**p,int i){auto c=p[i]->u.cd.value;char b[16];std::snprintf(b,sizeof(b),"#%02x%02x%02x",c.red,c.green,c.blue);return b;}
static const char* dith(int i){static const char*n[]={"none","bayer2","bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"};return n[std::max(0,std::min(15,i-1))];}
static const char* pals(int i){static const char*n[]={"mono","grey4","grey8","gameboy","cga0","cga1","pico8","rgb3","sepia","riso","cyber","monitorGlow","gameBoyDMG","oil6","retrotronic","gothicBit","curiosities","cgaPalette1","cgaPalette1Bright","cgaPalette0Bright"};return n[std::max(0,std::min(19,i-1))];}
static bool color(const std::string&s,BYTE&r,BYTE&g,BYTE&b){if(s.size()!=7)return false;unsigned z=0;try{z=std::stoul(s.substr(1),nullptr,16);}catch(...){return false;}r=z>>16;g=z>>8;b=z;return true;}
static void pathSvg(const std::string&d,Gdiplus::GraphicsPath&gp){
 size_t i=0;char cmd=0;double x=0,y=0,sx=0,sy=0;