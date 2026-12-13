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
enum{INPUT_LAYER=0,PRESET,RANDOMIZE,ENG,ASCII_ON,DITHER_ON,SHAPES_ON,PIXEL_ON,ASCII_START,CELL,ASPECT,CHARSET,INJECT,AUTOSORT,FIT,DETAIL,GLYPHSCALE,OFFSET,PIXELRES,JITTER,GLITCH,DEPTH,DITHER,DAMT,FONT_CATEGORY,ARABIC_FONT_START,FONT,ARABIC_FONT_END,ENGLISH_FONT_START,EN_FONT,ENGLISH_FONT_END,SYMBOL_FONT_START,SYMBOL_FONT,SYMBOL_FONT_END,ARABIC_JOIN,TEXT_MODE,REVERSE_ORDER,RANDOM_SHUFFLE,EDGE_MODE,EDGE_THRESHOLD,EDGE_STROKE,ASCII_END,MOSAIC_START,MOSAIC_ON,MOSAIC_CELL,MOSAIC_TONE,MOSAIC_GAP,MOSAIC_SORT,MOSAIC_GRID,MOSAIC_GRID_COLOR,MOSAIC_STRENGTH,MOSAIC_END,DITHER_START,PIXEL,ALGO,PAL,CHROMA,THRESH,STR,DITHER_END,SHAPES_START,SHAPE,SHAPECELL,MINSZ,MAXSZ,STROKE,LEVELS,SHAPE_DITHER,SHAPE_DAMT,SHAPES_END,PIXEL_START,PXSIZE,PXPAL,COLORS,PXALGO,CLEAN,OUTLINE,OUTCOLOR,PIXEL_END,COLOR_START,CMODE,CPAL,FG,BGMODE,BGCOLOR,COLOR_END,DROP,BRIGHT,CONTRAST,GAMMA,EMPTY,ALPHACUT,INVERT,SEED,ANIM_SPEED,GRAIN,DISP,DISPAMT,DISPSCALE,ABER,ABEROP,BLOOM,BLOOMRAD,BLOOMINT,ABBLEND,BLEND,STOP_COLOR,GRADIENT_UI,IMPORT_GRD,IMPORT_MORE_GRD,REMOVE_GRADIENT,GRADIENT_LIBRARY,GRADIENT_SMOOTHNESS,GRADIENT_OPACITY,GRADIENT_REVERSE,GRADIENT_DITHER,GRADIENT_ENABLED,REMOVE_ALL_GRADIENTS,MAIN_COLORS_ENABLED,SOURCE_CODE,RANDOM_GRADIENT,GRADIENT_TARGET,MAP_CHANNEL,MAP_MODE,MAP_HARDNESS,MAP_NONLINEARITY,MAP_CLAMP,MAP_SYMMETRY,MAP_ORIGIN_OFFSET,MAP_MIRROR_CYCLE,MAP_CYCLE,MAP_SYMMETRICAL_OFFSET,MAP_OFFSET,MAP_BLEND_ORIGINAL,MAP_BLEND_ALPHA,MAP_STOP_OPACITY,MAP_BLEND_IN,NP};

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
static void updateGradientStudioUI(PF_ParamDef**p){if(!p)return;if(p[GRADIENT_UI]){p[GRADIENT_UI]->ui_flags&=~PF_PUI_INVISIBLE;p[GRADIENT_UI]->ui_flags|=PF_PUI_CONTROL;}const int ids[]={IMPORT_GRD,IMPORT_MORE_GRD,REMOVE_ALL_GRADIENTS,GRADIENT_SMOOTHNESS,GRADIENT_OPACITY,MAP_STOP_OPACITY,GRADIENT_REVERSE,GRADIENT_DITHER};for(int id:ids)if(p[id])p[id]->ui_flags&=~PF_PUI_DISABLED;}
static void updateEngineGroups(PF_ParamDef**p){if(!p)return;auto set=[&](int id,bool collapsed){if(!p[id])return;if(collapsed)p[id]->flags|=PF_ParamFlag_COLLAPSE_TWIRLY;else p[id]->flags&=~PF_ParamFlag_COLLAPSE_TWIRLY;};auto show=[&](int id,bool visible){if(!p[id])return;if(visible)p[id]->ui_flags&=~PF_PUI_INVISIBLE;else p[id]->ui_flags|=PF_PUI_INVISIBLE;};bool ascii=p[ASCII_ON]&&p[ASCII_ON]->u.bd.value;bool mosaic=p[MOSAIC_ON]&&p[MOSAIC_ON]->u.bd.value;set(ASCII_START,!ascii);set(DITHER_START,!(p[DITHER_ON]&&p[DITHER_ON]->u.bd.value));set(SHAPES_START,!(p[SHAPES_ON]&&p[SHAPES_ON]->u.bd.value));set(PIXEL_START,!(p[PIXEL_ON]&&p[PIXEL_ON]->u.bd.value));show(MOSAIC_CELL,mosaic);show(MOSAIC_TONE,mosaic);show(MOSAIC_GAP,mosaic);show(MOSAIC_STRENGTH,mosaic);show(MOSAIC_SORT,mosaic);show(MOSAIC_GRID,mosaic);show(MOSAIC_GRID_COLOR,mosaic&&p[MOSAIC_GRID]&&p[MOSAIC_GRID]->u.bd.value);bool colorRelevant=ascii||(p[DITHER_ON]&&p[DITHER_ON]->u.bd.value)||(p[SHAPES_ON]&&p[SHAPES_ON]->u.bd.value);set(COLOR_START,!colorRelevant&&!mosaic);int fc=p[FONT_CATEGORY]?p[FONT_CATEGORY]->u.pd.value:1;set(ARABIC_FONT_START,fc!=1);set(ENGLISH_FONT_START,fc!=2);set(SYMBOL_FONT_START,fc!=3);if(p[CPAL])p[CPAL]->ui_flags|=PF_PUI_INVISIBLE;if(p[FG])p[FG]->ui_flags|=PF_PUI_INVISIBLE;if(p[BGMODE]){if(mosaic)p[BGMODE]->ui_flags&=~PF_PUI_INVISIBLE;else p[BGMODE]->ui_flags|=PF_PUI_INVISIBLE;}if(p[BGCOLOR]){if(mosaic&&p[BGMODE]&&p[BGMODE]->u.pd.value==2)p[BGCOLOR]->ui_flags&=~PF_PUI_INVISIBLE;else p[BGCOLOR]->ui_flags|=PF_PUI_INVISIBLE;}bool gradientActive=(p[GRADIENT_ENABLED]&&p[GRADIENT_ENABLED]->u.bd.value)||(p[MAIN_COLORS_ENABLED]&&p[MAIN_COLORS_ENABLED]->u.bd.value);if(p[GRADIENT_TARGET]){if(gradientActive)p[GRADIENT_TARGET]->ui_flags&=~PF_PUI_INVISIBLE;else p[GRADIENT_TARGET]->ui_flags|=PF_PUI_INVISIBLE;}const int mapIds[]={GRADIENT_SMOOTHNESS,GRADIENT_OPACITY,MAP_CHANNEL,MAP_MODE,MAP_HARDNESS,MAP_NONLINEARITY,MAP_CLAMP,MAP_SYMMETRY,MAP_ORIGIN_OFFSET,MAP_MIRROR_CYCLE,MAP_CYCLE,MAP_SYMMETRICAL_OFFSET,MAP_OFFSET,MAP_BLEND_ORIGINAL,MAP_BLEND_ALPHA,MAP_STOP_OPACITY,MAP_BLEND_IN};for(int id:mapIds)if(p[id]){if(gradientActive)p[id]->ui_flags&=~PF_PUI_INVISIBLE;else p[id]->ui_flags|=PF_PUI_INVISIBLE;}if(p[MAP_HARDNESS]){if(p[MAP_MODE]&&p[MAP_MODE]->u.pd.value==1)p[MAP_HARDNESS]->ui_flags&=~PF_PUI_INVISIBLE;else p[MAP_HARDNESS]->ui_flags|=PF_PUI_INVISIBLE;}if(p[MAP_NONLINEARITY]){if(p[MAP_MODE]&&p[MAP_MODE]->u.pd.value==2)p[MAP_NONLINEARITY]->ui_flags&=~PF_PUI_INVISIBLE;else p[MAP_NONLINEARITY]->ui_flags|=PF_PUI_INVISIBLE;}}
static PF_Err UpdateParamsUI(PF_InData*,PF_OutData*,PF_ParamDef**p,PF_LayerDef*){updateEngineGroups(p);updateGradientStudioUI(p);return PF_Err_NONE;}
static void resetEngineDefaults(PF_ParamDef**p,int engine){if(!p)return;auto n=[&](int id,double x){if(p[id]){p[id]->u.fs_d.value=x;p[id]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}};auto q=[&](int id,int x){if(p[id]){p[id]->u.pd.value=x;p[id]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}};auto b=[&](int id,bool x){if(p[id]){p[id]->u.bd.value=x;p[id]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}};auto col=[&](int id,int r,int g,int bl){if(p[id]){p[id]->u.cd.value.red=r;p[id]->u.cd.value.green=g;p[id]->u.cd.value.blue=bl;p[id]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}};q(PRESET,1);b(GRADIENT_DITHER,false);n(BRIGHT,0);n(CONTRAST,1);n(GAMMA,1);n(EMPTY,.05);n(ALPHACUT,.02);b(INVERT,false);b(SOURCE_CODE,false);b(RANDOM_GRADIENT,false);b(GRADIENT_ENABLED,false);b(MAIN_COLORS_ENABLED,false);n(SEED,7);n(ANIM_SPEED,1);n(GRAIN,0);q(DISP,1);n(DISPAMT,12);n(DISPSCALE,60);n(ABER,0);n(ABEROP,.8);b(BLOOM,false);n(BLOOMRAD,4);n(BLOOMINT,.8);q(ABBLEND,1);q(BLEND,1);q(CMODE,1);col(FG,238,55,69);q(BGMODE,1);col(BGCOLOR,255,255,255);q(DROP,1);q(CHARSET,5);n(CELL,6);n(ASPECT,.8);q(FIT,1);q(DETAIL,1);n(GLYPHSCALE,.96);n(OFFSET,0);n(PIXELRES,6);n(JITTER,0);n(GLITCH,0);n(DEPTH,1);q(DITHER,3);n(DAMT,.8);q(PAL,1);q(FONT_CATEGORY,2);q(FONT,2);q(EN_FONT,6);q(SYMBOL_FONT,6);q(ARABIC_JOIN,2);q(TEXT_MODE,1);b(REVERSE_ORDER,false);b(RANDOM_SHUFFLE,true);q(EDGE_MODE,1);n(EDGE_THRESHOLD,.25);n(EDGE_STROKE,1);q(ALGO,2);n(PIXEL,3);q(PAL,2);q(CHROMA,1);n(THRESH,0);n(STR,1);q(SHAPE,1);n(SHAPECELL,6);n(MINSZ,0);n(MAXSZ,1);n(STROKE,.18);n(LEVELS,0);q(SHAPE_DITHER,5);n(SHAPE_DAMT,.8);n(PXSIZE,10);q(PXPAL,1);n(COLORS,8);q(PXALGO,1);n(CLEAN,1);q(OUTLINE,1);col(OUTCOLOR,0,0,0);q(CPAL,2);q(ENG,engine);b(ASCII_ON,engine==1);b(DITHER_ON,engine==2);b(SHAPES_ON,engine==3);b(PIXEL_ON,engine==4);b(MOSAIC_ON,false);b(MOSAIC_SORT,true);b(MOSAIC_GRID,true);n(MOSAIC_CELL,60);n(MOSAIC_TONE,.6);n(MOSAIC_GAP,.035);n(MOSAIC_STRENGTH,200);b(MAP_BLEND_IN,false);b(MAP_BLEND_ALPHA,false);n(MAP_BLEND_ORIGINAL,0);if(engine==2){q(ALGO,2);q(PAL,2);}if(engine==3){q(SHAPE,1);q(CMODE,1);}if(engine==4){q(PXPAL,1);q(PXALGO,1);}}
static PF_Err UserChanged(PF_InData*in_data,PF_OutData*out_data,PF_ParamDef**params,const PF_UserChangedParamExtra*extra){if(!extra)return PF_Err_NONE;if(extra->param_index==IMPORT_GRD||extra->param_index==IMPORT_MORE_GRD){if(params&&params[RANDOM_GRADIENT]){params[RANDOM_GRADIENT]->u.bd.value=0;params[RANDOM_GRADIENT]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}PF_Err importErr=dragon_ui::ImportGrd(in_data,out_data,params,true);if(importErr==PF_Err_NONE)out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return importErr;}if(extra->param_index==GRADIENT_LIBRARY){if(params&&params[RANDOM_GRADIENT]){params[RANDOM_GRADIENT]->u.bd.value=0;params[RANDOM_GRADIENT]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}int family=params&&params[GRADIENT_LIBRARY]?params[GRADIENT_LIBRARY]->u.pd.value-2:-1;if(family<0){dragon_ui::DisableMainPalette(in_data,params);if(params&&params[MAIN_COLORS_ENABLED]){params[MAIN_COLORS_ENABLED]->u.bd.value=0;params[MAIN_COLORS_ENABLED]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}dragon_ui::SetLibraryGroup(-1);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return PF_Err_NONE;}if(params&&params[MAIN_COLORS_ENABLED]){params[MAIN_COLORS_ENABLED]->u.bd.value=1;params[MAIN_COLORS_ENABLED]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}if(params&&params[GRADIENT_ENABLED]){params[GRADIENT_ENABLED]->u.bd.value=0;params[GRADIENT_ENABLED]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}dragon_ui::SetLibraryGroup(family);dragon_ui::ApplyMainColorPalette(in_data,params,family);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return PF_Err_NONE;}if(extra->param_index==GRADIENT_SMOOTHNESS){int smooth=params&&params[GRADIENT_SMOOTHNESS]?int(params[GRADIENT_SMOOTHNESS]->u.fs_d.value+.5):100;PF_Err smoothErr=dragon_ui::SetGradientSmoothness(in_data,params,smooth);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return smoothErr;}if(extra->param_index==GRADIENT_OPACITY){out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return PF_Err_NONE;}if(extra->param_index==MAP_STOP_OPACITY){int opacity=params&&params[MAP_STOP_OPACITY]?int(params[MAP_STOP_OPACITY]->u.fs_d.value+.5):100;PF_Err opacityErr=dragon_ui::SetSelectedOpacity(in_data,params,opacity);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return opacityErr;}if(extra->param_index==GRADIENT_ENABLED){if(params&&params[RANDOM_GRADIENT]){params[RANDOM_GRADIENT]->u.bd.value=0;params[RANDOM_GRADIENT]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}if(params&&params[GRADIENT_ENABLED]&&params[GRADIENT_ENABLED]->u.bd.value){dragon_ui::DisableMainPalette(in_data,params);}if(params&&params[GRADIENT_ENABLED]&&params[GRADIENT_ENABLED]->u.bd.value&&params[MAIN_COLORS_ENABLED]){params[MAIN_COLORS_ENABLED]->u.bd.value=0;params[MAIN_COLORS_ENABLED]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}updateGradientStudioUI(params);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return PF_Err_NONE;}if(extra->param_index==SOURCE_CODE){out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return PF_Err_NONE;}if(extra->param_index==GRADIENT_TARGET){updateEngineGroups(params);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return PF_Err_NONE;}if(extra->param_index==MAP_CHANNEL||extra->param_index==MAP_MODE||extra->param_index==MAP_HARDNESS||extra->param_index==MAP_NONLINEARITY||extra->param_index==MAP_CLAMP||extra->param_index==MAP_SYMMETRY||extra->param_index==MAP_ORIGIN_OFFSET||extra->param_index==MAP_MIRROR_CYCLE||extra->param_index==MAP_CYCLE||extra->param_index==MAP_SYMMETRICAL_OFFSET||extra->param_index==MAP_OFFSET||extra->param_index==MAP_BLEND_ORIGINAL||extra->param_index==MAP_BLEND_ALPHA||extra->param_index==MAP_BLEND_IN||extra->param_index==MOSAIC_STRENGTH){updateEngineGroups(params);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return PF_Err_NONE;}if(extra->param_index==GRADIENT_REVERSE||extra->param_index==GRADIENT_DITHER){out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return PF_Err_NONE;}if(extra->param_index==REMOVE_GRADIENT){if(!params)return PF_Err_NONE;PF_Err removeErr=dragon_ui::RemoveImported(in_data,out_data,params);if(removeErr==PF_Err_NONE)out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return removeErr;}if(extra->param_index==REMOVE_ALL_GRADIENTS){if(!params)return PF_Err_NONE;PF_Err removeErr=dragon_ui::RemoveAllImported(in_data,out_data,params);if(removeErr==PF_Err_NONE)out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return removeErr;}if(extra->param_index==STOP_COLOR){PF_Err colorErr=dragon_ui::SetSelectedStopColor(in_data,params,params?params[STOP_COLOR]:nullptr);if(colorErr==PF_Err_NONE)out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return colorErr;}if(extra->param_index==INJECT||(extra->param_index==CHARSET&&params&&params[CHARSET]&&params[CHARSET]->u.pd.value==1)){std::wstring value=loadSavedCustomChars();if(value.empty())value=L" .:-=+*#%@";{std::lock_guard<std::mutex>lock(customCharsMutex);auto it=customCharsByEffect.find(in_data->effect_ref);if(it!=customCharsByEffect.end())value=it->second;}if(editCharsDialog(value)){if(value.empty())value=L" .:-=+*#%MW";saveCustomChars(value);{std::lock_guard<std::mutex>lock(customCharsMutex);customCharsByEffect[in_data->effect_ref]=value;customTextOrderByEffect[in_data->effect_ref]=true;}if(params&&params[CHARSET]){params[CHARSET]->u.pd.value=1;params[CHARSET]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}bool customTextHasArabic=std::any_of(value.begin(),value.end(),[](wchar_t ch){unsigned u=static_cast<unsigned>(ch);return (u>=0x0600&&u<=0x06FF)||(u>=0x0750&&u<=0x077F)||(u>=0x08A0&&u<=0x08FF)||(u>=0xFB50&&u<=0xFDFF)||(u>=0xFE70&&u<=0xFEFF)||(u>=0x1EE00&&u<=0x1EEFF);});if(customTextHasArabic&&params&&params[FONT_CATEGORY]&&params[FONT_CATEGORY]->u.pd.value!=1){params[FONT_CATEGORY]->u.pd.value=1;params[FONT_CATEGORY]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;}return PF_Err_NONE;}if(extra->param_index==MOSAIC_GRID||extra->param_index==MOSAIC_GRID_COLOR||extra->param_index==MOSAIC_CELL||extra->param_index==MOSAIC_TONE||extra->param_index==MOSAIC_GAP||extra->param_index==MOSAIC_SORT){updateEngineGroups(params);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return PF_Err_NONE;}if(extra->param_index==RANDOMIZE){randomizeNative(in_data,out_data,params);updateEngineGroups(params);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return PF_Err_NONE;}if(extra->param_index==PRESET&&params){applyPresetToParams(in_data,params,params[PRESET]->u.pd.value);updateEngineGroups(params);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return PF_Err_NONE;}if(extra->param_index==ENG&&params){int selected=params[ENG]->u.pd.value;int target=selected==1?ASCII_ON:selected==2?DITHER_ON:selected==3?SHAPES_ON:PIXEL_ON;if(params[target]){params[target]->u.bd.value=1;params[target]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}if(params[RANDOM_SHUFFLE]){params[RANDOM_SHUFFLE]->u.bd.value=(selected==1);params[RANDOM_SHUFFLE]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}updateEngineGroups(params);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;}if(extra->param_index==ASCII_ON||extra->param_index==DITHER_ON||extra->param_index==SHAPES_ON||extra->param_index==PIXEL_ON||extra->param_index==MOSAIC_ON){if(extra->param_index==ASCII_ON&&params&&params[RANDOM_SHUFFLE]&&params[ASCII_ON]){params[RANDOM_SHUFFLE]->u.bd.value=params[ASCII_ON]->u.bd.value!=0;params[RANDOM_SHUFFLE]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}updateEngineGroups(params);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;}if(extra->param_index==FONT_CATEGORY||extra->param_index==FONT||extra->param_index==EN_FONT||extra->param_index==SYMBOL_FONT||extra->param_index==ARABIC_JOIN||extra->param_index==TEXT_MODE||extra->param_index==CMODE||extra->param_index==BGMODE){if(extra->param_index==TEXT_MODE&&params&&params[TEXT_MODE]&&params[TEXT_MODE]->u.pd.value==2&&params[CHARSET]){params[CHARSET]->u.pd.value=10;params[CHARSET]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}updateEngineGroups(params);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;}return PF_Err_NONE;}

static ULONG_PTR gt=0;static std::once_flag gdiOnce;static void initGdi(){std::call_once(gdiOnce,[]{Gdiplus::GdiplusStartupInput i;Gdiplus::GdiplusStartup(&gt,&i,nullptr);});}
static PF_Err About(PF_InData*in_data,PF_OutData*o,PF_ParamDef*[],PF_LayerDef*){PF_SPRINTF(o->return_msg,"DRAGON Native 2.0\rFive native image engines");return PF_Err_NONE;}
static PF_Err Setup(PF_InData*,PF_OutData*o,PF_ParamDef*[],PF_LayerDef*){o->my_version=PF_VERSION(5,6,0,PF_Stage_DEVELOP,2);o->out_flags=PF_OutFlag_SEND_UPDATE_PARAMS_UI|PF_OutFlag_NON_PARAM_VARY|PF_OutFlag_CUSTOM_UI;o->out_flags2=PF_OutFlag2_PARAM_GROUP_START_COLLAPSED_FLAG;return PF_Err_NONE;}
#define F(n,a,b,d,id) do{AEFX_CLR_STRUCT(def);PF_ADD_FLOAT_SLIDERX(n,a,b,a,b,d,2,0,PF_ParamFlag_SUPERVISE,id);}while(0)
#define P(n,c,d,s,id) do{AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;PF_ADD_POPUP(n,c,d,s,id);}while(0)
#define C(n,r,g,b,id) do{AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;PF_ADD_COLOR(n,r,g,b,id);}while(0)
static PF_Err Params(PF_InData*in_data,PF_OutData*out_data,PF_ParamDef*params[],PF_LayerDef*output){
 PF_Err e=PF_Err_NONE;PF_ParamDef def;(void)params;(void)output;
 P("Choose a spell",32,2,"Custom|Golden Grimoire|Pixel Crypt|Arcade Tomb|CRT Ghost|Blood Fraktur|Paper Fraktur|Green Terminal|Matrix Hex|VHS Blocks|Game Boy|Macintosh 1-bit|Synthwave|Riso Print|8-bit Hero|Game Boy Sprite|Pico Dungeon|Glitch Terminal|VHS Static|Newsprint|Braille Ghost|Crosshatch Crypt|Neon Rings|Engraving|Alien Signal|Crossword|Matrix 2|Motherboard|Mosaic|Thermal Blueprint|Moonlit Etching|Prism Mosaic",PRESET);
 AEFX_CLR_STRUCT(def);def.param_type=PF_Param_BUTTON;PF_STRCPY(def.name,"Randomize");def.flags=PF_ParamFlag_SUPERVISE;def.u.button_d.u.namesptr="RANDOMIZE";def.uu.id=RANDOMIZE;if((e=PF_ADD_PARAM(in_data,-1,&def))!=PF_Err_NONE)return e;
 P("Engine",5,1,"ASCII|Dither|Shapes|Pixel Art|Mosaic",ENG);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("ASCII","On",1,PF_ParamFlag_SUPERVISE,ASCII_ON);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Dither","On",0,PF_ParamFlag_SUPERVISE,DITHER_ON);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Shapes","On",0,PF_ParamFlag_SUPERVISE,SHAPES_ON);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Pixel Art","On",0,PF_ParamFlag_SUPERVISE,PIXEL_ON);
  AEFX_CLR_STRUCT(def);/* Mosaic is now a sub-mode inside the ASCII topic. */

 AEFX_CLR_STRUCT(def);def.flags=0;PF_ADD_TOPIC("ASCII",ASCII_START);
 F("Cell Size",1,300,5,CELL);F("Cell Width",.3,3.0,.8,ASPECT);
 P("Character Set",14,5,"Custom|Standard|Dense|Blocks|Fraktur|Capitals|Binary|Hex|Symbols|Slashes|Alien Font|Circuits 1|Circuits 2|Classic Typewriter",CHARSET);
 AEFX_CLR_STRUCT(def);def.param_type=PF_Param_BUTTON;PF_STRCPY(def.name,"Custom text");def.flags=PF_ParamFlag_SUPERVISE;def.u.button_d.u.namesptr="Edit...";def.uu.id=INJECT;if((e=PF_ADD_PARAM(in_data,-1,&def))!=PF_Err_NONE)return e;
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Sort by ink","On",1,PF_ParamFlag_SUPERVISE,AUTOSORT);
 P("Glyph fit",2,1,"Fill cell|Font size grid",FIT);P("Glyph detail",3,1,"Simplified|Pixel blocks|Full curves",DETAIL);
 F("Glyph scale",.4,4.0,.96,GLYPHSCALE);F("Character offset",-12,12,0,OFFSET);F("Pixel grid",3,14,6,PIXELRES);
 F("Jitter",0,.6,0,JITTER);F("Glitch rows",0,1,0,GLITCH);F("Depth",.3,3,1,DEPTH);
 P("ASCII Tone Pattern",16,3,"None|Bayer 2|Bayer 4|Bayer 8|Bayer 16|Halftone|Radial|Horizontal|Vertical|Diagonal|White Noise|Blue Noise|Floyd|Atkinson|Stucki|Sierra Lite",DITHER);F("Tone Pattern Amount",0,1.5,.8,DAMT);
 P("Font Category",3,3,"Arabic|English|Symbols",FONT_CATEGORY);
 AEFX_CLR_STRUCT(def);def.flags=0;PF_ADD_TOPIC("Arabic Fonts",ARABIC_FONT_START);
 P("Arabic Font",24,2,"A Massir Ballpoint|A Naskh Tahrir|Arabic Childhood|Maqroo Arabick|Methlama Typeface|Milan Titles|Rooyin Free|Sponge Arabic|Tajarib Typeface|Takeaway|Ummi|ZIAN Black|Arslan Wessam A|Arslan Wessam B|A Bad Khat|Afsaneh Font|Afsaneh|Guesswhat Exceptional|B Shekari|Digi Hilan|K Kamran|Ka Hand Naskh Mob|Ka Hand Naskh|Nasma",FONT);
 AEFX_CLR_STRUCT(def);PF_END_TOPIC(ARABIC_FONT_END);
 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_START_COLLAPSED;PF_ADD_TOPIC("English Fonts",ENGLISH_FONT_START);
 P("English Font",10,1,"1942|Flame on Black|Flame on|La Machine Company|Manga Style|Minecraft|ZAMRUDS|Zenzai Itacha|Zenzai Itache|Matrix Code NFI",EN_FONT);
 AEFX_CLR_STRUCT(def);PF_END_TOPIC(ENGLISH_FONT_END);
 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_START_COLLAPSED;PF_ADD_TOPIC("Symbols Fonts",SYMBOL_FONT_START);
 P("Symbols Font",11,6,"AstroScript Bold|AstroScript|Cryptic Zodiac|MonsterMasher|Mxnster|Old Skull Hellron|PW New Arrows|Widget Italic|Zenzai Itachi|Fam Code|Hall of Heroes",SYMBOL_FONT);
 AEFX_CLR_STRUCT(def);PF_END_TOPIC(SYMBOL_FONT_END);
 P("The Letters",2,2,"Connected words|Separate letters",ARABIC_JOIN);
 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_POPUP("Custom Text Layout",2,1,"Distribute characters|Whole text as ASCII",TEXT_MODE);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Reverse Order","On",0,PF_ParamFlag_SUPERVISE,REVERSE_ORDER);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Random Shuffle","On",1,PF_ParamFlag_SUPERVISE,RANDOM_SHUFFLE);
 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_POPUP("Edge Structure",3,1,"Off|Edges Only|Fill + Edges",EDGE_MODE);
 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_FLOAT_SLIDERX("Edge Threshold",0,1,0,1,.25,2,0,PF_ParamFlag_SUPERVISE,EDGE_THRESHOLD);
 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_FLOAT_SLIDERX("Edge Stroke Width",.5,12,.5,12,1,2,0,PF_ParamFlag_SUPERVISE,EDGE_STROKE);
 PF_END_TOPIC(ASCII_END);

 AEFX_CLR_STRUCT(def);def.flags=0;PF_ADD_TOPIC("Mosaic Studio",MOSAIC_START);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Mosaic Tiles","On",0,PF_ParamFlag_SUPERVISE,MOSAIC_ON);
 AEFX_CLR_STRUCT(def);F("Mosaic Tile Size",2,300,60,MOSAIC_CELL);
 F("Mosaic Tone Detail",0,1.5,.6,MOSAIC_TONE);
 F("Mosaic Tile Spacing",0,.18,.035,MOSAIC_GAP);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Sort Tiles by Ink","On",1,PF_ParamFlag_SUPERVISE,MOSAIC_SORT);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Show Mosaic Grid","On",1,PF_ParamFlag_SUPERVISE,MOSAIC_GRID);
 C("Mosaic Grid Colour",0,0,0,MOSAIC_GRID_COLOR);
 F("Mosaic Strength",0,300,200,MOSAIC_STRENGTH);
 PF_END_TOPIC(MOSAIC_END);

 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_START_COLLAPSED;PF_ADD_TOPIC("Dither Engine",DITHER_START);
 F("Dither Pixel",.25,30,3,PIXEL);P("Algorithm",15,4,"Bayer 2|Bayer 4|Bayer 8|Bayer 16|Halftone|Radial|Horizontal|Vertical|Diagonal|White Noise|Blue Noise|Floyd|Atkinson|Stucki|Sierra Lite",ALGO);
 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_POPUP("Palette Data",1,1,"Default",PAL);
 P("Chroma",2,1,"Luminance|Nearest Colour",CHROMA);F("Threshold",-.5,.5,0,THRESH);F("Strength",0,1.5,1,STR);
 AEFX_CLR_STRUCT(def);PF_END_TOPIC(DITHER_END);

 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_START_COLLAPSED;PF_ADD_TOPIC("Shapes Engine",SHAPES_START);
 P("Shape",9,1,"Dots|Squares|Diamonds|Crosses|Rings|Horizontal Lines|Vertical Lines|Diagonal Lines|Braille",SHAPE);
 F("Shape Cell Size",1,300,6,SHAPECELL);F("Minimum Size",0,1,0,MINSZ);F("Maximum Size",.1,1.6,1,MAXSZ);F("Stroke",.05,.5,.18,STROKE);F("Size Steps",0,8,0,LEVELS);
 P("Shape Dither",16,5,"None|Bayer 2|Bayer 4|Bayer 8|Bayer 16|Halftone|Radial|Horizontal|Vertical|Diagonal|White Noise|Blue Noise|Floyd|Atkinson|Stucki|Sierra Lite",SHAPE_DITHER);F("Shape Dither Amount",0,1.5,.8,SHAPE_DAMT);
 AEFX_CLR_STRUCT(def);PF_END_TOPIC(SHAPES_END);

 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_START_COLLAPSED;PF_ADD_TOPIC("Pixel Art Engine",PIXEL_START);
 F("Pixel Art Size",2,100,10,PXSIZE);AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_POPUP("Pixel Palette",21,1,"Auto|Mono|Grey 4|Grey 8|Game Boy|CGA 0|CGA 1|Pico-8|RGB 3|Sepia|Risograph|Cyber|Monitor Glow|Game Boy DMG|Oil 6|Retrotronic|Gothic Bit|Curiosities|CGA Palette 1|CGA Palette 1 Bright|CGA Palette 0 Bright",PXPAL);F("Pixel Colours",2,32,8,COLORS);
 P("Pixel Dither",16,1,"None|Bayer 2|Bayer 4|Bayer 8|Bayer 16|Halftone|Radial|Horizontal|Vertical|Diagonal|White Noise|Blue Noise|Floyd|Atkinson|Stucki|Sierra Lite",PXALGO);
 F("Cleanup",0,3,1,CLEAN);P("Outline",3,1,"None|Darkest|Custom",OUTLINE);C("Outline Colour",0,0,0,OUTCOLOR);
 AEFX_CLR_STRUCT(def);PF_END_TOPIC(PIXEL_END);

 AEFX_CLR_STRUCT(def);def.flags=0;PF_ADD_TOPIC("Colour",COLOR_START);
 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;PF_ADD_POPUP("Colour Mode",2,1,"Original|Palette",CMODE);
 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_POPUP("Palette",21,12,"Mono|Grey 4|Grey 8|Game Boy|CGA 0|CGA 1|Pico-8|RGB 3|Sepia|Risograph|Cyber|Monitor Glow|Game Boy DMG|Oil 6|Retrotronic|Gothic Bit|Curiosities|CGA Palette 1|CGA Palette 1 Bright|CGA Palette 0 Bright|Preset Custom",CPAL);
 AEFX_CLR_STRUCT(def);def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_COLOR("Ink Colour",238,55,69,FG);
 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_POPUP("Background",2,2,"Transparent|Colour",BGMODE);
 AEFX_CLR_STRUCT(def);def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_COLOR("Background Colour",5,3,4,BGCOLOR);
 AEFX_CLR_STRUCT(def);PF_END_TOPIC(COLOR_END);
 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_POPUP("Empty colour",3,1,"None|Lightest|Darkest",DROP);
 F("Brightness",-.6,.6,0,BRIGHT);F("Contrast",.2,4,1,CONTRAST);F("Gamma",.3,3,1,GAMMA);F("Empty Below",0,.95,.06,EMPTY);F("Alpha Cut",0,1,.02,ALPHACUT);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Invert","On",1,PF_ParamFlag_SUPERVISE,INVERT);F("Seed",1,2147483647,7,SEED);F("Animation Speed",0,20,1,ANIM_SPEED);F("Grain",0,1,0,GRAIN);
 P("Displacement",4,1,"None|Noise|Wave|Disabled",DISP);F("Displace Amount",0,80,12,DISPAMT);F("Displace Scale",4,300,60,DISPSCALE);
 F("Chromatic Aberration",0,12,0,ABER);F("Aberration Opacity",0,1,.8,ABEROP);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Bloom","On",0,PF_ParamFlag_SUPERVISE,BLOOM);F("Bloom Radius",.5,30,4,BLOOMRAD);F("Bloom Intensity",0,2,.8,BLOOMINT);
 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_POPUP("Aberration blend",3,1,"Screen|Multiply|Normal",ABBLEND);P("Bloom blend",3,1,"Screen|Lighten|Normal",BLEND);

 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_COLOR("Selected Stop Color",9,5,31,STOP_COLOR);

 AEFX_CLR_STRUCT(def);
 def.param_type=PF_Param_ARBITRARY_DATA;
 def.ui_flags=PF_PUI_CONTROL;
 def.ui_width=520; def.ui_height=900;
 def.u.arb_d.id=1; def.u.arb_d.refconPV=const_cast<void*>(dragon_ui::kArbRefcon);
 PF_STRCPY(def.name,"Gradient Studio");
 if((e=dragon_ui::CreateDefault(in_data,out_data,&def.u.arb_d.dephault))!=PF_Err_NONE)return e;
 def.uu.id=GRADIENT_UI;
 if((e=PF_ADD_PARAM(in_data,-1,&def))!=PF_Err_NONE)return e;
 PF_CustomUIInfo cui; AEFX_CLR_STRUCT(cui); cui.events=PF_CustomEFlag_EFFECT;
 if(in_data->inter.register_ui) e=(*(in_data->inter.register_ui))(in_data->effect_ref,&cui);
 AEFX_CLR_STRUCT(def); def.param_type=PF_Param_BUTTON; PF_STRCPY(def.name,"Import Gradients"); def.flags=PF_ParamFlag_SUPERVISE;
 def.u.button_d.u.namesptr="Import GRD File"; def.uu.id=IMPORT_GRD;
 if((e=PF_ADD_PARAM(in_data,-1,&def))!=PF_Err_NONE)return e;
 AEFX_CLR_STRUCT(def); def.param_type=PF_Param_BUTTON; PF_STRCPY(def.name,"Import Gradients"); def.flags=PF_ParamFlag_SUPERVISE; def.ui_flags=PF_PUI_INVISIBLE;
 def.u.button_d.u.namesptr="Add Gradients from GRD Files"; def.uu.id=IMPORT_MORE_GRD;
 if((e=PF_ADD_PARAM(in_data,-1,&def))!=PF_Err_NONE)return e;
 AEFX_CLR_STRUCT(def); def.param_type=PF_Param_BUTTON; PF_STRCPY(def.name,"Remove Gradient"); def.flags=PF_ParamFlag_SUPERVISE;
 def.u.button_d.u.namesptr="Remove Selected Gradient"; def.uu.id=REMOVE_GRADIENT;
 if((e=PF_ADD_PARAM(in_data,-1,&def))!=PF_Err_NONE)return e;
 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;def.ui_flags=PF_PUI_INVISIBLE;
 PF_ADD_POPUP("Main Colors",21,1,"Off|Mono|Gray 4|Gray 8|Game Boy|CGA 0|CGA 1|Pico-8|RGB 3|Sepia|Risograph|Cyber|Monitor Glow|Game Boy DMG|Oil 6|Retrotronic|Gothic Bit|Curiosities|CGA Palette 1|CGA Palette 1 Bright|CGA Palette 0 Bright",GRADIENT_LIBRARY);
 F("Gradient Smoothness",0,100,100,GRADIENT_SMOOTHNESS);
 F("Gradient Opacity",0,100,100,GRADIENT_OPACITY);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Gradient Reverse","On",0,PF_ParamFlag_SUPERVISE,GRADIENT_REVERSE);
 AEFX_CLR_STRUCT(def);def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_CHECKBOX("Gradient Dither","On",0,PF_ParamFlag_SUPERVISE,GRADIENT_DITHER);
 AEFX_CLR_STRUCT(def);def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_CHECKBOX("Use Gradient","On",0,PF_ParamFlag_SUPERVISE,GRADIENT_ENABLED);
 AEFX_CLR_STRUCT(def); def.param_type=PF_Param_BUTTON; PF_STRCPY(def.name,"Remove All Imported"); def.flags=PF_ParamFlag_SUPERVISE;
 def.u.button_d.u.namesptr="Remove All Imported"; def.uu.id=REMOVE_ALL_GRADIENTS;
 if((e=PF_ADD_PARAM(in_data,-1,&def))!=PF_Err_NONE)return e;
 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_CHECKBOX("Main Colors Enabled","On",0,PF_ParamFlag_SUPERVISE,MAIN_COLORS_ENABLED);
 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_CHECKBOX("Source Code Enabled","On",0,PF_ParamFlag_SUPERVISE,SOURCE_CODE);
 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_CHECKBOX("Random Gradient Enabled","On",0,PF_ParamFlag_SUPERVISE,RANDOM_GRADIENT);
 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;def.ui_flags=PF_PUI_INVISIBLE;PF_ADD_POPUP("Gradient Applies To",2,1,"ASCII|Source Image",GRADIENT_TARGET);
 P("Map Channel",5,5,"Red|Green|Blue|Alpha|Lightness",MAP_CHANNEL);
 P("Interpolation Mode",4,1,"Linear|Variable|Bezier|B-Spline",MAP_MODE);
 F("Hardness",0,100,0,MAP_HARDNESS);F("Nonlinearity",-1,1,0,MAP_NONLINEARITY);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Clamp","On",1,PF_ParamFlag_SUPERVISE,MAP_CLAMP);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Symmetry","On",0,PF_ParamFlag_SUPERVISE,MAP_SYMMETRY);
 F("Origin Offset",-1,1,0,MAP_ORIGIN_OFFSET);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Mirror Cycle","On",0,PF_ParamFlag_SUPERVISE,MAP_MIRROR_CYCLE);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Cycle","On",0,PF_ParamFlag_SUPERVISE,MAP_CYCLE);
 F("Symmetrical Offset",-1,1,0,MAP_SYMMETRICAL_OFFSET);F("Offset",-1,1,0,MAP_OFFSET);
 F("Blend With Original",0,100,0,MAP_BLEND_ORIGINAL);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Blend Alpha Also","On",0,PF_ParamFlag_SUPERVISE,MAP_BLEND_ALPHA);
 F("Selected Stop Opacity",0,100,100,MAP_STOP_OPACITY);
 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;PF_ADD_CHECKBOX("Blend In","On",0,PF_ParamFlag_SUPERVISE,MAP_BLEND_IN);
 AEFX_CLR_STRUCT(def);def.flags=0;
 out_data->num_params=NP;return e;
}
static double v(PF_ParamDef**p,int i){return p[i]->u.fs_d.value;}static int pop(PF_ParamDef**p,int i){return p[i]->u.pd.value;}static bool ck(PF_ParamDef**p,int i){return p[i]->u.bd.value!=0;}
static std::string hex(PF_ParamDef**p,int i){auto c=p[i]->u.cd.value;char b[16];std::snprintf(b,sizeof(b),"#%02x%02x%02x",c.red,c.green,c.blue);return b;}
static const char* dith(int i){static const char*n[]={"none","bayer2","bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"};return n[std::max(0,std::min(15,i-1))];}
static const char* pals(int i){static const char*n[]={"mono","grey4","grey8","gameboy","cga0","cga1","pico8","rgb3","sepia","riso","cyber","monitorGlow","gameBoyDMG","oil6","retrotronic","gothicBit","curiosities","cgaPalette1","cgaPalette1Bright","cgaPalette0Bright"};return n[std::max(0,std::min(19,i-1))];}
static bool color(const std::string&s,BYTE&r,BYTE&g,BYTE&b){if(s.size()!=7)return false;unsigned z=0;try{z=std::stoul(s.substr(1),nullptr,16);}catch(...){return false;}r=z>>16;g=z>>8;b=z;return true;}
static double gradientMapPosition(double t,PF_ParamDef**p){
 t+=v(p,MAP_ORIGIN_OFFSET);
 if(ck(p,MAP_MIRROR_CYCLE)){double q=t-std::floor(t/2.0)*2.0;t=q<=1.0?q:2.0-q;}
 else if(ck(p,MAP_CYCLE))t-=std::floor(t);
 if(ck(p,MAP_SYMMETRY))t=1.0-std::fabs(2.0*t-1.0);
 if(v(p,MAP_SYMMETRICAL_OFFSET)!=0.0)t+=(t<.5?-1.0:1.0)*v(p,MAP_SYMMETRICAL_OFFSET);
 t+=v(p,MAP_OFFSET);
 if(ck(p,MAP_CLAMP))t=std::max(0.0,std::min(1.0,t));else if(t<0.0||t>1.0)return -1.0;
 t=std::max(0.0,std::min(1.0,t));
 double hardness=std::max(0.0,std::min(1.0,v(p,MAP_HARDNESS)/100.0));
 if(hardness>0.0)t=std::max(0.0,std::min(1.0,.5+(t-.5)*(1.0+4.0*hardness)));
 double nonlinearity=std::max(-1.0,std::min(1.0,v(p,MAP_NONLINEARITY)));
 if(std::abs(nonlinearity)>1e-6)t=std::pow(t,std::exp2(-2.0*nonlinearity));
 int mode=pop(p,MAP_MODE);
 if(mode==2)t=.5*t+.5*(t*t*(3.0-2.0*t));
 else if(mode==3)t=t*t*(3.0-2.0*t);
 else if(mode==4)t=t*t*t*(t*(t*6.0-15.0)+10.0);
 return std::max(0.0,std::min(1.0,t));
}
static void pathSvg(const std::string&d,Gdiplus::GraphicsPath&gp){
 size_t i=0;char cmd=0;double x=0,y=0,sx=0,sy=0;
 auto num=[&](){while(i<d.size()&&(d[i]==' '||d[i]==','))i++;char*e=nullptr;double a=std::strtod(d.c_str()+i,&e);if(e==d.c_str()+i)return 0.;i=size_t(e-d.c_str());return a;};
 auto arc=[&](double rx,double ry,double rotation,double largeArc,double sweep,double ex,double ey){
  rx=std::abs(rx);ry=std::abs(ry);if(rx<1e-6||ry<1e-6|| (std::abs(x-ex)<1e-9&&std::abs(y-ey)<1e-9)){gp.AddLine((Gdiplus::REAL)x,(Gdiplus::REAL)y,(Gdiplus::REAL)ex,(Gdiplus::REAL)ey);x=ex;y=ey;return;}
  const double pi=3.14159265358979323846,phi=std::fmod(rotation,360.0)*pi/180.0,cs=std::cos(phi),sn=std::sin(phi);
  double dx=(x-ex)/2.0,dy=(y-ey)/2.0,xp=cs*dx+sn*dy,yp=-sn*dx+cs*dy;
  double lam=xp*xp/(rx*rx)+yp*yp/(ry*ry);if(lam>1){double q=std::sqrt(lam);rx*=q;ry*=q;}
  double den=rx*rx*yp*yp+ry*ry*xp*xp;
  double nume=std::max(0.0,rx*rx*ry*ry-den);
  double sign=(largeArc==sweep)?-1.0:1.0;
  double coef=den>1e-12?sign*std::sqrt(nume/den):0.0;
  double cxp=coef*(rx*yp/ry),cyp=coef*(-ry*xp/rx);
  double cx=cs*cxp-sn*cyp+(x+ex)/2.0,cy=sn*cxp+cs*cyp+(y+ey)/2.0;
  double ux=(xp-cxp)/rx,uy=(yp-cyp)/ry,vx=(-xp-cxp)/rx,vy=(-yp-cyp)/ry;
  double theta=std::atan2(uy,ux),delta=std::atan2(ux*vy-uy*vx,ux*vx+uy*vy);
  if(!sweep&&delta>0)delta-=2*pi;else if(sweep&&delta<0)delta+=2*pi;
  int segments=std::max(1,int(std::ceil(std::abs(delta)/(pi/2.0))));double step=delta/segments;
  auto point=[&](double a){double ca=std::cos(a),sa=std::sin(a);return Gdiplus::PointF((Gdiplus::REAL)(cx+cs*rx*ca-sn*ry*sa),(Gdiplus::REAL)(cy+sn*rx*ca+cs*ry*sa));};
  auto deriv=[&](double a){double ca=std::cos(a),sa=std::sin(a);return Gdiplus::PointF((Gdiplus::REAL)(-cs*rx*sa-sn*ry*ca),(Gdiplus::REAL)(-sn*rx*sa+cs*ry*ca));};
  for(int k=0;k<segments;k++){double a0=theta+k*step,a1=a0+step,alpha=4.0/3.0*std::tan((a1-a0)/4.0);auto p0=point(a0),p1=point(a1),d0=deriv(a0),d1=deriv(a1);Gdiplus::PointF c1((Gdiplus::REAL)(p0.X+alpha*d0.X),(Gdiplus::REAL)(p0.Y+alpha*d0.Y)),c2((Gdiplus::REAL)(p1.X-alpha*d1.X),(Gdiplus::REAL)(p1.Y-alpha*d1.Y));gp.AddBezier(p0,c1,c2,p1);}
  x=ex;y=ey;
 };
 while(i<d.size()){
  if(std::isalpha((unsigned char)d[i]))cmd=d[i++];
  if(!cmd)break;
  bool rel=std::islower((unsigned char)cmd);char c=char(std::toupper((unsigned char)cmd));
  if(c=='Z'){gp.CloseFigure();x=sx;y=sy;cmd=0;continue;}
  if(c=='M'||c=='L'){double a=num(),b=num();if(rel){a+=x;b+=y;}if(c=='M'){x=sx=a;y=sy=b;gp.StartFigure();cmd=rel?'l':'L';}else{gp.AddLine((Gdiplus::REAL)x,(Gdiplus::REAL)y,(Gdiplus::REAL)a,(Gdiplus::REAL)b);x=a;y=b;}}
  else if(c=='H'){double a=num();if(rel)a+=x;gp.AddLine((Gdiplus::REAL)x,(Gdiplus::REAL)y,(Gdiplus::REAL)a,(Gdiplus::REAL)y);x=a;}
  else if(c=='V'){double b=num();if(rel)b+=y;gp.AddLine((Gdiplus::REAL)x,(Gdiplus::REAL)y,(Gdiplus::REAL)x,(Gdiplus::REAL)b);y=b;}
  else if(c=='Q'){double a=num(),b=num(),u=num(),z=num();if(rel){a+=x;b+=y;u+=x;z+=y;}gp.AddBezier((Gdiplus::REAL)x,(Gdiplus::REAL)y,(Gdiplus::REAL)(x+2*(a-x)/3),(Gdiplus::REAL)(y+2*(b-y)/3),(Gdiplus::REAL)(u+2*(a-u)/3),(Gdiplus::REAL)(z+2*(b-z)/3),(Gdiplus::REAL)u,(Gdiplus::REAL)z);x=u;y=z;}
  else if(c=='C'){double a=num(),b=num(),u=num(),z=num(),m=num(),n=num();if(rel){a+=x;b+=y;u+=x;z+=y;m+=x;n+=y;}gp.AddBezier((Gdiplus::REAL)x,(Gdiplus::REAL)y,(Gdiplus::REAL)a,(Gdiplus::REAL)b,(Gdiplus::REAL)u,(Gdiplus::REAL)z,(Gdiplus::REAL)m,(Gdiplus::REAL)n);x=m;y=n;}
  else if(c=='A'){double rx=num(),ry=num(),rot=num(),la=num(),sw=num(),u=num(),z=num();if(rel){u+=x;z+=y;}arc(rx,ry,rot,la!=0,sw!=0,u,z);}
 }
}
static std::vector<unsigned char> rasterAsciiCells(const dragon::Result&res,const std::vector<dragon::Glyph>&glyphs,int w,int h,bool mosaicTiles=false){
 std::vector<unsigned char>out(size_t(w)*h*4,0);if(res.cells.empty()||res.cw<=0||res.ch<=0)return out;
 if(mosaicTiles){for(size_t row=0;row<res.cells.size()&&row<size_t(res.rows);++row){const auto&cells=res.cells[row];for(size_t col=0;col<cells.size()&&col<size_t(res.cols);++col){const auto&cell=cells[col];if(cell.first.empty()||cell.first==" "||cell.second.empty())continue;BYTE rr=0,gg=0,bb=0;if(!color(cell.second,rr,gg,bb))continue;double left=res.ox+col*res.cw,top=res.oy+row*res.ch;int x0=std::max(0,int(std::floor(left))),y0=std::max(0,int(std::floor(top))),x1=std::min(w,int(std::ceil(left+res.cw))),y1=std::min(h,int(std::ceil(top+res.ch)));for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++){size_t o=(size_t(y)*w+x)*4;out[o]=bb;out[o+1]=gg;out[o+2]=rr;out[o+3]=255;}}}}
 int scale=2;auto maskBytes=[&](int q){double ww=std::ceil(res.cw*q),hh=std::ceil(res.ch*q);if(ww<1||hh<1||ww>8192||hh>8192)return std::numeric_limits<unsigned long long>::max();return (unsigned long long)ww*(unsigned long long)hh*(unsigned long long)std::max<size_t>(1,glyphs.size());};while(scale>1&&maskBytes(scale)>64ull*1024ull*1024ull)--scale;double mdw=std::ceil(res.cw*scale),mdh=std::ceil(res.ch*scale);if(mdw>8192||mdh>8192)return out;const int mw=std::max(1,int(mdw)),mh=std::max(1,int(mdh));
 std::unordered_map<std::string,size_t>lookup;for(size_t i=0;i<glyphs.size();++i)lookup.emplace(glyphs[i].label,i);
 std::vector<std::vector<unsigned char>>masks(glyphs.size());
 for(size_t gi=0;gi<glyphs.size();++gi){const auto&glyph=glyphs[gi];if(glyph.commands.empty())continue;
  Gdiplus::Bitmap mask(mw,mh,PixelFormat32bppARGB);Gdiplus::Graphics mg(&mask);mg.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);mg.Clear(Gdiplus::Color(0,0,0,0));Gdiplus::GraphicsPath gp(Gdiplus::FillModeWinding);
  std::string d;auto num=[](double v){return std::to_string(v);};
  for(const auto&cmd:glyph.commands){double x=(cmd.x+res.cw*.5)*scale,y=(cmd.y+res.ch*.5)*scale;
   switch(cmd.type){case 'M':d+="M"+num(x)+" "+num(y);break;case 'L':d+="L"+num(x)+" "+num(y);break;
    case 'Q':d+="Q"+num((cmd.x1+res.cw*.5)*scale)+" "+num((cmd.y1+res.ch*.5)*scale)+" "+num(x)+" "+num(y);break;
    case 'C':d+="C"+num((cmd.x1+res.cw*.5)*scale)+" "+num((cmd.y1+res.ch*.5)*scale)+" "+num((cmd.x2+res.cw*.5)*scale)+" "+num((cmd.y2+res.ch*.5)*scale)+" "+num(x)+" "+num(y);break;
    case 'Z':d+='Z';break;}}
  pathSvg(d,gp);Gdiplus::SolidBrush white(Gdiplus::Color(255,255,255,255));mg.FillPath(&white,&gp);
  Gdiplus::Rect rc(0,0,mw,mh);Gdiplus::BitmapData bd{};if(mask.LockBits(&rc,Gdiplus::ImageLockModeRead,PixelFormat32bppARGB,&bd)!=Gdiplus::Ok)continue;
  auto&alpha=masks[gi];alpha.resize(size_t(mw)*mh);for(int y=0;y<mh;y++){const BYTE*row=bd.Stride>=0?static_cast<const BYTE*>(bd.Scan0)+size_t(y)*size_t(bd.Stride):static_cast<const BYTE*>(bd.Scan0)+size_t(mh-1-y)*size_t(-bd.Stride);for(int x=0;x<mw;x++)alpha[size_t(y)*mw+x]=row[size_t(x)*4+3];}mask.UnlockBits(&bd);
 }
 auto sampleAlpha=[&](const std::vector<unsigned char>&a,double u,double v){if(a.empty()||u<0||u>1||v<0||v>1)return 0.0;double fx=std::max(0.0,std::min(double(mw-1),u*mw-.5)),fy=std::max(0.0,std::min(double(mh-1),v*mh-.5));int x0=int(fx),y0=int(fy),x1=std::min(mw-1,x0+1),y1=std::min(mh-1,y0+1);double tx=fx-x0,ty=fy-y0;double a00=a[size_t(y0)*mw+x0],a10=a[size_t(y0)*mw+x1],a01=a[size_t(y1)*mw+x0],a11=a[size_t(y1)*mw+x1];return ((a00*(1-tx)+a10*tx)*(1-ty)+(a01*(1-tx)+a11*tx)*ty)/255.0;};
 for(size_t row=0;row<res.cells.size()&&row<size_t(res.rows);++row){const auto&cells=res.cells[row];for(size_t col=0;col<cells.size()&&col<size_t(res.cols);++col){const auto&cell=cells[col];if(cell.second.empty())continue;auto it=lookup.find(cell.first);if(it==lookup.end())continue;const auto&mask=masks[it->second];if(mask.empty())continue;BYTE rr=0,gg=0,bb=0;if(!color(cell.second,rr,gg,bb))continue;if(mosaicTiles){double lum=.2126*rr+.7152*gg+.0722*bb;rr=gg=bb=(lum>127.5?16:245);}
  double left=res.ox+col*res.cw,top=res.oy+row*res.ch;int x0=std::max(0,int(std::floor(left))),y0=std::max(0,int(std::floor(top))),x1=std::min(w,int(std::ceil(left+res.cw))),y1=std::min(h,int(std::ceil(top+res.ch)));
  for(int y=y0;y<y1;y++){double v=(y+.5-top)/res.ch;for(int x=x0;x<x1;x++){double u=(x+.5-left)/res.cw;double a=sampleAlpha(mask,u,v);if(a<=0)continue;size_t o=(size_t(y)*w+x)*4;out[o]=bb;out[o+1]=gg;out[o+2]=rr;out[o+3]=(unsigned char)std::round(a*255.0);}}
 }}
 return out;
}
static std::wstring appDataDir(){wchar_t path[MAX_PATH]={};DWORD n=GetEnvironmentVariableW(L"APPDATA",path,MAX_PATH);std::wstring d=(n&&n<MAX_PATH)?path:L".";if(!d.empty()&&d.back()!=L'\\'&&d.back()!=L'/')d+=L'\\';d+=L"DRAGON\\";return d;}
static void ensureAssetsExtracted(){static std::once_flag once;std::call_once(once,[](){try{std::wstring base=appDataDir();std::filesystem::create_directories(std::filesystem::path(base));HMODULE module=nullptr;GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&Params),&module);if(!module)return;for(const auto&a:kDragonEmbeddedAssets){HRSRC resource=FindResourceW(module,MAKEINTRESOURCEW(a.id),MAKEINTRESOURCEW(10));if(!resource)continue;HGLOBAL loaded=LoadResource(module,resource);DWORD size=SizeofResource(module,resource);const void*data=LockResource(loaded);if(!loaded||!data||!size)continue;std::filesystem::path target=std::filesystem::path(base)/a.path;std::filesystem::create_directories(target.parent_path());std::ofstream out(target,std::ios::binary|std::ios::trunc);if(out)out.write(static_cast<const char*>(data),size);}}catch(...){}});}
static std::wstring pluginDir(){ensureAssetsExtracted();return appDataDir();}
static std::string presetObject(const std::string&name){static std::string all;static bool loaded=false;if(!loaded){std::ifstream f(pluginDir()+L"Presets.json",std::ios::binary);if(f){all.assign(std::istreambuf_iterator<char>(f),{});}loaded=true;}std::string key="\""+name+"\"";size_t p=all.find(key);if(p==std::string::npos)return {};p=all.find('{',p);if(p==std::string::npos)return {};int depth=0;bool quoted=false,esc=false;for(size_t i=p;i<all.size();i++){char c=all[i];if(quoted){if(esc)esc=false;else if(c=='\\')esc=true;else if(c=='"')quoted=false;continue;}if(c=='"'){quoted=true;continue;}if(c=='{')depth++;if(c=='}'&&--depth==0)return all.substr(p,i-p+1);}return {};}
static std::map<std::string,std::string> parsePreset(const std::string&obj){std::map<std::string,std::string>m;std::regex re("\"([^\"]+)\"\\s*:\\s*(\"(?:\\\\.|[^\"])*\"|true|false|-?[0-9]+(?:\\.[0-9]+)?)");for(std::sregex_iterator i(obj.begin(),obj.end(),re),e;i!=e;++i){std::string v=(*i)[2].str();if(v.size()>=2&&v.front()=='"')v=v.substr(1,v.size()-2);m[(*i)[1].str()]=v;}return m;}
static void applyPresetToParams(PF_InData*in_data,PF_ParamDef**p,int presetIndex){
 static const char*names[]={"Golden Grimoire","Pixel Crypt","Arcade Tomb","CRT Ghost","Blood Fraktur","Paper Fraktur","Green Terminal","Matrix Hex","VHS Blocks","Game Boy","Macintosh 1-bit","Synthwave","Riso Print","8-bit Hero","Game Boy Sprite","Pico Dungeon","Glitch Terminal","VHS Static","Newsprint","Braille Ghost","Crosshatch Crypt","Neon Rings","Engraving","Alien Signal","Crossword","Matrix 2","Motherboard","Mosaic","Thermal Blueprint","Moonlit Etching","Prism Mosaic"};
 if(!p||presetIndex<1||presetIndex>32)return;
 if(p[GRADIENT_ENABLED]){p[GRADIENT_ENABLED]->u.bd.value=0;p[GRADIENT_ENABLED]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}
 if(presetIndex==1){
  dragon_ui::DisableMainPalette(in_data,p);dragon_ui::SetLibraryGroup(-1);
  resetEngineDefaults(p,1);
  if(p[CELL]){p[CELL]->u.fs_d.value=13;p[CELL]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}
  if(p[SOURCE_CODE]){p[SOURCE_CODE]->u.bd.value=1;p[SOURCE_CODE]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}
  if(p[RANDOM_GRADIENT]){p[RANDOM_GRADIENT]->u.bd.value=0;p[RANDOM_GRADIENT]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}
  if(p[CPAL]){p[CPAL]->u.pd.value=12;p[CPAL]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}
  if(p[GRADIENT_LIBRARY]){p[GRADIENT_LIBRARY]->u.pd.value=1;p[GRADIENT_LIBRARY]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}
  if(p[MAIN_COLORS_ENABLED]){p[MAIN_COLORS_ENABLED]->u.bd.value=0;p[MAIN_COLORS_ENABLED]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}
  {std::lock_guard<std::mutex>lock(customCharsMutex);customPaletteByEffect.erase(in_data->effect_ref);customTextOrderByEffect[in_data->effect_ref]=false;}
  return;
 }
 dragon_ui::DisableMainPalette(in_data,p);
 if(p[MAIN_COLORS_ENABLED]){p[MAIN_COLORS_ENABLED]->u.bd.value=0;p[MAIN_COLORS_ENABLED]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}
 if(p[SOURCE_CODE]){p[SOURCE_CODE]->u.bd.value=0;p[SOURCE_CODE]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}
 if(p[RANDOM_GRADIENT]){p[RANDOM_GRADIENT]->u.bd.value=0;p[RANDOM_GRADIENT]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}
 if(p[GRADIENT_LIBRARY]){p[GRADIENT_LIBRARY]->u.pd.value=1;p[GRADIENT_LIBRARY]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}
 dragon_ui::SetLibraryGroup(-1);
 auto m=parsePreset(presetObject(names[presetIndex-2]));if(m.empty())return;{std::lock_guard<std::mutex>lock(customCharsMutex);auto ci=m.find("customPalette");if(ci!=m.end())customPaletteByEffect[in_data->effect_ref]=ci->second;else customPaletteByEffect.erase(in_data->effect_ref);}resetEngineDefaults(p,1);{std::lock_guard<std::mutex>lock(customCharsMutex);customTextOrderByEffect[in_data->effect_ref]=false;}
 auto mark=[&](int id){if(p[id])p[id]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;};
 auto setN=[&](const char*k,int id){auto i=m.find(k);if(i!=m.end()&&p[id]){p[id]->u.fs_d.value=std::atof(i->second.c_str());mark(id);}};
 auto setB=[&](const char*k,int id){auto i=m.find(k);if(i!=m.end()&&p[id]){p[id]->u.bd.value=i->second=="true";mark(id);}};
 auto setS=[&](const char*k,int id,const std::vector<std::string>&v){auto i=m.find(k);if(i==m.end()||!p[id])return;auto q=std::find(v.begin(),v.end(),i->second);if(q!=v.end()){p[id]->u.pd.value=int(q-v.begin())+1;mark(id);}};
 setS("engine",ENG,{"ascii","dither","shapes","pixel","mosaic"});const bool mosaicOnly=m["engine"]=="mosaic";const bool asciiPreset=m["engine"]=="ascii"||(m["mosaic"]=="true"&&m.count("charset")&&m.count("font"));if(p[ASCII_ON]){p[ASCII_ON]->u.bd.value=asciiPreset;mark(ASCII_ON);}if(p[DITHER_ON]){p[DITHER_ON]->u.bd.value=m["engine"]=="dither";mark(DITHER_ON);}if(p[SHAPES_ON]){p[SHAPES_ON]->u.bd.value=m["engine"]=="shapes";mark(SHAPES_ON);}if(p[PIXEL_ON]){p[PIXEL_ON]->u.bd.value=m["engine"]=="pixel";mark(PIXEL_ON);}if(p[MOSAIC_ON]){p[MOSAIC_ON]->u.bd.value=mosaicOnly||m["mosaic"]=="true";mark(MOSAIC_ON);}
 setS("charset",CHARSET,{"custom","standard","dense","blocks","fraktur","caps","binary","hex","symbols","slashes","alien","circuits1","circuits2","typewriter"});
 setS("fit",FIT,{"fill","grid"});setS("detail",DETAIL,{"simple","pixel","full"});
 setS(m["engine"]=="shapes"&&m.count("shapeDither")?"shapeDither":"dither",m["engine"]=="shapes"?SHAPE_DITHER:DITHER,{"none","bayer2","bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"});
 setS("algo",ALGO,{"bayer2","bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"});
 setS("palette",CPAL,{"mono","grey4","grey8","gameboy","cga0","cga1","pico8","rgb3","sepia","riso","cyber","monitorGlow","gameBoyDMG","oil6","retrotronic","gothicBit","curiosities","cgaPalette1","cgaPalette1Bright","cgaPalette0Bright","custom"});
 setS("chroma",CHROMA,{"luma","nearest"});setS("shape",SHAPE,{"dot","square","diamond","cross","ring","lineH","lineV","lineD","braille"});
 if(p[CMODE]){p[CMODE]->u.pd.value=(m["colorMode"]=="palette")?2:1;mark(CMODE);}if(p[SOURCE_CODE]&&presetIndex>=30&&m["colorMode"]=="source"){p[SOURCE_CODE]->u.bd.value=1;mark(SOURCE_CODE);}setS("bg",BGMODE,{"none","color"});
 setS("dispType",DISP,{"none","noise","wave","glitch"});setS("outline",OUTLINE,{"none","dark","color"});
 setS("dropColor",DROP,{"none","lightest","darkest"});setS("pxAlgo",PXALGO,{"none","bayer2","bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"});
 setS("aberrationBlend",ABBLEND,{"screen","multiply","normal"});setS("bloomBlend",BLEND,{"screen","lighten","normal"});
 {auto i=m.find("pxPalette");if(i!=m.end()&&p[PXPAL]){if(i->second=="auto")p[PXPAL]->u.pd.value=1;else{static const std::vector<std::string>v={"mono","grey4","grey8","gameboy","cga0","cga1","pico8","rgb3","sepia","riso","cyber","monitorGlow","gameBoyDMG","oil6","retrotronic","gothicBit","curiosities","cgaPalette1","cgaPalette1Bright","cgaPalette0Bright"};auto q=std::find(v.begin(),v.end(),i->second);if(q!=v.end())p[PXPAL]->u.pd.value=int(q-v.begin())+2;}mark(PXPAL);}}
 const std::pair<const char*,int>nums[]={{"brightness",BRIGHT},{"contrast",CONTRAST},{"gamma",GAMMA},{"emptyBelow",EMPTY},{"alphaCut",ALPHACUT},{"aspect",ASPECT},{"glyphScale",GLYPHSCALE},{"depth",DEPTH},{"offset",OFFSET},{"jitter",JITTER},{"glitch",GLITCH},{"pixel",PIXEL},{"threshold",THRESH},{"strength",STR},{"minSize",MINSZ},{"maxSize",MAXSZ},{"stroke",STROKE},{"levels",LEVELS},{"shapeCell",SHAPECELL},{"shapeDitherStrength",SHAPE_DAMT},{"grain",GRAIN},{"dispAmount",DISPAMT},{"dispScale",DISPSCALE},{"mosaicCell",MOSAIC_CELL},{"mosaicTone",MOSAIC_TONE},{"aberration",ABER},{"aberrationOpacity",ABEROP},{"bloomRadius",BLOOMRAD},{"bloomIntensity",BLOOMINT},{"pxSize",PXSIZE},{"colors",COLORS},{"cleanup",CLEAN},{"seed",SEED},{"pixelRes",PIXELRES}};
 for(auto&x:nums)setN(x.first,x.second);
 setN("cell",m["engine"]=="shapes"?SHAPECELL:CELL);if(m["mosaic"]=="true"){setN("cell",MOSAIC_CELL);setN("mosaicCell",MOSAIC_CELL);setN("mosaicTone",MOSAIC_TONE);setN("ditherStrength",MOSAIC_TONE);setN("mosaicGap",MOSAIC_GAP);setB("autoSort",MOSAIC_SORT);setB("mosaicGrid",MOSAIC_GRID);auto gi=m.find("mosaicGridColor");if(gi!=m.end()&&p[MOSAIC_GRID_COLOR]){BYTE rr=0,gg=0,bb=0;if(color(gi->second,rr,gg,bb)){p[MOSAIC_GRID_COLOR]->u.cd.value.red=rr;p[MOSAIC_GRID_COLOR]->u.cd.value.green=gg;p[MOSAIC_GRID_COLOR]->u.cd.value.blue=bb;mark(MOSAIC_GRID_COLOR);}}}setN("ditherStrength",m["engine"]=="shapes"?SHAPE_DAMT:DAMT);
 setB("gradientBlendIn",MAP_BLEND_IN);setN("mosaicStrength",MOSAIC_STRENGTH);setN("gradientBlendOriginal",MAP_BLEND_ORIGINAL);setB("invert",INVERT);setB("autoSort",AUTOSORT);setB("bloom",BLOOM);setB("reverseOrder",REVERSE_ORDER);if(p[RANDOM_SHUFFLE]){p[RANDOM_SHUFFLE]->u.bd.value=asciiPreset;mark(RANDOM_SHUFFLE);}setN("animationSpeed",ANIM_SPEED);
 auto setColor=[&](const char*k,int id){auto i=m.find(k);if(i==m.end()||!p[id])return;BYTE r=0,g=0,b=0;if(color(i->second,r,g,b)){p[id]->u.cd.value.red=r;p[id]->u.cd.value.green=g;p[id]->u.cd.value.blue=b;mark(id);}};
 setColor("fg",FG);setColor("bgColor",BGCOLOR);setColor("outlineColor",OUTCOLOR);
 {auto i=m.find("font");if(i!=m.end()&&p[FONT]){std::string f=i->second;int idx=0;static const char*files[]={"A Massir Ballpoint.ttf","A Naskh Tahrir.ttf","Arabic_Childhood_Regular.ttf","Maqroo_Arabick_Regular.ttf","Methlama_Typeface_Black.otf","Milan_Titles_Black.otf","Rooyin_Free_Bold.ttf","Sponge_Arabic_Regular.otf","Tajarib_Typeface_Black.otf","Takeaway_Regular.ttf","Ummi_Regular_Italic.ttf","ZIAN_Black.ttf","a-arslan-wessam-a.ttf","a-arslan-wessam-b.ttf","a-bad-khat.ttf","afsaneh-font.ttf","afsaneh.ttf","alfont_com_Guesswhat-Exceptional.otf","b-shekari.ttf","digi-hilan.ttf","k-kamran.ttf","ka-hand-naskh-mob-v2.ttf","ka-hand-naskh-v2.ttf","nasma.ttf","1942.ttf","Flame on Black.ttf","Flame on!.ttf","La Machine Company.ttf","Manga Style.ttf","Minecraft.ttf","ZAMRUDS.ttf","Zenzai Itacha.ttf","Zenzai Itache.ttf","matrix code nfi.ttf","AstroScript-Bold.ttf","AstroScript.ttf","Cryptic-Zodiac.ttf","MonsterMasher.ttf","Mxnster-Regular.ttf","Old_Skull_Hellron.ttf","PWNewArrows.ttf","Widget-Italic.ttf","Zenzai Itachi.ttf","fam-code.ttf","hallheroes.ttf"};std::string base=f.substr(f.find_last_of("/\\")+1);size_t scheme=base.find_last_of(':');if(scheme!=std::string::npos)base=base.substr(scheme+1);if(_stricmp(base.c_str(),"UnifrakturMaguntia.ttf")==0)base="Old_Skull_Hellron.ttf";else if(_stricmp(base.c_str(),"Silkscreen-Regular.ttf")==0||_stricmp(base.c_str(),"PressStart2P-Regular.ttf")==0)base="Old_Skull_Hellron.ttf";else if(_stricmp(base.c_str(),"VT323-Regular.ttf")==0||_stricmp(base.c_str(),"consola.ttf")==0||_stricmp(base.c_str(),"consolab.ttf")==0)base="matrix code nfi.ttf";for(int k=0;k<45;k++)if(_stricmp(base.c_str(),files[k])==0){idx=k+1;break;}if(idx>0){if(idx<=24){p[FONT_CATEGORY]->u.pd.value=1;p[FONT]->u.pd.value=idx;mark(FONT_CATEGORY);mark(FONT);}else if(idx<=34){p[FONT_CATEGORY]->u.pd.value=2;p[EN_FONT]->u.pd.value=idx-24;mark(FONT_CATEGORY);mark(EN_FONT);}else{p[FONT_CATEGORY]->u.pd.value=3;p[SYMBOL_FONT]->u.pd.value=idx-34;mark(FONT_CATEGORY);mark(SYMBOL_FONT);}}}}

 {auto i=m.find("customChars");if(i!=m.end()){std::lock_guard<std::mutex>lock(customCharsMutex);customCharsByEffect[in_data->effect_ref]=utf8Wide(i->second);customTextOrderByEffect[in_data->effect_ref]=false;}}
 if(p[PRESET]){p[PRESET]->u.pd.value=presetIndex;p[PRESET]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}
}

