#include "GradientStudio.h"
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <sstream>
#include <array>
#include <stdexcept>
#include <iterator>
#include <fstream>
#include <map>
#include <vector>
#include <windows.h>
#include <commdlg.h>

namespace dragon_ui {
static std::vector<GradientData> gImportedGradients;
static int gImportedPage=0;
static int gImportedSelected=-1;
static int gImportedHover=-1;
static size_t gBaseGradientCount=0;
static int gOpacitySelected=0;
static bool gLibraryLoaded=false;
static std::wstring libraryFile(){
    wchar_t app[MAX_PATH]={};DWORD n=GetEnvironmentVariableW(L"APPDATA",app,MAX_PATH);
    std::wstring dir=n&&n<MAX_PATH?std::wstring(app):L".";
    if(n&&n<MAX_PATH){dir+=L"\\DRAGON";CreateDirectoryW(dir.c_str(),nullptr);}
    return dir+L"\\DRAGON_ImportedGradients.bin";
}
static void saveImportedLibrary(){
    const std::wstring path=libraryFile();std::ofstream out(path,std::ios::binary|std::ios::trunc);
    if(!out)return;const size_t first=std::min(gBaseGradientCount,gImportedGradients.size());const uint32_t count=static_cast<uint32_t>(gImportedGradients.size()-first);
    out.write(reinterpret_cast<const char*>(&count),sizeof(count));
    if(count)out.write(reinterpret_cast<const char*>(gImportedGradients.data()+first),std::streamsize(count*sizeof(GradientData)));
}
static void loadImportedLibrary(){
    if(gLibraryLoaded)return;gLibraryLoaded=true;
    std::ifstream in(libraryFile(),std::ios::binary);if(!in)return;
    uint32_t count=0;in.read(reinterpret_cast<char*>(&count),sizeof(count));
    if(!in||count>100000)return;
    std::vector<GradientData> loaded(count);
    if(count)in.read(reinterpret_cast<char*>(loaded.data()),std::streamsize(count*sizeof(GradientData)));
    if(!in)return;
    for(const auto& g:loaded)if(g.version==kArbVersion&&g.count>=kMinStops&&g.count<=kMaxStops&&g.opacityCount>=2&&g.opacityCount<=kMaxStops)gImportedGradients.push_back(g);
    if(!gImportedGradients.empty()&&gImportedSelected<0)gImportedSelected=0;
}

struct ColorEditState { float r=0,g=0,b=0; HWND fields[7]{}; bool accepted=false; };
static void setEditText(HWND h,const wchar_t* value){SetWindowTextW(h,value);}
static LRESULT CALLBACK colorEditProc(HWND h,UINT msg,WPARAM w,LPARAM l){
    auto* st=reinterpret_cast<ColorEditState*>(GetWindowLongPtrW(h,GWLP_USERDATA));
    if(msg==WM_NCCREATE){auto* cs=reinterpret_cast<CREATESTRUCTW*>(l);st=static_cast<ColorEditState*>(cs->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(st));}
    if(msg==WM_CREATE&&st){
        const wchar_t* labels[]={L"HEX",L"R",L"G",L"B",L"H",L"S",L"V"};
        wchar_t values[7][32]{};
        swprintf_s(values[0],L"#%02X%02X%02X",int(Clamp01(st->r)*255.f+.5f),int(Clamp01(st->g)*255.f+.5f),int(Clamp01(st->b)*255.f+.5f));
        swprintf_s(values[1],L"%d",int(Clamp01(st->r)*255.f+.5f));swprintf_s(values[2],L"%d",int(Clamp01(st->g)*255.f+.5f));swprintf_s(values[3],L"%d",int(Clamp01(st->b)*255.f+.5f));
        float mx=std::max(st->r,std::max(st->g,st->b)),mn=std::min(st->r,std::min(st->g,st->b)),d=mx-mn,hh=0;
        if(d>1e-6f){if(mx==st->r)hh=60.f*std::fmod((st->g-st->b)/d,6.f);else if(mx==st->g)hh=60.f*((st->b-st->r)/d+2.f);else hh=60.f*((st->r-st->g)/d+4.f);if(hh<0)hh+=360.f;}
        swprintf_s(values[4],L"%.1f",hh);swprintf_s(values[5],L"%.1f",mx<=0?0:d/mx*100.f);swprintf_s(values[6],L"%.1f",mx*100.f);
        for(int i=0;i<7;++i){int y=18+i*31;CreateWindowExW(0,L"STATIC",labels[i],WS_CHILD|WS_VISIBLE,18,y+3,45,22,h,nullptr,GetModuleHandleW(nullptr),nullptr);st->fields[i]=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",values[i],WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_AUTOHSCROLL,70,y,145,25,h,(HMENU)(INT_PTR)(200+i),GetModuleHandleW(nullptr),nullptr);}
        const wchar_t* buttons[]={L"Apply HEX",L"Apply RGB",L"Apply HSB",L"Cancel"};const int ids[]={300,301,302,IDCANCEL};
        for(int i=0;i<4;++i)CreateWindowExW(0,L"BUTTON",buttons[i],WS_CHILD|WS_VISIBLE|WS_TABSTOP|(i==0?BS_DEFPUSHBUTTON:0),230,18+i*48,125,32,h,(HMENU)(INT_PTR)ids[i],GetModuleHandleW(nullptr),nullptr);
        return 0;
    }
    if(msg==WM_COMMAND&&st){
        int id=LOWORD(w);wchar_t b[64]{};
        if(id>=300&&id<=302){
            if(id==300){GetWindowTextW(st->fields[0],b,64);if(b[0]==L'#')++b[0];wchar_t* end=nullptr;unsigned long v=wcstoul(b,&end,16);if(end==b||*end)return 0;st->r=float((v>>16)&255)/255.f;st->g=float((v>>8)&255)/255.f;st->b=float(v&255)/255.f;}
            if(id==301){long v[3]{};for(int i=0;i<3;++i){GetWindowTextW(st->fields[i+1],b,64);v[i]=wcstol(b,nullptr,10);}st->r=Clamp01(float(v[0])/255.f);st->g=Clamp01(float(v[1])/255.f);st->b=Clamp01(float(v[2])/255.f);}
            if(id==302){float v[3]{};for(int i=0;i<3;++i){GetWindowTextW(st->fields[i+4],b,64);v[i]=float(wcstod(b,nullptr));}float hue=std::fmod(v[0],360.f);if(hue<0)hue+=360.f;float sat=Clamp01(v[1]/100.f),val=Clamp01(v[2]/100.f),c=val*sat,x=c*(1.f-std::fabs(std::fmod(hue/60.f,2.f)-1.f)),m=val-c,rr=0,gg=0,bb=0;if(hue<60){rr=c;gg=x;}else if(hue<120){rr=x;gg=c;}else if(hue<180){gg=c;bb=x;}else if(hue<240){gg=x;bb=c;}else if(hue<300){rr=x;bb=c;}else{rr=c;bb=x;}st->r=rr+m;st->g=gg+m;st->b=bb+m;}
            st->accepted=true;DestroyWindow(h);return 0;
        }
        if(id==IDCANCEL){DestroyWindow(h);return 0;}
    }
    if(msg==WM_CLOSE){DestroyWindow(h);return 0;}
    return DefWindowProcW(h,msg,w,l);
}
static bool editColorDialog(float& r,float& g,float& b){
    static bool registered=false;if(!registered){WNDCLASSW wc{};wc.lpfnWndProc=colorEditProc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"DRAGON_GradientColorEditor";wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);RegisterClassW(&wc);registered=true;}
    HWND owner=GetForegroundWindow();ColorEditState st;st.r=r;st.g=g;st.b=b;
    HWND h=CreateWindowExW(WS_EX_DLGMODALFRAME,L"DRAGON_GradientColorEditor",L"Gradient Stop — HEX / RGB / HSB",WS_CAPTION|WS_SYSMENU|WS_POPUP|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,390,270,owner,nullptr,GetModuleHandleW(nullptr),&st);
    if(!h)return false;if(owner)EnableWindow(owner,FALSE);ShowWindow(h,SW_SHOW);UpdateWindow(h);
    MSG msg{};while(IsWindow(h)&&GetMessageW(&msg,nullptr,0,0)>0){if(!IsDialogMessageW(h,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}
    if(owner){EnableWindow(owner,TRUE);SetForegroundWindow(owner);}if(st.accepted){r=st.r;g=st.g;b=st.b;}return st.accepted;
}

static PF_Err AcquireDrawbotSuites(PF_InData* in_data, DRAWBOT_Suites* db) {
    if(!in_data || !in_data->pica_basicP || !db) return PF_Err_INTERNAL_STRUCT_DAMAGED;
    std::memset(db,0,sizeof(*db));
    SPErr e=in_data->pica_basicP->AcquireSuite(kDRAWBOT_DrawSuite,kDRAWBOT_DrawSuite_Version1,(const void**)&db->drawbot_suiteP);
    if(!e)e=in_data->pica_basicP->AcquireSuite(kDRAWBOT_SupplierSuite,kDRAWBOT_SupplierSuite_Version1,(const void**)&db->supplier_suiteP);
    if(!e)e=in_data->pica_basicP->AcquireSuite(kDRAWBOT_SurfaceSuite,kDRAWBOT_SurfaceSuite_Version2,(const void**)&db->surface_suiteP);
    if(!e)e=in_data->pica_basicP->AcquireSuite(kDRAWBOT_PathSuite,kDRAWBOT_PathSuite_Version1,(const void**)&db->path_suiteP);
    if(e){
        if(db->path_suiteP)in_data->pica_basicP->ReleaseSuite(kDRAWBOT_PathSuite,kDRAWBOT_PathSuite_Version1);
        if(db->surface_suiteP)in_data->pica_basicP->ReleaseSuite(kDRAWBOT_SurfaceSuite,kDRAWBOT_SurfaceSuite_Version2);
        if(db->supplier_suiteP)in_data->pica_basicP->ReleaseSuite(kDRAWBOT_SupplierSuite,kDRAWBOT_SupplierSuite_Version1);
        if(db->drawbot_suiteP)in_data->pica_basicP->ReleaseSuite(kDRAWBOT_DrawSuite,kDRAWBOT_DrawSuite_Version1);
        std::memset(db,0,sizeof(*db));
    }
    return (PF_Err)e;
}
static void ReleaseDrawbotSuites(PF_InData* in_data, DRAWBOT_Suites* db) {
    if(!in_data || !in_data->pica_basicP || !db) return;
    if(db->path_suiteP)in_data->pica_basicP->ReleaseSuite(kDRAWBOT_PathSuite,kDRAWBOT_PathSuite_Version1);
    if(db->surface_suiteP)in_data->pica_basicP->ReleaseSuite(kDRAWBOT_SurfaceSuite,kDRAWBOT_SurfaceSuite_Version2);
    if(db->supplier_suiteP)in_data->pica_basicP->ReleaseSuite(kDRAWBOT_SupplierSuite,kDRAWBOT_SupplierSuite_Version1);
    if(db->drawbot_suiteP)in_data->pica_basicP->ReleaseSuite(kDRAWBOT_DrawSuite,kDRAWBOT_DrawSuite_Version1);
    std::memset(db,0,sizeof(*db));
}
static PF_Handle NewHandle(PF_InData* in_data) { return PF_NEW_HANDLE(sizeof(GradientData)); }

PF_Err CreateDefault(PF_InData* in_data, PF_OutData*, PF_ArbitraryH* out) {
    if(!in_data || !out) return PF_Err_INTERNAL_STRUCT_DAMAGED;
    PF_Handle h=NewHandle(in_data); if(!h) return PF_Err_OUT_OF_MEMORY;
    auto* g=static_cast<GradientData*>(PF_LOCK_HANDLE(h));
    if(!g){PF_DISPOSE_HANDLE(h);return PF_Err_OUT_OF_MEMORY;}
    std::memset(g,0,sizeof(*g));
    g->version=kArbVersion; g->geometry=0; g->smoothness=100; g->count=5; g->opacityCount=2; g->selected=0;
    g->stops[0]={0,.5f,.035f,.025f,.12f,1};
    g->stops[1]={.25f,.5f,.22f,.035f,.31f,1};
    g->stops[2]={.5f,.5f,.72f,.08f,.24f,1};
    g->stops[3]={.75f,.5f,.98f,.38f,.12f,1};
    g->stops[4]={1,.5f,1,.91f,.53f,1};
    g->opacity[0]={0,.5f,1}; g->opacity[1]={1,.5f,1};
    *out=h; PF_UNLOCK_HANDLE(h); return PF_Err_NONE;
}
static PF_Err CopyArb(PF_InData* in_data,const PF_ArbitraryH* src,PF_ArbitraryH* dst) {
    if(!src||!dst||!*src||!*dst)return PF_Err_NONE;
    void* a=PF_LOCK_HANDLE(*src); void* b=PF_LOCK_HANDLE(*dst);
    if(!a||!b){if(a)PF_UNLOCK_HANDLE(*src);if(b)PF_UNLOCK_HANDLE(*dst);return PF_Err_OUT_OF_MEMORY;}
    std::memcpy(b,a,sizeof(GradientData)); PF_UNLOCK_HANDLE(*src);PF_UNLOCK_HANDLE(*dst);return PF_Err_NONE;
}
static PF_Err CompareArb(PF_InData* in_data,const PF_ArbitraryH* aH,const PF_ArbitraryH* bH,PF_ArbCompareResult* result) {
    if(!result)return PF_Err_INTERNAL_STRUCT_DAMAGED;
    *result=PF_ArbCompare_NOT_EQUAL;
    auto* a=static_cast<GradientData*>(PF_LOCK_HANDLE(*aH));
    auto* b=static_cast<GradientData*>(PF_LOCK_HANDLE(*bH));
    if(a&&b&&std::memcmp(a,b,sizeof(GradientData))==0)*result=PF_ArbCompare_EQUAL;
    if(a)PF_UNLOCK_HANDLE(*aH);if(b)PF_UNLOCK_HANDLE(*bH);return PF_Err_NONE;
}
PF_Err HandleArbitrary(PF_InData* in_data,PF_OutData* out,PF_ParamDef**,PF_LayerDef*,PF_ArbParamsExtra* ex) {
    if(!ex)return PF_Err_NONE;
    switch(ex->which_function){
    case PF_Arbitrary_NEW_FUNC:
        if(ex->u.new_func_params.refconPV!=kArbRefcon)return PF_Err_INTERNAL_STRUCT_DAMAGED;
        return CreateDefault(in_data,out,ex->u.new_func_params.arbPH);
    case PF_Arbitrary_DISPOSE_FUNC:
        if(ex->u.dispose_func_params.refconPV==kArbRefcon)PF_DISPOSE_HANDLE(ex->u.dispose_func_params.arbH);
        return PF_Err_NONE;
    case PF_Arbitrary_COPY_FUNC:
        if(ex->u.copy_func_params.refconPV==kArbRefcon){
            PF_Err e=CreateDefault(in_data,out,ex->u.copy_func_params.dst_arbPH);
            if(e==PF_Err_NONE)e=CopyArb(in_data,&ex->u.copy_func_params.src_arbH,ex->u.copy_func_params.dst_arbPH);
            return e;
        } return PF_Err_NONE;
    case PF_Arbitrary_FLAT_SIZE_FUNC:
        *ex->u.flat_size_func_params.flat_data_sizePLu=sizeof(GradientData); return PF_Err_NONE;
    case PF_Arbitrary_FLATTEN_FUNC:
        if(ex->u.flatten_func_params.buf_sizeLu==sizeof(GradientData)){
            void* p=PF_LOCK_HANDLE(ex->u.flatten_func_params.arbH);
            if(!p)return PF_Err_OUT_OF_MEMORY;
            std::memcpy(ex->u.flatten_func_params.flat_dataPV,p,sizeof(GradientData));
            PF_UNLOCK_HANDLE(ex->u.flatten_func_params.arbH);
        } return PF_Err_NONE;
    case PF_Arbitrary_UNFLATTEN_FUNC:
        if(ex->u.unflatten_func_params.buf_sizeLu==sizeof(GradientData)){
            PF_Handle h=NewHandle(in_data); if(!h)return PF_Err_OUT_OF_MEMORY;
            void* p=PF_LOCK_HANDLE(h); if(!p){PF_DISPOSE_HANDLE(h);return PF_Err_OUT_OF_MEMORY;}
            std::memcpy(p,ex->u.unflatten_func_params.flat_dataPV,sizeof(GradientData));
            *ex->u.unflatten_func_params.arbPH=h; PF_UNLOCK_HANDLE(h);
        } return PF_Err_NONE;
    case PF_Arbitrary_COMPARE_FUNC:
        return CompareArb(in_data,&ex->u.compare_func_params.a_arbH,&ex->u.compare_func_params.b_arbH,ex->u.compare_func_params.compareP);
    case PF_Arbitrary_INTERP_FUNC:
        if(ex->u.interp_func_params.refconPV==kArbRefcon){
            PF_Err e=CreateDefault(in_data,out,ex->u.interp_func_params.interpPH); if(e!=PF_Err_NONE)return e;
            auto* l=static_cast<GradientData*>(PF_LOCK_HANDLE(ex->u.interp_func_params.left_arbH));
            auto* r=static_cast<GradientData*>(PF_LOCK_HANDLE(ex->u.interp_func_params.right_arbH));
            auto* o=static_cast<GradientData*>(PF_LOCK_HANDLE(*ex->u.interp_func_params.interpPH));
            if(l&&r&&o){*o=*l;if(l->count==r->count){float t=(float)ex->u.interp_func_params.tF;for(int i=0;i<l->count;++i){o->stops[i].position=l->stops[i].position+(r->stops[i].position-l->stops[i].position)*t;o->stops[i].r=l->stops[i].r+(r->stops[i].r-l->stops[i].r)*t;o->stops[i].g=l->stops[i].g+(r->stops[i].g-l->stops[i].g)*t;o->stops[i].b=l->stops[i].b+(r->stops[i].b-l->stops[i].b)*t;o->stops[i].a=l->stops[i].a+(r->stops[i].a-l->stops[i].a)*t;}}}
            if(l)PF_UNLOCK_HANDLE(ex->u.interp_func_params.left_arbH);if(r)PF_UNLOCK_HANDLE(ex->u.interp_func_params.right_arbH);if(o)PF_UNLOCK_HANDLE(*ex->u.interp_func_params.interpPH);
        } return PF_Err_NONE;
    default:return PF_Err_NONE;
    }
}
static float StopX(const PF_Rect* f,float p){return float(f->left+10)+p*float(f->right-f->left-20);}
static PF_Err Draw(PF_InData* in_data,PF_OutData* out,PF_ParamDef* params[],PF_EventExtra* ex) {
    if(ex->effect_win.area!=PF_EA_CONTROL||(*ex->contextH)->w_type!=PF_Window_EFFECT||ex->effect_win.index!=kGradientUiParam)return PF_Err_NONE;
    DRAWBOT_DrawRef dr=nullptr; DRAWBOT_Suites db{};
    PF_Err err=AcquireDrawbotSuites(in_data,&db);
    PF_EffectCustomUISuite2* cui=nullptr;
    if(!err)err=(PF_Err)in_data->pica_basicP->AcquireSuite(kPFEffectCustomUISuite,kPFEffectCustomUISuiteVersion2,(const void**)&cui);
    if(!err&&cui){err=cui->PF_GetDrawingReference(ex->contextH,&dr);in_data->pica_basicP->ReleaseSuite(kPFEffectCustomUISuite,kPFEffectCustomUISuiteVersion2);}
    if(err||!dr){ReleaseDrawbotSuites(in_data,&db);return err;}
    DRAWBOT_SupplierRef supplier=nullptr;DRAWBOT_SurfaceRef surface=nullptr;
    err=db.drawbot_suiteP->GetSupplier(dr,&supplier);if(!err)err=db.drawbot_suiteP->GetSurface(dr,&surface);
    if(err){ReleaseDrawbotSuites(in_data,&db);return err;}
    const PF_Rect* f=&ex->effect_win.current_frame;
    DRAWBOT_ColorRGBA bg{.105f,.11f,.125f,1}; DRAWBOT_RectF32 panel{float(f->left),float(f->top),float(f->right-f->left),float(f->bottom-f->top)};
    db.surface_suiteP->PaintRect(surface,&bg,&panel);
    auto* g=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));
    if(g){
        const float left=float(f->left+10),top=float(f->top+10),width=float(f->right-f->left-20),height=30;
        for(int x=0;x<160;++x){
            float r,gg,b;Sample(g,float(x)/159.f,&r,&gg,&b);DRAWBOT_ColorRGBA c{r,gg,b,1};
            DRAWBOT_BrushRef br=nullptr;DRAWBOT_PathRef path=nullptr;
            if(!db.supplier_suiteP->NewBrush(supplier,&c,&br)&&!db.supplier_suiteP->NewPath(supplier,&path)){
                DRAWBOT_RectF32 rect{left+width*x/160.f,top,width/160.f+1,height};db.path_suiteP->AddRect(path,&rect);db.surface_suiteP->FillPath(surface,br,path,kDRAWBOT_FillType_Default);
            }
            if(path)db.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)path);
            if(br)db.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)br);
        }
        for(int i=0;i<g->count;++i){
            float x=StopX(f,g->stops[i].position);DRAWBOT_ColorRGBA c{g->stops[i].r,g->stops[i].g,g->stops[i].b,1},edge{1,1,1,1};
            DRAWBOT_PathRef path=nullptr;DRAWBOT_BrushRef br=nullptr;DRAWBOT_PenRef pen=nullptr;
            if(!db.supplier_suiteP->NewPath(supplier,&path)){
                db.path_suiteP->MoveTo(path,x,top+height);db.path_suiteP->LineTo(path,x-6,top+height+14);db.path_suiteP->LineTo(path,x+6,top+height+14);db.path_suiteP->Close(path);
                db.supplier_suiteP->NewBrush(supplier,&c,&br);db.supplier_suiteP->NewPen(supplier,&edge,i==g->selected?2.f:1.f,&pen);
                if(br)db.surface_suiteP->FillPath(surface,br,path,kDRAWBOT_FillType_Default);
                if(pen)db.surface_suiteP->StrokePath(surface,pen,path);
            }
            if(pen)db.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)pen);if(br)db.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)br);if(path)db.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)path);
        }

        // Native HSV picker and 12 gradient-family thumbnails.
        auto paintCell=[&](float x,float y,float w,float h,float rr,float gg,float bb){
            DRAWBOT_ColorRGBA cc{Clamp01(rr),Clamp01(gg),Clamp01(bb),1}; DRAWBOT_BrushRef brush=nullptr; DRAWBOT_PathRef pth=nullptr;
            if(!db.supplier_suiteP->NewBrush(supplier,&cc,&brush)&&!db.supplier_suiteP->NewPath(supplier,&pth)){
                DRAWBOT_RectF32 rc{x,y,w,h}; db.path_suiteP->AddRect(pth,&rc); db.surface_suiteP->FillPath(surface,brush,pth,kDRAWBOT_FillType_Default);
            }
            if(pth)db.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)pth); if(brush)db.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)brush);
        };
        auto hsvToRgb=[](float h,float s,float v,float& r,float& gg,float& b){
            float c=v*s,x=c*(1.f-std::fabs(std::fmod(h/60.f,2.f)-1.f)),m=v-c;r=gg=b=0;
            if(h<60){r=c;gg=x;}else if(h<120){r=x;gg=c;}else if(h<180){gg=c;b=x;}else if(h<240){gg=x;b=c;}else if(h<300){r=x;b=c;}else{r=c;b=x;}r+=m;gg+=m;b+=m;
        };
        const float px=left,py=top+58.f,sw=116.f,sh=112.f;
        if(g->selected>=0&&g->selected<g->count){
            const Stop& st=g->stops[g->selected];float mx=std::max(st.r,std::max(st.g,st.b)),mn=std::min(st.r,std::min(st.g,st.b)),d=mx-mn,h=0;
            if(d>1e-6f){if(mx==st.r)h=60.f*std::fmod((st.g-st.b)/d,6.f);else if(mx==st.g)h=60.f*((st.b-st.r)/d+2.f);else h=60.f*((st.r-st.g)/d+4.f);if(h<0)h+=360.f;}
            for(int yy=0;yy<16;++yy)for(int xx=0;xx<24;++xx){float r,gg,b;hsvToRgb(h,float(xx)/23.f,1.f-float(yy)/15.f,r,gg,b);paintCell(px+xx*sw/24.f,py+yy*sh/16.f,sw/24.f+1,sh/16.f+1,r,gg,b);}
            for(int yy=0;yy<64;++yy){float r,gg,b;hsvToRgb(float(yy)*360.f/64.f,1,1,r,gg,b);paintCell(px+122.f,py+yy*sh/64.f,13.f,sh/64.f+1,r,gg,b);}
        }
        static const float family[12][4][3]={
          {{.02f,.01f,.08f},{.20f,.03f,.28f},{.75f,.08f,.35f},{1,.72f,.30f}},{{.02f,.05f,.12f},{.08f,.30f,.52f},{.45f,.65f,.78f},{.92f,.95f,1}},{{.02f,.02f,.08f},{.15f,.05f,.42f},{.05f,.75f,.85f},{1,.25f,.55f}},{{.03f,.04f,.02f},{.15f,.35f,.08f},{.55f,.70f,.16f},{.85f,.90f,.45f}},{{.12f,.02f,.08f},{.45f,.04f,.18f},{.85f,.22f,.20f},{1,.72f,.48f}},{{.02f,.02f,.05f},{.18f,.12f,.28f},{.42f,.35f,.55f},{.82f,.75f,.82f}},{{.01f,.06f,.08f},{.02f,.32f,.38f},{.15f,.72f,.65f},{.72f,.95f,.82f}},{{.02f,.02f,.03f},{.30f,.18f,.12f},{.70f,.42f,.20f},{.95f,.78f,.45f}},{{.02f,.02f,.02f},{.35f,.35f,.38f},{.68f,.68f,.70f},{.96f,.96f,.94f}},{{.02f,.02f,.08f},{.10f,.18f,.48f},{.45f,.12f,.55f},{.95f,.30f,.55f}},{{.03f,.02f,.12f},{.25f,.08f,.45f},{.65f,.25f,.62f},{.98f,.72f,.82f}},{{.01f,.04f,.08f},{.02f,.35f,.55f},{.10f,.72f,.78f},{.78f,.95f,.88f}}
        };
        // Compact sample palettes remain visible above; the complete imported
        // Photoshop library is shown as a pageable 6x5 visual preset grid below.
        for(int n=0;n<12;++n){
            float xx=left+158.f+(n%3)*109.f,yy=py+(n/3)*31.f;
            if(gImportedGradients.empty()){
                for(int k=0;k<4;++k)paintCell(xx+k*25.f,yy,25.f,23.f,family[n][k][0],family[n][k][1],family[n][k][2]);
            }
        }
        if(!gImportedGradients.empty()){
            constexpr int perPage=30, cols=6, rows=5;
            const int pages=(int(gImportedGradients.size())+perPage-1)/perPage;
            const int page=std::min(gImportedPage,std::max(0,pages-1));
            const float gridY=top+356.f, cellW=width/float(cols), cellH=25.f;
            for(int n=0;n<perPage;++n){
                const int index=page*perPage+n;if(index>=int(gImportedGradients.size()))break;
                const int col=n%cols,row=n/cols;const float xx=left+col*cellW,yy=gridY+row*cellH;
                const GradientData& preset=gImportedGradients[index];
                const bool hovered=(index==gImportedHover);
                const float drawW=(cellW-3.f)*(hovered?1.045f:1.f);
                const float drawH=18.f*(hovered?1.22f:1.f);
                const float drawX=xx+(cellW-3.f-drawW)*.5f;
                const float drawY=yy+(18.f-drawH)*.5f;
                for(int k=0;k<24;++k){float rr,gg,bb;Sample(&preset,float(k)/23.f,&rr,&gg,&bb);paintCell(drawX+k*drawW/24.f,drawY,drawW/24.f+1.f,drawH,rr,gg,bb);}
                if(index==gImportedSelected){paintCell(drawX,drawY,drawW,2.f,1.f,.78f,.22f);paintCell(drawX,drawY+drawH-2.f,drawW,2.f,1.f,.78f,.22f);}
                else if(hovered){paintCell(drawX,drawY,drawW,1.f,1.f,1.f,1.f);paintCell(drawX,drawY+drawH-1.f,drawW,1.f,1.f,1.f,1.f);}
            }
            paintCell(left,top+486.f,48.f,20.f,.22f,.25f,.31f);
            paintCell(left+width-48.f,top+486.f,48.f,20.f,.22f,.25f,.31f);
            const float progress=float(page+1)/float(std::max(1,pages));
            paintCell(left+52.f,top+493.f,(width-104.f)*progress,6.f,.30f,.62f,.84f);
        }
        // Opacity stop track, geometry selector, and smoothness control.
        const float oy=top+228.f;
        paintCell(left,oy,width,10.f,.24f,.25f,.28f);
        for(int x=0;x<120;++x){
            float alpha=float(x)/119.f, checker=(x/8)%2?.36f:.58f;
            paintCell(left+x*width/120.f,oy, width/120.f+1.f,10.f,
                checker*(1.f-alpha)+.12f*alpha,checker*(1.f-alpha)+.12f*alpha,checker*(1.f-alpha)+.12f*alpha);
        }
        for(int i=0;i<g->opacityCount;++i){
            float sx=left+g->opacity[i].position*width;
            paintCell(sx-3.f,oy+11.f,6.f,9.f,
                i==gOpacitySelected?1.f:.72f,i==gOpacitySelected?.72f:.76f,i==gOpacitySelected?.18f:.82f);
        }
        const float alphaY=top+250.f;
        paintCell(left,alphaY,width,6.f,.22f,.23f,.26f);
        if(gOpacitySelected>=0&&gOpacitySelected<g->opacityCount)
            paintCell(left,alphaY,width*Clamp01(g->opacity[gOpacitySelected].opacity),6.f,.30f,.66f,.82f);
        const float gy=top+258.f;
        for(int i=0;i<5;++i)paintCell(left+i*(width/5.f),gy,width/5.f-3.f,20.f,
            g->geometry==i?.30f:.17f,g->geometry==i?.48f:.20f,g->geometry==i?.70f:.24f);
        const float sy=top+293.f;
        paintCell(left,sy,width,7.f,.22f,.23f,.26f);
        paintCell(left,sy,width*Clamp01(float(g->smoothness)/100.f),7.f,.28f,.62f,.86f);
        paintCell(left+width*Clamp01(float(g->smoothness)/100.f)-3.f,sy-3.f,6.f,13.f,.92f,.94f,.98f);
        const float cy=top+320.f;
        paintCell(left,cy,72.f,18.f,.28f,.32f,.40f);
        if(g->selected>=0&&g->selected<g->count)paintCell(left+76.f,cy,24.f,18.f,g->stops[g->selected].r,g->stops[g->selected].g,g->stops[g->selected].b);
        PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);
    }
    ReleaseDrawbotSuites(in_data,&db);ex->evt_out_flags|=PF_EO_HANDLED_EVENT;return PF_Err_NONE;
}
static PF_Err Click(PF_InData* in_data,PF_OutData*,PF_ParamDef* params[],PF_EventExtra* ex) {
    if(ex->effect_win.area!=PF_EA_CONTROL||ex->effect_win.index!=kGradientUiParam)return PF_Err_NONE;
    auto* g=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));if(!g)return PF_Err_NONE;
    const PF_Rect* f=&ex->effect_win.current_frame;float x=float(ex->u.do_click.screen_point.h),y=float(ex->u.do_click.screen_point.v);
    float left=float(f->left+10),right=float(f->right-10),top=float(f->top+10),bottom=top+44;int hit=-1;
    if(y>=top+30&&y<=bottom)for(int i=0;i<g->count;++i)if(std::fabs(x-StopX(f,g->stops[i].position))<9){hit=i;break;}

    bool dirty=false,drag=false;int dragIndex=-1;
    if(y>=top+320.f&&y<=top+342.f&&x>=left&&x<=left+105.f&&g->selected>=0&&g->selected<g->count){
        Stop& st=g->stops[g->selected];float rr=st.r,gg=st.g,bb=st.b;
        PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);
        if(editColorDialog(rr,gg,bb)){auto* edit=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));if(edit&&edit->selected>=0&&edit->selected<edit->count){edit->stops[edit->selected].r=rr;edit->stops[edit->selected].g=gg;edit->stops[edit->selected].b=bb;PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;return PF_Err_NONE;}}
        return PF_Err_NONE;
    }
    const float opacityY=top+228.f;
    if(y>=opacityY-3.f&&y<=opacityY+11.f&&x>=left&&x<=right){
        int hitOpacity=-1;
        for(int i=0;i<g->opacityCount;++i)if(std::fabs(x-(left+g->opacity[i].position*(right-left)))<9.f){hitOpacity=i;break;}
        if(hitOpacity>=0){gOpacitySelected=hitOpacity;drag=true;dragIndex=-(hitOpacity+1);}
        else if(g->opacityCount<kMaxStops){
            float t=Clamp01((x-left)/(right-left));int idx=0;
            while(idx<g->opacityCount&&g->opacity[idx].position<t)++idx;
            for(int j=g->opacityCount;j>idx;--j)g->opacity[j]=g->opacity[j-1];
            g->opacity[idx]={t,.5f,1.f};++g->opacityCount;gOpacitySelected=idx;
            dirty=true;drag=true;dragIndex=-(idx+1);
        }
        if(dirty||drag){PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);if(dirty)params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;ex->u.do_click.send_drag=TRUE;ex->u.do_click.continue_refcon[1]=dragIndex;ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;return PF_Err_NONE;}
    }
    if(y>=top+249.f&&y<=top+257.f&&x>=left&&x<=right&&gOpacitySelected>=0&&gOpacitySelected<g->opacityCount){
        g->opacity[gOpacitySelected].opacity=Clamp01((x-left)/(right-left));dirty=true;
    }
    if(y>=top+258.f&&y<=top+280.f&&x>=left&&x<=right){
        g->geometry=std::max(0,std::min(4,int((x-left)/std::max(1.f,(right-left)/5.f))));dirty=true;
    }
    if(y>=top+290.f&&y<=top+310.f&&x>=left&&x<=right){
        g->smoothness=int(Clamp01((x-left)/(right-left))*100.f+.5f);dirty=true;
    }
    // Full visual preset browser: 30 thumbnails per page, Photoshop-style swatches.
    if(!gImportedGradients.empty()&&y>=top+486.f&&y<=top+510.f&&x>=left&&x<=right){
        const int pages=(int(gImportedGradients.size())+29)/30;
        if(x<left+48.f)gImportedPage=std::max(0,gImportedPage-1);
        else if(x>right-48.f)gImportedPage=std::min(std::max(0,pages-1),gImportedPage+1);
        ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;
        PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);
        return PF_Err_NONE;
    }
    if(!gImportedGradients.empty()&&y>=top+356.f&&y<top+481.f&&x>=left&&x<=right){
        const int col=std::max(0,std::min(5,int((x-left)/((right-left)/6.f))));
        const int row=std::max(0,std::min(4,int((y-(top+356.f))/25.f)));
        const int index=gImportedPage*30+row*6+col;
        if(index>=0&&index<int(gImportedGradients.size())){
            *g=gImportedGradients[index];gImportedSelected=index;dirty=true;
            PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);
            params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;
            ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;
            return PF_Err_NONE;
        }
    }
    // The picker edits the active stop; the hue rail and SV square are live controls.
    if(g->selected>=0&&g->selected<g->count&&y>=top+58.f&&y<=top+170.f&&x>=left&&x<=left+151.f){
        Stop& st=g->stops[g->selected];float mx=std::max(st.r,std::max(st.g,st.b)),mn=std::min(st.r,std::min(st.g,st.b)),d=mx-mn,h=0;
        if(d>1e-6f){if(mx==st.r)h=60.f*std::fmod((st.g-st.b)/d,6.f);else if(mx==st.g)h=60.f*((st.b-st.r)/d+2.f);else h=60.f*((st.r-st.g)/d+4.f);if(h<0)h+=360.f;}
        float sat=mx<=0?0:d/mx,val=mx;
        if(x<=left+116.f){sat=Clamp01((x-left)/116.f);val=1.f-Clamp01((y-(top+58.f))/112.f);}
        else h=Clamp01((y-(top+58.f))/112.f)*360.f;
        float c=val*sat,xx=c*(1.f-std::fabs(std::fmod(h/60.f,2.f)-1.f)),m=val-c,r=0,gg=0,b=0;
        if(h<60){r=c;gg=xx;}else if(h<120){r=xx;gg=c;}else if(h<180){gg=c;b=xx;}else if(h<240){gg=xx;b=c;}else if(h<300){r=xx;b=c;}else{r=c;b=xx;}
        st.r=r+m;st.g=gg+m;st.b=b+m;dirty=true;
    }else if(gImportedGradients.empty()&&y>=top+58.f&&y<=top+58.f+4.f*31.f&&x>=left+158.f&&x<=left+158.f+3.f*109.f){
        static const float family[12][4][3]={
          {{.02f,.01f,.08f},{.20f,.03f,.28f},{.75f,.08f,.35f},{1,.72f,.30f}},{{.02f,.05f,.12f},{.08f,.30f,.52f},{.45f,.65f,.78f},{.92f,.95f,1}},{{.02f,.02f,.08f},{.15f,.05f,.42f},{.05f,.75f,.85f},{1,.25f,.55f}},{{.03f,.04f,.02f},{.15f,.35f,.08f},{.55f,.70f,.16f},{.85f,.90f,.45f}},{{.12f,.02f,.08f},{.45f,.04f,.18f},{.85f,.22f,.20f},{1,.72f,.48f}},{{.02f,.02f,.05f},{.18f,.12f,.28f},{.42f,.35f,.55f},{.82f,.75f,.82f}},{{.01f,.06f,.08f},{.02f,.32f,.38f},{.15f,.72f,.65f},{.72f,.95f,.82f}},{{.02f,.02f,.03f},{.30f,.18f,.12f},{.70f,.42f,.20f},{.95f,.78f,.45f}},{{.02f,.02f,.02f},{.35f,.35f,.38f},{.68f,.68f,.70f},{.96f,.96f,.94f}},{{.02f,.02f,.08f},{.10f,.18f,.48f},{.45f,.12f,.55f},{.95f,.30f,.55f}},{{.03f,.02f,.12f},{.25f,.08f,.45f},{.65f,.25f,.62f},{.98f,.72f,.82f}},{{.01f,.04f,.08f},{.02f,.35f,.55f},{.10f,.72f,.78f},{.78f,.95f,.88f}}
        };
        int col=std::max(0,std::min(2,int((x-(left+158.f))/109.f))),row=std::max(0,std::min(3,int((y-(top+58.f))/31.f))),n=row*3+col;
        const int libraryIndex=gImportedPage*12+n;
        if(!gImportedGradients.empty()&&libraryIndex<int(gImportedGradients.size())){*g=gImportedGradients[libraryIndex];}
        else {g->count=4;g->selected=0;for(int k=0;k<4;++k)g->stops[k]={(float)k/3.f,.5f,family[n][k][0],family[n][k][1],family[n][k][2],1.f};}
        dirty=true;
    }
    if(dirty){PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;return PF_Err_NONE;}
    if(hit>=0&&(ex->u.do_click.modifiers&PF_Mod_OPT_ALT_KEY)&&g->count>kMinStops){
        for(int i=hit;i<g->count-1;++i)g->stops[i]=g->stops[i+1];--g->count;g->selected=std::min(g->selected,g->count-1);dirty=true;
    }else if(hit>=0){g->selected=hit;drag=true;dragIndex=hit;}
    else if(x>=left&&x<=right&&y>=top&&y<=top+30&&g->count<kMaxStops){
        float t=Clamp01((x-left)/(right-left)),r,gg,b;Sample(g,t,&r,&gg,&b);int idx=0;while(idx<g->count&&g->stops[idx].position<t)++idx;for(int j=g->count;j>idx;--j)g->stops[j]=g->stops[j-1];g->stops[idx]={t,.5f,r,gg,b,1};++g->count;g->selected=idx;dirty=true;drag=true;dragIndex=idx;
    }
    PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);
    if(dirty)params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;
    if(dirty||drag){}
    if(drag){ex->u.do_click.send_drag=TRUE;ex->u.do_click.continue_refcon[1]=dragIndex;}
    ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;return PF_Err_NONE;
}
static PF_Err Drag(PF_InData* in_data,PF_OutData*,PF_ParamDef* params[],PF_EventExtra* ex) {
    if(ex->effect_win.area!=PF_EA_CONTROL||ex->effect_win.index!=kGradientUiParam)return PF_Err_NONE;
    int idx=(int)ex->u.do_click.continue_refcon[1];auto* g=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));if(!g)return PF_Err_NONE;
    bool changed=false;const PF_Rect* f=&ex->effect_win.current_frame;
    const float t=Clamp01((float(ex->u.do_click.screen_point.h)-float(f->left+10))/float(std::max<int>(1,int(f->right-f->left-20))));
    if(idx<0){int oi=-idx-1;if(oi>=0&&oi<g->opacityCount){float lo=oi?g->opacity[oi-1].position+.001f:0.f;float hi=oi+1<g->opacityCount?g->opacity[oi+1].position-.001f:1.f;g->opacity[oi].position=std::max(lo,std::min(hi,t));changed=true;}}
    else if(idx<g->count){float lo=idx?g->stops[idx-1].position+.001f:0;float hi=idx+1<g->count?g->stops[idx+1].position-.001f:1;g->stops[idx].position=std::max(lo,std::min(hi,t));changed=true;}
    PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);
    if(changed)params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;
    ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;return PF_Err_NONE;
}
PF_Err HandleEvent(PF_InData* in_data,PF_OutData* out,PF_ParamDef* params[],PF_LayerDef*,PF_EventExtra* ex) {
    if(!ex)return PF_Err_NONE;
    if(ex->e_type==PF_Event_ADJUST_CURSOR && ex->effect_win.area==PF_EA_CONTROL &&
       ex->effect_win.index==kGradientUiParam && !gImportedGradients.empty()){
        const PF_Rect* f=&ex->effect_win.current_frame;
        const float x=float(ex->u.adjust_cursor.screen_point.h), y=float(ex->u.adjust_cursor.screen_point.v);
        const float left=float(f->left+10), right=float(f->right-10), top=float(f->top+356);
        int hover=-1;
        if(x>=left&&x<=right&&y>=top&&y<top+125.f){
            const int col=std::max(0,std::min(5,int((x-left)/((right-left)/6.f))));
            const int row=std::max(0,std::min(4,int((y-top)/25.f)));
            const int index=gImportedPage*30+row*6+col;
            if(index>=0&&index<int(gImportedGradients.size()))hover=index;
        }
        if(hover!=gImportedHover){
            gImportedHover=hover;
            ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;
        }
        if(hover>=0)ex->u.adjust_cursor.set_cursor=PF_Cursor_FINGER_POINTER;
        return PF_Err_NONE;
    }
    switch(ex->e_type){case PF_Event_DRAW:return Draw(in_data,out,params,ex);case PF_Event_DO_CLICK:return Click(in_data,out,params,ex);case PF_Event_DRAG:return Drag(in_data,out,params,ex);default:return PF_Err_NONE;}
}
std::string PaletteHex(PF_InData* in_data,PF_ParamDef** params) {
    if(!params||!params[kGradientUiParam]||!params[kGradientUiParam]->u.arb_d.value)return {};
    auto* g=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));if(!g)return {};
    std::ostringstream out;
    // Resample the editable gradient uniformly so stop positions and midpoint values
    // are represented by the actual DRAGON palette instead of treating every stop equally.
    constexpr int kPaletteSamples=32;
    for(int i=0;i<kPaletteSamples;++i){
        float rr=0,gg=0,bb=0;Sample(g,float(i)/float(kPaletteSamples-1),&rr,&gg,&bb);
        char h[8];std::snprintf(h,sizeof(h),"#%02X%02X%02X",int(Clamp01(rr)*255+.5f),int(Clamp01(gg)*255+.5f),int(Clamp01(bb)*255+.5f));
        if(i)out<<' ';out<<h;
    }
    PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);return out.str();
}
}


