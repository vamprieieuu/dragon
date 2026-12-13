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
#include <limits>
#include <vector>
#include <windows.h>
#include <commdlg.h>

namespace dragon_ui {
static std::vector<GradientData> gImportedGradients;
static std::vector<std::string> gImportedNames;
static int gImportedPage=0;
static int gPresetPage=0;
static int gUserPage=0;
static int gImportedSelected=-1;
static int gImportedHover=-1;
static int gSelectedOpacity=0;
static size_t gBaseGradientCount=0;
static bool gLibraryLoaded=false;
static constexpr uint32_t kImportedLibraryMagic=0x33475244u;
static std::wstring libraryFile(){
    wchar_t app[MAX_PATH]={};DWORD n=GetEnvironmentVariableW(L"APPDATA",app,MAX_PATH);
    std::wstring dir=n&&n<MAX_PATH?std::wstring(app):L".";
    if(n&&n<MAX_PATH){dir+=L"\\DRAGON";CreateDirectoryW(dir.c_str(),nullptr);}
    return dir+L"\\DRAGON_ImportedGradients.bin";
}
static std::wstring libraryNamesFile(){std::wstring p=libraryFile();p+=L".names";return p;}
static void saveImportedLibrary(){
    const std::wstring path=libraryFile();std::ofstream out(path,std::ios::binary|std::ios::trunc);
    if(!out)return;const size_t first=std::min(gBaseGradientCount,gImportedGradients.size());const uint32_t count=static_cast<uint32_t>(gImportedGradients.size()-first);
    const uint32_t magic=kImportedLibraryMagic;out.write(reinterpret_cast<const char*>(&magic),sizeof(magic));
    out.write(reinterpret_cast<const char*>(&count),sizeof(count));
    if(count)out.write(reinterpret_cast<const char*>(gImportedGradients.data()+first),std::streamsize(count*sizeof(GradientData)));
    std::ofstream names(libraryNamesFile(),std::ios::binary|std::ios::trunc);
    for(size_t i=0;i<count;++i){std::string name=i<gImportedNames.size()?gImportedNames[i]:std::to_string(i+1);names<<name<<"\n";}
}
static void loadImportedLibrary(){
    if(gLibraryLoaded)return;gLibraryLoaded=true;
    std::ifstream in(libraryFile(),std::ios::binary);if(!in)return;
    uint32_t magic=0,count=0;in.read(reinterpret_cast<char*>(&magic),sizeof(magic));
    if(!in)return;
    if(magic!=kImportedLibraryMagic){
        in.close();std::ofstream reset(libraryFile(),std::ios::binary|std::ios::trunc);
        const uint32_t empty=0;reset.write(reinterpret_cast<const char*>(&kImportedLibraryMagic),sizeof(kImportedLibraryMagic));reset.write(reinterpret_cast<const char*>(&empty),sizeof(empty));
        std::ofstream names(libraryNamesFile(),std::ios::binary|std::ios::trunc);return;
    }
    in.read(reinterpret_cast<char*>(&count),sizeof(count));
    if(!in||count>100000)return;
    std::vector<GradientData> loaded(count);
    if(count)in.read(reinterpret_cast<char*>(loaded.data()),std::streamsize(count*sizeof(GradientData)));
    if(!in)return;
    std::vector<std::string> names;std::ifstream nameIn(libraryNamesFile(),std::ios::binary);std::string name;while(std::getline(nameIn,name))names.push_back(name);
    for(uint32_t i=0;i<count;++i){const auto&g=loaded[i];if(g.version==kArbVersion&&g.count>=kMinStops&&g.count<=kMaxStops&&g.opacityCount>=2&&g.opacityCount<=kMaxStops){gImportedGradients.push_back(g);gImportedNames.push_back(i<names.size()&&!names[i].empty()?names[i]:std::to_string(gImportedNames.size()+1));}}
    if(!gImportedGradients.empty()&&gImportedSelected<0)gImportedSelected=0;
}
static bool gBuiltInGenerated=false;
static int gLibraryGroup=0;
static std::map<PF_ArbitraryH,int> gMainPaletteGroups;
static std::map<PF_ArbitraryH,GradientData> gMainPaletteBackups;
static GradientData gMainPaletteData{};
struct MainPalette { const char* name; int count; const char* colors[16]; };
static const MainPalette kMainPalettes[]={
 {"Mono",2,{"#000000","#ffffff"}},
 {"Gray 4",4,{"#000000","#555555","#aaaaaa","#ffffff"}},
 {"Gray 8",8,{"#000000","#242424","#494949","#6d6d6d","#929292","#b6b6b6","#dbdbdb","#ffffff"}},
 {"Game Boy",4,{"#0f380f","#306230","#8bac0f","#9bbc0f"}},
 {"CGA 0",4,{"#000000","#00aa00","#aa0000","#aa5500"}},
 {"CGA 1",4,{"#000000","#00aaaa","#aa00aa","#aaaaaa"}},
 {"Pico-8",16,{"#000000","#1d2b53","#7e2553","#008751","#ab5236","#5f574f","#c2c3c7","#fff1e8","#ff004d","#ffa300","#ffec27","#00e436","#29adff","#83769c","#ff77a8","#ffccaa"}},
 {"RGB 3",8,{"#000000","#ff0000","#00ff00","#0000ff","#ffff00","#00ffff","#ff00ff","#ffffff"}},
 {"Sepia",4,{"#2b1d0e","#6b4f2a","#b08d57","#e8d5b0"}},
 {"Risograph",5,{"#1a1a1a","#0078bf","#ff48b0","#ffe800","#f2efe6"}},
 {"Cyber",6,{"#0d0221","#261447","#ff3864","#2de2e6","#f6019d","#ffffff"}},
 {"Monitor Glow",2,{"#222323","#f0f6f0"}},
 {"Game Boy DMG",4,{"#0f380f","#306230","#8bac0f","#9bbc0f"}},
 {"Oil 6",6,{"#fbf5ef","#f2d3ab","#c69fa5","#8b6d9c","#494d7e","#272744"}},
 {"Retrotronic",5,{"#392b35","#7a9c96","#486b7f","#d1bfb0","#bb474f"}},
 {"Gothic Bit",8,{"#0e0e12","#1a1a24","#333346","#535373","#8080a4","#a6a6bf","#c1c1d2","#e6e6ec"}},
 {"Curiosities",6,{"#46425e","#15788c","#00b9be","#ffeecc","#ffb0a3","#ff6973"}},
 {"CGA Palette 1",4,{"#000000","#aa00aa","#00aaaa","#aaaaaa"}},
 {"CGA Palette 1 Bright",4,{"#000000","#ff55ff","#55ffff","#ffffff"}},
 {"CGA Palette 0 Bright",4,{"#000000","#ff5555","#55ff55","#ffff55"}}
};
static constexpr int kMainPaletteCount=20;
static float hexChannel(char a,char b){auto n=[](char c)->int{if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return 0;};return float(n(a)*16+n(b))/255.f;}
static void buildMainPalette(int group,GradientData& d){
 group=std::max(0,std::min(kMainPaletteCount-1,group));const auto& p=kMainPalettes[group];
 std::memset(&d,0,sizeof(d));d.version=kArbVersion;d.geometry=0;d.smoothness=100;d.count=p.count;d.opacityCount=2;d.selected=0;
 for(int i=0;i<d.count;++i){const char* h=p.colors[i];float pos=d.count<=1?0.f:float(i)/float(d.count-1);d.stops[i]={pos,.5f,hexChannel(h[1],h[2]),hexChannel(h[3],h[4]),hexChannel(h[5],h[6]),1.f};}
 d.opacity[0]={0,.5f,1.f};d.opacity[1]={1,.5f,1.f};
}
static void forgetMainPaletteBackup(PF_ParamDef** params){if(params&&params[kGradientUiParam]&&params[kGradientUiParam]->u.arb_d.value){auto handle=params[kGradientUiParam]->u.arb_d.value;gMainPaletteBackups.erase(handle);gMainPaletteGroups.erase(handle);}}
static int visibleGradientCount(){return static_cast<int>(std::min<size_t>(gImportedGradients.size(),static_cast<size_t>(std::numeric_limits<int>::max())));}
static int visibleGradientIndex(int visible){return visible>=0&&visible<visibleGradientCount()?visible:-1;}
static void hsvToRgb(float h,float sat,float val,float& r,float& gg,float& b){
    h=std::fmod(h,360.f);if(h<0)h+=360.f;sat=Clamp01(sat);val=Clamp01(val);
    const float c=val*sat,x=c*(1.f-std::fabs(std::fmod(h/60.f,2.f)-1.f)),m=val-c;
    float rr=0,g=0,bb=0;
    if(h<60){rr=c;g=x;}else if(h<120){rr=x;g=c;}else if(h<180){g=c;bb=x;}
    else if(h<240){g=x;bb=c;}else if(h<300){rr=x;bb=c;}else{rr=c;bb=x;}
    r=rr+m;gg=g+m;b=bb+m;
}
static void ensureGradientLibrary(){
    if(gBuiltInGenerated)return;
    loadImportedLibrary();
    std::vector<GradientData> built;built.reserve(520);
    // 500 individually composed gradients: golden-angle hue progression and
    // eight distinct harmony/contrast recipes, not palette rotations.
    static const float offsets[8][5]={
        {0,0,0,0,0},{-34,0,34,0,0},{0,180,0,0,0},{0,150,210,0,0},
        {0,120,240,0,0},{0,90,180,270,0},{-24,-8,12,34,0},{0,42,190,232,0}
    };
    static const int stopCounts[8]={3,4,3,3,3,4,5,4};
    for(int index=0;index<500;++index){
        const int recipe=index%8;const int cycle=index/8;
        const float hue=std::fmod(float(cycle)*137.507764f+float(recipe)*19.3f,360.f);
        const int count=stopCounts[recipe];
        GradientData d{};d.version=kArbVersion;d.geometry=0;d.smoothness=35+(index*17)%66;
        d.count=count;d.opacityCount=2;d.selected=0;
        const float satBase=.48f+float((index*13)%48)/100.f;
        const float valBase=.42f+float((index*29)%55)/100.f;
        for(int stop=0;stop<count;++stop){
            const float offset=offsets[recipe][stop];
            const float sat=Clamp01(satBase+((stop%2)?-.12f:.08f));
            const float val=Clamp01(valBase+((stop%3)-1)*.17f);
            float rr=0,gg=0,bb=0;
            hsvToRgb(hue+offset,sat,val,rr,gg,bb);
            const float pos=float(stop)/float(count-1);
            const float midpoint=.38f+float((index+stop*11)%25)/100.f;
            d.stops[stop]={pos,midpoint,rr,gg,bb,1.f};
        }
        d.opacity[0]={0,.5f,1.f};d.opacity[1]={1,.5f,1.f};built.push_back(d);
    }
    // Fold the former small Main Colors swatches into the full-size gradient library.
    for(int family=0;family<kMainPaletteCount;++family){GradientData d{};buildMainPalette(family,d);built.push_back(d);}
    gBaseGradientCount=built.size();
    gImportedGradients.insert(gImportedGradients.begin(),built.begin(),built.end());
    auto sameGradient=[](const GradientData&a,const GradientData&b){
        if(a.count!=b.count||a.opacityCount!=b.opacityCount||a.geometry!=b.geometry)return false;
        for(int i=0;i<a.count;++i){const auto&x=a.stops[i];const auto&y=b.stops[i];if(std::fabs(x.position-y.position)>.0001f||std::fabs(x.r-y.r)>.0001f||std::fabs(x.g-y.g)>.0001f||std::fabs(x.b-y.b)>.0001f)return false;}
        return true;
    };
    // Discard legacy Main Colors swatches that older builds persisted as user imports.
    for(size_t i=gBaseGradientCount;i<gImportedGradients.size();){
        bool duplicate=false;for(const auto&base:built)if(sameGradient(gImportedGradients[i],base)){duplicate=true;break;}
        if(duplicate){gImportedGradients.erase(gImportedGradients.begin()+i);const size_t ni=i-gBaseGradientCount;if(ni<gImportedNames.size())gImportedNames.erase(gImportedNames.begin()+ni);}
        else ++i;
    }
    gImportedSelected=gImportedGradients.size()>gBaseGradientCount?static_cast<int>(gBaseGradientCount):0;
    gBuiltInGenerated=true;
}
static PF_Err OpenStopColorPicker(PF_InData* in_data,PF_ParamDef** params){
    if(!in_data||!in_data->pica_basicP||!params||!params[kGradientUiParam]||!params[kGradientUiParam]->u.arb_d.value)return PF_Err_BAD_CALLBACK_PARAM;
    PF_PixelFloat sample{},chosen{};int selected=-1;
    auto* g=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));if(!g)return PF_Err_OUT_OF_MEMORY;
    selected=g->selected;if(selected>=0&&selected<g->count){sample.red=g->stops[selected].r;sample.green=g->stops[selected].g;sample.blue=g->stops[selected].b;sample.alpha=1.f;}
    PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);if(selected<0)return PF_Err_NONE;
    const void* appSuiteP=nullptr;SPErr se=in_data->pica_basicP->AcquireSuite(kPFAppSuite,kPFAppSuiteVersion6,&appSuiteP);
    if(se||!appSuiteP)return PF_Err_INTERNAL_STRUCT_DAMAGED;
    PFAppSuite6* app=const_cast<PFAppSuite6*>(static_cast<const PFAppSuite6*>(appSuiteP));
    PF_Err err=(PF_Err)app->PF_AppColorPickerDialog("Gradient Stop Color",&sample,TRUE,&chosen);
    in_data->pica_basicP->ReleaseSuite(kPFAppSuite,kPFAppSuiteVersion6);
    if(err==PF_Interrupt_CANCEL)return PF_Err_NONE;if(err)return err;
    g=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));if(!g)return PF_Err_OUT_OF_MEMORY;
    if(g->selected>=0&&g->selected<g->count){auto& s=g->stops[g->selected];s.r=Clamp01(chosen.red);s.g=Clamp01(chosen.green);s.b=Clamp01(chosen.blue);
        if(params[kStopColorParam]){params[kStopColorParam]->u.cd.value.red=(BYTE)(s.r*255.f+.5f);params[kStopColorParam]->u.cd.value.green=(BYTE)(s.g*255.f+.5f);params[kStopColorParam]->u.cd.value.blue=(BYTE)(s.b*255.f+.5f);params[kStopColorParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
        params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;
    }
    PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);return PF_Err_NONE;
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
static PF_Err Draw(PF_InData* in_data,PF_OutData*,PF_ParamDef* params[],PF_EventExtra* ex) {
    if(ex->effect_win.area!=PF_EA_CONTROL||(*ex->contextH)->w_type!=PF_Window_EFFECT||ex->effect_win.index!=kGradientUiParam)return PF_Err_NONE;
    ensureGradientLibrary();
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
    auto* g=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));
    if(g){
        auto paintCell=[&](float x,float y,float w,float h,float rr,float gg,float bb){
            DRAWBOT_ColorRGBA cc{Clamp01(rr),Clamp01(gg),Clamp01(bb),1};
            DRAWBOT_RectF32 rc{x,y,w,h};db.surface_suiteP->PaintRect(surface,&cc,&rc);
        };
        auto paintArrow=[&](float cx,float cy,bool right){
            DRAWBOT_ColorRGBA color{.62f,.67f,.74f,1};DRAWBOT_BrushRef brush=nullptr;DRAWBOT_PathRef path=nullptr;
            if(!db.supplier_suiteP->NewBrush(supplier,&color,&brush)&&!db.supplier_suiteP->NewPath(supplier,&path)){
                if(right){db.path_suiteP->MoveTo(path,cx-4.f,cy-7.f);db.path_suiteP->LineTo(path,cx+4.f,cy);db.path_suiteP->LineTo(path,cx-4.f,cy+7.f);}
                else{db.path_suiteP->MoveTo(path,cx+4.f,cy-7.f);db.path_suiteP->LineTo(path,cx-4.f,cy);db.path_suiteP->LineTo(path,cx+4.f,cy+7.f);}
                db.path_suiteP->Close(path);db.surface_suiteP->FillPath(surface,brush,path,kDRAWBOT_FillType_Default);
            }
            if(path)db.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)path);
            if(brush)db.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)brush);
        };
        DRAWBOT_FontRef labelFont=nullptr;db.supplier_suiteP->NewDefaultFont(supplier,9.f,&labelFont);
        auto paintLabel=[&](const std::string& value,float x,float y,float maxWidth){
            if(!labelFont||value.empty())return;int n=MultiByteToWideChar(CP_UTF8,0,value.c_str(),-1,nullptr,0);if(n<=1)return;
            std::wstring wide(size_t(n),L'\0');MultiByteToWideChar(CP_UTF8,0,value.c_str(),-1,wide.data(),n);
            DRAWBOT_ColorRGBA color{.78f,.80f,.84f,1};DRAWBOT_BrushRef brush=nullptr;
            if(!db.supplier_suiteP->NewBrush(supplier,&color,&brush)){DRAWBOT_PointF32 origin{x,y};db.surface_suiteP->DrawString(surface,brush,labelFont,reinterpret_cast<const DRAWBOT_UTF16Char*>(wide.c_str()),&origin,kDRAWBOT_TextAlignment_Left,kDRAWBOT_TextTruncation_EndEllipsis,maxWidth);db.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)brush);}
        };
        auto paintGradientTile=[&](const GradientData& preset,const std::string& label,float x,float y,float size,bool selected){
            paintCell(x-1.f,y-1.f,size+2.f,size+2.f,selected?1.f:.12f,selected?.72f:.14f,selected?.22f:.17f);
            constexpr int slices=24;
            for(int k=0;k<slices;++k){float rr,gg,bb;Sample(&preset,(float(k)+.5f)/slices,&rr,&gg,&bb);paintCell(x+k*size/slices,y,size/slices+1.f,size,rr,gg,bb);}
            paintCell(x,y+size-13.f,size,13.f,.045f,.05f,.065f);
            paintLabel(label,x+3.f,y+size-10.f,size-6.f);
        };
        const float left=float(f->left+10),top=float(f->top+121),width=float(f->right-f->left-20),height=28;
        const int paletteValue=params&&params[kGradientLibraryParam]?params[kGradientLibraryParam]->u.pd.value:1;
        const bool paletteEnabled=true;
        const bool mainColorsOn=paletteEnabled&&params&&params[kMainColorsEnabledParam]&&params[kMainColorsEnabledParam]->u.bd.value&&paletteValue>1;
        const bool studioOn=params&&params[kGradientEnableParam]&&params[kGradientEnableParam]->u.bd.value;
        const GradientData* stripPreview=g;
        const float targetY=float(f->top+5),mainColorsY=float(f->top+26),studioY=float(f->top+47),paletteChipY1=float(f->top+69),paletteChipY2=float(f->top+88);
        const int targetValue=params&&params[kGradientTargetParam]?params[kGradientTargetParam]->u.pd.value:1;
        paintCell(left,targetY,width,19.f,.16f,.18f,.21f);paintLabel("GRADIENT APPLIES TO",left+6.f,targetY+4.5f,width-155.f);
        const float targetBtnX=left+width-132.f;
        paintCell(targetBtnX,targetY+2.f,62.f,15.f,targetValue==1?.20f:.11f,targetValue==1?.48f:.16f,targetValue==1?.72f:.20f);paintLabel("ASCII",targetBtnX+15.f,targetY+5.f,48.f);
        paintCell(targetBtnX+66.f,targetY+2.f,66.f,15.f,targetValue==2?.20f:.11f,targetValue==2?.48f:.16f,targetValue==2?.72f:.20f);paintLabel("SOURCE",targetBtnX+72.f,targetY+5.f,58.f);
        paintCell(left,mainColorsY,width,19.f,mainColorsOn?.13f:.19f,mainColorsOn?.34f:.22f,mainColorsOn?.22f:.25f);
        paintLabel("MAIN COLORS",left+6.f,mainColorsY+4.5f,width-150.f);
        const float switchX=left+width-43.f,mainSwitchY=mainColorsY+3.5f;
        paintCell(switchX,mainSwitchY,36.f,12.f,mainColorsOn?.20f:.24f,mainColorsOn?.62f:.27f,mainColorsOn?.32f:.30f);
        paintCell(switchX+(mainColorsOn?21.f:3.f),mainSwitchY+2.f,10.f,8.f,.92f,.94f,.97f);
        paintCell(left,studioY,width,19.f,studioOn?.13f:.20f,studioOn?.34f:.21f,studioOn?.22f:.24f);
        paintLabel("GRADIENT STUDIO",left+6.f,studioY+5.f,width-82.f);
        const float switchY=studioY+3.5f;
        paintCell(switchX,switchY,36.f,12.f,studioOn?.20f:.24f,studioOn?.62f:.27f,studioOn?.32f:.30f);
        paintCell(switchX+(studioOn?21.f:3.f),switchY+2.f,10.f,8.f,.92f,.94f,.97f);
        const float chipGap=3.f,chipH=15.f;
        for(int i=0;i<21;++i){
            const int row=i<11?0:1,col=row==0?i:i-11,cols=row==0?11:10;
            const float chipW=(width-chipGap*(cols-1))/cols,xx=left+col*(chipW+chipGap),yy=row==0?paletteChipY1:paletteChipY2;
            const bool selected=paletteValue==i+1;
            paintCell(xx-1.f,yy-1.f,chipW+2.f,chipH+2.f,selected?1.f:.10f,selected?.70f:.12f,selected?.20f:.15f);
            if(i==0){paintCell(xx,yy,chipW,chipH,.25f,.26f,.28f);}
            else{
                GradientData chip{};buildMainPalette(i-1,chip);
                constexpr int slices=16;
                for(int k=0;k<slices;++k){float rr,gg,bb;Sample(&chip,(float(k)+.5f)/slices,&rr,&gg,&bb);paintCell(xx+k*chipW/slices,yy,chipW/slices+1.f,chipH,rr,gg,bb);}
            }
            if(!paletteEnabled){DRAWBOT_ColorRGBA tint{.12f,.12f,.13f,.48f};DRAWBOT_RectF32 rc{xx,yy,chipW,chipH};db.surface_suiteP->PaintRect(surface,&tint,&rc);}
        }

        const bool reversePreview=params&&params[kGradientReverseParam]&&params[kGradientReverseParam]->u.bd.value;
        for(int x=0;x<96;++x){
            const float t=float(x)/95.f,st=reversePreview?1.f-t:t;float r,gg,b;Sample(stripPreview,st,&r,&gg,&b);const float alpha=SampleOpacity(stripPreview,st),back=((x/6)&1)?.48f:.62f;r=r*alpha+back*(1.f-alpha);gg=gg*alpha+back*(1.f-alpha);b=b*alpha+back*(1.f-alpha);DRAWBOT_ColorRGBA c{r,gg,b,1};
            DRAWBOT_RectF32 rect{left+width*x/96.f,top,width/96.f+1,height};db.surface_suiteP->PaintRect(surface,&c,&rect);
        }
        // Opacity stops above the strip, matching Photoshop's Gradient Editor.
        for(int i=0;i<g->opacityCount;++i){
            const float x=StopX(f,g->opacity[i].position),y=top;
            DRAWBOT_ColorRGBA c{g->opacity[i].opacity,g->opacity[i].opacity,g->opacity[i].opacity,1},edge{1,1,1,1};
            DRAWBOT_PathRef path=nullptr;DRAWBOT_BrushRef br=nullptr;DRAWBOT_PenRef pen=nullptr;
            if(!db.supplier_suiteP->NewPath(supplier,&path)){
                db.path_suiteP->MoveTo(path,x,y);db.path_suiteP->LineTo(path,x-5,y-10);db.path_suiteP->LineTo(path,x+5,y-10);db.path_suiteP->Close(path);
                db.supplier_suiteP->NewBrush(supplier,&c,&br);db.supplier_suiteP->NewPen(supplier,&edge,i==gSelectedOpacity?2.f:1.f,&pen);
                if(br)db.surface_suiteP->FillPath(surface,br,path,kDRAWBOT_FillType_Default);if(pen)db.surface_suiteP->StrokePath(surface,pen,path);
            }
            if(pen)db.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)pen);if(br)db.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)br);if(path)db.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)path);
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
        // Midpoint diamonds adjust the balance between adjacent color stops.
        for(int i=0;i<g->count-1;++i){
            const auto& a=g->stops[i];const auto& z=g->stops[i+1];
            const float x=StopX(f,a.position+(z.position-a.position)*a.midpoint),y=top+height+18.f;
            DRAWBOT_ColorRGBA dc{i==g->selected?1.f:.82f,i==g->selected?.78f:.84f,i==g->selected?.22f:.9f,1};
            DRAWBOT_PathRef path=nullptr;DRAWBOT_BrushRef br=nullptr;DRAWBOT_PenRef pen=nullptr;
            if(!db.supplier_suiteP->NewPath(supplier,&path)){
                db.path_suiteP->MoveTo(path,x,y-4);db.path_suiteP->LineTo(path,x+4,y);db.path_suiteP->LineTo(path,x,y+4);db.path_suiteP->LineTo(path,x-4,y);db.path_suiteP->Close(path);
                db.supplier_suiteP->NewBrush(supplier,&dc,&br);db.supplier_suiteP->NewPen(supplier,&dc,1.f,&pen);
                if(br)db.surface_suiteP->FillPath(surface,br,path,kDRAWBOT_FillType_Default);if(pen)db.surface_suiteP->StrokePath(surface,pen,path);
            }
            if(pen)db.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)pen);if(br)db.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)br);if(path)db.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)path);
        }

        // Square gradient galleries, with the same low-cost tile renderer as standalone Gradient Studio.
        {
            const int presetCount=std::min<int>(int(gBaseGradientCount),int(gImportedGradients.size()));
            constexpr int perPage=20,cols=5,rows=4;
            const float cell=84.f,gap=6.f,rowStep=90.f,gridY=top+100.f;
            const int pages=(presetCount+perPage-1)/perPage;gPresetPage=std::max(0,std::min(gPresetPage,std::max(0,pages-1)));
            paintLabel("BUILT-IN GRADIENTS",left,gridY-9.f,width);
            const float x0=left+(width-(cols*cell+(cols-1)*gap))*.5f;
            for(int n=0;n<perPage;++n){const int index=gPresetPage*perPage+n;if(index>=presetCount)break;const int col=n%cols,row=n/cols;const float xx=x0+col*(cell+gap),yy=gridY+row*rowStep;std::string label;if(index<500){char name[32];std::snprintf(name,sizeof(name),"%d",index+1);label=name;}else label=std::string("Main - ")+kMainPalettes[index-500].name;paintGradientTile(gImportedGradients[index],label,xx,yy,cell,index==gImportedSelected);}
            const float navY=top+466.f,mid=left+width*.5f;paintArrow(mid-42.f,navY+9.f,false);paintArrow(mid+42.f,navY+9.f,true);
            char pageLabel[40];std::snprintf(pageLabel,sizeof(pageLabel),"%d / %d",gPresetPage+1,std::max(1,pages));paintLabel(pageLabel,mid-16.f,navY+12.f,32.f);
        }
        {
            const int importedCount=std::max(0,int(gImportedGradients.size())-int(gBaseGradientCount));
            const float headerY=top+495.f,shelfY=top+520.f;
            paintCell(left,headerY-5.f,width,1.f,.32f,.35f,.40f);paintLabel("IMPORTED GRADIENTS",left,headerY+5.f,width);
            if(importedCount>0){
                constexpr int perPage=10,cols=5,rows=2;const float cell=84.f,gap=6.f,rowStep=90.f;
                const int pages=(importedCount+perPage-1)/perPage;gUserPage=std::max(0,std::min(gUserPage,std::max(0,pages-1)));
                const float x0=left+(width-(cols*cell+(cols-1)*gap))*.5f;
                for(int n=0;n<perPage;++n){const int local=gUserPage*perPage+n;if(local>=importedCount)break;const int index=int(gBaseGradientCount)+local;const int col=n%cols,row=n/cols;const float xx=x0+col*(cell+gap),yy=shelfY+row*rowStep;const std::string label=local<static_cast<int>(gImportedNames.size())?gImportedNames[local]:std::to_string(local+1);paintGradientTile(gImportedGradients[index],label,xx,yy,cell,index==gImportedSelected);}
                const float navY=top+704.f,mid=left+width*.5f;paintArrow(mid-42.f,navY+9.f,false);paintArrow(mid+42.f,navY+9.f,true);
                char pageLabel[40];std::snprintf(pageLabel,sizeof(pageLabel),"%d / %d",gUserPage+1,std::max(1,pages));paintLabel(pageLabel,mid-16.f,navY+12.f,32.f);
                if(gImportedSelected>=int(gBaseGradientCount)&&gImportedSelected<int(gImportedGradients.size())){const size_t ni=size_t(gImportedSelected)-gBaseGradientCount;const std::string selectedName=ni<gImportedNames.size()?gImportedNames[ni]:std::to_string(ni+1);paintLabel("Selected: "+selectedName,left,top+732.f,width);}
            }else paintLabel("NO IMPORTED GRADIENTS",left,shelfY+8.f,width);
        }
        if(labelFont)db.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)labelFont);
        if(!studioOn&&!mainColorsOn){
            DRAWBOT_ColorRGBA disabled{.20f,.21f,.23f,.58f};
            const bool mainColorsActive=mainColorsOn;
            if(mainColorsActive){
                DRAWBOT_RectF32 handles{left,top-8.f,width,8.f},gallery{left,top+30.f,width,407.f};
                db.surface_suiteP->PaintRect(surface,&disabled,&handles);db.surface_suiteP->PaintRect(surface,&disabled,&gallery);
            }else{DRAWBOT_RectF32 disabledRect{left,top-3.f,width,740.f};db.surface_suiteP->PaintRect(surface,&disabled,&disabledRect);}
        }
        PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);
    }
    ReleaseDrawbotSuites(in_data,&db);ex->evt_out_flags|=PF_EO_HANDLED_EVENT;return PF_Err_NONE;
}
static PF_Err Click(PF_InData* in_data,PF_OutData* out_data,PF_ParamDef* params[],PF_EventExtra* ex) {
    if(ex->effect_win.area!=PF_EA_CONTROL||ex->effect_win.index!=kGradientUiParam)return PF_Err_NONE;
    if(!params||!params[kGradientUiParam]||!params[kGradientUiParam]->u.arb_d.value||!params[kGradientEnableParam]||!params[kGradientLibraryParam])return PF_Err_NONE;
    const PF_Rect* f=&ex->effect_win.current_frame;
    const float x=float(ex->u.do_click.screen_point.h),y=float(ex->u.do_click.screen_point.v);
    const float left=float(f->left+10),right=float(f->right-10);
    auto setDisabled=[&](int id,bool disabled){if(!params[id])return;if(disabled)params[id]->ui_flags|=PF_PUI_DISABLED;else params[id]->ui_flags&=~PF_PUI_DISABLED;};
    auto setStudioControls=[&](bool){setDisabled(kImportGrdParam,false);setDisabled(kImportGrdParam+1,false);setDisabled(kRemoveAllImportedParam,false);setDisabled(kGradientSmoothnessParam,false);setDisabled(kGradientOpacityParam,false);setDisabled(kGradientReverseParam,false);setDisabled(kGradientDitherParam,false);};
    const float targetY=float(f->top+5),mainColorsY=float(f->top+26),studioY=float(f->top+47),paletteChipY1=float(f->top+69),paletteChipY2=float(f->top+88);
    if(y>=targetY&&y<=targetY+19.f&&x>=left&&x<=right){
        const float targetBtnX=left+float(right-left)-132.f;
        if(x>=targetBtnX&&x<=targetBtnX+62.f&&params[kGradientTargetParam]){params[kGradientTargetParam]->u.pd.value=1;params[kGradientTargetParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
        else if(x>=targetBtnX+66.f&&x<=targetBtnX+132.f&&params[kGradientTargetParam]){params[kGradientTargetParam]->u.pd.value=2;params[kGradientTargetParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
        if(out_data)out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;
        ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;return PF_Err_NONE;
    }
    if(y>=mainColorsY&&y<=mainColorsY+19.f&&x>=left&&x<=right){
        const bool enabled=!(params[kMainColorsEnabledParam]&&params[kMainColorsEnabledParam]->u.bd.value);
        if(params[kMainColorsEnabledParam]){params[kMainColorsEnabledParam]->u.bd.value=enabled?1:0;params[kMainColorsEnabledParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
        if(enabled&&params[kGradientEnableParam]){params[kGradientEnableParam]->u.bd.value=0;params[kGradientEnableParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
        if(params[kRandomGradientEnabledParam]){params[kRandomGradientEnabledParam]->u.bd.value=0;params[kRandomGradientEnabledParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
        int palette=params[kGradientLibraryParam]->u.pd.value;
        if(enabled&&palette<=1){palette=5;params[kGradientLibraryParam]->u.pd.value=palette;params[kGradientLibraryParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
        if(enabled)ApplyMainColorPalette(in_data,params,palette-2);
        else DisableMainPalette(in_data,params);
        if(out_data)out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;
        ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;return PF_Err_NONE;
    }
    if(y>=studioY&&y<=studioY+19.f&&x>=left&&x<=right){
        const bool enabled=!params[kGradientEnableParam]->u.bd.value;
        if(enabled)DisableMainPalette(in_data,params);
        params[kGradientEnableParam]->u.bd.value=enabled?1:0;params[kGradientEnableParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;
        if(enabled&&params[kMainColorsEnabledParam]){params[kMainColorsEnabledParam]->u.bd.value=0;params[kMainColorsEnabledParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
        setStudioControls(enabled);if(params[kRandomGradientEnabledParam]){params[kRandomGradientEnabledParam]->u.bd.value=0;params[kRandomGradientEnabledParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
        if(out_data)out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;
        ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;return PF_Err_NONE;
    }
    const bool paletteRow1=y>=paletteChipY1&&y<=paletteChipY1+17.f,paletteRow2=y>=paletteChipY2&&y<=paletteChipY2+17.f;
    if((paletteRow1||paletteRow2)&&x>=left&&x<=right){
        {
            const int cols=paletteRow1?11:10;const float chipGap=3.f,chipW=(right-left-chipGap*(cols-1))/cols;
            const int col=std::max(0,std::min(cols-1,int((x-left)/(chipW+chipGap))));
            const int chip=paletteRow1?col:11+col;
            params[kGradientLibraryParam]->u.pd.value=chip==0?1:chip+1;params[kGradientLibraryParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;if(params[kRandomGradientEnabledParam]){params[kRandomGradientEnabledParam]->u.bd.value=0;params[kRandomGradientEnabledParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
            if(chip==0){if(params[kMainColorsEnabledParam]){params[kMainColorsEnabledParam]->u.bd.value=0;params[kMainColorsEnabledParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}DisableMainPalette(in_data,params);}
            else{if(params[kMainColorsEnabledParam]){params[kMainColorsEnabledParam]->u.bd.value=1;params[kMainColorsEnabledParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}if(params[kGradientEnableParam]){params[kGradientEnableParam]->u.bd.value=0;params[kGradientEnableParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}ApplyMainColorPalette(in_data,params,chip-1);}
            if(out_data)out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;
        }
        ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;return PF_Err_NONE;
    }
    const bool editorEnabled=params[kGradientEnableParam]->u.bd.value!=0;
    const bool mainColorsEnabled=params[kMainColorsEnabledParam]&&params[kMainColorsEnabledParam]->u.bd.value!=0;
    if(!editorEnabled&&!mainColorsEnabled)return PF_Err_NONE;
    ensureGradientLibrary();
    auto* g=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));
    if(!g)return PF_Err_OUT_OF_MEMORY;
    const float top=float(f->top+121);
    bool dirty=false,drag=false;int dragIndex=-1,hit=-1;A_long dragStartX=static_cast<A_long>(x);

    // Square built-in gradient previews: 5 columns x 4 rows.
    const float gridY=top+100.f,presetNavY=top+466.f;
    constexpr int presetPerPage=20,presetCols=5,presetRows=4;const float presetGap=6.f,presetCellW=84.f,presetRowStep=90.f;
    const float presetX=left+((right-left)-(presetCols*presetCellW+(presetCols-1)*presetGap))*.5f;
    const int presetCount=std::min<int>(int(gBaseGradientCount),int(gImportedGradients.size()));
    const int presetPages=(presetCount+presetPerPage-1)/presetPerPage;const float mid=left+(right-left)*.5f;
    auto applyGradient=[&](int index){if(index<0||index>=int(gImportedGradients.size()))return;

        if(!params[kGradientEnableParam])return;params[kGradientEnableParam]->u.bd.value=1;params[kGradientEnableParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;if(params[kMainColorsEnabledParam]){params[kMainColorsEnabledParam]->u.bd.value=0;params[kMainColorsEnabledParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
        forgetMainPaletteBackup(params);*g=gImportedGradients[index];gImportedSelected=index;gSelectedOpacity=0;dirty=true;if(params[kRandomGradientEnabledParam]){params[kRandomGradientEnabledParam]->u.bd.value=0;params[kRandomGradientEnabledParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
        if(params[kMapStopOpacityParam]){params[kMapStopOpacityParam]->u.fs_d.value=g->opacity[0].opacity*100.f;params[kMapStopOpacityParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
        if(params[kGradientSmoothnessParam]){params[kGradientSmoothnessParam]->u.fs_d.value=float(g->smoothness);params[kGradientSmoothnessParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
        if(params[kGradientReverseParam]){params[kGradientReverseParam]->u.bd.value=0;params[kGradientReverseParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
        if(params[kGradientLibraryParam]){params[kGradientLibraryParam]->u.pd.value=1;params[kGradientLibraryParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
        gMainPaletteGroups.erase(params[kGradientUiParam]->u.arb_d.value);
        if(params[kMainColorsEnabledParam]){params[kMainColorsEnabledParam]->u.bd.value=0;params[kMainColorsEnabledParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
        params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;
    };
    if(!dirty&&!drag&&y>=presetNavY&&y<=presetNavY+20.f){
        if(x>=mid-56.f&&x<=mid-28.f)gPresetPage=std::max(0,gPresetPage-1);
        else if(x>=mid+28.f&&x<=mid+56.f)gPresetPage=std::min(std::max(0,presetPages-1),gPresetPage+1);
        PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;return PF_Err_NONE;
    }
    if(!dirty&&!drag&&y>=gridY&&y<gridY+presetRows*presetRowStep&&x>=presetX&&x<=presetX+presetCols*presetCellW+(presetCols-1)*presetGap){
        const int col=std::max(0,std::min(presetCols-1,int((x-presetX)/(presetCellW+presetGap))));
        const int row=std::max(0,std::min(presetRows-1,int((y-gridY)/presetRowStep)));
        const float localX=std::fmod(x-presetX,presetCellW+presetGap),localY=std::fmod(y-gridY,presetRowStep);
        const int index=gPresetPage*presetPerPage+row*presetCols+col;
        if(localX<=presetCellW&&localY<=presetCellW&&index<presetCount){applyGradient(index);if(out_data)out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;return PF_Err_NONE;}
    }
    // Imported gradients: same square preview size and hit regions.
    const float importedY=top+520.f,importedNavY=top+704.f;
    const int importedCount=std::max(0,int(gImportedGradients.size())-int(gBaseGradientCount));
    constexpr int importedPerPage=10,importedCols=5,importedRows=2;const float importedGap=6.f,importedCellW=84.f,importedRowStep=90.f;
    const float importedX=left+((right-left)-(importedCols*importedCellW+(importedCols-1)*importedGap))*.5f;
    const int importedPages=(importedCount+importedPerPage-1)/importedPerPage;
    if(!dirty&&!drag&&y>=importedNavY&&y<=importedNavY+20.f&&importedCount>0){
        if(x>=mid-56.f&&x<=mid-28.f)gUserPage=std::max(0,gUserPage-1);
        else if(x>=mid+28.f&&x<=mid+56.f)gUserPage=std::min(std::max(0,importedPages-1),gUserPage+1);
        PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;return PF_Err_NONE;
    }
    if(!dirty&&!drag&&importedCount>0&&y>=importedY&&y<importedY+importedRows*importedRowStep&&x>=importedX&&x<=importedX+importedCols*importedCellW+(importedCols-1)*importedGap){
        const int col=std::max(0,std::min(importedCols-1,int((x-importedX)/(importedCellW+importedGap))));
        const int row=std::max(0,std::min(importedRows-1,int((y-importedY)/importedRowStep)));
        const float localX=std::fmod(x-importedX,importedCellW+importedGap),localY=std::fmod(y-importedY,importedRowStep);
        const int index=int(gBaseGradientCount)+gUserPage*importedPerPage+row*importedCols+col;
        if(localX<=importedCellW&&localY<=importedCellW&&index<int(gImportedGradients.size())){applyGradient(index);if(out_data)out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;return PF_Err_NONE;}
    }

    // Color, opacity and midpoint handles all start a drag. A short click opens the Adobe color picker on mouse-up.
    bool openPicker=false;
    if(!dirty&&!drag&&y>=top-12.f&&y<=top){
        for(int i=0;i<g->opacityCount;++i)if(std::fabs(x-StopX(f,g->opacity[i].position))<9.f){hit=i;break;}
        if(hit>=0){
            if((ex->u.do_click.modifiers&PF_Mod_OPT_ALT_KEY)&&g->opacityCount>2){for(int i=hit;i<g->opacityCount-1;++i)g->opacity[i]=g->opacity[i+1];--g->opacityCount;gSelectedOpacity=std::min(gSelectedOpacity,g->opacityCount-1);dirty=true;}
            else{gSelectedOpacity=hit;drag=true;dragIndex=-hit-1;if(params[kMapStopOpacityParam]){params[kMapStopOpacityParam]->u.fs_d.value=g->opacity[hit].opacity*100.f;params[kMapStopOpacityParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}}
        }else if(g->opacityCount<kMaxStops){
            const float t=Clamp01((x-left)/(right-left)),opacity=SampleOpacity(g,t);int idx=0;while(idx<g->opacityCount&&g->opacity[idx].position<t)++idx;
            for(int j=g->opacityCount;j>idx;--j)g->opacity[j]=g->opacity[j-1];g->opacity[idx]={t,.5f,opacity};++g->opacityCount;gSelectedOpacity=idx;dirty=true;
            if(params[kMapStopOpacityParam]){params[kMapStopOpacityParam]->u.fs_d.value=opacity*100.f;params[kMapStopOpacityParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
        }
    }
    if(!dirty&&!drag&&y>=top+26.f&&y<=top+46.f){
        for(int i=0;i<g->count;++i)if(std::fabs(x-StopX(f,g->stops[i].position))<14.f){hit=i;break;}
        if(hit>=0&&(ex->u.do_click.modifiers&PF_Mod_OPT_ALT_KEY)&&g->count>kMinStops){for(int i=hit;i<g->count-1;++i)g->stops[i]=g->stops[i+1];--g->count;g->selected=std::min(g->selected,g->count-1);dirty=true;}
        else if(hit>=0){g->selected=hit;dirty=true;drag=true;dragIndex=hit;}
    }
    if(!dirty&&!drag&&y>=top+42.f&&y<=top+50.f){
        for(int i=0;i<g->count-1;++i){const auto&a=g->stops[i];const auto&z=g->stops[i+1];const float mx=StopX(f,a.position+(z.position-a.position)*a.midpoint);if(std::fabs(x-mx)<8.f){hit=i;break;}}
        if(hit>=0){g->selected=hit;drag=true;dragIndex=1000+hit;dirty=true;}
    }
    if(!dirty&&!drag&&x>=left&&x<=right&&y>=top&&y<=top+28.f&&g->count<kMaxStops){
        float t=Clamp01((x-left)/(right-left)),rr=0,gg=0,bb=0;Sample(g,t,&rr,&gg,&bb);
        int idx=0;while(idx<g->count&&g->stops[idx].position<t)++idx;
        for(int j=g->count;j>idx;--j)g->stops[j]=g->stops[j-1];
        g->stops[idx]={t,.5f,rr,gg,bb,1.f};++g->count;g->selected=idx;dirty=true;openPicker=true;
    }

    if((hit>=0||dirty)&&params[kStopColorParam]&&g->selected>=0&&g->selected<g->count){
        params[kStopColorParam]->u.cd.value.red=(BYTE)(Clamp01(g->stops[g->selected].r)*255.f+.5f);
        params[kStopColorParam]->u.cd.value.green=(BYTE)(Clamp01(g->stops[g->selected].g)*255.f+.5f);
        params[kStopColorParam]->u.cd.value.blue=(BYTE)(Clamp01(g->stops[g->selected].b)*255.f+.5f);
        params[kStopColorParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;
    }
    PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);
    if(dirty)params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;
    if(openPicker){PF_Err pickerErr=OpenStopColorPicker(in_data,params);if(pickerErr!=PF_Err_NONE)return pickerErr;}
    if(drag){ex->u.do_click.send_drag=TRUE;ex->u.do_click.continue_refcon[0]=dragIndex;ex->u.do_click.continue_refcon[1]=dragStartX;ex->u.do_click.continue_refcon[2]=0;}
    if(dirty||drag||hit>=0){ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;}
    return PF_Err_NONE;
}
static PF_Err Drag(PF_InData* in_data,PF_OutData*,PF_ParamDef* params[],PF_EventExtra* ex) {
    if(ex->effect_win.area!=PF_EA_CONTROL||ex->effect_win.index!=kGradientUiParam)return PF_Err_NONE;
    if(!params||!params[kGradientEnableParam]||
       (!params[kGradientEnableParam]->u.bd.value&&!(params[kMainColorsEnabledParam]&&params[kMainColorsEnabledParam]->u.bd.value)))return PF_Err_NONE;
    const int idx=static_cast<int>(ex->u.do_click.continue_refcon[0]);
    const float startX=float(ex->u.do_click.continue_refcon[1]);
    if(idx>=2000){
        const int selected=idx-2000;const PF_Rect* frame=&ex->effect_win.current_frame;
        const float currentY=float(ex->u.do_click.screen_point.v);
        const float startY=float(ex->u.do_click.continue_refcon[1]);
        bool moved=ex->u.do_click.continue_refcon[2]!=0||std::fabs(currentY-startY)>2.f;
        ex->u.do_click.continue_refcon[2]=moved?1:0;
        if(!ex->u.do_click.last_time){ex->evt_out_flags|=PF_EO_HANDLED_EVENT;return PF_Err_NONE;}
        const bool droppedOnStrip=currentY>=float(frame->top+121)&&currentY<=float(frame->top+151);
        if(selected>=0&&selected<int(gImportedGradients.size())&&(!moved||droppedOnStrip)){
            auto* target=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));
            if(target){*target=gImportedGradients[selected];const float opacity=target->opacity[0].opacity*100.f;const int smoothness=target->smoothness;gImportedSelected=selected;gSelectedOpacity=0;PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);
                if(params[kMapStopOpacityParam]){params[kMapStopOpacityParam]->u.fs_d.value=opacity;params[kMapStopOpacityParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
                if(params[kGradientSmoothnessParam]){params[kGradientSmoothnessParam]->u.fs_d.value=smoothness;params[kGradientSmoothnessParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
                params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;
            }
        }
        ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;return PF_Err_NONE;
    }
    bool moved=ex->u.do_click.continue_refcon[2]!=0;
    const float currentX=float(ex->u.do_click.screen_point.h);
    if(std::fabs(currentX-startX)>2.f)moved=true;
    auto* g=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));if(!g)return PF_Err_NONE;
    bool changed=false;const PF_Rect* f=&ex->effect_win.current_frame;
    const float t=Clamp01((currentX-float(f->left+10))/float(std::max<int>(1,int(f->right-f->left-20))));
    if(moved){
        if(idx<0){int oi=-idx-1;if(oi>=0&&oi<g->opacityCount){float lo=oi?g->opacity[oi-1].position+.001f:0.f;float hi=oi+1<g->opacityCount?g->opacity[oi+1].position-.001f:1.f;g->opacity[oi].position=std::max(lo,std::min(hi,t));changed=true;}}
        else if(idx>=1000){int mi=idx-1000;if(mi>=0&&mi<g->count-1){const float span=g->stops[mi+1].position-g->stops[mi].position;if(span>.002f){g->stops[mi].midpoint=std::max(.05f,std::min(.95f,(t-g->stops[mi].position)/span));changed=true;}}}
        else if(idx>=0&&idx<g->count){float lo=idx?g->stops[idx-1].position+.001f:0.f;float hi=idx+1<g->count?g->stops[idx+1].position-.001f:1.f;g->stops[idx].position=std::max(lo,std::min(hi,t));changed=true;}
    }
    PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);
    ex->u.do_click.continue_refcon[2]=moved?1:0;
    if(changed)params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;
    if(ex->u.do_click.last_time&&!moved&&idx>=0&&idx<kMaxStops){PF_Err picker=OpenStopColorPicker(in_data,params);if(picker!=PF_Err_NONE)return picker;}
    ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;return PF_Err_NONE;
}
PF_Err HandleEvent(PF_InData* in_data,PF_OutData* out,PF_ParamDef* params[],PF_LayerDef*,PF_EventExtra* ex) {
    if(!ex)return PF_Err_NONE;
    if(ex->e_type==PF_Event_ADJUST_CURSOR && ex->effect_win.area==PF_EA_CONTROL &&
       ex->effect_win.index==kGradientUiParam){
        const PF_Rect* f=&ex->effect_win.current_frame;
        const float x=float(ex->u.adjust_cursor.screen_point.h),y=float(ex->u.adjust_cursor.screen_point.v);
        const float left=float(f->left+10),top=float(f->top+121);
        if(((y>=float(f->top+5)&&y<=float(f->top+24))||(y>=float(f->top+26)&&y<=float(f->top+45))||(y>=float(f->top+47)&&y<=float(f->top+66)))&&x>=left&&x<=float(f->right-10)){ex->u.adjust_cursor.set_cursor=PF_Cursor_FINGER_POINTER;ex->evt_out_flags|=PF_EO_HANDLED_EVENT;return PF_Err_NONE;}
        if(((y>=float(f->top+69)&&y<=float(f->top+86))||(y>=float(f->top+88)&&y<=float(f->top+105)))&&x>=left&&x<=float(f->right-10)){ex->u.adjust_cursor.set_cursor=PF_Cursor_FINGER_POINTER;ex->evt_out_flags|=PF_EO_HANDLED_EVENT;return PF_Err_NONE;}
        if(!params||!params[kGradientEnableParam]||
           (!params[kGradientEnableParam]->u.bd.value&&!(params[kMainColorsEnabledParam]&&params[kMainColorsEnabledParam]->u.bd.value)))return PF_Err_NONE;
        const float pw=(float(f->right-f->left-20)-28.f)/8.f;
        bool hover=false;
        if(y>=top+100.f&&y<top+466.f&&x>=left&&x<float(f->right-10))hover=true;
        if(y>=top+520.f&&y<top+700.f&&x>=left&&x<float(f->right-10)&&gImportedGradients.size()>gBaseGradientCount)hover=true;
        if(y>=top+466.f&&y<=top+488.f)hover=true;
        if(y>=top+704.f&&y<=top+726.f)hover=true;
        if(hover){ex->u.adjust_cursor.set_cursor=PF_Cursor_FINGER_POINTER;ex->evt_out_flags|=PF_EO_HANDLED_EVENT;}
        return PF_Err_NONE;
    }
    switch(ex->e_type){case PF_Event_DRAW:return Draw(in_data,out,params,ex);case PF_Event_DO_CLICK:return Click(in_data,out,params,ex);case PF_Event_DRAG:return Drag(in_data,out,params,ex);default:return PF_Err_NONE;}
}
std::string PaletteHex(PF_InData* in_data,PF_ParamDef** params,bool allowGradient) {
    if(!params||!allowGradient||!params[kGradientUiParam]||!params[kGradientUiParam]->u.arb_d.value)return {};
    auto* editable=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));if(!editable)return {};
    const GradientData* source=editable;
    std::ostringstream out;constexpr int kPaletteSamples=32;const bool reverse=params&&params[kGradientReverseParam]&&params[kGradientReverseParam]->u.bd.value;const int mode=params&&params[kMapModeParam]?std::max(1,std::min(4,params[kMapModeParam]->u.pd.value)):1;const float hardness=params&&params[kMapHardnessParam]?float(params[kMapHardnessParam]->u.fs_d.value):0.f;const float nonlinearity=params&&params[kMapNonlinearityParam]?float(params[kMapNonlinearityParam]->u.fs_d.value):0.f;
    for(int i=0;i<kPaletteSamples;++i){const float t=float(i)/float(kPaletteSamples-1),sampleT=reverse?1.f-t:t;float rr=0,gg=0,bb=0;SampleMapRamp(source,sampleT,mode,hardness,nonlinearity,&rr,&gg,&bb);const float alpha=SampleMapRampOpacity(source,sampleT,mode,hardness,nonlinearity);char h[10];std::snprintf(h,sizeof(h),"#%02X%02X%02X%02X",int(Clamp01(rr)*255+.5f),int(Clamp01(gg)*255+.5f),int(Clamp01(bb)*255+.5f),int(Clamp01(alpha)*255+.5f));if(i)out<<' ';out<<h;}
    if(editable)PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);return out.str();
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
static bool parseGrd(const std::vector<unsigned char>& bytes,std::vector<GradientData>& parsed,std::vector<std::string>& parsedNames){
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
        candidate.selected=0;parsed.push_back(candidate);std::string name=entry.text;if(name.empty())name=stringValue(field(entry,"Nm  "));if(name.empty())name=stringValue(field(entry,"name"));if(name.empty())name=std::to_string(parsed.size());parsedNames.push_back(name);
    }
    return !parsed.empty();
}
}
PF_Err ImportGrd(PF_InData* in_data,PF_OutData* out_data,PF_ParamDef** params,bool append){
    if(!in_data||!out_data||!params||!params[kGradientUiParam]||!params[kGradientUiParam]->u.arb_d.value)return PF_Err_BAD_CALLBACK_PARAM;
    ensureGradientLibrary();(void)append;
    wchar_t path[32768]={};OPENFILENAMEW ofn{};ofn.lStructSize=sizeof(ofn);ofn.hwndOwner=GetActiveWindow();
    ofn.lpstrFilter=L"Photoshop Gradient Files (*.grd)\0*.grd\0All Files (*.*)\0*.*\0\0";
    ofn.lpstrTitle=L"Import a Photoshop Gradient (.GRD) file";ofn.lpstrFile=path;ofn.nMaxFile=32768;
    ofn.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_EXPLORER;
    if(!GetOpenFileNameW(&ofn))return PF_Err_NONE;
    try{
        std::ifstream file(path,std::ios::binary);
        if(!file){MessageBoxW(GetActiveWindow(),L"Could not open this GRD file.",L"DRAGON Gradient Studio",MB_OK|MB_ICONWARNING);return PF_Err_NONE;}
        std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)),std::istreambuf_iterator<char>());
        std::vector<GradientData> parsed;std::vector<std::string> parsedNames;
        if(bytes.empty()||bytes.size()>64u*1024u*1024u||!parseGrd(bytes,parsed,parsedNames)){
            MessageBoxW(GetActiveWindow(),L"This file contains no supported Photoshop gradients. Choose a valid .GRD file.",L"DRAGON Gradient Studio",MB_OK|MB_ICONWARNING);return PF_Err_NONE;
        }
        loadImportedLibrary();
        const size_t firstImported=gImportedGradients.size();
        gImportedGradients.insert(gImportedGradients.end(),parsed.begin(),parsed.end());gImportedNames.insert(gImportedNames.end(),parsedNames.begin(),parsedNames.end());
        gImportedSelected=static_cast<int>(firstImported);gUserPage=std::max(0,int((firstImported-gBaseGradientCount)/10));gImportedHover=-1;
        saveImportedLibrary();
        auto* current=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));if(!current)return PF_Err_OUT_OF_MEMORY;
        forgetMainPaletteBackup(params);*current=gImportedGradients[firstImported];gSelectedOpacity=0;PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);if(params[kGradientLibraryParam]){params[kGradientLibraryParam]->u.pd.value=1;params[kGradientLibraryParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}if(params[kMainColorsEnabledParam]){params[kMainColorsEnabledParam]->u.bd.value=0;params[kMainColorsEnabledParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
        if(params[kMapStopOpacityParam]){params[kMapStopOpacityParam]->u.fs_d.value=gImportedGradients[firstImported].opacity[0].opacity*100.f;params[kMapStopOpacityParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
        if(params[kGradientSmoothnessParam]){params[kGradientSmoothnessParam]->u.fs_d.value=gImportedGradients[firstImported].smoothness;params[kGradientSmoothnessParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
        params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;
        out_data->out_flags|=PF_OutFlag_FORCE_RERENDER|PF_OutFlag_REFRESH_UI;return PF_Err_NONE;
    }catch(...){MessageBoxW(GetActiveWindow(),L"DRAGON could not read this GRD file.",L"DRAGON Gradient Studio",MB_OK|MB_ICONWARNING);return PF_Err_NONE;}
}

} // namespace dragon_ui
namespace dragon_ui {
PF_Err RemoveImported(PF_InData* in_data,PF_OutData*,PF_ParamDef** params){
    if(!params||!params[kGradientUiParam])return PF_Err_BAD_CALLBACK_PARAM;
    ensureGradientLibrary();
    if(gImportedGradients.size()<=gBaseGradientCount||gImportedSelected<static_cast<int>(gBaseGradientCount)||gImportedSelected>=static_cast<int>(gImportedGradients.size()))return PF_Err_NONE;
    gImportedGradients.erase(gImportedGradients.begin()+gImportedSelected);const size_t nameIndex=size_t(gImportedSelected)-gBaseGradientCount;if(nameIndex<gImportedNames.size())gImportedNames.erase(gImportedNames.begin()+nameIndex);if(params[kGradientLibraryParam]){params[kGradientLibraryParam]->u.pd.value=1;params[kGradientLibraryParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}if(params[kMainColorsEnabledParam]){params[kMainColorsEnabledParam]->u.bd.value=0;params[kMainColorsEnabledParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
    if(gImportedGradients.size()<=gBaseGradientCount){gImportedSelected=0;gImportedPage=0;gUserPage=0;}
    else{gImportedSelected=std::max(static_cast<int>(gBaseGradientCount),std::min(gImportedSelected,static_cast<int>(gImportedGradients.size())-1));gUserPage=(gImportedSelected-int(gBaseGradientCount))/10;}
    gImportedHover=-1;saveImportedLibrary();forgetMainPaletteBackup(params);if(params[kGradientLibraryParam]){params[kGradientLibraryParam]->u.pd.value=1;params[kGradientLibraryParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}if(params[kMainColorsEnabledParam]){params[kMainColorsEnabledParam]->u.bd.value=0;params[kMainColorsEnabledParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
    auto* current=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));
    if(!current)return PF_Err_OUT_OF_MEMORY;
    float opacity=100.f;int smoothness=100;
    if(gImportedSelected>=0&&gImportedSelected<static_cast<int>(gImportedGradients.size())){*current=gImportedGradients[gImportedSelected];opacity=current->opacity[0].opacity*100.f;smoothness=current->smoothness;}
    PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);
    if(params[kMapStopOpacityParam]){params[kMapStopOpacityParam]->u.fs_d.value=opacity;params[kMapStopOpacityParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
    if(params[kGradientSmoothnessParam]){params[kGradientSmoothnessParam]->u.fs_d.value=float(smoothness);params[kGradientSmoothnessParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
    params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;
    return PF_Err_NONE;
}
PF_Err RemoveAllImported(PF_InData* in_data,PF_OutData* out_data,PF_ParamDef** params){
    if(!params||!params[kGradientUiParam]||!params[kGradientUiParam]->u.arb_d.value)return PF_Err_BAD_CALLBACK_PARAM;
    ensureGradientLibrary();
    if(gImportedGradients.size()>gBaseGradientCount)gImportedGradients.erase(gImportedGradients.begin()+gBaseGradientCount,gImportedGradients.end());
    gImportedNames.clear();gImportedSelected=0;gImportedPage=0;gUserPage=0;gImportedHover=-1;
    saveImportedLibrary();forgetMainPaletteBackup(params);
    if(params[kGradientLibraryParam]){params[kGradientLibraryParam]->u.pd.value=1;params[kGradientLibraryParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
    if(params[kMainColorsEnabledParam]){params[kMainColorsEnabledParam]->u.bd.value=0;params[kMainColorsEnabledParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
    auto* current=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));
    if(!current)return PF_Err_OUT_OF_MEMORY;
    if(!gImportedGradients.empty())*current=gImportedGradients[0];
    PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);
    if(params[kMapStopOpacityParam]){params[kMapStopOpacityParam]->u.fs_d.value=100.f;params[kMapStopOpacityParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
    if(params[kGradientSmoothnessParam]){params[kGradientSmoothnessParam]->u.fs_d.value=100.f;params[kGradientSmoothnessParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
    params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;
    return PF_Err_NONE;
}
void SetLibraryGroup(int group){(void)group;gImportedHover=-1;}
PF_Err DisableMainPalette(PF_InData* in_data,PF_ParamDef** params){
    if(params&&params[kGradientUiParam]&&params[kGradientUiParam]->u.arb_d.value){auto handle=params[kGradientUiParam]->u.arb_d.value;auto it=gMainPaletteBackups.find(handle);if(it!=gMainPaletteBackups.end()){auto* current=static_cast<GradientData*>(PF_LOCK_HANDLE(handle));if(!current)return PF_Err_OUT_OF_MEMORY;*current=it->second;PF_UNLOCK_HANDLE(handle);gMainPaletteBackups.erase(it);params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}gMainPaletteGroups.erase(handle);}
    return PF_Err_NONE;
}
PF_Err ApplyMainColorPalette(PF_InData* in_data,PF_ParamDef** params,int group){
    buildMainPalette(group,gMainPaletteData);
    if(params&&params[kGradientUiParam]&&params[kGradientUiParam]->u.arb_d.value){auto handle=params[kGradientUiParam]->u.arb_d.value;auto* current=static_cast<GradientData*>(PF_LOCK_HANDLE(handle));if(!current)return PF_Err_OUT_OF_MEMORY;if(gMainPaletteBackups.find(handle)==gMainPaletteBackups.end())gMainPaletteBackups.emplace(handle,*current);*current=gMainPaletteData;PF_UNLOCK_HANDLE(handle);gMainPaletteGroups[handle]=std::max(0,std::min(kMainPaletteCount-1,group));params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
    return PF_Err_NONE;
}
PF_Err RandomizeGradient(PF_InData* in_data,PF_ParamDef** params){
    if(!params||!params[kGradientUiParam]||!params[kGradientUiParam]->u.arb_d.value)return PF_Err_BAD_CALLBACK_PARAM;
    ensureGradientLibrary();if(gBaseGradientCount==0)return PF_Err_NONE;
    static uint32_t state=0x9e3779b9u;state^=state<<13;state^=state>>17;state^=state<<5;const size_t randomCount=gBaseGradientCount>kMainPaletteCount?gBaseGradientCount-kMainPaletteCount:gBaseGradientCount;const int index=int(state%std::max<size_t>(1,randomCount));
    auto* target=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));if(!target)return PF_Err_OUT_OF_MEMORY;
    forgetMainPaletteBackup(params);*target=gImportedGradients[index];const float opacity=target->opacity[0].opacity*100.f;const float smoothness=float(target->smoothness);PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);
    gImportedSelected=index;gSelectedOpacity=0;if(params[kGradientEnableParam]){params[kGradientEnableParam]->u.bd.value=1;params[kGradientEnableParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
    if(params[kMapStopOpacityParam]){params[kMapStopOpacityParam]->u.fs_d.value=opacity;params[kMapStopOpacityParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
    if(params[kGradientSmoothnessParam]){params[kGradientSmoothnessParam]->u.fs_d.value=smoothness;params[kGradientSmoothnessParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
    gMainPaletteGroups.erase(params[kGradientUiParam]->u.arb_d.value);
    if(params[kMainColorsEnabledParam]){params[kMainColorsEnabledParam]->u.bd.value=0;params[kMainColorsEnabledParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
    if(params[kGradientLibraryParam]){params[kGradientLibraryParam]->u.pd.value=1;params[kGradientLibraryParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;}
    params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;return PF_Err_NONE;
}
PF_Err SetSelectedOpacity(PF_InData* in_data,PF_ParamDef** params,int value){
    if(!params||!params[kGradientUiParam]||!params[kGradientUiParam]->u.arb_d.value)return PF_Err_BAD_CALLBACK_PARAM;
    auto* g=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));if(!g)return PF_Err_OUT_OF_MEMORY;
    if(gSelectedOpacity>=0&&gSelectedOpacity<g->opacityCount)g->opacity[gSelectedOpacity].opacity=Clamp01(float(value)/100.f);
    PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;return PF_Err_NONE;
}
PF_Err SetGradientSmoothness(PF_InData* in_data,PF_ParamDef** params,int value){
    if(!params||!params[kGradientUiParam]||!params[kGradientUiParam]->u.arb_d.value)return PF_Err_BAD_CALLBACK_PARAM;
    auto* g=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));if(!g)return PF_Err_OUT_OF_MEMORY;
    g->smoothness=std::max(0,std::min(100,value));PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);
    params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;return PF_Err_NONE;
}
PF_Err SetSelectedStopColor(PF_InData* in_data,PF_ParamDef** params,const PF_ParamDef* colorParam){
    if(!params||!params[kGradientUiParam]||!params[kGradientUiParam]->u.arb_d.value||!colorParam)
        return PF_Err_BAD_CALLBACK_PARAM;
    auto* g=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));
    if(!g)return PF_Err_OUT_OF_MEMORY;
    if(g->selected>=0&&g->selected<g->count){
        g->stops[g->selected].r=float(colorParam->u.cd.value.red)/255.f;
        g->stops[g->selected].g=float(colorParam->u.cd.value.green)/255.f;
        g->stops[g->selected].b=float(colorParam->u.cd.value.blue)/255.f;
        params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;
    }
    PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);
    return PF_Err_NONE;
}
}