static double rollRandom(std::mt19937&g){return std::generate_canonical<double,32>(g);}
static double rollRnd(std::mt19937&g,double a,double b,double step=0){double v=a+rollRandom(g)*(b-a);return step?std::round(v/step)*step:v;}
static bool rollChance(std::mt19937&g,double p){return rollRandom(g)<p;}
static std::string rollPick(std::mt19937&g,const std::vector<std::string>&v){return v.empty()?std::string():v[std::min(v.size()-1,size_t(rollRandom(g)*v.size()))];}
static double rollLum(const std::string&h){BYTE r=0,g=0,b=0;if(!color(h,r,g,b))return 0.5;return(.2126*r+.7152*g+.0722*b)/255.;}
struct RollChoice{dragon::Settings s;int font=40;bool randomGradient=false;};
static std::vector<std::string> rollPalette(const std::string&name){
 static const std::map<std::string,std::vector<std::string>>p={
 {"grey4",{"#000000","#555555","#aaaaaa","#ffffff"}},{"grey8",{"#000000","#242424","#494949","#6d6d6d","#929292","#b6b6b6","#dbdbdb","#ffffff"}},
 {"gameboy",{"#0f380f","#306230","#8bac0f","#9bbc0f"}},{"cga0",{"#000000","#00aa00","#aa0000","#aa5500"}},{"cga1",{"#000000","#00aaaa","#aa00aa","#aaaaaa"}},
 {"pico8",{"#000000","#1d2b53","#7e2553","#008751","#ab5236","#5f574f","#c2c3c7","#fff1e8","#ff004d","#ffa300","#ffec27","#00e436","#29adff","#83769c","#ff77a8","#ffccaa"}},
 {"rgb3",{"#000000","#ff0000","#00ff00","#0000ff","#ffff00","#00ffff","#ff00ff","#ffffff"}},{"sepia",{"#2b1d0e","#6b4f2a","#b08d57","#e8d5b0"}},
 {"riso",{"#1a1a1a","#0078bf","#ff48b0","#ffe800","#f2efe6"}},{"cyber",{"#0d0221","#261447","#ff3864","#2de2e6","#f6019d","#ffffff"}},
 {"monitorGlow",{"#222323","#f0f6f0"}},{"gameBoyDMG",{"#0f380f","#306230","#8bac0f","#9bbc0f"}},
 {"oil6",{"#272744","#494d7e","#8b6d9c","#c69fa5","#f2d3ab","#fbf5ef"}},{"retrotronic",{"#392b35","#bb474f","#486b7f","#7a9c96","#d1bfb0"}},
 {"gothicBit",{"#0e0e12","#1a1a24","#333346","#535373","#8080a4","#a6a6bf","#c1c1d2","#e6e6ec"}},
 {"curiosities",{"#46425e","#15788c","#ff6973","#00b9be","#ffb0a3","#ffeecc"}},{"cgaPalette1",{"#000000","#aa00aa","#00aaaa","#aaaaaa"}},
 {"cgaPalette1Bright",{"#000000","#ff55ff","#55ffff","#ffffff"}},{"cgaPalette0Bright",{"#000000","#ff5555","#55ff55","#ffff55"}}
 };
 auto i=p.find(name);return i==p.end()?std::vector<std::string>{}:i->second;
}
static RollChoice rollSettings(std::mt19937&g,double W,double sourceLuma,bool hasSource,
 double keepBloom,double keepBloomRadius,double keepBloomIntensity,const std::string&keepBloomBlend){
 RollChoice c;auto&s=c.s;s.bloom=keepBloom!=0;s.bloomRadius=keepBloomRadius;s.bloomIntensity=keepBloomIntensity;s.bloomBlend=keepBloomBlend;
 s.seed=int(std::floor(rollRnd(g,1,2147483000)));s.randomShuffle=rollRnd(g,0,.45,.05);s.randomSpeed=rollRnd(g,1,20,1);c.randomGradient=rollChance(g,.28);
 s.engine=rollPick(g,{"ascii","ascii","ascii","ascii","pixel","pixel","dither","dither","shapes","shapes"});const std::string primaryEngine=s.engine;s.useEngineStack=true;s.asciiEnabled=primaryEngine=="ascii"||rollChance(g,.42);s.ditherEnabled=primaryEngine=="dither"||rollChance(g,.38);s.shapesEnabled=primaryEngine=="shapes"||rollChance(g,.24);s.pixelEnabled=primaryEngine=="pixel"||rollChance(g,.48);s.mosaicEnabled=s.asciiEnabled&&rollChance(g,.34);if(s.asciiEnabled)s.engine="ascii";
 bool dark=hasSource?sourceLuma<.5:rollChance(g,.5);s.invert=rollChance(g,.85)?dark:!dark;
 std::string look=rollPick(g,{"dark","dark","paper","paper","colour"});
 s.bg=look=="dark"?"color":(rollChance(g,.5)?"color":"none");
 s.bgColor=look=="dark"?rollPick(g,{"#07050b","#000000","#0d0221","#020a04","#0a0500","#110c17"}):rollPick(g,{"#ffffff","#f2efe6","#ece2cb","#e8e4f0"});
 double ground=s.bg=="color"?rollLum(s.bgColor):1.0;bool onDark=ground<.5;
 s.fg=onDark?rollPick(g,{"#ff2a45","#39ff6a","#ffb000","#2fbfc5","#d9d0ff","#ffffff","#ff77a8","#b14dff"}):rollPick(g,{"#111111","#b8142f","#1d2b53","#2b1d0e","#0d0221","#3a0ca3"});
 s.colorMode=look=="colour"?"source":rollPick(g,{"original","original","source"});
 static const std::vector<std::string>palNames={"grey4","grey8","gameboy","cga0","cga1","pico8","rgb3","sepia","riso","cyber","monitorGlow","gameBoyDMG","oil6","retrotronic","gothicBit","curiosities","cgaPalette1","cgaPalette1Bright","cgaPalette0Bright"};
 for(int tries=0;tries<12;tries++){std::string pn=rollPick(g,palNames);auto cols=rollPalette(pn);std::vector<std::string>kept;for(auto&x:cols)if(std::abs(rollLum(x)-ground)>.22)kept.push_back(x);if(kept.size()<2)continue;s.palette=pn;break;}
 s.contrast=rollRnd(g,1,1.45,.05);s.gamma=rollRnd(g,.85,1.2,.05);s.brightness=rollRnd(g,-.05,.05,.01);s.emptyBelow=rollRnd(g,.03,.12,.01);
 double cellPt=0;
 if(s.engine=="ascii"){
  s.charset=rollPick(g,{"fraktur","fraktur","caps","standard","standard","dense","blocks","binary","hex","symbols","slashes","alien","circuits1","circuits2","typewriter"});if(rollChance(g,.16)){s.charset="custom";s.customChars=rollPick(g,{"MIDNIGHT SIGNAL","GOLDEN STATIC","NEON DREAMS","NO SIGNAL","AFTER HOURS","DIGITAL ECHO","VOID RUNNER","SYSTEM ERROR","ARCADE GHOST","LOST IN TIME"});}
  {std::uniform_int_distribution<int>fontPick(1,45);c.font=fontPick(g);}
  s.fit=rollChance(g,.75)?"fill":"grid";s.detail=rollChance(g,.75)?"simple":"pixel";s.pixelRes=int(std::round(rollRnd(g,5,8)));
  s.aspect=rollRnd(g,.6,.9,.05);s.cell=std::max(1.0,std::min(40.0,std::round(W/rollRnd(g,55,110)/s.aspect*4)/4));
  s.depth=rollRnd(g,.9,1.3,.05);s.glyphScale=rollRnd(g,.9,1.05,.01);
  s.dither=rollPick(g,{"none","bayer4","bayer8","halftone","blue","floyd","atkinson"});s.ditherStrength=rollRnd(g,.5,1,.05);
  s.jitter=rollChance(g,.15)?rollRnd(g,.03,.1,.01):0;s.glitch=0;cellPt=s.cell*s.aspect;
 }else if(s.engine=="dither"){
  s.pixel=std::max(.25,std::min(30.0,std::round(W/rollRnd(g,90,200)*4)/4));s.algo=rollPick(g,{"bayer2","bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"});
  s.chroma=rollChance(g,.6)?"luma":"nearest";s.strength=rollRnd(g,.7,1.1,.05);s.threshold=rollRnd(g,-.08,.08,.01);s.dropColor=s.bg=="none"?"lightest":"none";cellPt=s.pixel*3;
 }else if(s.engine=="pixel"){
  s.pxSize=std::max(2.0,std::min(40.0,std::round(W/rollRnd(g,32,80)*2)/2));s.pxPalette=rollChance(g,.6)?"auto":s.palette;s.colors=int(std::round(rollRnd(g,5,14)));
  s.pxAlgo=rollChance(g,.65)?"none":rollPick(g,{"bayer2","bayer4","floyd","atkinson"});s.strength=rollRnd(g,.5,.9,.05);s.cleanup=int(std::round(rollRnd(g,1,2)));s.outline=rollChance(g,.3)?"dark":"none";s.dropColor=s.bg=="none"&&rollChance(g,.5)?"lightest":"none";cellPt=s.pxSize;
 }else{
  s.shape=rollPick(g,{"dot","dot","square","diamond","cross","ring","lineH","lineV","lineD","braille"});
  s.cell=std::max(1.0,std::min(40.0,std::round(W/rollRnd(g,45,100)*4)/4));s.minSize=rollRnd(g,0,.2,.05);s.maxSize=rollRnd(g,.85,1.2,.05);s.stroke=rollRnd(g,.15,.3,.01);
  s.levels=rollChance(g,.4)?int(std::round(rollRnd(g,3,6))):0;s.dither=rollPick(g,{"bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"});s.ditherStrength=rollRnd(g,.6,1,.05);
  cellPt=s.cell;
 }
 s.asciiCell=s.cell;s.shapeCell=s.cell;s.asciiDitherStrength=s.ditherStrength;s.shapeDitherStrength=s.ditherStrength;
 if(s.ditherEnabled){s.pixel=std::max(.5,std::min(24.0,std::round(W/rollRnd(g,85,190)*4)/4));s.algo=rollPick(g,{"bayer2","bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"});s.strength=rollRnd(g,.55,1.25,.05);s.threshold=rollRnd(g,-.12,.12,.01);}
 if(s.pixelEnabled){s.pxSize=std::max(2.0,std::min(42.0,std::round(W/rollRnd(g,30,90)*2)/2));s.pxPalette=rollChance(g,.55)?"auto":s.palette;s.colors=int(std::round(rollRnd(g,4,18)));s.pxAlgo=rollChance(g,.55)?"none":rollPick(g,{"bayer2","bayer4","bayer8","floyd","atkinson","stucki"});s.cleanup=int(std::round(rollRnd(g,0,3)));s.outline=rollChance(g,.32)?"dark":"none";}
 if(s.shapesEnabled){s.shape=rollPick(g,{"dot","square","diamond","cross","ring","lineH","lineV","lineD","braille"});s.shapeCell=std::max(1.0,std::min(45.0,std::round(W/rollRnd(g,40,110)*4)/4));s.minSize=rollRnd(g,0,.25,.05);s.maxSize=rollRnd(g,.7,1.35,.05);s.stroke=rollRnd(g,.08,.38,.01);s.levels=rollChance(g,.45)?int(std::round(rollRnd(g,3,8))):0;s.shapeDither=rollPick(g,{"bayer4","bayer8","halftone","radial","linesH","linesV","blue","floyd","atkinson","sierraLite"});s.shapeDitherStrength=rollRnd(g,.45,1.2,.05);}
 if(s.mosaicEnabled){s.mosaic=true;s.cell=std::max(18.0,std::min(150.0,std::round(rollRnd(g,28,125))));s.asciiCell=s.cell;s.asciiDitherStrength=rollRnd(g,.25,1.3,.05);s.mosaicGap=rollRnd(g,0,.12,.005);s.autoSort=rollChance(g,.72);s.mosaicGrid=rollChance(g,.82);s.mosaicGridColor=rollPick(g,{"#000000","#111111","#333333","#ffffff","#e9c27a"});}
 s.grain=rollChance(g,.25)?rollRnd(g,.04,.18,.01):0;
 std::string fx=rollPick(g,{"none","none","none","none","noise","wave","aberration"});
 if(fx=="noise"||fx=="wave"){s.dispType=fx;s.dispAmount=std::max(.5,std::min(80.0,std::round(cellPt*rollRnd(g,1,2.5)*2)/2));s.dispScale=std::max(4.0,std::min(300.0,std::round(cellPt*rollRnd(g,10,30))));}
 if(fx=="aberration"){s.aberration=std::max(.25,std::min(4.0,std::round(cellPt*rollRnd(g,.3,.7)*4)/4));s.aberrationOpacity=rollRnd(g,.6,.85,.05);}
 s.aberrationBlend=look=="dark"?"screen":"multiply";return c;
}
static std::wstring rollFontPath(int index){static const wchar_t*files[]={L"arabic/A Massir Ballpoint.ttf",L"arabic/A Naskh Tahrir.ttf",L"arabic/Arabic_Childhood_Regular.ttf",L"arabic/Maqroo_Arabick_Regular.ttf",L"arabic/Methlama_Typeface_Black.otf",L"arabic/Milan_Titles_Black.otf",L"arabic/Rooyin_Free_Bold.ttf",L"arabic/Sponge_Arabic_Regular.otf",L"arabic/Tajarib_Typeface_Black.otf",L"arabic/Takeaway_Regular.ttf",L"arabic/Ummi_Regular_Italic.ttf",L"arabic/ZIAN_Black.ttf",L"arabic/a-arslan-wessam-a.ttf",L"arabic/a-arslan-wessam-b.ttf",L"arabic/a-bad-khat.ttf",L"arabic/afsaneh-font.ttf",L"arabic/afsaneh.ttf",L"arabic/alfont_com_Guesswhat-Exceptional.otf",L"arabic/b-shekari.ttf",L"arabic/digi-hilan.ttf",L"arabic/k-kamran.ttf",L"arabic/ka-hand-naskh-mob-v2.ttf",L"arabic/ka-hand-naskh-v2.ttf",L"arabic/nasma.ttf",L"english/1942.ttf",L"english/Flame on Black.ttf",L"english/Flame on!.ttf",L"english/La Machine Company.ttf",L"english/Manga Style.ttf",L"english/Minecraft.ttf",L"english/ZAMRUDS.ttf",L"english/Zenzai Itacha.ttf",L"english/Zenzai Itache.ttf",L"english/matrix code nfi.ttf",L"weird/AstroScript-Bold.ttf",L"weird/AstroScript.ttf",L"weird/Cryptic-Zodiac.ttf",L"weird/MonsterMasher.ttf",L"weird/Mxnster-Regular.ttf",L"weird/Old_Skull_Hellron.ttf",L"weird/PWNewArrows.ttf",L"weird/Widget-Italic.ttf",L"weird/Zenzai Itachi.ttf",L"weird/fam-code.ttf",L"weird/hallheroes.ttf"};int i=std::max(1,std::min(45,index))-1;return pluginDir()+L"Fonts\\"+files[i];}
static std::wstring rollRamp(const std::string&cs,const std::string&custom=""){
 if(cs=="custom")return utf8Wide(custom);
 if(cs=="standard")return L" .:-=+*#%@";if(cs=="dense")return L" .'^\",:;Il!i><~+_-?][}{1)(|\\/tfjrxnuvczXYUJCLQ0OZmwqpdbkhao*#MW&8%B@$";
 if(cs=="blocks")return L" ░▒▓█";if(cs=="fraktur")return L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";if(cs=="caps")return L"ABCDEFGHIJKLMNOPQRSTUVWXYZ";
 if(cs=="binary")return L" 01";if(cs=="hex")return L" 0123456789ABCDEF";if(cs=="symbols")return L" ·:+×*#";return L" .-/\\|X#";
}
static bool rollMeasure(PF_ParamDef**p,const RollChoice&c,double&sourceLuma,dragon::Result&result){
 if(!p||!p[INPUT_LAYER]||!p[INPUT_LAYER]->u.ld.data)return false;auto*src=&p[INPUT_LAYER]->u.ld;int w=src->width,h=src->height;if(w<=0||h<=0)return false;
 dragon::Image im;im.width=w;im.height=h;im.pixels.resize(size_t(w)*h);double sum=0,n=0;
 for(int y=0;y<h;y++){auto*r=(PF_Pixel*)((char*)src->data+y*src->rowbytes);for(int x=0;x<w;x++){im.pixels[size_t(y)*w+x]={r[x].red,r[x].green,r[x].blue,r[x].alpha};if(((y*w+x)&15)==0&&r[x].alpha>25){double a=r[x].alpha/255.0;sum+=(.2126*r[x].red+.7152*r[x].green+.0722*r[x].blue)/255.*a;n+=a;}}}
 sourceLuma=n?sum/n:.5;std::vector<dragon::Glyph>glyphs;
 if(c.s.asciiEnabled){std::wstring font=rollFontPath(c.font);glyphs=dragon::shapeTextWindows(rollRamp(c.s.charset,c.s.customChars),font,c.s.cell*c.s.aspect,c.s.cell,c.s.glyphScale,c.s.fit,c.s.detail,c.s.pixelRes,true,true,c.s.charset=="custom");if(glyphs.empty())return false;}
 auto measureSettings=c.s;measureSettings.wholeTextLayout=c.s.charset=="custom";result=dragon::build(im,w,h,measureSettings,glyphs);return true;
}
static void setRollParams(PF_ParamDef**p,const RollChoice&c){
 auto&s=c.s;auto mark=[&](int id){if(p[id])p[id]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;};
 auto num=[&](int id,double v){if(p[id]){p[id]->u.fs_d.value=v;mark(id);}};
 auto popv=[&](int id,int v){if(p[id]){p[id]->u.pd.value=v;mark(id);}};
 auto check=[&](int id,bool v){if(p[id]){p[id]->u.bd.value=v;mark(id);}};
 auto col=[&](int id,const std::string&v){BYTE r=0,g=0,b=0;if(p[id]&&color(v,r,g,b)){p[id]->u.cd.value.red=r;p[id]->u.cd.value.green=g;p[id]->u.cd.value.blue=b;mark(id);}};
 auto indexOf=[](const std::string&v,const std::vector<std::string>&a){auto i=std::find(a.begin(),a.end(),v);return i==a.end()?1:int(i-a.begin())+1;};
 popv(ENG,indexOf(s.engine,{"ascii","dither","shapes","pixel","mosaic"}));check(ASCII_ON,s.asciiEnabled);check(DITHER_ON,s.ditherEnabled);check(SHAPES_ON,s.shapesEnabled);check(PIXEL_ON,s.pixelEnabled);check(MOSAIC_ON,s.mosaicEnabled);popv(CHARSET,indexOf(s.charset,{"custom","standard","dense","blocks","fraktur","caps","binary","hex","symbols","slashes","alien","circuits1","circuits2","typewriter"}));
 if(c.font<=24){popv(FONT_CATEGORY,1);popv(FONT,c.font);}else if(c.font<=34){popv(FONT_CATEGORY,2);popv(EN_FONT,c.font-24);}else{popv(FONT_CATEGORY,3);popv(SYMBOL_FONT,c.font-34);}popv(FIT,indexOf(s.fit,{"fill","grid"}));popv(DETAIL,indexOf(s.detail,{"simple","pixel","full"}));popv(DITHER,indexOf(s.asciiDither.empty()?s.dither:s.asciiDither,{"none","bayer2","bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"}));popv(SHAPE_DITHER,indexOf(s.shapeDither.empty()?s.dither:s.shapeDither,{"none","bayer2","bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"}));
 popv(ALGO,indexOf(s.algo,{"bayer2","bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"}));
 popv(CPAL,indexOf(s.palette,{"mono","grey4","grey8","gameboy","cga0","cga1","pico8","rgb3","sepia","riso","cyber","monitorGlow","gameBoyDMG","oil6","retrotronic","gothicBit","curiosities","cgaPalette1","cgaPalette1Bright","cgaPalette0Bright"}));popv(PAL,1);popv(CHROMA,indexOf(s.chroma,{"luma","nearest"}));
 popv(SHAPE,indexOf(s.shape,{"dot","square","diamond","cross","ring","lineH","lineV","lineD","braille"}));popv(CMODE,1);check(SOURCE_CODE,s.colorMode=="source");check(RANDOM_GRADIENT,false);popv(BGMODE,indexOf(s.bg,{"none","color"}));
 popv(DISP,indexOf(s.dispType,{"none","noise","wave","glitch"}));popv(OUTLINE,indexOf(s.outline,{"none","dark","color"}));popv(DROP,indexOf(s.dropColor,{"none","lightest","darkest"}));
 popv(PXPAL,s.pxPalette=="auto"?1:indexOf(s.pxPalette,{"mono","grey4","grey8","gameboy","cga0","cga1","pico8","rgb3","sepia","riso","cyber","monitorGlow","gameBoyDMG","oil6","retrotronic","gothicBit","curiosities","cgaPalette1","cgaPalette1Bright","cgaPalette0Bright"})+1);
 popv(PXALGO,indexOf(s.pxAlgo,{"none","bayer2","bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"}));
 popv(ABBLEND,indexOf(s.aberrationBlend,{"screen","multiply","normal"}));popv(BLEND,indexOf(s.bloomBlend,{"screen","lighten","normal"}));popv(TEXT_MODE,s.charset=="custom"?2:1);
 const std::pair<int,double>nums[]={{ASPECT,s.aspect},{GLYPHSCALE,s.glyphScale},{OFFSET,s.offset},{PIXELRES,double(s.pixelRes)},{JITTER,s.jitter},{GLITCH,s.glitch},{DEPTH,s.depth},{PIXEL,s.pixel},{THRESH,s.threshold},{STR,s.strength},{MINSZ,s.minSize},{MAXSZ,s.maxSize},{STROKE,s.stroke},{LEVELS,s.levels},{BRIGHT,s.brightness},{CONTRAST,s.contrast},{GAMMA,s.gamma},{EMPTY,s.emptyBelow},{ALPHACUT,s.alphaCut},{SEED,double(s.seed)},{GRAIN,s.grain},{DISPAMT,s.dispAmount},{DISPSCALE,s.dispScale},{ABER,s.aberration},{ABEROP,s.aberrationOpacity},{PXSIZE,s.pxSize},{COLORS,s.colors},{CLEAN,s.cleanup}};
 for(auto&x:nums)num(x.first,x.second);
 num(CELL,s.asciiCell>0?s.asciiCell:s.cell);num(SHAPECELL,s.shapeCell>0?s.shapeCell:s.cell);num(DAMT,s.asciiDitherStrength>=0?s.asciiDitherStrength:s.ditherStrength);num(SHAPE_DAMT,s.shapeDitherStrength>=0?s.shapeDitherStrength:s.ditherStrength);num(MOSAIC_CELL,s.cell);num(MOSAIC_TONE,s.asciiDitherStrength>=0?s.asciiDitherStrength:s.ditherStrength);num(MOSAIC_GAP,s.mosaicGap);num(MOSAIC_STRENGTH,s.mosaicStrength);num(MAP_BLEND_ORIGINAL,s.gradientBlendOriginal);check(MAP_BLEND_IN,s.gradientBlendIn);check(MOSAIC_SORT,s.autoSort);check(MOSAIC_GRID,s.mosaicGrid);col(MOSAIC_GRID_COLOR,s.mosaicGridColor);check(RANDOM_SHUFFLE,s.randomShuffle>0.001);num(ANIM_SPEED,s.randomSpeed);
 check(INVERT,s.invert);check(AUTOSORT,s.autoSort);check(BLOOM,s.bloom);num(BLOOMRAD,s.bloomRadius);num(BLOOMINT,s.bloomIntensity);
 col(FG,s.fg);col(BGCOLOR,s.bgColor);
 popv(PRESET,1);check(SOURCE_CODE,s.colorMode=="source");check(RANDOM_GRADIENT,c.randomGradient);check(GRADIENT_ENABLED,false);
}
static void randomizeNative(PF_InData*in_data,PF_OutData*out_data,PF_ParamDef**p){
 if(!p)return;static std::atomic<uint64_t>rollCounter{0};std::random_device rd;auto tick=uint64_t(std::chrono::high_resolution_clock::now().time_since_epoch().count());uint64_t seq=++rollCounter;std::seed_seq seed{rd(),rd(),rd(),uint32_t(tick),uint32_t(tick>>32),uint32_t(seq),uint32_t(seq>>32)};std::mt19937 rng(seed);
 double W=300,sourceLuma=.5;bool hasSource=p[INPUT_LAYER]&&p[INPUT_LAYER]->u.ld.data;
 if(hasSource){W=p[INPUT_LAYER]->u.ld.width;auto*src=&p[INPUT_LAYER]->u.ld;double sum=0,n=0;for(int y=0;y<src->height;y++){auto*r=(PF_Pixel*)((char*)src->data+y*src->rowbytes);for(int x=0;x<src->width;x++)if(((y*src->width+x)&15)==0&&r[x].alpha>25){double a=r[x].alpha/255.;sum+=(.2126*r[x].red+.7152*r[x].green+.0722*r[x].blue)/255.*a;n+=a;}}sourceLuma=n?sum/n:.5;}
 double bloom=ck(p,BLOOM)?1:0,bloomRadius=v(p,BLOOMRAD),bloomIntensity=v(p,BLOOMINT);std::string blend=pop(p,BLEND)==2?"lighten":pop(p,BLEND)==3?"normal":"screen";
 RollChoice best,prev;bool haveBest=false;
 for(int t=0;t<5;t++){RollChoice candidate=rollSettings(rng,W,sourceLuma,hasSource,bloom,bloomRadius,bloomIntensity,blend);if(!haveBest){best=candidate;haveBest=true;}
  if(!hasSource){best=candidate;break;}
  double lm=sourceLuma;dragon::Result r;if(!rollMeasure(p,candidate,lm,r)){best=candidate;break;}
  int cells=r.cols*r.rows;double k=double(r.count)/std::max(1,cells);bool perCell=candidate.s.asciiEnabled||candidate.s.shapesEnabled;bool wholeText=candidate.s.charset=="custom";
  if(r.points<1500000&&(wholeText?r.points>20:r.count>200)&&(!perCell||wholeText||(k>.12&&k<.92))){best=candidate;break;}
 }
 if(haveBest){{std::lock_guard<std::mutex>lock(customCharsMutex);if(best.s.charset=="custom"){customCharsByEffect[in_data->effect_ref]=utf8Wide(best.s.customChars);customTextOrderByEffect[in_data->effect_ref]=true;}else customTextOrderByEffect[in_data->effect_ref]=false;}dragon_ui::DisableMainPalette(in_data,p);setRollParams(p,best);if(p[MAIN_COLORS_ENABLED]){p[MAIN_COLORS_ENABLED]->u.bd.value=0;p[MAIN_COLORS_ENABLED]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}if(best.randomGradient)dragon_ui::RandomizeGradient(in_data,p);else{if(p[RANDOM_GRADIENT]){p[RANDOM_GRADIENT]->u.bd.value=0;p[RANDOM_GRADIENT]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}if(p[GRADIENT_ENABLED]){p[GRADIENT_ENABLED]->u.bd.value=0;p[GRADIENT_ENABLED]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}}out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;}
}

