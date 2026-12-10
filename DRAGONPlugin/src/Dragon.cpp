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
#include <chrono>
#include <atomic>
#pragma comment(lib,"gdiplus.lib")
enum{INPUT_LAYER=0,PRESET,RANDOMIZE,ENG,ASCII_ON,DITHER_ON,SHAPES_ON,PIXEL_ON,ASCII_START,CELL,ASPECT,CHARSET,INJECT,AUTOSORT,FIT,DETAIL,GLYPHSCALE,OFFSET,PIXELRES,JITTER,GLITCH,DEPTH,DITHER,DAMT,FONT_CATEGORY,ARABIC_FONT_START,FONT,ARABIC_FONT_END,ENGLISH_FONT_START,EN_FONT,ENGLISH_FONT_END,SYMBOL_FONT_START,SYMBOL_FONT,SYMBOL_FONT_END,ARABIC_JOIN,TEXT_MODE,REVERSE_ORDER,RANDOM_SHUFFLE,EDGE_MODE,EDGE_THRESHOLD,EDGE_STROKE,ASCII_END,DITHER_START,PIXEL,ALGO,PAL,CHROMA,THRESH,STR,DITHER_END,SHAPES_START,SHAPE,SHAPECELL,MINSZ,MAXSZ,STROKE,LEVELS,SHAPE_DITHER,SHAPE_DAMT,SHAPES_END,PIXEL_START,PXSIZE,PXPAL,COLORS,PXALGO,CLEAN,OUTLINE,OUTCOLOR,PIXEL_END,COLOR_START,CMODE,CPAL,FG,BGMODE,BGCOLOR,COLOR_END,DROP,BRIGHT,CONTRAST,GAMMA,EMPTY,ALPHACUT,INVERT,SEED,ANIM_SPEED,GRAIN,DISP,DISPAMT,DISPSCALE,ABER,ABEROP,BLOOM,BLOOMRAD,BLOOMINT,ABBLEND,BLEND,PALETTE_START,PALCOUNT,CP1,CP2,CP3,CP4,CP5,CP6,CP7,CP8,PALETTE_END,NP};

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
static std::map<PF_ProgPtr,std::wstring> customCharsByEffect;static std::map<PF_ProgPtr,bool> customTextOrderByEffect;static std::mutex customCharsMutex;
static std::map<std::wstring,std::shared_ptr<const std::vector<dragon::Glyph>>> glyphCache;static std::mutex glyphCacheMutex;
static std::wstring utf8Wide(const std::string&v){if(v.empty())return L"";int n=MultiByteToWideChar(CP_UTF8,0,v.data(),int(v.size()),nullptr,0);if(n<=0)return std::wstring(v.begin(),v.end());std::wstring o(n,L'\0');MultiByteToWideChar(CP_UTF8,0,v.data(),int(v.size()),o.data(),n);return o;}