namespace dragon_ui {
namespace {
struct GrdValue {
    enum Kind { Empty, Number, String, Object, List } kind=Empty;
    double number=0;
    std::string text, classId;
    std::map<std::string,GrdValue> fields;
    std::vector<GrdValue> items;
};
class GrdReader {
    const std::vector<unsigned char>& b; size_t p=0;
public:
    explicit GrdReader(const std::vector<unsigned char>& bytes):b(bytes){}
    size_t pos()const{return p;}
    void need(size_t n){if(n>b.size()-std::min(p,b.size()))throw std::runtime_error("truncated GRD descriptor");}
    std::vector<unsigned char> take(size_t n){need(n);std::vector<unsigned char> x(b.begin()+p,b.begin()+p+n);p+=n;return x;}
    uint8_t u8(){need(1);return b[p++];}
    uint16_t u16(){need(2);uint16_t v=(uint16_t(b[p])<<8)|b[p+1];p+=2;return v;}
    int16_t i16(){return (int16_t)u16();}
    uint32_t u32(){need(4);uint32_t v=(uint32_t(b[p])<<24)|(uint32_t(b[p+1])<<16)|(uint32_t(b[p+2])<<8)|b[p+3];p+=4;return v;}
    int32_t i32(){return (int32_t)u32();}
    int64_t i64(){uint64_t v=0;for(int i=0;i<8;i++)v=(v<<8)|u8();return (int64_t)v;}
    double f64(){uint64_t bits=(uint64_t)i64();double v;std::memcpy(&v,&bits,sizeof(v));return v;}
    std::string rawString(size_t n){auto x=take(n);return std::string(x.begin(),x.end());}
    std::string ident(){uint32_t n=u32();return n?rawString(n):rawString(4);}
    std::string unicode(){uint32_t n=u32();if(n>100000)throw std::runtime_error("unreasonable GRD string");std::string out;for(uint32_t i=0;i<n;i++){uint16_t c=u16();if(c<0x80)out.push_back(char(c));else if(c<0x800){out.push_back(char(0xC0|(c>>6)));out.push_back(char(0x80|(c&63)));}else{out.push_back(char(0xE0|(c>>12)));out.push_back(char(0x80|((c>>6)&63)));out.push_back(char(0x80|(c&63)));}}return out;}
};
static GrdValue readDescriptor(GrdReader& r,int depth);
static GrdValue readValue(GrdReader& r,const std::string& type,int depth){
    if(depth>64)throw std::runtime_error("GRD nesting too deep");
    GrdValue v;
    if(type=="bool"){v.kind=GrdValue::Number;v.number=r.u8()?1:0;}
    else if(type=="long"){v.kind=GrdValue::Number;v.number=r.i32();}
    else if(type=="comp"){v.kind=GrdValue::Number;v.number=(double)r.i64();}
    else if(type=="doub"){v.kind=GrdValue::Number;v.number=r.f64();}
    else if(type=="UntF"){r.take(4);v.kind=GrdValue::Number;v.number=r.f64();}
    else if(type=="enum"){r.ident();v.kind=GrdValue::String;v.text=r.ident();}
    else if(type=="TEXT"){v.kind=GrdValue::String;v.text=r.unicode();}
    else if(type=="Objc"||type=="GlbO"||type==" ob "){v=readDescriptor(r,depth+1);}
    else if(type=="VlLs"){v.kind=GrdValue::List;uint32_t n=r.u32();if(n>100000)throw std::runtime_error("GRD list too large");v.items.reserve(n);for(uint32_t i=0;i<n;i++)v.items.push_back(readValue(r,r.rawString(4),depth+1));}
    else if(type=="type"||type=="GlbC"||type=="Clss"){v.kind=GrdValue::String;v.text=r.ident();}
    else if(type=="alis"||type=="tdta"||type=="Pth "){uint32_t n=r.u32();r.take(n);}
    else if(type=="ObAr"){v.kind=GrdValue::List;uint32_t n=r.u32();if(n>100000)throw std::runtime_error("GRD object array too large");for(uint32_t i=0;i<n;i++)v.items.push_back(readDescriptor(r,depth+1));}
    else throw std::runtime_error("unsupported GRD value type: "+type);
    return v;
}
static GrdValue readDescriptor(GrdReader& r,int depth){
    if(depth>64)throw std::runtime_error("GRD descriptor nesting too deep");
    GrdValue v;v.kind=GrdValue::Object;v.text=r.unicode();v.classId=r.ident();uint32_t n=r.u32();if(n>100000)throw std::runtime_error("too many GRD descriptor entries");
    for(uint32_t i=0;i<n;i++){std::string key=r.ident();std::string type=r.rawString(4);v.fields.emplace(key,readValue(r,type,depth+1));}
    return v;
}
static const GrdValue* field(const GrdValue& v,const char* key){auto i=v.fields.find(key);return i==v.fields.end()?nullptr:&i->second;}
static double number(const GrdValue& v,double fallback=0){return v.kind==GrdValue::Number&&std::isfinite(v.number)?v.number:fallback;}
static std::string stringValue(const GrdValue* v){return v&&v->kind==GrdValue::String?v->text:std::string();}
static double fieldNumber(const GrdValue& v,const char* key,double fallback=0){auto p=field(v,key);return p?number(*p,fallback):fallback;}
static std::array<double,3> hsvRgb(double h,double s,double v){
    h=std::fmod(h,360.0);if(h<0)h+=360.0;s=std::max(0.0,std::min(1.0,s));v=std::max(0.0,std::min(1.0,v));
    double c=v*s,x=c*(1-std::fabs(std::fmod(h/60.0,2.0)-1)),m=v-c;double r=0,g=0,b=0;
    if(h<60){r=c;g=x;}else if(h<120){r=x;g=c;}else if(h<180){g=c;b=x;}else if(h<240){g=x;b=c;}else if(h<300){r=x;b=c;}else{r=c;b=x;}
    return {r+m,g+m,b+m};
}
static bool grdColor(const GrdValue& c,float& r,float& g,float& b){
    auto n=[&](const char*k,double d=0){return fieldNumber(c,k,d);};
    std::array<double,3> rgb{};
    if(c.classId=="RGBC")rgb={n("Rd  "),n("Grn "),n("Bl  ")};
    else if(c.classId=="HSBC"){rgb=hsvRgb(n("H   "),n("Strt")/100.0,n("Brgh")/100.0);for(auto&x:rgb)x*=255.0;}
    else if(c.classId=="Grsc"){double x=255.0*(1.0-n("Gry ")/100.0);rgb={x,x,x};}
    else if(c.classId=="CMYC"){double C=n("Cyn ")/100.0,M=n("Mgnt")/100.0,Y=n("Ylw ")/100.0,K=n("Blck")/100.0;rgb={255*(1-C)*(1-K),255*(1-M)*(1-K),255*(1-Y)*(1-K)};}
    else return false;
    r=float(std::max(0.0,std::min(255.0,rgb[0]))/255.0);g=float(std::max(0.0,std::min(255.0,rgb[1]))/255.0);b=float(std::max(0.0,std::min(255.0,rgb[2]))/255.0);return true;
}
static bool parseGrd(const std::vector<unsigned char>& bytes,std::vector<GradientData>& parsed){
    GrdReader r(bytes);if(r.rawString(4)!="8BGR"||r.u16()!=5||r.u32()!=16)return false;
    GrdValue root=readDescriptor(r,0);auto list=field(root,"GrdL");if(!list||list->kind!=GrdValue::List)return false;
    for(const auto& entry:list->items){
        auto g=field(entry,"Grad");if(!g||g->kind!=GrdValue::Object)continue;
        auto form=field(g->fields.count("GrdF")?*field(*g,"GrdF"):GrdValue(),"value");
        (void)form;
        auto format=field(*g,"GrdF");if(format&&stringValue(format)=="ClNs")continue;
        GradientData candidate{};candidate.version=kArbVersion;{std::string gt=stringValue(format);candidate.geometry=gt=="Rdl "?1:gt=="Angl"?2:gt=="Rflc"?3:gt=="Dmnd"?4:0;}candidate.smoothness=(A_long)std::max(0.0,std::min(100.0,fieldNumber(*g,"Intr",4096)/4096.0*100.0));
        auto colors=field(*g,"Clrs");if(colors&&colors->kind==GrdValue::List){
            for(const auto& stop:colors->items){
                if(candidate.count>=kMaxStops)break;
                double pos=std::max(0.0,std::min(4096.0,fieldNumber(stop,"Lctn",0)))/4096.0;
                double mid=std::max(0.0,std::min(100.0,fieldNumber(stop,"Mdpn",50)))/100.0;
                float rr=0,gg=0,bb=0;auto type=field(stop,"Type");std::string kind=stringValue(type);
                if(kind=="FrgC"){rr=gg=bb=0;}
                else if(kind=="BckC"){rr=gg=bb=1;}
                else{auto color=field(stop,"Clr ");if(!color||!grdColor(*color,rr,gg,bb))continue;}
                candidate.stops[candidate.count++]={float(pos),float(std::max(.001,std::min(.999,mid))),rr,gg,bb,1};
            }
        }
        if(candidate.count<2)continue;
        std::sort(candidate.stops,candidate.stops+candidate.count,[](const Stop&a,const Stop&b){return a.position<b.position;});
        auto trans=field(*g,"Trns");
        if(trans&&trans->kind==GrdValue::List){
            for(const auto& stop:trans->items){
                if(candidate.opacityCount>=kMaxStops)break;
                double pos=std::max(0.0,std::min(4096.0,fieldNumber(stop,"Lctn",0)))/4096.0;
                double mid=std::max(.001,std::min(.999,fieldNumber(stop,"Mdpn",50)/100.0));
                double opacity=fieldNumber(stop,"Opct",100);auto op=field(stop,"Opct");if(op&&op->kind==GrdValue::Number&&op->number<=1.0)opacity=op->number*100.0;
                candidate.opacity[candidate.opacityCount++]={float(pos),float(mid),float(std::max(0.0,std::min(100.0,opacity))/100.0)};
            }
        }
        if(candidate.opacityCount<2){candidate.opacityCount=2;candidate.opacity[0]={0,.5f,1};candidate.opacity[1]={1,.5f,1};}
        else std::sort(candidate.opacity,candidate.opacity+candidate.opacityCount,[](const OpacityStop&a,const OpacityStop&b){return a.position<b.position;});
        candidate.selected=0;parsed.push_back(candidate);
    }
    return !parsed.empty();
}
}
PF_Err ImportGrd(PF_InData* in_data,PF_OutData* out_data,PF_ParamDef** params,bool append){
    if(!in_data||!out_data||!params||!params[kGradientUiParam])return PF_Err_BAD_CALLBACK_PARAM;
    wchar_t path[32768]={};OPENFILENAMEW ofn{};ofn.lStructSize=sizeof(ofn);ofn.hwndOwner=GetActiveWindow();ofn.lpstrFilter=L"Photoshop Gradient Files (*.grd)\0*.grd\0All Files (*.*)\0*.*\0\0";ofn.lpstrTitle=append?L"Import Additional Photoshop Gradients":L"More Presets — Load 500 Photoshop Gradients";ofn.lpstrFile=path;ofn.nMaxFile=32768;ofn.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_EXPLORER|OFN_ALLOWMULTISELECT;
    if(!GetOpenFileNameW(&ofn))return PF_Err_NONE;
    try{
        std::vector<std::wstring> paths;
        wchar_t* cursor=path;std::wstring first=cursor;cursor+=first.size()+1;
        if(*cursor==L'\0')paths.push_back(first);
        else{const std::wstring folder=first;while(*cursor){std::wstring name=cursor;paths.push_back(folder+L"\\"+name);cursor+=name.size()+1;}}
        std::vector<std::vector<GradientData>> perFile;
        for(const auto& selectedPath:paths){
            std::ifstream file(selectedPath,std::ios::binary);if(!file)continue;
            std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)),std::istreambuf_iterator<char>());
            if(bytes.empty()||bytes.size()>64u*1024u*1024u)continue;
            std::vector<GradientData> parsed;if(parseGrd(bytes,parsed))perFile.push_back(std::move(parsed));
        }
        // Build a balanced 500-item sampler: take one gradient at a time from
        // each selected GRD collection so every source file contributes.
        std::vector<GradientData> imported;
        if(append){
            for(auto& collection:perFile)imported.insert(imported.end(),collection.begin(),collection.end());
            if(imported.empty())return PF_Err_BAD_CALLBACK_PARAM;
        }else{
            constexpr size_t kTargetGradientCount=500;
            imported.reserve(kTargetGradientCount);
            for(size_t round=0;imported.size()<kTargetGradientCount;++round){
                bool added=false;
                for(const auto& collection:perFile){
                    if(round<collection.size()){imported.push_back(collection[round]);added=true;if(imported.size()==kTargetGradientCount)break;}
                }
                if(!added)break;
            }
            if(imported.size()!=kTargetGradientCount)return PF_Err_BAD_CALLBACK_PARAM;
        }
        auto* current=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));if(!current)return PF_Err_OUT_OF_MEMORY;
        if(append){
            loadImportedLibrary();
            gImportedGradients.insert(gImportedGradients.end(),imported.begin(),imported.end());
            saveImportedLibrary();
            if(gImportedSelected<0&&!gImportedGradients.empty())gImportedSelected=0;
        }else{std::vector<GradientData> savedExtras;const size_t first=std::min(gBaseGradientCount,gImportedGradients.size());savedExtras.assign(gImportedGradients.begin()+first,gImportedGradients.end());gImportedGradients=std::move(imported);gBaseGradientCount=gImportedGradients.size();gImportedGradients.insert(gImportedGradients.end(),savedExtras.begin(),savedExtras.end());gImportedSelected=0;}
        gImportedPage=0;gImportedHover=-1;
        if(!gImportedGradients.empty())*current=gImportedGradients[gImportedSelected>=0?gImportedSelected:0];
        PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);
        params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;
        out_data->out_flags|=PF_OutFlag_FORCE_RERENDER;
        return PF_Err_NONE;
    }catch(...){return PF_Err_BAD_CALLBACK_PARAM;}
}

} // namespace dragon_ui
namespace dragon_ui {
PF_Err RemoveImported(PF_InData* in_data,PF_OutData*,PF_ParamDef** params){
    if(!params||!params[kGradientUiParam])return PF_Err_BAD_CALLBACK_PARAM;
    loadImportedLibrary();
    if(gImportedGradients.empty()||gImportedSelected<static_cast<int>(gBaseGradientCount)||gImportedSelected>=static_cast<int>(gImportedGradients.size()))return PF_Err_NONE;
    gImportedGradients.erase(gImportedGradients.begin()+gImportedSelected);
    if(gImportedGradients.empty()){gImportedSelected=-1;gImportedPage=0;}
    else{gImportedSelected=std::min(gImportedSelected,static_cast<int>(gImportedGradients.size())-1);gImportedPage=gImportedSelected/30;}
    gImportedHover=-1;saveImportedLibrary();
    auto* current=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));
    if(!current)return PF_Err_OUT_OF_MEMORY;
    if(gImportedSelected>=0)*current=gImportedGradients[gImportedSelected];
    PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);
    params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;
    return PF_Err_NONE;
}
}