static void applyPreset(dragon::Settings&s,const std::string&name){auto m=parsePreset(presetObject(name));if(m.empty())return;auto st=[&](const char*k,std::string&v){auto i=m.find(k);if(i!=m.end())v=i->second;};auto nu=[&](const char*k,double&v){auto i=m.find(k);if(i!=m.end())v=std::atof(i->second.c_str());};auto bo=[&](const char*k,bool&v){auto i=m.find(k);if(i!=m.end())v=i->second=="true";};
 st("engine",s.engine);st("pxPalette",s.pxPalette);st("pxAlgo",s.pxAlgo);st("detail",s.detail);st("bloomMode",s.bloomMode);st("charset",s.charset);st("customChars",s.customChars);st("fit",s.fit);st("dither",s.dither);st("algo",s.algo);st("palette",s.palette);st("chroma",s.chroma);st("dropColor",s.dropColor);st("shape",s.shape);st("colorMode",s.colorMode);st("fg",s.fg);st("bg",s.bg);st("bgColor",s.bgColor);st("dispType",s.dispType);st("outline",s.outline);st("outlineColor",s.outlineColor);st("aberrationBlend",s.aberrationBlend);st("bloomBlend",s.bloomBlend);
 nu("brightness",s.brightness);nu("contrast",s.contrast);nu("gamma",s.gamma);nu("mosaicGap",s.mosaicGap);nu("emptyBelow",s.emptyBelow);nu("alphaCut",s.alphaCut);nu("cell",s.cell);nu("aspect",s.aspect);nu("glyphScale",s.glyphScale);nu("depth",s.depth);nu("offset",s.offset);nu("ditherStrength",s.ditherStrength);nu("jitter",s.jitter);nu("glitch",s.glitch);nu("pixel",s.pixel);nu("threshold",s.threshold);nu("strength",s.strength);nu("minSize",s.minSize);nu("maxSize",s.maxSize);nu("stroke",s.stroke);nu("levels",s.levels);nu("grain",s.grain);nu("dispAmount",s.dispAmount);nu("dispScale",s.dispScale);nu("mosaicCell",s.mosaicCell);nu("mosaicTone",s.mosaicTone);nu("aberration",s.aberration);nu("aberrationOpacity",s.aberrationOpacity);nu("bloomRadius",s.bloomRadius);nu("bloomIntensity",s.bloomIntensity);nu("pxSize",s.pxSize);nu("colors",s.colors);nu("cleanup",s.cleanup);{auto i=m.find("seed");if(i!=m.end())s.seed=std::atoi(i->second.c_str());}{auto i=m.find("pixelRes");if(i!=m.end())s.pixelRes=std::atoi(i->second.c_str());}
 bo("invert",s.invert);bo("autoSort",s.autoSort);bo("bloom",s.bloom);bo("mosaic",s.mosaic);s.mosaicEnabled=s.mosaic;s.asciiEnabled=s.engine=="ascii"||(s.mosaic&&m.count("charset")&&m.count("font"));
}