static std::wstring customCharsFile(){wchar_t app[MAX_PATH]={};DWORD n=GetEnvironmentVariableW(L"APPDATA",app,MAX_PATH);std::wstring dir=n&&n<MAX_PATH?std::wstring(app):L".";if(n&&n<MAX_PATH){dir+=L"\\DRAGON";CreateDirectoryW(dir.c_str(),nullptr);}return dir+L"\\DRAGON_CustomChars.txt";}
static std::wstring loadSavedCustomChars(){std::ifstream f(customCharsFile(),std::ios::binary);if(!f)return L"";std::string bytes((std::istreambuf_iterator<char>(f)),{});return utf8Wide(bytes);}
static void saveCustomChars(const std::wstring&v){int n=WideCharToMultiByte(CP_UTF8,0,v.data(),int(v.size()),nullptr,0,nullptr,nullptr);if(n<=0)return;std::string bytes(n,'\0');WideCharToMultiByte(CP_UTF8,0,v.data(),int(v.size()),bytes.data(),n,nullptr,nullptr);std::ofstream f(customCharsFile(),std::ios::binary|std::ios::trunc);if(f)f.write(bytes.data(),bytes.size());}
static std::string presetObject(const std::string&name);static std::map<std::string,std::string> parsePreset(const std::string&obj);static void applyPresetToParams(PF_InData*,PF_ParamDef**,int);static void randomizeNative(PF_InData*,PF_OutData*,PF_ParamDef**);static void updateEngineGroups(PF_ParamDef**);static PF_Err UpdateParamsUI(PF_InData*,PF_OutData*,PF_ParamDef**,PF_LayerDef*);
static void updateEngineGroups(PF_ParamDef**p){if(!p)return;int e=p[ENG]?p[ENG]->u.pd.value:1;auto set=[&](int id,bool collapsed){if(!p[id])return;if(collapsed)p[id]->flags|=PF_ParamFlag_COLLAPSE_TWIRLY;else p[id]->flags&=~PF_ParamFlag_COLLAPSE_TWIRLY;};set(ASCII_START,!(p[ASCII_ON]&&p[ASCII_ON]->u.bd.value));set(DITHER_START,!(p[DITHER_ON]&&p[DITHER_ON]->u.bd.value));set(SHAPES_START,!(p[SHAPES_ON]&&p[SHAPES_ON]->u.bd.value));set(PIXEL_START,!(p[PIXEL_ON]&&p[PIXEL_ON]->u.bd.value));int cm=p[CMODE]?p[CMODE]->u.pd.value:1;int pal=p[PAL]?p[PAL]->u.pd.value:1;int cpal=p[CPAL]?p[CPAL]->u.pd.value:1;int pxpal=p[PXPAL]?p[PXPAL]->u.pd.value:1;bool colorRelevant=(p[ASCII_ON]&&p[ASCII_ON]->u.bd.value)||(p[SHAPES_ON]&&p[SHAPES_ON]->u.bd.value);bool customNeeded=(e==4&&pxpal==13)||(colorRelevant&&cm==3&&cpal==12);set(COLOR_START,!colorRelevant);set(PALETTE_START,!customNeeded);int fc=p[FONT_CATEGORY]?p[FONT_CATEGORY]->u.pd.value:1;set(ARABIC_FONT_START,fc!=1);set(ENGLISH_FONT_START,fc!=2);set(SYMBOL_FONT_START,fc!=3);}
static PF_Err UpdateParamsUI(PF_InData*,PF_OutData*,PF_ParamDef**p,PF_LayerDef*){updateEngineGroups(p);return PF_Err_NONE;}
static void resetEngineDefaults(PF_ParamDef**p,int engine){if(!p)return;auto n=[&](int id,double x){if(p[id]){p[id]->u.fs_d.value=x;p[id]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}};auto q=[&](int id,int x){if(p[id]){p[id]->u.pd.value=x;p[id]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}};auto b=[&](int id,bool x){if(p[id]){p[id]->u.bd.value=x;p[id]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}};auto col=[&](int id,int r,int g,int bl){if(p[id]){p[id]->u.cd.value.red=r;p[id]->u.cd.value.green=g;p[id]->u.cd.value.blue=bl;p[id]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}};q(PRESET,1);n(BRIGHT,0);n(CONTRAST,1);n(GAMMA,1);n(EMPTY,.05);n(ALPHACUT,.02);b(INVERT,false);n(SEED,7);n(ANIM_SPEED,1);n(GRAIN,0);q(DISP,1);n(DISPAMT,12);n(DISPSCALE,60);n(ABER,0);n(ABEROP,.8);b(BLOOM,false);n(BLOOMRAD,4);n(BLOOMINT,.8);q(ABBLEND,1);q(BLEND,1);q(CMODE,1);col(FG,238,55,69);q(BGMODE,1);col(BGCOLOR,255,255,255);q(DROP,1);q(CHARSET,1);n(CELL,6);n(ASPECT,.8);q(FIT,1);q(DETAIL,1);n(GLYPHSCALE,.96);n(OFFSET,0);n(PIXELRES,6);n(JITTER,0);n(GLITCH,0);n(DEPTH,1);q(DITHER,3);n(DAMT,.8);q(PAL,1);q(FONT_CATEGORY,2);q(FONT,2);q(EN_FONT,6);q(SYMBOL_FONT,6);q(ARABIC_JOIN,1);q(TEXT_MODE,1);b(REVERSE_ORDER,false);n(RANDOM_SHUFFLE,0);q(EDGE_MODE,1);n(EDGE_THRESHOLD,.25);n(EDGE_STROKE,1);q(ALGO,2);n(PIXEL,3);q(PAL,2);q(CHROMA,1);n(THRESH,0);n(STR,1);q(SHAPE,1);n(SHAPECELL,6);n(MINSZ,0);n(MAXSZ,1);n(STROKE,.18);n(LEVELS,0);q(SHAPE_DITHER,5);n(SHAPE_DAMT,.8);n(PXSIZE,10);q(PXPAL,1);n(COLORS,8);q(PXALGO,1);n(CLEAN,1);q(OUTLINE,1);col(OUTCOLOR,0,0,0);q(CPAL,2);n(PALCOUNT,3);col(CP1,2,3,30);col(CP2,237,20,56);col(CP3,246,237,219);col(CP4,255,255,255);col(CP5,255,255,255);col(CP6,255,255,255);col(CP7,255,255,255);col(CP8,255,255,255);q(ENG,engine);b(ASCII_ON,engine==1);b(DITHER_ON,engine==2);b(SHAPES_ON,engine==3);b(PIXEL_ON,engine==4);if(engine==2){q(ALGO,2);q(PAL,2);}if(engine==3){q(SHAPE,1);q(CMODE,1);}if(engine==4){q(PXPAL,1);q(PXALGO,1);}}
static PF_Err UserChanged(PF_InData*in_data,PF_OutData*out_data,PF_ParamDef**params,const PF_UserChangedParamExtra*extra){if(!extra)return PF_Err_NONE;if(extra->param_index==INJECT||(extra->param_index==CHARSET&&params&&params[CHARSET]&&params[CHARSET]->u.pd.value==10)){std::wstring value=loadSavedCustomChars();if(value.empty())value=L" .:-=+*#%@";{std::lock_guard<std::mutex>lock(customCharsMutex);auto it=customCharsByEffect.find(in_data->effect_ref);if(it!=customCharsByEffect.end())value=it->second;}if(editCharsDialog(value)){if(value.empty())value=L" .:-=+*#%@";saveCustomChars(value);{std::lock_guard<std::mutex>lock(customCharsMutex);customCharsByEffect[in_data->effect_ref]=value;customTextOrderByEffect[in_data->effect_ref]=true;}if(params&&params[CHARSET]){params[CHARSET]->u.pd.value=10;params[CHARSET]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}if(params&&params[PRESET]){params[PRESET]->u.pd.value=1;params[PRESET]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;}return PF_Err_NONE;}if(extra->param_index==RANDOMIZE){randomizeNative(in_data,out_data,params);updateEngineGroups(params);out_data->out_flags|=PF_OutFlag_REFRESH_UI;return PF_Err_NONE;}if(extra->param_index==PRESET&&params){applyPresetToParams(in_data,params,params[PRESET]->u.pd.value);updateEngineGroups(params);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return PF_Err_NONE;}if(extra->param_index!=PRESET&&extra->param_index!=INPUT_LAYER&&params&&params[PRESET]&&params[PRESET]->u.pd.value!=1){params[PRESET]->u.pd.value=1;params[PRESET]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}if(extra->param_index==ENG){resetEngineDefaults(params,params[ENG]?params[ENG]->u.pd.value:1);updateEngineGroups(params);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;}if(extra->param_index==ASCII_ON||extra->param_index==DITHER_ON||extra->param_index==SHAPES_ON||extra->param_index==PIXEL_ON){updateEngineGroups(params);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;}if(extra->param_index==FONT_CATEGORY||extra->param_index==FONT||extra->param_index==EN_FONT||extra->param_index==SYMBOL_FONT||extra->param_index==ARABIC_JOIN||extra->param_index==TEXT_MODE){if(extra->param_index==TEXT_MODE&&params&&params[TEXT_MODE]&&params[TEXT_MODE]->u.pd.value==2&&params[CHARSET]){params[CHARSET]->u.pd.value=10;params[CHARSET]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}updateEngineGroups(params);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;}return PF_Err_NONE;}

static ULONG_PTR gt=0;static std::once_flag gdiOnce;static void initGdi(){std::call_once(gdiOnce,[]{Gdiplus::GdiplusStartupInput i;Gdiplus::GdiplusStartup(&gt,&i,nullptr);});}
static PF_Err About(PF_InData*in_data,PF_OutData*o,PF_ParamDef*[],PF_LayerDef*){PF_SPRINTF(o->return_msg,"DRAGON Native 2.0\rFour native image engines");return PF_Err_NONE;}
static PF_Err Setup(PF_InData*,PF_OutData*o,PF_ParamDef*[],PF_LayerDef*){o->my_version=PF_VERSION(5,6,0,PF_Stage_DEVELOP,2);o->out_flags=PF_OutFlag_SEND_UPDATE_PARAMS_UI|PF_OutFlag_CUSTOM_UI;o->out_flags2=PF_OutFlag2_SUPPORTS_THREADED_RENDERING|PF_OutFlag2_PARAM_GROUP_START_COLLAPSED_FLAG;return PF_Err_NONE;}
#define F(n,a,b,d,id) do{AEFX_CLR_STRUCT(def);PF_ADD_FLOAT_SLIDERX(n,a,b,a,b,d,2,0,PF_ParamFlag_SUPERVISE,id);}while(0)
#define P(n,c,d,s,id) do{AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;PF_ADD_POPUP(n,c,d,s,id);}while(0)
#define C(n,r,g,b,id) do{AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_SUPERVISE;PF_ADD_COLOR(n,r,g,b,id);}while(0)
static PF_Err Params(PF_InData*in_data,PF_OutData*out_data,PF_ParamDef*params[],PF_LayerDef*output){
 PF_Err e=PF_Err_NONE;PF_ParamDef def;(void)params;(void)output;
 P("Choose a spell",28,2,"Custom|Golden Grimoire|Pixel Crypt|Arcade Tomb|CRT Ghost|Blood Fraktur|Paper Fraktur|Green Terminal|Matrix Hex|VHS Blocks|Game Boy|Macintosh 1-bit|Synthwave|Riso Print|8-bit Hero|Game Boy Sprite|Pico Dungeon|Glitch Terminal|VHS Static|Newsprint|Braille Ghost|Crosshatch Crypt|Neon Rings|Engraving|Alien Signal|Crossword|Matrix 2|Motherboard",PRESET);
 AEFX_CLR_STRUCT(def);def.param_type=PF_Param_BUTTON;PF_STRCPY(def.name,"Randomize");def.flags=PF_ParamFlag_SUPERVISE;def.u.button_d.u.namesptr="◆ RANDOMIZE";def.uu.id=RANDOMIZE;if((e=PF_ADD_PARAM(in_data,-1,&def))!=PF_Err_NONE)return e;
 P("Engine",4,1,"ASCII|Dither|Shapes|Pixel Art",ENG);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("ASCII","On",1,PF_ParamFlag_SUPERVISE,ASCII_ON);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Dither","On",0,PF_ParamFlag_SUPERVISE,DITHER_ON);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Shapes","On",0,PF_ParamFlag_SUPERVISE,SHAPES_ON);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Pixel Art","On",0,PF_ParamFlag_SUPERVISE,PIXEL_ON);

 AEFX_CLR_STRUCT(def);def.flags=0;PF_ADD_TOPIC("ASCII",ASCII_START);
 F("Cell Size",1,300,5,CELL);F("Cell Width",.3,3.0,.8,ASPECT);
 P("Character Set",10,4,"Standard|Dense|Blocks|Fraktur|Capitals|Binary|Hex|Symbols|Slashes|Custom",CHARSET);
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
 P("Arabic Letters",2,1,"Connected words|Separate letters",ARABIC_JOIN);
 P("Custom Text Layout",2,1,"Distribute characters|Whole text as ASCII",TEXT_MODE);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Reverse Order","On",0,PF_ParamFlag_SUPERVISE,REVERSE_ORDER);
 F("Random Shuffle",0,1,0,RANDOM_SHUFFLE);
 P("Edge Structure",3,1,"Off|Edges Only|Fill + Edges",EDGE_MODE);
 F("Edge Threshold",0,1,.25,EDGE_THRESHOLD);
 F("Edge Stroke Width",.5,12,1,EDGE_STROKE);
 AEFX_CLR_STRUCT(def);PF_END_TOPIC(ASCII_END);

 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_START_COLLAPSED;PF_ADD_TOPIC("Dither Engine",DITHER_START);
 F("Dither Pixel",.25,30,3,PIXEL);P("Algorithm",15,4,"Bayer 2|Bayer 4|Bayer 8|Bayer 16|Halftone|Radial|Horizontal|Vertical|Diagonal|White Noise|Blue Noise|Floyd|Atkinson|Stucki|Sierra Lite",ALGO);
 P("Palette",1,1,"Use global Colour palette",PAL);
 P("Chroma",2,1,"Luminance|Nearest Colour",CHROMA);F("Threshold",-.5,.5,0,THRESH);F("Strength",0,1.5,1,STR);
 AEFX_CLR_STRUCT(def);PF_END_TOPIC(DITHER_END);

 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_START_COLLAPSED;PF_ADD_TOPIC("Shapes Engine",SHAPES_START);
 P("Shape",9,1,"Dots|Squares|Diamonds|Crosses|Rings|Horizontal Lines|Vertical Lines|Diagonal Lines|Braille",SHAPE);
 F("Shape Cell Size",1,300,6,SHAPECELL);F("Minimum Size",0,1,0,MINSZ);F("Maximum Size",.1,1.6,1,MAXSZ);F("Stroke",.05,.5,.18,STROKE);F("Size Steps",0,8,0,LEVELS);
 P("Shape Dither",16,5,"None|Bayer 2|Bayer 4|Bayer 8|Bayer 16|Halftone|Radial|Horizontal|Vertical|Diagonal|White Noise|Blue Noise|Floyd|Atkinson|Stucki|Sierra Lite",SHAPE_DITHER);F("Shape Dither Amount",0,1.5,.8,SHAPE_DAMT);
 AEFX_CLR_STRUCT(def);PF_END_TOPIC(SHAPES_END);

 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_START_COLLAPSED;PF_ADD_TOPIC("Pixel Art Engine",PIXEL_START);
 F("Pixel Art Size",2,100,10,PXSIZE);P("Pixel Palette",13,1,"Auto|Mono|Grey 4|Grey 8|Game Boy|CGA 0|CGA 1|Pico-8|RGB 3|Sepia|Risograph|Cyber|Custom",PXPAL);F("Pixel Colours",2,32,8,COLORS);
 P("Pixel Dither",16,1,"None|Bayer 2|Bayer 4|Bayer 8|Bayer 16|Halftone|Radial|Horizontal|Vertical|Diagonal|White Noise|Blue Noise|Floyd|Atkinson|Stucki|Sierra Lite",PXALGO);
 F("Cleanup",0,3,1,CLEAN);P("Outline",3,1,"None|Darkest|Custom",OUTLINE);C("Outline Colour",0,0,0,OUTCOLOR);
 AEFX_CLR_STRUCT(def);PF_END_TOPIC(PIXEL_END);

 AEFX_CLR_STRUCT(def);def.flags=0;PF_ADD_TOPIC("Colour",COLOR_START);
 P("Colour Mode",3,3,"Single|Original|Palette",CMODE);P("Palette",12,12,"Mono|Grey 4|Grey 8|Game Boy|CGA 0|CGA 1|Pico-8|RGB 3|Sepia|Risograph|Cyber|Custom",CPAL);C("Ink Colour",238,55,69,FG);P("Background",2,2,"Transparent|Colour",BGMODE);C("Background Colour",5,3,4,BGCOLOR);
 AEFX_CLR_STRUCT(def);PF_END_TOPIC(COLOR_END);
 P("Empty colour",3,1,"None|Lightest|Darkest",DROP);
 F("Brightness",-.6,.6,0,BRIGHT);F("Contrast",.2,4,1,CONTRAST);F("Gamma",.3,3,1,GAMMA);F("Empty Below",0,.95,.06,EMPTY);F("Alpha Cut",0,1,.02,ALPHACUT);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Invert","On",1,PF_ParamFlag_SUPERVISE,INVERT);F("Seed",1,2147483647,7,SEED);F("Animation Speed",0,20,1,ANIM_SPEED);F("Grain",0,1,0,GRAIN);
 P("Displacement",4,1,"None|Noise|Wave|Disabled",DISP);F("Displace Amount",0,80,12,DISPAMT);F("Displace Scale",4,300,60,DISPSCALE);
 F("Chromatic Aberration",0,12,0,ABER);F("Aberration Opacity",0,1,.8,ABEROP);
 AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Bloom","On",0,PF_ParamFlag_SUPERVISE,BLOOM);F("Bloom Radius",.5,30,4,BLOOMRAD);F("Bloom Intensity",0,2,.8,BLOOMINT);
 P("Aberration blend",3,1,"Screen|Multiply|Normal",ABBLEND);P("Bloom blend",3,1,"Screen|Lighten|Normal",BLEND);
 AEFX_CLR_STRUCT(def);def.flags=PF_ParamFlag_START_COLLAPSED;PF_ADD_TOPIC("Custom Palette",PALETTE_START);
 F("Custom palette colours",2,8,4,PALCOUNT);C("Custom colour 1",58,29,12,CP1);C("Custom colour 2",140,90,38,CP2);C("Custom colour 3",233,194,122,CP3);
 C("Custom colour 4",255,244,214,CP4);C("Custom colour 5",255,255,255,CP5);C("Custom colour 6",255,255,255,CP6);C("Custom colour 7",255,255,255,CP7);C("Custom colour 8",255,255,255,CP8);

 AEFX_CLR_STRUCT(def);PF_END_TOPIC(PALETTE_END);
 out_data->num_params=NP;return e;
}
static double v(PF_ParamDef**p,int i){return p[i]->u.fs_d.value;}static int pop(PF_ParamDef**p,int i){return p[i]->u.pd.value;}static bool ck(PF_ParamDef**p,int i){return p[i]->u.bd.value!=0;}
static std::string hex(PF_ParamDef**p,int i){auto c=p[i]->u.cd.value;char b[16];std::snprintf(b,sizeof(b),"#%02x%02x%02x",c.red,c.green,c.blue);return b;}
static const char* dith(int i){static const char*n[]={"none","bayer2","bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"};return n[std::max(0,std::min(15,i-1))];}
static const char* pals(int i){static const char*n[]={"mono","grey4","grey8","gameboy","cga0","cga1","pico8","rgb3","sepia","riso","cyber","custom"};return n[std::max(0,std::min(11,i-1))];}
static bool color(const std::string&s,BYTE&r,BYTE&g,BYTE&b){if(s.size()!=7)return false;unsigned z=0;try{z=std::stoul(s.substr(1),nullptr,16);}catch(...){return false;}r=z>>16;g=z>>8;b=z;return true;}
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
static std::vector<unsigned char> rasterAsciiCells(const dragon::Result&res,const std::vector<dragon::Glyph>&glyphs,int w,int h){
 std::vector<unsigned char>out(size_t(w)*h*4,0);if(res.cells.empty()||res.cw<=0||res.ch<=0)return out;
 const int scale=4,mw=std::max(1,int(std::ceil(res.cw*scale))),mh=std::max(1,int(std::ceil(res.ch*scale)));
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
  auto&alpha=masks[gi];alpha.resize(size_t(mw)*mh);for(int y=0;y<mh;y++){const BYTE*row=(const BYTE*)bd.Scan0+y*bd.Stride;for(int x=0;x<mw;x++)alpha[size_t(y)*mw+x]=row[size_t(x)*4+3];}mask.UnlockBits(&bd);
 }
 auto sampleAlpha=[&](const std::vector<unsigned char>&a,double u,double v){if(a.empty()||u<0||u>1||v<0||v>1)return 0.0;double fx=std::max(0.0,std::min(double(mw-1),u*mw-.5)),fy=std::max(0.0,std::min(double(mh-1),v*mh-.5));int x0=int(fx),y0=int(fy),x1=std::min(mw-1,x0+1),y1=std::min(mh-1,y0+1);double tx=fx-x0,ty=fy-y0;double a00=a[size_t(y0)*mw+x0],a10=a[size_t(y0)*mw+x1],a01=a[size_t(y1)*mw+x0],a11=a[size_t(y1)*mw+x1];return ((a00*(1-tx)+a10*tx)*(1-ty)+(a01*(1-tx)+a11*tx)*ty)/255.0;};
 for(size_t row=0;row<res.cells.size()&&row<size_t(res.rows);++row){const auto&cells=res.cells[row];for(size_t col=0;col<cells.size()&&col<size_t(res.cols);++col){const auto&cell=cells[col];if(cell.second.empty())continue;auto it=lookup.find(cell.first);if(it==lookup.end())continue;const auto&mask=masks[it->second];if(mask.empty())continue;BYTE rr=0,gg=0,bb=0;if(!color(cell.second,rr,gg,bb))continue;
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
 static const char*names[]={"Golden Grimoire","Pixel Crypt","Arcade Tomb","CRT Ghost","Blood Fraktur","Paper Fraktur","Green Terminal","Matrix Hex","VHS Blocks","Game Boy","Macintosh 1-bit","Synthwave","Riso Print","8-bit Hero","Game Boy Sprite","Pico Dungeon","Glitch Terminal","VHS Static","Newsprint","Braille Ghost","Crosshatch Crypt","Neon Rings","Engraving","Alien Signal","Crossword","Matrix 2","Motherboard"};
 if(!p||presetIndex<2||presetIndex>28)return;auto m=parsePreset(presetObject(names[presetIndex-2]));if(m.empty())return;resetEngineDefaults(p,1);{std::lock_guard<std::mutex>lock(customCharsMutex);customTextOrderByEffect[in_data->effect_ref]=false;}
 auto mark=[&](int id){if(p[id])p[id]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;};
 auto setN=[&](const char*k,int id){auto i=m.find(k);if(i!=m.end()&&p[id]){p[id]->u.fs_d.value=std::atof(i->second.c_str());mark(id);}};
 auto setB=[&](const char*k,int id){auto i=m.find(k);if(i!=m.end()&&p[id]){p[id]->u.bd.value=i->second=="true";mark(id);}};
 auto setS=[&](const char*k,int id,const std::vector<std::string>&v){auto i=m.find(k);if(i==m.end()||!p[id])return;auto q=std::find(v.begin(),v.end(),i->second);if(q!=v.end()){p[id]->u.pd.value=int(q-v.begin())+1;mark(id);}};
 setS("engine",ENG,{"ascii","dither","shapes","pixel"});if(p[ASCII_ON]){p[ASCII_ON]->u.bd.value=m["engine"]=="ascii";mark(ASCII_ON);}if(p[DITHER_ON]){p[DITHER_ON]->u.bd.value=m["engine"]=="dither";mark(DITHER_ON);}if(p[SHAPES_ON]){p[SHAPES_ON]->u.bd.value=m["engine"]=="shapes";mark(SHAPES_ON);}if(p[PIXEL_ON]){p[PIXEL_ON]->u.bd.value=m["engine"]=="pixel";mark(PIXEL_ON);}
 setS("charset",CHARSET,{"standard","dense","blocks","fraktur","caps","binary","hex","symbols","slashes","custom"});
 setS("fit",FIT,{"fill","grid"});setS("detail",DETAIL,{"simple","pixel","full"});
 setS("dither",m["engine"]=="shapes"?SHAPE_DITHER:DITHER,{"none","bayer2","bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"});
 setS("algo",ALGO,{"bayer2","bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"});
 setS("palette",CPAL,{"mono","grey4","grey8","gameboy","cga0","cga1","pico8","rgb3","sepia","riso","cyber","custom"});
 setS("chroma",CHROMA,{"luma","nearest"});setS("shape",SHAPE,{"dot","square","diamond","cross","ring","lineH","lineV","lineD","braille"});
 setS("colorMode",CMODE,{"single","original","palette"});setS("bg",BGMODE,{"none","color"});
 setS("dispType",DISP,{"none","noise","wave","glitch"});setS("outline",OUTLINE,{"none","dark","color"});
 setS("dropColor",DROP,{"none","lightest","darkest"});setS("pxAlgo",PXALGO,{"none","bayer2","bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"});
 setS("aberrationBlend",ABBLEND,{"screen","multiply","normal"});setS("bloomBlend",BLEND,{"screen","lighten","normal"});
 {auto i=m.find("pxPalette");if(i!=m.end()&&p[PXPAL]){if(i->second=="auto")p[PXPAL]->u.pd.value=1;else{static const std::vector<std::string>v={"mono","grey4","grey8","gameboy","cga0","cga1","pico8","rgb3","sepia","riso","cyber","custom"};auto q=std::find(v.begin(),v.end(),i->second);if(q!=v.end())p[PXPAL]->u.pd.value=int(q-v.begin())+2;}mark(PXPAL);}}
 const std::pair<const char*,int>nums[]={{"brightness",BRIGHT},{"contrast",CONTRAST},{"gamma",GAMMA},{"emptyBelow",EMPTY},{"alphaCut",ALPHACUT},{"aspect",ASPECT},{"glyphScale",GLYPHSCALE},{"depth",DEPTH},{"offset",OFFSET},{"jitter",JITTER},{"glitch",GLITCH},{"pixel",PIXEL},{"threshold",THRESH},{"strength",STR},{"minSize",MINSZ},{"maxSize",MAXSZ},{"stroke",STROKE},{"levels",LEVELS},{"grain",GRAIN},{"dispAmount",DISPAMT},{"dispScale",DISPSCALE},{"aberration",ABER},{"aberrationOpacity",ABEROP},{"bloomRadius",BLOOMRAD},{"bloomIntensity",BLOOMINT},{"pxSize",PXSIZE},{"colors",COLORS},{"cleanup",CLEAN},{"seed",SEED},{"pixelRes",PIXELRES}};
 for(auto&x:nums)setN(x.first,x.second);
 setN("cell",m["engine"]=="shapes"?SHAPECELL:CELL);setN("ditherStrength",m["engine"]=="shapes"?SHAPE_DAMT:DAMT);
 setB("invert",INVERT);setB("autoSort",AUTOSORT);setB("bloom",BLOOM);setB("reverseOrder",REVERSE_ORDER);setN("randomShuffle",RANDOM_SHUFFLE);setN("animationSpeed",ANIM_SPEED);
 auto setColor=[&](const char*k,int id){auto i=m.find(k);if(i==m.end()||!p[id])return;BYTE r=0,g=0,b=0;if(color(i->second,r,g,b)){p[id]->u.cd.value.red=r;p[id]->u.cd.value.green=g;p[id]->u.cd.value.blue=b;mark(id);}};
 setColor("fg",FG);setColor("bgColor",BGCOLOR);setColor("outlineColor",OUTCOLOR);
 {auto i=m.find("font");if(i!=m.end()&&p[FONT]){std::string f=i->second;int idx=0;static const char*files[]={"A Massir Ballpoint.ttf","A Naskh Tahrir.ttf","Arabic_Childhood_Regular.ttf","Maqroo_Arabick_Regular.ttf","Methlama_Typeface_Black.otf","Milan_Titles_Black.otf","Rooyin_Free_Bold.ttf","Sponge_Arabic_Regular.otf","Tajarib_Typeface_Black.otf","Takeaway_Regular.ttf","Ummi_Regular_Italic.ttf","ZIAN_Black.ttf","a-arslan-wessam-a.ttf","a-arslan-wessam-b.ttf","a-bad-khat.ttf","afsaneh-font.ttf","afsaneh.ttf","alfont_com_Guesswhat-Exceptional.otf","b-shekari.ttf","digi-hilan.ttf","k-kamran.ttf","ka-hand-naskh-mob-v2.ttf","ka-hand-naskh-v2.ttf","nasma.ttf","1942.ttf","Flame on Black.ttf","Flame on!.ttf","La Machine Company.ttf","Manga Style.ttf","Minecraft.ttf","ZAMRUDS.ttf","Zenzai Itacha.ttf","Zenzai Itache.ttf","matrix code nfi.ttf","AstroScript-Bold.ttf","AstroScript.ttf","Cryptic-Zodiac.ttf","MonsterMasher.ttf","Mxnster-Regular.ttf","Old_Skull_Hellron.ttf","PWNewArrows.ttf","Widget-Italic.ttf","Zenzai Itachi.ttf","fam-code.ttf","hallheroes.ttf"};std::string base=f.substr(f.find_last_of("/\\")+1);size_t scheme=base.find_last_of(':');if(scheme!=std::string::npos)base=base.substr(scheme+1);if(_stricmp(base.c_str(),"UnifrakturMaguntia.ttf")==0)base="Old_Skull_Hellron.ttf";else if(_stricmp(base.c_str(),"Silkscreen-Regular.ttf")==0||_stricmp(base.c_str(),"PressStart2P-Regular.ttf")==0)base="Old_Skull_Hellron.ttf";else if(_stricmp(base.c_str(),"VT323-Regular.ttf")==0||_stricmp(base.c_str(),"consola.ttf")==0||_stricmp(base.c_str(),"consolab.ttf")==0)base="matrix code nfi.ttf";for(int k=0;k<45;k++)if(_stricmp(base.c_str(),files[k])==0){idx=k+1;break;}if(idx>0){if(idx<=24){p[FONT_CATEGORY]->u.pd.value=1;p[FONT]->u.pd.value=idx;mark(FONT_CATEGORY);mark(FONT);}else if(idx<=34){p[FONT_CATEGORY]->u.pd.value=2;p[EN_FONT]->u.pd.value=idx-24;mark(FONT_CATEGORY);mark(EN_FONT);}else{p[FONT_CATEGORY]->u.pd.value=3;p[SYMBOL_FONT]->u.pd.value=idx-34;mark(FONT_CATEGORY);mark(SYMBOL_FONT);}}}}
 {auto i=m.find("customPalette");if(i!=m.end()){std::regex re("#[0-9a-fA-F]{6}");std::vector<std::string>cols;for(std::sregex_iterator q(i->second.begin(),i->second.end(),re),e;q!=e;++q)cols.push_back(q->str());int ids[]={CP1,CP2,CP3,CP4,CP5,CP6,CP7,CP8};if(!cols.empty()){p[PALCOUNT]->u.fs_d.value=double(std::min(8,int(cols.size())));mark(PALCOUNT);for(int k=0;k<std::min(8,int(cols.size()));k++){BYTE r=0,g=0,b=0;if(color(cols[k],r,g,b)){p[ids[k]]->u.cd.value.red=r;p[ids[k]]->u.cd.value.green=g;p[ids[k]]->u.cd.value.blue=b;mark(ids[k]);}}}}}
 {auto i=m.find("customChars");if(i!=m.end()){std::lock_guard<std::mutex>lock(customCharsMutex);customCharsByEffect[in_data->effect_ref]=utf8Wide(i->second);customTextOrderByEffect[in_data->effect_ref]=false;}}
 // Preserve the source presets' visual language while making their ink density readable in AE.
 const std::string presetName=names[presetIndex-2];
 auto setValue=[&](int id,double value){if(p[id]){p[id]->u.fs_d.value=value;mark(id);}};
 if(presetName=="Blood Fraktur"){
  setValue(CELL,4.5);setValue(EMPTY,.015);setValue(CONTRAST,1.25);setValue(DEPTH,1.0);setValue(DAMT,1.0);setValue(GLYPHSCALE,1.04);
 }
 if(presetName=="Paper Fraktur"){
  setValue(CELL,4.25);setValue(EMPTY,.01);setValue(CONTRAST,1.2);setValue(DAMT,1.0);setColor("fg",FG);
  if(p[FG]){p[FG]->u.cd.value.red=48;p[FG]->u.cd.value.green=35;p[FG]->u.cd.value.blue=25;mark(FG);}
 }
 if(presetName=="Macintosh 1-bit"&&p[DROP]){p[DROP]->u.pd.value=1;mark(DROP);}
 if(p[PRESET]){p[PRESET]->u.pd.value=presetIndex;p[PRESET]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}
}

static double rollRandom(std::mt19937&g){return std::generate_canonical<double,32>(g);}
static double rollRnd(std::mt19937&g,double a,double b,double step=0){double v=a+rollRandom(g)*(b-a);return step?std::round(v/step)*step:v;}
static bool rollChance(std::mt19937&g,double p){return rollRandom(g)<p;}
static std::string rollPick(std::mt19937&g,const std::vector<std::string>&v){return v.empty()?std::string():v[std::min(v.size()-1,size_t(rollRandom(g)*v.size()))];}
static double rollLum(const std::string&h){BYTE r=0,g=0,b=0;if(!color(h,r,g,b))return 0.5;return(.2126*r+.7152*g+.0722*b)/255.;}
struct RollChoice{dragon::Settings s;int font=40;};
static std::vector<std::string> rollPalette(const std::string&name){
 static const std::map<std::string,std::vector<std::string>>p={
 {"grey4",{"#000000","#555555","#aaaaaa","#ffffff"}},
 {"grey8",{"#000000","#242424","#494949","#6d6d6d","#929292","#b6b6b6","#dbdbdb","#ffffff"}},
 {"gameboy",{"#0f380f","#306230","#8bac0f","#9bbc0f"}},
 {"cga0",{"#000000","#00aa00","#aa0000","#aa5500"}},
 {"cga1",{"#000000","#00aaaa","#aa00aa","#aaaaaa"}},
 {"pico8",{"#000000","#1d2b53","#7e2553","#008751","#ab5236","#5f574f","#c2c3c7","#fff1e8","#ff004d","#ffa300","#ffec27","#00e436","#29adff","#83769c","#ff77a8","#ffccaa"}},
 {"rgb3",{"#000000","#ff0000","#00ff00","#0000ff","#ffff00","#00ffff","#ff00ff","#ffffff"}},
 {"sepia",{"#2b1d0e","#6b4f2a","#b08d57","#e8d5b0"}},
 {"riso",{"#1a1a1a","#0078bf","#ff48b0","#ffe800","#f2efe6"}},
 {"cyber",{"#0d0221","#261447","#ff3864","#2de2e6","#f6019d","#ffffff"}}
 };
 auto i=p.find(name);return i==p.end()?std::vector<std::string>{}:i->second;
}
static RollChoice rollSettings(std::mt19937&g,double W,double sourceLuma,bool hasSource,
 double keepBloom,double keepBloomRadius,double keepBloomIntensity,const std::string&keepBloomBlend){
 RollChoice c;auto&s=c.s;s.bloom=keepBloom!=0;s.bloomRadius=keepBloomRadius;s.bloomIntensity=keepBloomIntensity;s.bloomBlend=keepBloomBlend;
 s.seed=int(std::floor(rollRnd(g,1,2147483000)));
 s.engine=rollPick(g,{"ascii","ascii","ascii","ascii","pixel","pixel","dither","dither","shapes","shapes"});
 bool dark=hasSource?sourceLuma<.5:rollChance(g,.5);s.invert=rollChance(g,.85)?dark:!dark;
 std::string look=rollPick(g,{"dark","dark","paper","paper","colour"});
 s.bg=look=="dark"?"color":(rollChance(g,.5)?"color":"none");
 s.bgColor=look=="dark"?rollPick(g,{"#07050b","#000000","#0d0221","#020a04","#0a0500","#110c17"}):rollPick(g,{"#ffffff","#f2efe6","#ece2cb","#e8e4f0"});
 double ground=s.bg=="color"?rollLum(s.bgColor):1.0;bool onDark=ground<.5;
 s.fg=onDark?rollPick(g,{"#ff2a45","#39ff6a","#ffb000","#2fbfc5","#d9d0ff","#ffffff","#ff77a8","#b14dff"}):rollPick(g,{"#111111","#b8142f","#1d2b53","#2b1d0e","#0d0221","#3a0ca3"});
 s.colorMode=look=="colour"?"original":rollPick(g,{"single","single","palette"});
 static const std::vector<std::string>palNames={"grey4","grey8","gameboy","cga0","cga1","pico8","rgb3","sepia","riso","cyber"};
 for(int tries=0;tries<12;tries++){std::string pn=rollPick(g,palNames);auto cols=rollPalette(pn);std::vector<std::string>kept;for(auto&x:cols)if(std::abs(rollLum(x)-ground)>.22)kept.push_back(x);if(kept.size()<2)continue;if(s.engine=="dither"||s.engine=="pixel")s.palette=pn;else{s.palette="custom";s.customPalette.clear();for(auto&x:kept){if(!s.customPalette.empty())s.customPalette+=" ";s.customPalette+=x;}}break;}
 s.contrast=rollRnd(g,1,1.45,.05);s.gamma=rollRnd(g,.85,1.2,.05);s.brightness=rollRnd(g,-.05,.05,.01);s.emptyBelow=rollRnd(g,.03,.12,.01);
 double cellPt=0;
 if(s.engine=="ascii"){
  s.charset=rollPick(g,{"fraktur","fraktur","caps","standard","standard","dense","blocks","binary","hex","symbols","slashes"});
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
  if(s.colorMode=="original"&&rollChance(g,.5))s.colorMode="palette";cellPt=s.cell;
 }
 s.grain=rollChance(g,.25)?rollRnd(g,.04,.18,.01):0;
 std::string fx=rollPick(g,{"none","none","none","none","noise","wave","aberration"});
 if(fx=="noise"||fx=="wave"){s.dispType=fx;s.dispAmount=std::max(.5,std::min(80.0,std::round(cellPt*rollRnd(g,1,2.5)*2)/2));s.dispScale=std::max(4.0,std::min(300.0,std::round(cellPt*rollRnd(g,10,30))));}
 if(fx=="aberration"){s.aberration=std::max(.25,std::min(4.0,std::round(cellPt*rollRnd(g,.3,.7)*4)/4));s.aberrationOpacity=rollRnd(g,.6,.85,.05);}
 s.aberrationBlend=look=="dark"?"screen":"multiply";return c;
}
static std::wstring rollFontPath(int index){static const wchar_t*files[]={L"arabic/A Massir Ballpoint.ttf",L"arabic/A Naskh Tahrir.ttf",L"arabic/Arabic_Childhood_Regular.ttf",L"arabic/Maqroo_Arabick_Regular.ttf",L"arabic/Methlama_Typeface_Black.otf",L"arabic/Milan_Titles_Black.otf",L"arabic/Rooyin_Free_Bold.ttf",L"arabic/Sponge_Arabic_Regular.otf",L"arabic/Tajarib_Typeface_Black.otf",L"arabic/Takeaway_Regular.ttf",L"arabic/Ummi_Regular_Italic.ttf",L"arabic/ZIAN_Black.ttf",L"arabic/a-arslan-wessam-a.ttf",L"arabic/a-arslan-wessam-b.ttf",L"arabic/a-bad-khat.ttf",L"arabic/afsaneh-font.ttf",L"arabic/afsaneh.ttf",L"arabic/alfont_com_Guesswhat-Exceptional.otf",L"arabic/b-shekari.ttf",L"arabic/digi-hilan.ttf",L"arabic/k-kamran.ttf",L"arabic/ka-hand-naskh-mob-v2.ttf",L"arabic/ka-hand-naskh-v2.ttf",L"arabic/nasma.ttf",L"english/1942.ttf",L"english/Flame on Black.ttf",L"english/Flame on!.ttf",L"english/La Machine Company.ttf",L"english/Manga Style.ttf",L"english/Minecraft.ttf",L"english/ZAMRUDS.ttf",L"english/Zenzai Itacha.ttf",L"english/Zenzai Itache.ttf",L"english/matrix code nfi.ttf",L"weird/AstroScript-Bold.ttf",L"weird/AstroScript.ttf",L"weird/Cryptic-Zodiac.ttf",L"weird/MonsterMasher.ttf",L"weird/Mxnster-Regular.ttf",L"weird/Old_Skull_Hellron.ttf",L"weird/PWNewArrows.ttf",L"weird/Widget-Italic.ttf",L"weird/Zenzai Itachi.ttf",L"weird/fam-code.ttf",L"weird/hallheroes.ttf"};int i=std::max(1,std::min(45,index))-1;return pluginDir()+L"Fonts\\"+files[i];}
static std::wstring rollRamp(const std::string&cs){
 if(cs=="standard")return L" .:-=+*#%@";if(cs=="dense")return L" .'^\",:;Il!i><~+_-?][}{1)(|\\/tfjrxnuvczXYUJCLQ0OZmwqpdbkhao*#MW&8%B@$";
 if(cs=="blocks")return L" ░▒▓█";if(cs=="fraktur")return L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";if(cs=="caps")return L"ABCDEFGHIJKLMNOPQRSTUVWXYZ";
 if(cs=="binary")return L" 01";if(cs=="hex")return L" 0123456789ABCDEF";if(cs=="symbols")return L" ·:+×*#";return L" .-/\\|X#";
}
static bool rollMeasure(PF_ParamDef**p,const RollChoice&c,double&sourceLuma,dragon::Result&result){
 if(!p||!p[INPUT_LAYER]||!p[INPUT_LAYER]->u.ld.data)return false;auto*src=&p[INPUT_LAYER]->u.ld;int w=src->width,h=src->height;if(w<=0||h<=0)return false;
 dragon::Image im;im.width=w;im.height=h;im.pixels.resize(size_t(w)*h);double sum=0,n=0;
 for(int y=0;y<h;y++){auto*r=(PF_Pixel*)((char*)src->data+y*src->rowbytes);for(int x=0;x<w;x++){im.pixels[size_t(y)*w+x]={r[x].red,r[x].green,r[x].blue,r[x].alpha};if(((y*w+x)&15)==0&&r[x].alpha>25){double a=r[x].alpha/255.0;sum+=(.2126*r[x].red+.7152*r[x].green+.0722*r[x].blue)/255.*a;n+=a;}}}
 sourceLuma=n?sum/n:.5;std::vector<dragon::Glyph>glyphs;
 if(c.s.engine=="ascii"){std::wstring font=rollFontPath(c.font);glyphs=dragon::shapeTextWindows(rollRamp(c.s.charset),font,c.s.cell*c.s.aspect,c.s.cell,c.s.glyphScale,c.s.fit,c.s.detail,c.s.pixelRes,true,true);if(glyphs.empty())return false;}
 result=dragon::build(im,w,h,c.s,glyphs);return true;
}
static void setRollParams(PF_ParamDef**p,const RollChoice&c){
 auto&s=c.s;auto mark=[&](int id){if(p[id])p[id]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;};
 auto num=[&](int id,double v){if(p[id]){p[id]->u.fs_d.value=v;mark(id);}};
 auto popv=[&](int id,int v){if(p[id]){p[id]->u.pd.value=v;mark(id);}};
 auto check=[&](int id,bool v){if(p[id]){p[id]->u.bd.value=v;mark(id);}};
 auto col=[&](int id,const std::string&v){BYTE r=0,g=0,b=0;if(p[id]&&color(v,r,g,b)){p[id]->u.cd.value.red=r;p[id]->u.cd.value.green=g;p[id]->u.cd.value.blue=b;mark(id);}};
 auto indexOf=[](const std::string&v,const std::vector<std::string>&a){auto i=std::find(a.begin(),a.end(),v);return i==a.end()?1:int(i-a.begin())+1;};
 popv(ENG,indexOf(s.engine,{"ascii","dither","shapes","pixel"}));check(ASCII_ON,s.engine=="ascii");check(DITHER_ON,s.engine=="dither");check(SHAPES_ON,s.engine=="shapes");check(PIXEL_ON,s.engine=="pixel");popv(CHARSET,indexOf(s.charset,{"standard","dense","blocks","fraktur","caps","binary","hex","symbols","slashes","custom"}));
 if(c.font<=24){popv(FONT_CATEGORY,1);popv(FONT,c.font);}else if(c.font<=34){popv(FONT_CATEGORY,2);popv(EN_FONT,c.font-24);}else{popv(FONT_CATEGORY,3);popv(SYMBOL_FONT,c.font-34);}popv(FIT,indexOf(s.fit,{"fill","grid"}));popv(DETAIL,indexOf(s.detail,{"simple","pixel","full"}));popv(s.engine=="shapes"?SHAPE_DITHER:DITHER,indexOf(s.dither,{"none","bayer2","bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"}));
 popv(ALGO,indexOf(s.algo,{"bayer2","bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"}));
 popv(s.engine=="ascii"||s.engine=="shapes"?CPAL:PAL,indexOf(s.palette,{"mono","grey4","grey8","gameboy","cga0","cga1","pico8","rgb3","sepia","riso","cyber","custom"}));popv(CHROMA,indexOf(s.chroma,{"luma","nearest"}));
 popv(SHAPE,indexOf(s.shape,{"dot","square","diamond","cross","ring","lineH","lineV","lineD","braille"}));popv(CMODE,indexOf(s.colorMode,{"single","original","palette"}));popv(BGMODE,indexOf(s.bg,{"none","color"}));
 popv(DISP,indexOf(s.dispType,{"none","noise","wave","glitch"}));popv(OUTLINE,indexOf(s.outline,{"none","dark","color"}));popv(DROP,indexOf(s.dropColor,{"none","lightest","darkest"}));
 popv(PXPAL,s.pxPalette=="auto"?1:indexOf(s.pxPalette,{"mono","grey4","grey8","gameboy","cga0","cga1","pico8","rgb3","sepia","riso","cyber","custom"})+1);
 popv(PXALGO,indexOf(s.pxAlgo,{"none","bayer2","bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"}));
 popv(ABBLEND,indexOf(s.aberrationBlend,{"screen","multiply","normal"}));popv(BLEND,indexOf(s.bloomBlend,{"screen","lighten","normal"}));popv(TEXT_MODE,1);
 const std::pair<int,double>nums[]={{ASPECT,s.aspect},{GLYPHSCALE,s.glyphScale},{OFFSET,s.offset},{PIXELRES,double(s.pixelRes)},{JITTER,s.jitter},{GLITCH,s.glitch},{DEPTH,s.depth},{PIXEL,s.pixel},{THRESH,s.threshold},{STR,s.strength},{MINSZ,s.minSize},{MAXSZ,s.maxSize},{STROKE,s.stroke},{LEVELS,s.levels},{BRIGHT,s.brightness},{CONTRAST,s.contrast},{GAMMA,s.gamma},{EMPTY,s.emptyBelow},{ALPHACUT,s.alphaCut},{SEED,double(s.seed)},{GRAIN,s.grain},{DISPAMT,s.dispAmount},{DISPSCALE,s.dispScale},{ABER,s.aberration},{ABEROP,s.aberrationOpacity},{PXSIZE,s.pxSize},{COLORS,s.colors},{CLEAN,s.cleanup}};
 for(auto&x:nums)num(x.first,x.second);
 num(s.engine=="shapes"?SHAPECELL:CELL,s.cell);num(s.engine=="shapes"?SHAPE_DAMT:DAMT,s.ditherStrength);
 check(INVERT,s.invert);check(AUTOSORT,s.autoSort);check(BLOOM,s.bloom);num(BLOOMRAD,s.bloomRadius);num(BLOOMINT,s.bloomIntensity);
 col(FG,s.fg);col(BGCOLOR,s.bgColor);int ids[]={CP1,CP2,CP3,CP4,CP5,CP6,CP7,CP8};std::regex re("#[0-9a-fA-F]{6}");std::vector<std::string>cols;for(std::sregex_iterator i(s.customPalette.begin(),s.customPalette.end(),re),e;i!=e;++i)cols.push_back(i->str());if(!cols.empty()){num(PALCOUNT,std::min(8,int(cols.size())));for(int k=0;k<std::min(8,int(cols.size()));k++)col(ids[k],cols[k]);}
 popv(PRESET,1);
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
  int cells=r.cols*r.rows;double k=double(r.count)/std::max(1,cells);bool perCell=candidate.s.engine=="ascii"||candidate.s.engine=="shapes";
  if(r.points<1500000&&r.count>200&&(!perCell||(k>.12&&k<.92))){best=candidate;break;}
 }
 if(haveBest){{std::lock_guard<std::mutex>lock(customCharsMutex);customTextOrderByEffect[in_data->effect_ref]=false;}setRollParams(p,best);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER;}
}