static PF_Err RenderCore(PF_InData*in_data,PF_OutData*,PF_ParamDef**p,PF_LayerDef*out){if(!p||!p[INPUT_LAYER]||!out||!out->data)return PF_Err_BAD_CALLBACK_PARAM;auto*src=&p[INPUT_LAYER]->u.ld;if(!src->data||src->width<=0||src->height<=0||out->width<=0||out->height<=0||src->rowbytes<0||out->rowbytes<0)return PF_Err_BAD_CALLBACK_PARAM;int w=std::min<int>(src->width,out->width),h=std::min<int>(src->height,out->height);if(w<=0||h<=0||size_t(src->rowbytes)<size_t(src->width)*sizeof(PF_Pixel)||size_t(out->rowbytes)<size_t(out->width)*sizeof(PF_Pixel))return PF_Err_BAD_CALLBACK_PARAM;auto copyInput=[&](){for(int y=0;y<h;y++){const char*sr=(const char*)src->data+y*src->rowbytes;char*dr=(char*)out->data+y*out->rowbytes;std::memmove(dr,sr,size_t(w)*sizeof(PF_Pixel));}};copyInput();constexpr size_t kMaxRenderPixels=16u*1024u*1024u;if(size_t(w)>kMaxRenderPixels/size_t(h))return PF_Err_NONE;try{dragon::Image im;im.width=w;im.height=h;im.pixels.resize(size_t(w)*h);for(int y=0;y<h;y++){auto*r=(PF_Pixel*)((char*)src->data+y*src->rowbytes);for(int x=0;x<w;x++)im.pixels[y*w+x]={r[x].red,r[x].green,r[x].blue,r[x].alpha};}
 dragon::Settings s;s.engine=pop(p,ENG)==1?"ascii":pop(p,ENG)==2?"dither":pop(p,ENG)==3?"shapes":pop(p,ENG)==4?"pixel":"mosaic";s.useEngineStack=true;s.asciiEnabled=ck(p,ASCII_ON);s.ditherEnabled=ck(p,DITHER_ON);s.shapesEnabled=ck(p,SHAPES_ON);s.pixelEnabled=ck(p,PIXEL_ON);s.mosaicEnabled=ck(p,MOSAIC_ON);s.mosaic=s.mosaicEnabled;s.mosaicCell=v(p,MOSAIC_CELL);s.mosaicTone=v(p,MOSAIC_TONE);static const char*cs[]={ "standard","dense","blocks","fraktur","caps","binary","hex","symbols","slashes","custom","alien","circuits1","circuits2","typewriter" };s.charset=pop(p,CHARSET)==1?"custom":cs[std::max(0,std::min(12,pop(p,CHARSET)-2))];s.cell=s.engine=="shapes"?v(p,SHAPECELL):v(p,CELL);s.mosaicGrid=ck(p,MOSAIC_GRID);s.mosaicGridColor=hex(p,MOSAIC_GRID_COLOR);s.mosaicGap=v(p,MOSAIC_GAP);s.mosaicStrength=v(p,MOSAIC_STRENGTH);s.asciiCell=v(p,CELL);s.shapeCell=v(p,SHAPECELL);s.asciiDither=dith(pop(p,DITHER));s.shapeDither=dith(pop(p,SHAPE_DITHER));s.asciiDitherStrength=v(p,DAMT);s.shapeDitherStrength=v(p,SHAPE_DAMT);s.aspect=v(p,ASPECT);s.depth=v(p,DEPTH);s.glyphScale=v(p,GLYPHSCALE);s.offset=v(p,OFFSET);s.pixelRes=(int)v(p,PIXELRES);s.autoSort=ck(p,AUTOSORT);if(s.mosaicEnabled){s.autoSort=ck(p,MOSAIC_SORT);}s.fit=pop(p,FIT)==2?"grid":"fill";s.detail=pop(p,DETAIL)==2?"pixel":pop(p,DETAIL)==3?"full":"simple";s.jitter=v(p,JITTER);s.glitch=v(p,GLITCH);s.dither=dith(pop(p,s.engine=="shapes"?SHAPE_DITHER:DITHER));s.ditherStrength=v(p,s.engine=="shapes"?SHAPE_DAMT:DAMT);s.pixel=v(p,PIXEL);s.algo=dith(pop(p,ALGO));s.palette=pop(p,CPAL)==21?"custom":pals(pop(p,CPAL));if(s.palette=="custom"){std::lock_guard<std::mutex>lock(customCharsMutex);auto ci=customPaletteByEffect.find(in_data->effect_ref);if(ci!=customPaletteByEffect.end())s.customPalette=ci->second;}if(s.mosaicEnabled&&s.palette=="custom")s.mosaicPalette=s.customPalette;s.chroma=pop(p,CHROMA)==2?"nearest":"luma";s.threshold=v(p,THRESH);s.strength=v(p,STR);
 static const char*sh[]={"dot","square","diamond","cross","ring","lineH","lineV","lineD","braille"};s.shape=sh[std::max(0,std::min(8,pop(p,SHAPE)-1))];s.minSize=v(p,MINSZ);s.maxSize=v(p,MAXSZ);s.stroke=v(p,STROKE);s.levels=v(p,LEVELS);s.colorMode=pop(p,CMODE)==2?"palette":"original";if(ck(p,SOURCE_CODE))s.colorMode="source";s.gradientTarget=pop(p,GRADIENT_TARGET)==2?"image":"ascii";static const char*mapChannels[]={"red","green","blue","alpha","lightness"};s.gradientChannel=mapChannels[std::max(0,std::min(4,pop(p,MAP_CHANNEL)-1))];s.gradientMode=pop(p,MAP_MODE)==2?"variable":pop(p,MAP_MODE)==3?"bezier":pop(p,MAP_MODE)==4?"bspline":"linear";s.gradientHardness=v(p,MAP_HARDNESS);s.gradientNonlinearity=v(p,MAP_NONLINEARITY);s.gradientClamp=ck(p,MAP_CLAMP);s.gradientSymmetry=ck(p,MAP_SYMMETRY);s.gradientOriginOffset=v(p,MAP_ORIGIN_OFFSET);s.gradientMirrorCycle=ck(p,MAP_MIRROR_CYCLE);s.gradientCycle=ck(p,MAP_CYCLE);s.gradientSymmetricalOffset=v(p,MAP_SYMMETRICAL_OFFSET);s.gradientOffset=v(p,MAP_OFFSET);s.gradientBlendOriginal=v(p,MAP_BLEND_ORIGINAL);s.gradientBlendAlpha=ck(p,MAP_BLEND_ALPHA);s.gradientBlendIn=ck(p,MAP_BLEND_IN);s.gradientOpacity=v(p,GRADIENT_OPACITY);s.fg=hex(p,FG);s.bg=pop(p,BGMODE)==2?"color":"none";s.bgColor=hex(p,BGCOLOR);const bool customSpell=(pop(p,PRESET)==1);const bool useGradient=customSpell&&(ck(p,GRADIENT_ENABLED)||ck(p,RANDOM_GRADIENT));const bool useMainColors=customSpell&&ck(p,MAIN_COLORS_ENABLED)&&pop(p,GRADIENT_LIBRARY)>1;std::string activeGradientPalette=dragon_ui::PaletteHex(in_data,p,useGradient||useMainColors);s.gradientPalette=!activeGradientPalette.empty();s.gradientDither=false;if(!s.asciiEnabled&&!s.ditherEnabled&&!s.shapesEnabled&&!s.pixelEnabled&&!s.mosaicEnabled&&s.gradientPalette){std::vector<std::string> gp;{std::istringstream ss(activeGradientPalette);std::string token;while(ss>>token)if(token.size()>=7&&token[0]==char(35))gp.push_back(token.substr(0,token.size()>=9?9:7));}if(gp.empty())gp.push_back("#ffffff");for(int y=0;y<h;y++){auto*sr=(PF_Pixel*)((char*)src->data+y*src->rowbytes);auto*dr=(PF_Pixel*)((char*)out->data+y*out->rowbytes);for(int x=0;x<w;x++){const PF_Pixel px=sr[x];double t=pop(p,MAP_CHANNEL)==1?px.red/255.0:pop(p,MAP_CHANNEL)==2?px.green/255.0:pop(p,MAP_CHANNEL)==3?px.blue/255.0:pop(p,MAP_CHANNEL)==4?px.alpha/255.0:(.2126*px.red+.7152*px.green+.0722*px.blue)/255.0;t=gradientMapPosition(t,p);if(t<0.0){dr[x]=px;continue;}size_t k=std::min(gp.size()-1,size_t(std::lround(t*double(gp.size()-1))));dr[x]=px;BYTE rr=px.red,gg=px.green,bb=px.blue;if(color(gp[k].substr(0,7),rr,gg,bb)){double a=gp[k].size()>=9?std::strtoul(gp[k].substr(7,2).c_str(),nullptr,16)/255.0:1.0;double originalMix=std::max(0.0,std::min(1.0,v(p,MAP_BLEND_ORIGINAL)/100.0));if(ck(p,MAP_BLEND_IN))originalMix=1.0-(1.0-originalMix)*.65;double gradientMix=std::max(0.0,std::min(1.0,v(p,GRADIENT_OPACITY)/100.0))*(ck(p,MAP_BLEND_ALPHA)?a:1.0)*(1.0-originalMix);dr[x].red=(BYTE)std::lround(rr*gradientMix+px.red*(1.0-gradientMix));dr[x].green=(BYTE)std::lround(gg*gradientMix+px.green*(1.0-gradientMix));dr[x].blue=(BYTE)std::lround(bb*gradientMix+px.blue*(1.0-gradientMix));dr[x].alpha=px.alpha;}}}return PF_Err_NONE;}
 s.reverseOrder=ck(p,REVERSE_ORDER);s.randomShuffle=ck(p,RANDOM_SHUFFLE)?0.25:0.0;s.edgeMode=0;s.edgeThreshold=.25;s.edgeStrokeWidth=1;s.randomSpeed=v(p,ANIM_SPEED);s.animationTime=double(in_data->current_time)/std::max(1.0,double(in_data->time_scale));s.brightness=v(p,BRIGHT);s.contrast=v(p,CONTRAST);s.gamma=v(p,GAMMA);s.emptyBelow=v(p,EMPTY);s.alphaCut=v(p,ALPHACUT);s.invert=ck(p,INVERT);s.seed=int(v(p,SEED))+int(std::floor(std::max(0.0,s.animationTime)*s.randomSpeed*12.0));s.grain=v(p,GRAIN);if(!s.asciiEnabled&&!s.ditherEnabled&&!s.shapesEnabled&&!s.pixelEnabled&&!s.mosaicEnabled&&!s.gradientPalette){copyInput();return PF_Err_NONE;}
 static const char*dp[]={"none","noise","wave","none"};s.dispType=dp[std::max(0,std::min(3,pop(p,DISP)-1))];s.dispAmount=v(p,DISPAMT);s.dispScale=v(p,DISPSCALE);s.aberration=v(p,ABER);s.aberrationOpacity=v(p,ABEROP);s.bloom=ck(p,BLOOM);s.bloomRadius=v(p,BLOOMRAD);s.bloomIntensity=v(p,BLOOMINT);
 s.pxSize=v(p,PXSIZE);s.pxPalette=pop(p,PXPAL)==1?"auto":pals(pop(p,PXPAL)-1);s.colors=v(p,COLORS);s.pxAlgo=dith(pop(p,PXALGO));s.cleanup=v(p,CLEAN);s.outline=pop(p,OUTLINE)==2?"dark":pop(p,OUTLINE)==3?"color":"none";s.outlineColor=hex(p,OUTCOLOR);s.dropColor=pop(p,DROP)==2?"lightest":pop(p,DROP)==3?"darkest":"none";s.aberrationBlend=pop(p,ABBLEND)==2?"multiply":pop(p,ABBLEND)==3?"normal":"screen";s.bloomBlend=pop(p,BLEND)==2?"lighten":pop(p,BLEND)==3?"normal":"screen";bool presetHasCustomChars=false;std::wstring presetFontOverride;if(pop(p,PRESET)>1){static const char*names[]={"Golden Grimoire","Pixel Crypt","Arcade Tomb","CRT Ghost","Blood Fraktur","Paper Fraktur","Green Terminal","Matrix Hex","VHS Blocks","Game Boy","Macintosh 1-bit","Synthwave","Riso Print","8-bit Hero","Game Boy Sprite","Pico Dungeon","Glitch Terminal","VHS Static","Newsprint","Braille Ghost","Crosshatch Crypt","Neon Rings","Engraving","Alien Signal","Crossword","Matrix 2","Motherboard","Mosaic","Thermal Blueprint","Moonlit Etching","Prism Mosaic"};const std::string&pn=std::string(names[std::max(0,std::min(30,pop(p,PRESET)-2))]);auto pm=parsePreset(presetObject(pn));presetHasCustomChars=pm.find("customChars")!=pm.end();auto fi=pm.find("font");if(fi!=pm.end()){std::string font=fi->second;size_t slash=font.find_last_of("/\\");if(slash!=std::string::npos)font=font.substr(slash+1);std::transform(font.begin(),font.end(),font.begin(),[](unsigned char c){return char(std::tolower(c));});if(font=="consola.ttf"&&pop(p,FONT_CATEGORY)==2&&pop(p,EN_FONT)==10)presetFontOverride=L"system:Consolas";else if(font=="consolab.ttf"&&pop(p,FONT_CATEGORY)==2&&pop(p,EN_FONT)==10)presetFontOverride=L"system:Consolas|bold";}auto pi=pm.find("palette"),ci=pm.find("customPalette");if(pi!=pm.end()&&pi->second=="custom"&&ci!=pm.end()){s.palette="custom";s.customPalette=ci->second;}/* Preserve each built-in spell's JavaScript colour mode; Studio gradients remain Custom-only. */auto mi=pm.find("colorMode");if(mi!=pm.end()&&(mi->second=="original"||mi->second=="source"||mi->second=="single"||mi->second=="palette"))s.colorMode=mi->second;auto mosaicIt=pm.find("mosaic");s.mosaic=mosaicIt!=pm.end()&&mosaicIt->second=="true";auto mosaicPaletteIt=pm.find("customPalette");if(s.mosaic&&mosaicPaletteIt!=pm.end())s.mosaicPalette=mosaicPaletteIt->second;}
 if(ck(p,SOURCE_CODE))s.colorMode="source";
 if(!activeGradientPalette.empty()){
  if(s.gradientTarget=="image"){
   std::vector<std::string> gradientStops;{std::istringstream stream(activeGradientPalette);std::string token;while(stream>>token)if(token.size()==7||token.size()==9)gradientStops.push_back(token);}
   if(!gradientStops.empty())for(auto&px:im.pixels){
    double mapValue=pop(p,MAP_CHANNEL)==1?px.r/255.0:pop(p,MAP_CHANNEL)==2?px.g/255.0:pop(p,MAP_CHANNEL)==3?px.b/255.0:pop(p,MAP_CHANNEL)==4?px.a/255.0:(.2126*px.r+.7152*px.g+.0722*px.b)/255.0;mapValue=gradientMapPosition(mapValue,p);if(mapValue<0.0)continue;
    const size_t index=std::min(gradientStops.size()-1,size_t(std::lround(mapValue*double(gradientStops.size()-1))));
    BYTE rr=0,gg=0,bb=0;if(color(gradientStops[index].substr(0,7),rr,gg,bb)){
     double alpha=1.0;if(gradientStops[index].size()==9)alpha=std::strtoul(gradientStops[index].substr(7,2).c_str(),nullptr,16)/255.0;
     double originalMix=std::max(0.0,std::min(1.0,v(p,MAP_BLEND_ORIGINAL)/100.0));if(ck(p,MAP_BLEND_IN))originalMix=1.0-(1.0-originalMix)*.65;double gradientMix=std::max(0.0,std::min(1.0,v(p,GRADIENT_OPACITY)/100.0))*(ck(p,MAP_BLEND_ALPHA)?alpha:1.0)*(1.0-originalMix);
     px.r=static_cast<uint8_t>(std::lround(rr*gradientMix+px.r*(1.0-gradientMix)));
     px.g=static_cast<uint8_t>(std::lround(gg*gradientMix+px.g*(1.0-gradientMix)));
     px.b=static_cast<uint8_t>(std::lround(bb*gradientMix+px.b*(1.0-gradientMix)));
    }
   }
   s.gradientPalette=false;
  }else{s.palette="custom";s.pxPalette="custom";s.customPalette=activeGradientPalette;s.colorMode="palette";}
 }
 std::vector<dragon::Glyph>glyphs;std::shared_ptr<const std::vector<dragon::Glyph>>glyphCacheEntry;if(s.asciiEnabled||s.mosaicEnabled){static const std::wstring ramps[]={L" .:-=+*#%@",L" .'^\",:;Il!i><~+_-?][}{1)(|\\/tfjrxnuvczXYUJCLQ0OZmwqpdbkhao*#MW&8%B@$",L" ░▒▓█",L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz",L"ABCDEFGHIJKLMNOPQRSTUVWXYZ",L" 01",L" 0123456789ABCDEF",L" ·:+×*#",L" .-/\\|X#",L" #%&(38:HJLPSUVXZ\\^`cefksx}",L")147:;=IJ]",L")14:EFIJNOde\\",L" ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.,:;!?@#$%&*+-=/()[]{}<>_"};static const wchar_t*arabicFontRel[]={L"arabic/A Massir Ballpoint.ttf",L"arabic/A Naskh Tahrir.ttf",L"arabic/Arabic_Childhood_Regular.ttf",L"arabic/Maqroo_Arabick_Regular.ttf",L"arabic/Methlama_Typeface_Black.otf",L"arabic/Milan_Titles_Black.otf",L"arabic/Rooyin_Free_Bold.ttf",L"arabic/Sponge_Arabic_Regular.otf",L"arabic/Tajarib_Typeface_Black.otf",L"arabic/Takeaway_Regular.ttf",L"arabic/Ummi_Regular_Italic.ttf",L"arabic/ZIAN_Black.ttf",L"arabic/a-arslan-wessam-a.ttf",L"arabic/a-arslan-wessam-b.ttf",L"arabic/a-bad-khat.ttf",L"arabic/afsaneh-font.ttf",L"arabic/afsaneh.ttf",L"arabic/alfont_com_Guesswhat-Exceptional.otf",L"arabic/b-shekari.ttf",L"arabic/digi-hilan.ttf",L"arabic/k-kamran.ttf",L"arabic/ka-hand-naskh-mob-v2.ttf",L"arabic/ka-hand-naskh-v2.ttf",L"arabic/nasma.ttf"};
static const wchar_t*englishFontRel[]={L"english/1942.ttf",L"english/Flame on Black.ttf",L"english/Flame on!.ttf",L"english/La Machine Company.ttf",L"english/Manga Style.ttf",L"english/Minecraft.ttf",L"english/ZAMRUDS.ttf",L"english/Zenzai Itacha.ttf",L"english/Zenzai Itache.ttf",L"english/matrix code nfi.ttf"};
static const wchar_t*symbolFontRel[]={L"weird/AstroScript-Bold.ttf",L"weird/AstroScript.ttf",L"weird/Cryptic-Zodiac.ttf",L"weird/MonsterMasher.ttf",L"weird/Mxnster-Regular.ttf",L"weird/Old_Skull_Hellron.ttf",L"weird/PWNewArrows.ttf",L"weird/Widget-Italic.ttf",L"weird/Zenzai Itachi.ttf",L"weird/fam-code.ttf",L"weird/hallheroes.ttf"};
HMODULE module=nullptr;GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&RenderCore),&module);wchar_t mod[MAX_PATH]={};GetModuleFileNameW(module,mod,MAX_PATH);std::wstring fontRoot=pluginDir()+L"Fonts\\";
int fontCategory=std::max(1,std::min(3,pop(p,FONT_CATEGORY))),fontIndex=0;const wchar_t*fontFile=nullptr;
if(fontCategory==1){fontIndex=std::max(1,std::min(24,pop(p,FONT)))-1;fontFile=arabicFontRel[fontIndex];}
else if(fontCategory==2){fontIndex=std::max(1,std::min(10,pop(p,EN_FONT)))-1;fontFile=englishFontRel[fontIndex];}
else{fontIndex=std::max(1,std::min(11,pop(p,SYMBOL_FONT)))-1;fontFile=symbolFontRel[fontIndex];}
std::wstring fp=presetFontOverride.empty()?fontRoot+fontFile:presetFontOverride;std::wstring ramp=s.charset=="custom"?utf8Wide(s.customChars):ramps[s.charset=="standard"?0:s.charset=="dense"?1:s.charset=="blocks"?2:s.charset=="fraktur"?3:s.charset=="caps"?4:s.charset=="binary"?5:s.charset=="hex"?6:s.charset=="symbols"?7:s.charset=="slashes"?8:s.charset=="alien"?9:s.charset=="circuits1"?10:s.charset=="circuits2"?11:s.charset=="typewriter"?12:8];if(s.charset=="custom"){std::lock_guard<std::mutex>lock(customCharsMutex);auto it=customCharsByEffect.find(in_data->effect_ref);if(it!=customCharsByEffect.end())ramp=it->second;else if(!presetHasCustomChars){std::wstring saved=loadSavedCustomChars();if(!saved.empty())ramp=saved;}}if(s.mosaicEnabled&&fontCategory==1)ramp=L" ابتثجحخدذرزسشصضطظعغفقكلمنهوي";bool preserveCustomTextOrder=false;{std::lock_guard<std::mutex>lock(customCharsMutex);auto it=customTextOrderByEffect.find(in_data->effect_ref);if(it!=customTextOrderByEffect.end())preserveCustomTextOrder=it->second;}bool wholeTextMode=pop(p,TEXT_MODE)==2;s.wholeTextLayout=wholeTextMode;bool sortRamp=s.autoSort&&(!preserveCustomTextOrder||s.mosaic)&&!wholeTextMode;std::wstring cacheKey=fp+L"\x1f"+ramp+L"|"+std::to_wstring(s.cell)+L"|"+std::to_wstring(s.aspect)+L"|"+std::to_wstring(s.glyphScale)+L"|"+std::to_wstring(s.pixelRes)+L"|"+std::to_wstring(sortRamp)+L"|"+std::to_wstring(pop(p,FIT))+L"|"+std::to_wstring(pop(p,DETAIL))+L"|"+std::to_wstring(pop(p,ARABIC_JOIN))+L"|"+std::to_wstring(pop(p,TEXT_MODE))+L"|"+std::to_wstring(wholeTextMode?w:0)+L"|"+std::to_wstring(wholeTextMode?h:0);{std::lock_guard<std::mutex>lock(glyphCacheMutex);auto it=glyphCache.find(cacheKey);if(it!=glyphCache.end())glyphCacheEntry=it->second;}if(!glyphCacheEntry){auto built=std::make_shared<std::vector<dragon::Glyph>>(dragon::shapeTextWindows(ramp,fp,wholeTextMode?double(w):s.cell*s.aspect,wholeTextMode?double(h):s.cell,s.glyphScale,s.fit,s.detail,s.pixelRes,sortRamp,pop(p,ARABIC_JOIN)==1,wholeTextMode));if(built->empty()&&fp!=L"system:Segoe UI")*built=dragon::shapeTextWindows(ramp,L"system:Segoe UI",wholeTextMode?double(w):s.cell*s.aspect,wholeTextMode?double(h):s.cell,s.glyphScale,s.fit,s.detail,s.pixelRes,s.autoSort,pop(p,ARABIC_JOIN)==1,wholeTextMode);if(built->empty()&&fp!=L"system:Arial")*built=dragon::shapeTextWindows(ramp,L"system:Arial",wholeTextMode?double(w):s.cell*s.aspect,wholeTextMode?double(h):s.cell,s.glyphScale,s.fit,s.detail,s.pixelRes,s.autoSort,pop(p,ARABIC_JOIN)==1,wholeTextMode);{std::lock_guard<std::mutex>lock(glyphCacheMutex);if(glyphCache.size()>=32)glyphCache.erase(glyphCache.begin());auto inserted=glyphCache.emplace(cacheKey,built);glyphCacheEntry=inserted.first->second;}}}
 auto res=dragon::build(im,w,h,s,glyphCacheEntry?*glyphCacheEntry:glyphs);initGdi();
 auto rasterPaths=[&]()->std::vector<unsigned char>{Gdiplus::Bitmap bm(w,h,PixelFormat32bppARGB);Gdiplus::Graphics g(&bm);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);g.Clear(Gdiplus::Color(0,0,0,0));BYTE r,gg,b;for(auto&l:res.layers){if(!color(l.color,r,gg,b))continue;Gdiplus::SolidBrush br(Gdiplus::Color(255,r,gg,b));for(auto&band:l.bands){Gdiplus::GraphicsPath gp(Gdiplus::FillModeWinding);pathSvg(band.d,gp);g.FillPath(&br,&gp);}}Gdiplus::Rect rc(0,0,w,h);Gdiplus::BitmapData bd{};if(bm.LockBits(&rc,Gdiplus::ImageLockModeRead,PixelFormat32bppARGB,&bd)!=Gdiplus::Ok)return {};std::vector<unsigned char>v(size_t(w)*h*4);for(int y=0;y<h;y++){const BYTE*row=bd.Stride>=0?static_cast<const BYTE*>(bd.Scan0)+size_t(y)*size_t(bd.Stride):static_cast<const BYTE*>(bd.Scan0)+size_t(h-1-y)*size_t(-bd.Stride);std::memcpy(v.data()+size_t(y)*w*4,row,size_t(w)*4);}bm.UnlockBits(&bd);return v;};
 bool onlyAscii=s.asciiEnabled&&!s.ditherEnabled&&!s.shapesEnabled&&!s.pixelEnabled&&!s.mosaicEnabled;bool crosswordPreset=pop(p,PRESET)==26;std::vector<unsigned char>art;if(crosswordPreset&&s.asciiEnabled){dragon::Settings asciiSettings=s;asciiSettings.useEngineStack=false;asciiSettings.engine="ascii";asciiSettings.cell=asciiSettings.asciiCell>0?asciiSettings.asciiCell:asciiSettings.cell;if(!asciiSettings.asciiDither.empty())asciiSettings.dither=asciiSettings.asciiDither;if(asciiSettings.asciiDitherStrength>=0)asciiSettings.ditherStrength=asciiSettings.asciiDitherStrength;auto asciiRes=dragon::build(im,w,h,asciiSettings,glyphCacheEntry?*glyphCacheEntry:glyphs);art=rasterAsciiCells(asciiRes,glyphCacheEntry?*glyphCacheEntry:glyphs,w,h,true);if(res.layers.size()>=asciiRes.layers.size())res.layers.erase(res.layers.begin(),res.layers.begin()+asciiRes.layers.size());auto otherArt=rasterPaths();if(otherArt.size()==art.size()){for(size_t i=0;i<art.size();i+=4){double sa=otherArt[i+3]/255.0,da=art[i+3]/255.0,oa=sa+da*(1.0-sa);if(oa<=0)continue;for(int c=0;c<3;c++)art[i+c]=(unsigned char)std::max(0.0,std::min(255.0,(otherArt[i+c]*sa+art[i+c]*da*(1.0-sa))/oa));art[i+3]=(unsigned char)std::round(oa*255.0);}}}else art=onlyAscii&&!s.wholeTextLayout?rasterAsciiCells(res,glyphCacheEntry?*glyphCacheEntry:glyphs,w,h,false):rasterPaths();if(art.size()!=size_t(w)*h*4)return PF_Err_INTERNAL_STRUCT_DAMAGED;
 std::vector<unsigned char>buf(size_t(w)*h*4,0);BYTE br=0,bg=0,bb=0;if(s.bg=="color"&&color(s.bgColor,br,bg,bb)){for(size_t i=0;i<buf.size();i+=4){buf[i]=bb;buf[i+1]=bg;buf[i+2]=br;buf[i+3]=255;}}
 auto over=[&](unsigned char*d,const unsigned char*src,double opacity){double sa=(src[3]/255.0)*std::max(0.0,std::min(1.0,opacity));if(sa<=0)return;double da=d[3]/255.0,oa=sa+da*(1.0-sa);if(oa<=0)return;for(int c=0;c<3;c++)d[c]=(unsigned char)std::max(0.0,std::min(255.0,(src[c]*sa+d[c]*da*(1.0-sa))/oa));d[3]=(unsigned char)std::round(oa*255.0);};
 std::vector<unsigned char>blur(buf.size(),0);
 auto boxBlurArt=[&](int rad){rad=std::max(1,std::min(90,rad));std::vector<unsigned char>src=art,tmp(src.size());for(int pass=0;pass<2;pass++){if(pass==0){for(int y=0;y<h;y++){unsigned sums[4]={0,0,0,0};int count=0;for(int k=0;k<=rad&&k<w;k++){size_t j=(size_t(y)*w+k)*4;for(int q=0;q<4;q++)sums[q]+=src[j+q];count++;}for(int x=0;x<w;x++){size_t j=(size_t(y)*w+x)*4;for(int q=0;q<4;q++)tmp[j+q]=(unsigned char)(sums[q]/std::max(1,count));int remove=x-rad;if(remove>=0){size_t z=(size_t(y)*w+remove)*4;for(int q=0;q<4;q++)sums[q]-=src[z+q];count--;}int add=x+rad+1;if(add<w){size_t z=(size_t(y)*w+add)*4;for(int q=0;q<4;q++)sums[q]+=src[z+q];count++;}}}}else{for(int x=0;x<w;x++){unsigned sums[4]={0,0,0,0};int count=0;for(int k=0;k<=rad&&k<h;k++){size_t j=(size_t(k)*w+x)*4;for(int q=0;q<4;q++)sums[q]+=src[j+q];count++;}for(int y=0;y<h;y++){size_t j=(size_t(y)*w+x)*4;for(int q=0;q<4;q++)tmp[j+q]=(unsigned char)(sums[q]/std::max(1,count));int remove=y-rad;if(remove>=0){size_t z=(size_t(remove)*w+x)*4;for(int q=0;q<4;q++)sums[q]-=src[z+q];count--;}int add=y+rad+1;if(add<h){size_t z=(size_t(add)*w+x)*4;for(int q=0;q<4;q++)sums[q]+=src[z+q];count++;}}}}src.swap(tmp);}return src;};
 if(s.bloom&&s.bloomIntensity>0){auto addBloomLayer=[&](int radius,double amount){auto layer=boxBlurArt(radius);for(double alpha=amount;alpha>0.001;alpha-=1.0){double opacity=std::min(1.0,alpha);for(size_t i=0;i<blur.size();i+=4)over(&blur[i],&layer[i],opacity);}};addBloomLayer(int(std::round(s.bloomRadius)),s.bloomIntensity);addBloomLayer(int(std::round(s.bloomRadius*3.0)),s.bloomIntensity*.6);}
 if(s.bloom&&s.bloomIntensity>0&&s.bloomBlend=="normal"){for(size_t i=0;i<buf.size();i+=4)over(&buf[i],&blur[i],1.0);}
 if(s.aberration>0){double opacity=std::max(0.0,std::min(1.0,s.aberrationOpacity));int d=std::max(1,int(std::round(s.aberration)));auto tint=[&](int shift,BYTE rr,BYTE gr,BYTE bl){for(int y=0;y<h;y++)for(int x=0;x<w;x++){int sx=x+shift;if(sx<0||sx>=w)continue;size_t si=(size_t(y)*w+sx)*4,di=(size_t(y)*w+x)*4;double a=(art[si+3]/255.0)*opacity;if(a<=0)continue;BYTE src[3]={bl,gr,rr};double da=buf[di+3]/255.0;for(int q=0;q<3;q++){double base=buf[di+q],blend=src[q];if(da>0){if(s.aberrationBlend=="screen")blend=255.0-(255.0-base)*(255.0-src[q])/255.0;else if(s.aberrationBlend=="multiply")blend=base*src[q]/255.0;}buf[di+q]=(unsigned char)std::max(0.0,std::min(255.0,base*(1.0-a)+blend*a));}buf[di+3]=(unsigned char)std::round((a+da*(1.0-a))*255.0);}};tint(d,0,255,255);tint(-d,255,0,51);}
 for(size_t i=0;i<buf.size();i+=4)over(&buf[i],&art[i],1.0);
 if(s.bloom&&s.bloomIntensity>0&&s.bloomBlend!="normal"){for(size_t i=0;i<buf.size();i+=4){double a=blur[i+3]/255.0;if(a<=0)continue;for(int q=0;q<3;q++){double base=buf[i+q],glow=blur[i+q],blend=glow;if(s.bloomBlend=="screen")blend=255.0-(255.0-base)*(255.0-glow)/255.0;else if(s.bloomBlend=="lighten")blend=std::max(base,glow);buf[i+q]=(unsigned char)std::max(0.0,std::min(255.0,base*(1.0-a)+blend*a));}double da=buf[i+3]/255.0;buf[i+3]=(unsigned char)std::round((a+da*(1.0-a))*255.0);}}
 for(int y=0;y<h;y++){auto*dst=(PF_Pixel*)((char*)out->data+y*out->rowbytes);for(int x=0;x<w;x++){size_t i=(size_t(y)*w+x)*4;dst[x].blue=buf[i];dst[x].green=buf[i+1];dst[x].red=buf[i+2];dst[x].alpha=buf[i+3];}}return PF_Err_NONE;}catch(const std::bad_alloc&){return PF_Err_NONE;}catch(...){return PF_Err_NONE;}}
static PF_Err Render(PF_InData*in_data,PF_OutData*out_data,PF_ParamDef**params,PF_LayerDef*output){__try{return RenderCore(in_data,out_data,params,output);}__except(EXCEPTION_EXECUTE_HANDLER){return PF_Err_NONE;}}

extern "C" DllExport PF_Err PluginDataEntryFunction2(PF_PluginDataPtr in,PF_PluginDataCB2 cb,SPBasicSuite*,const char*,const char*){return PF_REGISTER_EFFECT_EXT2(in,cb,"DRAGON","DRAGON Native","Stylize",AE_RESERVED_INFO,"EffectMain","https://github.com/vamprieieuu/dragon");}
extern "C" DllExport PF_Err EffectMain(
    PF_Cmd c,
    PF_InData* i,
    PF_OutData* o,
    PF_ParamDef* p[],
    PF_LayerDef* l,
    void* extra)
{
    switch (c) {
        case PF_Cmd_ABOUT:
            return About(i, o, p, l);
        case PF_Cmd_GLOBAL_SETUP:
            return Setup(i, o, p, l);
        case PF_Cmd_PARAMS_SETUP:
            return Params(i, o, p, l);
        case PF_Cmd_USER_CHANGED_PARAM:
            return UserChanged(i, o, p, reinterpret_cast<const PF_UserChangedParamExtra*>(extra));
        case PF_Cmd_UPDATE_PARAMS_UI:
            return UpdateParamsUI(i, o, p, l);
        case PF_Cmd_ARBITRARY_CALLBACK:
            return dragon_ui::HandleArbitrary(i,o,p,l,reinterpret_cast<PF_ArbParamsExtra*>(extra));
        case PF_Cmd_EVENT:
            return dragon_ui::HandleEvent(i,o,p,l,reinterpret_cast<PF_EventExtra*>(extra));
        case PF_Cmd_RENDER:
            return Render(i, o, p, l);
        default:
            return PF_Err_NONE;
    }
}