typedef struct _DRAWBOT_ObjectRef* DRAWBOT_ObjectRef;
typedef unsigned char DRAWBOT_Boolean;
typedef DRAWBOT_Boolean DRAWBOT_boolean;
typedef unsigned short DRAWBOT_UTF16Char;
struct DRAWBOT_Rect32{int left,top,width,height;};
struct DRAWBOT_MatrixF32{float mat[3][3];};
struct DragonDrawbotSuite1{
 PF_Err(*GetSupplier)(DRAWBOT_DrawRef,DRAWBOT_SupplierRef*);
 PF_Err(*GetSurface)(DRAWBOT_DrawRef,DRAWBOT_SurfaceRef*);
};
struct DragonDrawbotSupplierSuite1{
 PF_Err(*NewPen)(DRAWBOT_SupplierRef,const DRAWBOT_ColorRGBA*,float,DRAWBOT_PenRef*);
 PF_Err(*NewBrush)(DRAWBOT_SupplierRef,const DRAWBOT_ColorRGBA*,DRAWBOT_BrushRef*);
 PF_Err(*NewPath)(DRAWBOT_SupplierRef,DRAWBOT_PathRef*);
 PF_Err(*NewDefaultFont)(DRAWBOT_SupplierRef,float,DRAWBOT_FontRef*);
 PF_Err(*GetDefaultFontSize)(DRAWBOT_SupplierRef,float*);
 PF_Err(*NewImageFromBuffer)(DRAWBOT_SupplierRef,int,int,int,int,const void*,DRAWBOT_ImageRef*);
 PF_Err(*SupportsText)(DRAWBOT_SupplierRef,DRAWBOT_Boolean*);
 PF_Err(*SupportsPixelLayoutBGRA)(DRAWBOT_SupplierRef,DRAWBOT_Boolean*);
 PF_Err(*PrefersPixelLayoutBGRA)(DRAWBOT_SupplierRef,DRAWBOT_Boolean*);
 PF_Err(*SupportsPixelLayoutARGB)(DRAWBOT_SupplierRef,DRAWBOT_Boolean*);
 PF_Err(*PrefersPixelLayoutARGB)(DRAWBOT_SupplierRef,DRAWBOT_Boolean*);
 PF_Err(*RetainObject)(DRAWBOT_ObjectRef);
 PF_Err(*ReleaseObject)(DRAWBOT_ObjectRef);
};
struct DragonDrawbotSurfaceSuite1{
 PF_Err(*PushStateStack)(DRAWBOT_SurfaceRef);
 PF_Err(*PopStateStack)(DRAWBOT_SurfaceRef);
 PF_Err(*PaintRect)(DRAWBOT_SurfaceRef,const DRAWBOT_ColorRGBA*,const DRAWBOT_RectF32*);
 PF_Err(*FillPath)(DRAWBOT_SurfaceRef,DRAWBOT_BrushRef,DRAWBOT_PathRef,int);
 PF_Err(*StrokePath)(DRAWBOT_SurfaceRef,DRAWBOT_PenRef,DRAWBOT_PathRef);
 PF_Err(*Clip)(DRAWBOT_SurfaceRef,DRAWBOT_SupplierRef,const DRAWBOT_Rect32*);
 PF_Err(*GetClipBounds)(DRAWBOT_SurfaceRef,DRAWBOT_Rect32*);
 PF_Err(*IsWithinClipBounds)(DRAWBOT_SurfaceRef,const DRAWBOT_Rect32*,DRAWBOT_Boolean*);
 PF_Err(*Transform)(DRAWBOT_SurfaceRef,const DRAWBOT_MatrixF32*);
 PF_Err(*DrawString)(DRAWBOT_SurfaceRef,DRAWBOT_BrushRef,DRAWBOT_FontRef,const DRAWBOT_UTF16Char*,const DRAWBOT_PointF32*,int,int,float);
 PF_Err(*DrawImage)(DRAWBOT_SurfaceRef,DRAWBOT_ImageRef,const DRAWBOT_PointF32*,float);
 PF_Err(*SetInterpolationPolicy)(DRAWBOT_SurfaceRef,int);
 PF_Err(*SetAntiAliasPolicy)(DRAWBOT_SurfaceRef,int);
 PF_Err(*Flush)(DRAWBOT_SurfaceRef);
};
struct D20Vec{double x=0,y=0,z=0;};
struct D20Mat{double m[3][3]={{1,0,0},{0,1,0},{0,0,1}};};
static D20Vec d20Norm(D20Vec v){double l=std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z);if(l<1e-12)return {};return {v.x/l,v.y/l,v.z/l};}
static D20Vec d20Sub(D20Vec a,D20Vec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static D20Vec d20Cross(D20Vec a,D20Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static double d20Dot(D20Vec a,D20Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static D20Vec d20Apply(const D20Mat&M,D20Vec v){return {M.m[0][0]*v.x+M.m[0][1]*v.y+M.m[0][2]*v.z,M.m[1][0]*v.x+M.m[1][1]*v.y+M.m[1][2]*v.z,M.m[2][0]*v.x+M.m[2][1]*v.y+M.m[2][2]*v.z};}
static D20Mat d20Mul(const D20Mat&A,const D20Mat&B){D20Mat C{};for(int i=0;i<3;i++)for(int j=0;j<3;j++){C.m[i][j]=0;for(int k=0;k<3;k++)C.m[i][j]+=A.m[i][k]*B.m[k][j];}return C;}
static D20Mat d20Rot(int axis,double a){D20Mat M{};double c=std::cos(a),q=std::sin(a);if(axis==0){M.m[1][1]=c;M.m[1][2]=-q;M.m[2][1]=q;M.m[2][2]=c;}else if(axis==1){M.m[0][0]=c;M.m[0][2]=q;M.m[2][0]=-q;M.m[2][2]=c;}else{M.m[0][0]=c;M.m[0][1]=-q;M.m[1][0]=q;M.m[1][1]=c;}return M;}
static const std::vector<D20Vec>&d20Vertices(){static const std::vector<D20Vec>v=[](){double p=(1+std::sqrt(5.0))/2;std::vector<D20Vec>o;for(int a:{-1,1})for(int b:{-1,1}){o.push_back({0.,double(a),b*p});o.push_back({double(a),b*p,0.});o.push_back({b*p,0.,double(a)});}return o;}();return v;}
static const std::vector<std::array<int,3>>&d20Faces(){static const std::vector<std::array<int,3>>f=[](){const auto&v=d20Vertices();std::vector<std::array<int,3>>o;auto edge=[&](int i,int j){auto d=d20Sub(v[i],v[j]);return std::abs(d20Dot(d,d)-4.0)<1e-6;};for(int i=0;i<12;i++)for(int j=i+1;j<12;j++)for(int k=j+1;k<12;k++)if(edge(i,j)&&edge(j,k)&&edge(i,k))o.push_back({i,j,k});return o;}();return f;}
static D20Mat d20RestOn(int face,double twist){const auto&v=d20Vertices();const auto&f=d20Faces();D20Vec c{};for(int i:f[std::max(0,std::min(19,face))]){c.x+=v[i].x/3.;c.y+=v[i].y/3.;c.z+=v[i].z/3.;}D20Vec n=d20Norm(c),ax=d20Norm({n.y,-n.x,1e-7});double a=std::acos(std::max(-1.0,std::min(1.0,n.z))),x=ax.x,y=ax.y,z=ax.z,C=std::cos(a),S=std::sin(a),t=1-C;D20Mat M{};M.m[0][0]=t*x*x+C;M.m[0][1]=t*x*y-S*z;M.m[0][2]=t*x*z+S*y;M.m[1][0]=t*x*y+S*z;M.m[1][1]=t*y*y+C;M.m[1][2]=t*y*z-S*x;M.m[2][0]=t*x*z-S*y;M.m[2][1]=t*y*z+S*x;M.m[2][2]=t*z*z+C;return d20Mul(d20Rot(2,twist),M);}
struct D20UIState{bool rolling=false,hover=false,hasRect=false;DWORD start=0;int frame=0;PF_Rect controlRect{};D20Mat target{};std::array<double,8>rx{},ry{};};
static std::unordered_map<PF_ContextH,D20UIState>gD20States;
static std::vector<unsigned char>d20Image(const D20Mat&M,bool bright){
 (void)bright;constexpr int N=19,SZ=19;const auto&V=d20Vertices();const auto&F=d20Faces();int ids[N*N];std::fill(ids,ids+N*N,-1);int tones[20]{};double p=(N/2.0-1.2)/1.902,cx=N/2.0,cy=N/2.0;D20Vec light=d20Norm({-.45,.7,1});std::array<std::array<double,2>,12>P{};
 for(int i=0;i<12;i++){auto q=d20Apply(M,V[i]);P[i]={{cx+q.x*p,cy-q.y*p}};}
 for(int fi=0;fi<(int)F.size();fi++){auto f=F[fi];D20Vec a=d20Apply(M,V[f[0]]),b=d20Apply(M,V[f[1]]),c=d20Apply(M,V[f[2]]);D20Vec n=d20Norm(d20Cross(d20Sub(b,a),d20Sub(c,a))),mid{(a.x+b.x+c.x)/3.,(a.y+b.y+c.y)/3.,(a.z+b.z+c.z)/3.};if(d20Dot(n,mid)<0)n={-n.x,-n.y,-n.z};if(n.z<=0)continue;double l=std::max(0.0,d20Dot(n,light));tones[fi]=std::min(4,int(std::floor(l*l*5*1.05)));auto A=P[f[0]],B=P[f[1]],C=P[f[2]];for(int y=0;y<N;y++)for(int x=0;x<N;x++){double xx=x+.5,yy=y+.5;double w0=(B[0]-A[0])*(yy-A[1])-(B[1]-A[1])*(xx-A[0]),w1=(C[0]-B[0])*(yy-B[1])-(C[1]-B[1])*(xx-B[0]),w2=(A[0]-C[0])*(yy-C[1])-(A[1]-C[1])*(xx-C[0]);if((w0>=0&&w1>=0&&w2>=0)||(w0<=0&&w1<=0&&w2<=0))ids[y*N+x]=fi;}}
 auto inside=[&](int x,int y){return x>=0&&y>=0&&x<N&&y<N&&ids[y*N+x]>=0;};for(int pass=0;pass<2;pass++)for(int q=0;q<N*N;q++){if(ids[q]<0)continue;int x=q%N,y=q/N;if(int(inside(x-1,y))+int(inside(x+1,y))+int(inside(x,y-1))+int(inside(x,y+1))<2)ids[q]=-1;}
 unsigned char rgb[N*N][4]{};const int tone[5][3]={{58,4,14},{106,10,28},{163,18,45},{216,29,63},{255,102,128}};for(int i=0;i<N*N;i++){if(ids[i]<0)continue;int x=i%N,y=i/N;bool edge=!inside(x-1,y)||!inside(x+1,y)||!inside(x,y-1)||!inside(x,y+1);bool seam=!edge&&(ids[i+1]!=ids[i]||ids[i+N]!=ids[i]);int t=edge? -1:std::max(0,tones[ids[i]]-(seam?2:0));if(t<0){rgb[i][0]=22;rgb[i][1]=2;rgb[i][2]=10;}else{rgb[i][0]=tone[t][0];rgb[i][1]=tone[t][1];rgb[i][2]=tone[t][2];}rgb[i][3]=255;}
 std::vector<unsigned char>out(SZ*SZ*4,0);for(int i=0;i<N*N;i++)if(rgb[i][3]){size_t o=size_t(i)*4;out[o]=rgb[i][2];out[o+1]=rgb[i][1];out[o+2]=rgb[i][0];out[o+3]=255;}
 return out;
}
static D20Mat d20Current(D20UIState&st){if(!st.rolling)return st.target;DWORD elapsed=GetTickCount()-st.start;int f=std::min(9,int(elapsed/83));st.frame=f;if(f>=9){st.rolling=false;return st.target;}D20Mat M{};for(int i=0;i<f&&i<8;i++)M=d20Mul(d20Mul(d20Rot(0,.7+st.rx[i]),d20Rot(1,.7+st.ry[i])),M);return M;}
static void d20Invalidate(PF_InData*in_data,PF_EventExtra*extra,const PF_Rect*rect=nullptr){if(!in_data||!in_data->pica_basicP||!extra)return;const void*p=nullptr;if(in_data->pica_basicP->AcquireSuite(kPFAppSuite,kPFAppSuiteVersion6,&p)!=kSPNoError||!p)return;auto*app=(const PFAppSuite6*)p;if(app->PF_InvalidateRect)app->PF_InvalidateRect(extra->contextH,rect?rect:&extra->effect_win.current_frame);in_data->pica_basicP->ReleaseSuite(kPFAppSuite,kPFAppSuiteVersion6);}
static void drawD20Control(PF_InData*in_data,PF_EventExtra*extra,D20UIState&st){if(!in_data||!in_data->pica_basicP||!extra)return;const void*cp=nullptr;if(in_data->pica_basicP->AcquireSuite(kPFEffectCustomUISuite,kPFEffectCustomUISuiteVersion1,&cp)!=kSPNoError||!cp)return;auto*custom=(const PF_EffectCustomUISuite1*)cp;DRAWBOT_DrawRef draw=nullptr;if(custom->PF_GetDrawingReference(extra->contextH,&draw)!=PF_Err_NONE||!draw){in_data->pica_basicP->ReleaseSuite(kPFEffectCustomUISuite,kPFEffectCustomUISuiteVersion1);return;}
 const void*dp=nullptr,*sp=nullptr,*up=nullptr;auto basic=in_data->pica_basicP;if(basic->AcquireSuite("DRAWBOT Draw Suite",1,&dp)!=kSPNoError||!dp)goto done_custom;if(basic->AcquireSuite("DRAWBOT Supplier Suite",1,&sp)!=kSPNoError||!sp)goto done_draw;if(basic->AcquireSuite("DRAWBOT Surface Suite",1,&up)!=kSPNoError||!up)goto done_supplier;
 {auto*ds=(const DragonDrawbotSuite1*)dp;auto*ss=(const DragonDrawbotSupplierSuite1*)sp;auto*us=(const DragonDrawbotSurfaceSuite1*)up;DRAWBOT_SupplierRef supplier=nullptr;DRAWBOT_SurfaceRef surface=nullptr;if(ds->GetSupplier(draw,&supplier)!=PF_Err_NONE||ds->GetSurface(draw,&surface)!=PF_Err_NONE)goto done_surface;D20Mat M=d20Current(st);auto pixels=d20Image(M,st.hover||(st.rolling&&(st.frame%2==0)));DRAWBOT_ImageRef image=nullptr;if(ss->NewImageFromBuffer(supplier,19,19,19*4,6,pixels.data(),&image)==PF_Err_NONE&&image){static const int hop[]={0,-5,-9,-11,-11,-9,-5,0,-3,0};int hf=std::max(0,std::min(9,st.frame));DRAWBOT_PointF32 pos{float(extra->effect_win.current_frame.left+8),float(extra->effect_win.current_frame.top+16+hop[hf])};us->DrawImage(surface,image,&pos,1.f);ss->ReleaseObject((DRAWBOT_ObjectRef)image);}DRAWBOT_Boolean supportsText=0;DRAWBOT_ColorRGBA tc{.92f,.86f,.89f,1.f};DRAWBOT_BrushRef brush=nullptr;DRAWBOT_FontRef font=nullptr;if(ss->SupportsText&&ss->SupportsText(supplier,&supportsText)==PF_Err_NONE&&supportsText&&ss->NewBrush(supplier,&tc,&brush)==PF_Err_NONE&&ss->NewDefaultFont(supplier,13.f,&font)==PF_Err_NONE&&brush&&font){const DRAWBOT_UTF16Char label[]={static_cast<DRAWBOT_UTF16Char>('R'),static_cast<DRAWBOT_UTF16Char>('A'),static_cast<DRAWBOT_UTF16Char>('N'),static_cast<DRAWBOT_UTF16Char>('D'),static_cast<DRAWBOT_UTF16Char>('O'),static_cast<DRAWBOT_UTF16Char>('M'),static_cast<DRAWBOT_UTF16Char>('I'),static_cast<DRAWBOT_UTF16Char>('Z'),static_cast<DRAWBOT_UTF16Char>('E'),0};DRAWBOT_PointF32 at{float(extra->effect_win.current_frame.left+35),float(extra->effect_win.current_frame.top+29)};us->DrawString(surface,brush,font,label,&at,0,0,0.f);}if(font)ss->ReleaseObject((DRAWBOT_ObjectRef)font);if(brush)ss->ReleaseObject((DRAWBOT_ObjectRef)brush);}
 done_surface:basic->ReleaseSuite("DRAWBOT Surface Suite",1);
 done_supplier:basic->ReleaseSuite("DRAWBOT Supplier Suite",1);
 done_draw:basic->ReleaseSuite("DRAWBOT Draw Suite",1);
 done_custom:basic->ReleaseSuite(kPFEffectCustomUISuite,kPFEffectCustomUISuiteVersion1);
}
static PF_Err DragonEvent(PF_InData*in_data,PF_OutData*out_data,PF_ParamDef**p,PF_EventExtra*extra){if(!extra)return PF_Err_NONE;if(extra->e_type==PF_Event_NEW_CONTEXT){auto&st=gD20States[extra->contextH];st=D20UIState{};st.target=d20RestOn(0,0.3);return PF_Err_NONE;}if(extra->e_type==PF_Event_CLOSE_CONTEXT){gD20States.erase(extra->contextH);return PF_Err_NONE;}if(extra->e_type==PF_Event_IDLE){auto it=gD20States.find(extra->contextH);if(it!=gD20States.end()&&it->second.rolling){d20Current(it->second);d20Invalidate(in_data,extra,it->second.hasRect?&it->second.controlRect:nullptr);extra->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_ALWAYS_UPDATE|PF_EO_UPDATE_NOW;}return PF_Err_NONE;}if(!extra->contextH||(**extra->contextH).w_type!=PF_Window_EFFECT)return PF_Err_NONE;if(extra->e_type==PF_Event_MOUSE_EXITED){auto it=gD20States.find(extra->contextH);if(it!=gD20States.end()&&it->second.hover){it->second.hover=false;d20Invalidate(in_data,extra,it->second.hasRect?&it->second.controlRect:nullptr);}return PF_Err_NONE;}if(extra->e_type==PF_Event_ADJUST_CURSOR&&extra->effect_win.index!=RANDOMIZE){auto it=gD20States.find(extra->contextH);if(it!=gD20States.end()&&it->second.hover){it->second.hover=false;d20Invalidate(in_data,extra,it->second.hasRect?&it->second.controlRect:nullptr);}return PF_Err_NONE;}if(extra->effect_win.index!=RANDOMIZE)return PF_Err_NONE;auto&st=gD20States[extra->contextH];st.controlRect=extra->effect_win.current_frame;st.hasRect=true;switch(extra->e_type){case PF_Event_DO_CLICK:{std::random_device rd;std::mt19937 g(rd());std::uniform_real_distribution<double>u(0.0,1.0);for(int i=0;i<8;i++){st.rx[i]=u(g);st.ry[i]=u(g);}std::uniform_int_distribution<int>face(0,19);st.target=d20RestOn(face(g),u(g)*6.283185307179586);st.start=GetTickCount();st.frame=0;st.rolling=true;randomizeNative(in_data,out_data,p);updateEngineGroups(p);out_data->out_flags|=PF_OutFlag_FORCE_RERENDER;extra->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_ALWAYS_UPDATE|PF_EO_UPDATE_NOW;d20Invalidate(in_data,extra);return PF_Err_NONE;}case PF_Event_ADJUST_CURSOR:if(!st.hover){st.hover=true;d20Invalidate(in_data,extra,&st.controlRect);}extra->u.adjust_cursor.set_cursor=PF_Cursor_HAND;return PF_Err_NONE;case PF_Event_MOUSE_EXITED:st.hover=false;d20Invalidate(in_data,extra,&st.controlRect);return PF_Err_NONE;case PF_Event_DRAW:st.controlRect=extra->effect_win.current_frame;st.hasRect=true;drawD20Control(in_data,extra,st);extra->evt_out_flags|=PF_EO_HANDLED_EVENT;return PF_Err_NONE;default:return PF_Err_NONE;}}

static void applyPreset(dragon::Settings&s,const std::string&name){auto m=parsePreset(presetObject(name));if(m.empty())return;auto st=[&](const char*k,std::string&v){auto i=m.find(k);if(i!=m.end())v=i->second;};auto nu=[&](const char*k,double&v){auto i=m.find(k);if(i!=m.end())v=std::atof(i->second.c_str());};auto bo=[&](const char*k,bool&v){auto i=m.find(k);if(i!=m.end())v=i->second=="true";};
 st("engine",s.engine);st("pxPalette",s.pxPalette);st("pxAlgo",s.pxAlgo);st("detail",s.detail);st("bloomMode",s.bloomMode);st("charset",s.charset);st("customChars",s.customChars);st("fit",s.fit);st("dither",s.dither);st("algo",s.algo);st("palette",s.palette);st("customPalette",s.customPalette);st("chroma",s.chroma);st("dropColor",s.dropColor);st("shape",s.shape);st("colorMode",s.colorMode);st("fg",s.fg);st("bg",s.bg);st("bgColor",s.bgColor);st("dispType",s.dispType);st("outline",s.outline);st("outlineColor",s.outlineColor);st("aberrationBlend",s.aberrationBlend);st("bloomBlend",s.bloomBlend);
 nu("brightness",s.brightness);nu("contrast",s.contrast);nu("gamma",s.gamma);nu("emptyBelow",s.emptyBelow);nu("alphaCut",s.alphaCut);nu("cell",s.cell);nu("aspect",s.aspect);nu("glyphScale",s.glyphScale);nu("depth",s.depth);nu("offset",s.offset);nu("ditherStrength",s.ditherStrength);nu("jitter",s.jitter);nu("glitch",s.glitch);nu("pixel",s.pixel);nu("threshold",s.threshold);nu("strength",s.strength);nu("minSize",s.minSize);nu("maxSize",s.maxSize);nu("stroke",s.stroke);nu("levels",s.levels);nu("grain",s.grain);nu("dispAmount",s.dispAmount);nu("dispScale",s.dispScale);nu("aberration",s.aberration);nu("aberrationOpacity",s.aberrationOpacity);nu("bloomRadius",s.bloomRadius);nu("bloomIntensity",s.bloomIntensity);nu("pxSize",s.pxSize);nu("colors",s.colors);nu("cleanup",s.cleanup);{auto i=m.find("seed");if(i!=m.end())s.seed=std::atoi(i->second.c_str());}{auto i=m.find("pixelRes");if(i!=m.end())s.pixelRes=std::atoi(i->second.c_str());}
 bo("invert",s.invert);bo("autoSort",s.autoSort);bo("bloom",s.bloom);
}

static PF_Err Render(PF_InData*in_data,PF_OutData*,PF_ParamDef**p,PF_LayerDef*out){if(!p||!out||!out->data||!p[INPUT_LAYER]->u.ld.data)return PF_Err_BAD_CALLBACK_PARAM;auto*src=&p[INPUT_LAYER]->u.ld;int w=std::min<int>(src->width,out->width),h=std::min<int>(src->height,out->height);dragon::Image im;im.width=w;im.height=h;im.pixels.resize(size_t(w)*h);for(int y=0;y<h;y++){auto*r=(PF_Pixel*)((char*)src->data+y*src->rowbytes);for(int x=0;x<w;x++)im.pixels[y*w+x]={r[x].red,r[x].green,r[x].blue,r[x].alpha};}
 dragon::Settings s;s.engine=pop(p,ENG)==1?"ascii":pop(p,ENG)==2?"dither":pop(p,ENG)==3?"shapes":"pixel";s.useEngineStack=true;s.asciiEnabled=ck(p,ASCII_ON);s.ditherEnabled=ck(p,DITHER_ON);s.shapesEnabled=ck(p,SHAPES_ON);s.pixelEnabled=ck(p,PIXEL_ON);static const char*cs[]={ "standard","dense","blocks","fraktur","caps","binary","hex","symbols","slashes","custom" };s.charset=cs[std::max(0,std::min(9,pop(p,CHARSET)-1))];s.cell=s.engine=="shapes"?v(p,SHAPECELL):v(p,CELL);s.asciiCell=v(p,CELL);s.shapeCell=v(p,SHAPECELL);s.asciiDither=dith(pop(p,DITHER));s.shapeDither=dith(pop(p,SHAPE_DITHER));s.asciiDitherStrength=v(p,DAMT);s.shapeDitherStrength=v(p,SHAPE_DAMT);s.aspect=v(p,ASPECT);s.depth=v(p,DEPTH);s.glyphScale=v(p,GLYPHSCALE);s.offset=v(p,OFFSET);s.pixelRes=(int)v(p,PIXELRES);s.autoSort=ck(p,AUTOSORT);s.fit=pop(p,FIT)==2?"grid":"fill";s.detail=pop(p,DETAIL)==2?"pixel":pop(p,DETAIL)==3?"full":"simple";s.jitter=v(p,JITTER);s.glitch=0;s.dither=dith(pop(p,s.engine=="shapes"?SHAPE_DITHER:DITHER));s.ditherStrength=v(p,s.engine=="shapes"?SHAPE_DAMT:DAMT);s.pixel=v(p,PIXEL);s.algo=dith(pop(p,ALGO)+1);s.palette=pals(pop(p,CPAL));s.chroma=pop(p,CHROMA)==2?"nearest":"luma";s.threshold=v(p,THRESH);s.strength=v(p,STR);
 static const char*sh[]={"dot","square","diamond","cross","ring","lineH","lineV","lineD","braille"};s.shape=sh[std::max(0,std::min(8,pop(p,SHAPE)-1))];s.minSize=v(p,MINSZ);s.maxSize=v(p,MAXSZ);s.stroke=v(p,STROKE);s.levels=v(p,LEVELS);s.colorMode=pop(p,CMODE)==2?"original":pop(p,CMODE)==3?"palette":"single";s.fg=hex(p,FG);s.bg=pop(p,BGMODE)==2?"color":"none";s.bgColor=hex(p,BGCOLOR);
 s.reverseOrder=ck(p,REVERSE_ORDER);s.randomShuffle=v(p,RANDOM_SHUFFLE);s.edgeMode=pop(p,EDGE_MODE)-1;s.edgeThreshold=v(p,EDGE_THRESHOLD);s.edgeStrokeWidth=v(p,EDGE_STROKE);s.randomSpeed=v(p,ANIM_SPEED);s.animationTime=double(in_data->current_time)/std::max(1.0,double(in_data->time_scale));s.brightness=v(p,BRIGHT);s.contrast=v(p,CONTRAST);s.gamma=v(p,GAMMA);s.emptyBelow=v(p,EMPTY);s.alphaCut=v(p,ALPHACUT);s.invert=ck(p,INVERT);s.seed=int(v(p,SEED))+int(std::floor(std::max(0.0,s.animationTime)*s.randomSpeed*12.0));s.grain=v(p,GRAIN);
 static const char*dp[]={"none","noise","wave","none"};s.dispType=dp[std::max(0,std::min(3,pop(p,DISP)-1))];s.dispAmount=v(p,DISPAMT);s.dispScale=v(p,DISPSCALE);s.aberration=v(p,ABER);s.aberrationOpacity=v(p,ABEROP);s.bloom=ck(p,BLOOM);s.bloomRadius=v(p,BLOOMRAD);s.bloomIntensity=v(p,BLOOMINT);
 s.pxSize=v(p,PXSIZE);s.pxPalette=pop(p,PXPAL)==1?"auto":pals(pop(p,PXPAL)-1);s.colors=v(p,COLORS);{int n=std::max(2,std::min(8,int(v(p,PALCOUNT))));int ids[]={CP1,CP2,CP3,CP4,CP5,CP6,CP7,CP8};s.customPalette.clear();for(int k=0;k<n;k++){if(k)s.customPalette+=" ";s.customPalette+=hex(p,ids[k]);}}s.pxAlgo=dith(pop(p,PXALGO));s.cleanup=v(p,CLEAN);s.outline=pop(p,OUTLINE)==2?"dark":pop(p,OUTLINE)==3?"color":"none";s.outlineColor=hex(p,OUTCOLOR);s.dropColor=pop(p,DROP)==2?"lightest":pop(p,DROP)==3?"darkest":"none";s.aberrationBlend=pop(p,ABBLEND)==2?"multiply":pop(p,ABBLEND)==3?"normal":"screen";s.bloomBlend=pop(p,BLEND)==2?"lighten":pop(p,BLEND)==3?"normal":"screen";bool presetHasCustomChars=false;if(pop(p,PRESET)>1){static const char*names[]={"Golden Grimoire","Pixel Crypt","Arcade Tomb","CRT Ghost","Blood Fraktur","Paper Fraktur","Green Terminal","Matrix Hex","VHS Blocks","Game Boy","Macintosh 1-bit","Synthwave","Riso Print","8-bit Hero","Game Boy Sprite","Pico Dungeon","Glitch Terminal","VHS Static","Newsprint","Braille Ghost","Crosshatch Crypt","Neon Rings","Engraving","Alien Signal","Crossword","Matrix 2","Motherboard"};const std::string&pn=std::string(names[std::max(0,std::min(26,pop(p,PRESET)-2))]);auto pm=parsePreset(presetObject(pn));presetHasCustomChars=pm.find("customChars")!=pm.end();}
 std::vector<dragon::Glyph>glyphs;std::shared_ptr<const std::vector<dragon::Glyph>>glyphCacheEntry;if(s.asciiEnabled){static const std::wstring ramps[]={L" .:-=+*#%@",L" .'^\",:;Il!i><~+_-?][}{1)(|\\/tfjrxnuvczXYUJCLQ0OZmwqpdbkhao*#MW&8%B@$",L" ░▒▓█",L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz",L"ABCDEFGHIJKLMNOPQRSTUVWXYZ",L" 01",L" 0123456789ABCDEF",L" ·:+×*#",L" .-/\\|X#"};static const wchar_t*arabicFontRel[]={L"arabic/A Massir Ballpoint.ttf",L"arabic/A Naskh Tahrir.ttf",L"arabic/Arabic_Childhood_Regular.ttf",L"arabic/Maqroo_Arabick_Regular.ttf",L"arabic/Methlama_Typeface_Black.otf",L"arabic/Milan_Titles_Black.otf",L"arabic/Rooyin_Free_Bold.ttf",L"arabic/Sponge_Arabic_Regular.otf",L"arabic/Tajarib_Typeface_Black.otf",L"arabic/Takeaway_Regular.ttf",L"arabic/Ummi_Regular_Italic.ttf",L"arabic/ZIAN_Black.ttf",L"arabic/a-arslan-wessam-a.ttf",L"arabic/a-arslan-wessam-b.ttf",L"arabic/a-bad-khat.ttf",L"arabic/afsaneh-font.ttf",L"arabic/afsaneh.ttf",L"arabic/alfont_com_Guesswhat-Exceptional.otf",L"arabic/b-shekari.ttf",L"arabic/digi-hilan.ttf",L"arabic/k-kamran.ttf",L"arabic/ka-hand-naskh-mob-v2.ttf",L"arabic/ka-hand-naskh-v2.ttf",L"arabic/nasma.ttf"};
static const wchar_t*englishFontRel[]={L"english/1942.ttf",L"english/Flame on Black.ttf",L"english/Flame on!.ttf",L"english/La Machine Company.ttf",L"english/Manga Style.ttf",L"english/Minecraft.ttf",L"english/ZAMRUDS.ttf",L"english/Zenzai Itacha.ttf",L"english/Zenzai Itache.ttf",L"english/matrix code nfi.ttf"};
static const wchar_t*symbolFontRel[]={L"weird/AstroScript-Bold.ttf",L"weird/AstroScript.ttf",L"weird/Cryptic-Zodiac.ttf",L"weird/MonsterMasher.ttf",L"weird/Mxnster-Regular.ttf",L"weird/Old_Skull_Hellron.ttf",L"weird/PWNewArrows.ttf",L"weird/Widget-Italic.ttf",L"weird/Zenzai Itachi.ttf",L"weird/fam-code.ttf",L"weird/hallheroes.ttf"};
HMODULE module=nullptr;GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&Render),&module);wchar_t mod[MAX_PATH]={};GetModuleFileNameW(module,mod,MAX_PATH);std::wstring fontRoot=pluginDir()+L"Fonts\\";
int fontCategory=std::max(1,std::min(3,pop(p,FONT_CATEGORY))),fontIndex=0;const wchar_t*fontFile=nullptr;
if(fontCategory==1){fontIndex=std::max(1,std::min(24,pop(p,FONT)))-1;fontFile=arabicFontRel[fontIndex];}
else if(fontCategory==2){fontIndex=std::max(1,std::min(10,pop(p,EN_FONT)))-1;fontFile=englishFontRel[fontIndex];}
else{fontIndex=std::max(1,std::min(11,pop(p,SYMBOL_FONT)))-1;fontFile=symbolFontRel[fontIndex];}
std::wstring fp=fontRoot+fontFile;std::wstring ramp=s.charset=="custom"?utf8Wide(s.customChars):ramps[s.charset=="standard"?0:s.charset=="dense"?1:s.charset=="blocks"?2:s.charset=="fraktur"?3:s.charset=="caps"?4:s.charset=="binary"?5:s.charset=="hex"?6:s.charset=="symbols"?7:8];if(s.charset=="custom"){std::lock_guard<std::mutex>lock(customCharsMutex);auto it=customCharsByEffect.find(in_data->effect_ref);if(it!=customCharsByEffect.end())ramp=it->second;else if(!presetHasCustomChars){std::wstring saved=loadSavedCustomChars();if(!saved.empty())ramp=saved;}}bool preserveCustomTextOrder=false;{std::lock_guard<std::mutex>lock(customCharsMutex);auto it=customTextOrderByEffect.find(in_data->effect_ref);if(it!=customTextOrderByEffect.end())preserveCustomTextOrder=it->second;}bool wholeTextMode=s.charset=="custom"&&pop(p,TEXT_MODE)==2;if(wholeTextMode)ramp.erase(std::remove_if(ramp.begin(),ramp.end(),[](wchar_t ch){return ch==L'\r'||ch==L'\n'||ch==L'\t';}),ramp.end());bool sortRamp=s.autoSort&&!preserveCustomTextOrder&&!wholeTextMode;std::wstring cacheKey=fp+L"\x1f"+ramp+L"|"+std::to_wstring(s.cell)+L"|"+std::to_wstring(s.aspect)+L"|"+std::to_wstring(s.glyphScale)+L"|"+std::to_wstring(s.pixelRes)+L"|"+std::to_wstring(sortRamp)+L"|"+std::to_wstring(pop(p,FIT))+L"|"+std::to_wstring(pop(p,DETAIL))+L"|"+std::to_wstring(pop(p,ARABIC_JOIN))+L"|"+std::to_wstring(pop(p,TEXT_MODE));{std::lock_guard<std::mutex>lock(glyphCacheMutex);auto it=glyphCache.find(cacheKey);if(it!=glyphCache.end())glyphCacheEntry=it->second;}if(!glyphCacheEntry){auto built=std::make_shared<std::vector<dragon::Glyph>>(dragon::shapeTextWindows(ramp,fp,s.cell*s.aspect,s.cell,s.glyphScale,s.fit,s.detail,s.pixelRes,sortRamp,pop(p,ARABIC_JOIN)==1,false));if(built->empty()&&fp!=L"system:Segoe UI")*built=dragon::shapeTextWindows(ramp,L"system:Segoe UI",s.cell*s.aspect,s.cell,s.glyphScale,s.fit,s.detail,s.pixelRes,s.autoSort);if(built->empty()&&fp!=L"system:Arial")*built=dragon::shapeTextWindows(ramp,L"system:Arial",s.cell*s.aspect,s.cell,s.glyphScale,s.fit,s.detail,s.pixelRes,s.autoSort);{std::lock_guard<std::mutex>lock(glyphCacheMutex);if(glyphCache.size()>=32)glyphCache.erase(glyphCache.begin());auto inserted=glyphCache.emplace(cacheKey,built);glyphCacheEntry=inserted.first->second;}}}
 auto res=s.engine=="ascii"?dragon::buildAscii(im,w,h,s,glyphCacheEntry?*glyphCacheEntry:glyphs,false):dragon::build(im,w,h,s,glyphCacheEntry?*glyphCacheEntry:glyphs);initGdi();
 auto rasterPaths=[&]()->std::vector<unsigned char>{Gdiplus::Bitmap bm(w,h,PixelFormat32bppARGB);Gdiplus::Graphics g(&bm);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);g.Clear(Gdiplus::Color(0,0,0,0));BYTE r,gg,b;for(auto&l:res.layers){if(!color(l.color,r,gg,b))continue;Gdiplus::SolidBrush br(Gdiplus::Color(255,r,gg,b));for(auto&band:l.bands){Gdiplus::GraphicsPath gp(Gdiplus::FillModeWinding);pathSvg(band.d,gp);g.FillPath(&br,&gp);}}Gdiplus::Rect rc(0,0,w,h);Gdiplus::BitmapData bd{};if(bm.LockBits(&rc,Gdiplus::ImageLockModeRead,PixelFormat32bppARGB,&bd)!=Gdiplus::Ok)return {};std::vector<unsigned char>v(size_t(w)*h*4);for(int y=0;y<h;y++)std::memcpy(v.data()+size_t(y)*w*4,(BYTE*)bd.Scan0+y*bd.Stride,size_t(w)*4);bm.UnlockBits(&bd);return v;};
 bool onlyAscii=s.asciiEnabled&&!s.ditherEnabled&&!s.shapesEnabled&&!s.pixelEnabled;std::vector<unsigned char>art=onlyAscii?rasterAsciiCells(res,glyphCacheEntry?*glyphCacheEntry:glyphs,w,h):rasterPaths();if(art.size()!=size_t(w)*h*4)return PF_Err_INTERNAL_STRUCT_DAMAGED;
 std::vector<unsigned char>buf(size_t(w)*h*4,0);BYTE br=0,bg=0,bb=0;if(s.bg=="color"&&color(s.bgColor,br,bg,bb)){for(size_t i=0;i<buf.size();i+=4){buf[i]=bb;buf[i+1]=bg;buf[i+2]=br;buf[i+3]=255;}}
 auto over=[&](unsigned char*d,const unsigned char*src,double opacity){double sa=(src[3]/255.0)*std::max(0.0,std::min(1.0,opacity));if(sa<=0)return;double da=d[3]/255.0,oa=sa+da*(1.0-sa);if(oa<=0)return;for(int c=0;c<3;c++)d[c]=(unsigned char)std::max(0.0,std::min(255.0,(src[c]*sa+d[c]*da*(1.0-sa))/oa));d[3]=(unsigned char)std::round(oa*255.0);};
 std::vector<unsigned char>blur(buf.size(),0);
 auto boxBlurArt=[&](int rad){rad=std::max(1,std::min(90,rad));std::vector<unsigned char>src=art,tmp(src.size());for(int pass=0;pass<2;pass++){if(pass==0){for(int y=0;y<h;y++){unsigned sums[4]={0,0,0,0};int count=0;for(int k=0;k<=rad&&k<w;k++){size_t j=(size_t(y)*w+k)*4;for(int q=0;q<4;q++)sums[q]+=src[j+q];count++;}for(int x=0;x<w;x++){size_t j=(size_t(y)*w+x)*4;for(int q=0;q<4;q++)tmp[j+q]=(unsigned char)(sums[q]/std::max(1,count));int remove=x-rad;if(remove>=0){size_t z=(size_t(y)*w+remove)*4;for(int q=0;q<4;q++)sums[q]-=src[z+q];count--;}int add=x+rad+1;if(add<w){size_t z=(size_t(y)*w+add)*4;for(int q=0;q<4;q++)sums[q]+=src[z+q];count++;}}}}else{for(int x=0;x<w;x++){unsigned sums[4]={0,0,0,0};int count=0;for(int k=0;k<=rad&&k<h;k++){size_t j=(size_t(k)*w+x)*4;for(int q=0;q<4;q++)sums[q]+=src[j+q];count++;}for(int y=0;y<h;y++){size_t j=(size_t(y)*w+x)*4;for(int q=0;q<4;q++)tmp[j+q]=(unsigned char)(sums[q]/std::max(1,count));int remove=y-rad;if(remove>=0){size_t z=(size_t(remove)*w+x)*4;for(int q=0;q<4;q++)sums[q]-=src[z+q];count--;}int add=y+rad+1;if(add<h){size_t z=(size_t(add)*w+x)*4;for(int q=0;q<4;q++)sums[q]+=src[z+q];count++;}}}}src.swap(tmp);}return src;};
 if(s.bloom&&s.bloomIntensity>0){auto addBloomLayer=[&](int radius,double amount){auto layer=boxBlurArt(radius);for(double alpha=amount;alpha>0.001;alpha-=1.0){double opacity=std::min(1.0,alpha);for(size_t i=0;i<blur.size();i+=4)over(&blur[i],&layer[i],opacity);}};addBloomLayer(int(std::round(s.bloomRadius)),s.bloomIntensity);addBloomLayer(int(std::round(s.bloomRadius*3.0)),s.bloomIntensity*.6);}
 if(s.bloom&&s.bloomIntensity>0&&s.bloomBlend=="normal"){for(size_t i=0;i<buf.size();i+=4)over(&buf[i],&blur[i],1.0);}
 if(s.aberration>0){double opacity=std::max(0.0,std::min(1.0,s.aberrationOpacity));int d=std::max(1,int(std::round(s.aberration)));auto tint=[&](int shift,BYTE rr,BYTE gr,BYTE bl){for(int y=0;y<h;y++)for(int x=0;x<w;x++){int sx=x+shift;if(sx<0||sx>=w)continue;size_t si=(size_t(y)*w+sx)*4,di=(size_t(y)*w+x)*4;double a=(art[si+3]/255.0)*opacity;if(a<=0)continue;BYTE src[3]={bl,gr,rr};double da=buf[di+3]/255.0;for(int q=0;q<3;q++){double base=buf[di+q],blend=src[q];if(da>0){if(s.aberrationBlend=="screen")blend=255.0-(255.0-base)*(255.0-src[q])/255.0;else if(s.aberrationBlend=="multiply")blend=base*src[q]/255.0;}buf[di+q]=(unsigned char)std::max(0.0,std::min(255.0,base*(1.0-a)+blend*a));}buf[di+3]=(unsigned char)std::round((a+da*(1.0-a))*255.0);}};tint(d,0,255,255);tint(-d,255,0,51);}
 for(size_t i=0;i<buf.size();i+=4)over(&buf[i],&art[i],1.0);
 if(s.bloom&&s.bloomIntensity>0&&s.bloomBlend!="normal"){for(size_t i=0;i<buf.size();i+=4){double a=blur[i+3]/255.0;if(a<=0)continue;for(int q=0;q<3;q++){double base=buf[i+q],glow=blur[i+q],blend=glow;if(s.bloomBlend=="screen")blend=255.0-(255.0-base)*(255.0-glow)/255.0;else if(s.bloomBlend=="lighten")blend=std::max(base,glow);buf[i+q]=(unsigned char)std::max(0.0,std::min(255.0,base*(1.0-a)+blend*a));}double da=buf[i+3]/255.0;buf[i+3]=(unsigned char)std::round((a+da*(1.0-a))*255.0);}}
 for(int y=0;y<h;y++){auto*dst=(PF_Pixel*)((char*)out->data+y*out->rowbytes);for(int x=0;x<w;x++){size_t i=(size_t(y)*w+x)*4;dst[x].blue=buf[i];dst[x].green=buf[i+1];dst[x].red=buf[i+2];dst[x].alpha=buf[i+3];}}return PF_Err_NONE;}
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
        case PF_Cmd_EVENT:
            // Keep AE event dispatch inert while using a standard PF button for Randomize.
            // The manually declared Drawbot ABI was not safe to invoke across AE 23 contexts.
            return PF_Err_NONE;
        case PF_Cmd_RENDER:
            return Render(i, o, p, l);
        default:
            return PF_Err_NONE;
    }
}
