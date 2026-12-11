#include "GradientStudio.h"
#include <cstdio>
#include <cstring>
#include <sstream>
#include <iomanip>

namespace dragon_ui {
static PF_Err AcquireDrawbotSuites(PF_InData* in, DRAWBOT_Suites* db) {
    if(!in||!in->pica_basicP||!db)return PF_Err_INTERNAL_STRUCT_DAMAGED;
    std::memset(db,0,sizeof(*db));
    SPErr e=in->pica_basicP->AcquireSuite(kDRAWBOT_DrawSuite,kDRAWBOT_DrawSuite_Version1,(const void**)&db->drawbot_suiteP);
    if(!e)e=in->pica_basicP->AcquireSuite(kDRAWBOT_SupplierSuite,kDRAWBOT_SupplierSuite_Version1,(const void**)&db->supplier_suiteP);
    if(!e)e=in->pica_basicP->AcquireSuite(kDRAWBOT_SurfaceSuite,kDRAWBOT_SurfaceSuite_Version2,(const void**)&db->surface_suiteP);
    if(!e)e=in->pica_basicP->AcquireSuite(kDRAWBOT_PathSuite,kDRAWBOT_PathSuite_Version1,(const void**)&db->path_suiteP);
    if(e){if(db->path_suiteP)in->pica_basicP->ReleaseSuite(kDRAWBOT_PathSuite,kDRAWBOT_PathSuite_Version1);if(db->surface_suiteP)in->pica_basicP->ReleaseSuite(kDRAWBOT_SurfaceSuite,kDRAWBOT_SurfaceSuite_Version2);if(db->supplier_suiteP)in->pica_basicP->ReleaseSuite(kDRAWBOT_SupplierSuite,kDRAWBOT_SupplierSuite_Version1);if(db->drawbot_suiteP)in->pica_basicP->ReleaseSuite(kDRAWBOT_DrawSuite,kDRAWBOT_DrawSuite_Version1);std::memset(db,0,sizeof(*db));}
    return (PF_Err)e;
}
static void ReleaseDrawbotSuites(PF_InData* in, DRAWBOT_Suites* db) {
    if(!in||!in->pica_basicP||!db)return;
    if(db->path_suiteP)in->pica_basicP->ReleaseSuite(kDRAWBOT_PathSuite,kDRAWBOT_PathSuite_Version1);
    if(db->surface_suiteP)in->pica_basicP->ReleaseSuite(kDRAWBOT_SurfaceSuite,kDRAWBOT_SurfaceSuite_Version2);
    if(db->supplier_suiteP)in->pica_basicP->ReleaseSuite(kDRAWBOT_SupplierSuite,kDRAWBOT_SupplierSuite_Version1);
    if(db->drawbot_suiteP)in->pica_basicP->ReleaseSuite(kDRAWBOT_DrawSuite,kDRAWBOT_DrawSuite_Version1);
    std::memset(db,0,sizeof(*db));
}

static PF_Handle NewHandle(PF_InData* in) {
    AEGP_SuiteHandler suites(in->pica_basicP);
    return suites.HandleSuite1()->host_new_handle(sizeof(GradientData));
}
PF_Err CreateDefault(PF_InData* in, PF_OutData*, PF_ArbitraryH* out) {
    if (!in || !out) return PF_Err_INTERNAL_STRUCT_DAMAGED;
    PF_Handle h=NewHandle(in); if(!h) return PF_Err_OUT_OF_MEMORY;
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
static PF_Err CopyArb(PF_InData* in,const PF_ArbitraryH* src,PF_ArbitraryH* dst) {
    if(!src||!dst||!*src||!*dst)return PF_Err_NONE;
    void* a=PF_LOCK_HANDLE(*src); void* b=PF_LOCK_HANDLE(*dst);
    if(!a||!b){if(a)PF_UNLOCK_HANDLE(*src);if(b)PF_UNLOCK_HANDLE(*dst);return PF_Err_OUT_OF_MEMORY;}
    std::memcpy(b,a,sizeof(GradientData)); PF_UNLOCK_HANDLE(*src);PF_UNLOCK_HANDLE(*dst);return PF_Err_NONE;
}
static PF_Err CompareArb(const PF_ArbitraryH* aH,const PF_ArbitraryH* bH,PF_ArbCompareResult* result) {
    if(!result)return PF_Err_INTERNAL_STRUCT_DAMAGED;
    *result=PF_ArbCompare_NOT_EQUAL;
    auto* a=static_cast<GradientData*>(PF_LOCK_HANDLE(*aH));
    auto* b=static_cast<GradientData*>(PF_LOCK_HANDLE(*bH));
    if(a&&b&&std::memcmp(a,b,sizeof(GradientData))==0)*result=PF_ArbCompare_EQUAL;
    if(a)PF_UNLOCK_HANDLE(*aH);if(b)PF_UNLOCK_HANDLE(*bH);return PF_Err_NONE;
}
PF_Err HandleArbitrary(PF_InData* in,PF_OutData* out,PF_ParamDef**,PF_LayerDef*,PF_ArbParamsExtra* ex) {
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
            if(e==PF_Err_NONE)e=CopyArb(in,&ex->u.copy_func_params.src_arbH,ex->u.copy_func_params.dst_arbPH);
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
            PF_Handle h=NewHandle(in); if(!h)return PF_Err_OUT_OF_MEMORY;
            void* p=PF_LOCK_HANDLE(h); if(!p){PF_DISPOSE_HANDLE(h);return PF_Err_OUT_OF_MEMORY;}
            std::memcpy(p,ex->u.unflatten_func_params.flat_dataPV,sizeof(GradientData));
            *ex->u.unflatten_func_params.arbPH=h; PF_UNLOCK_HANDLE(h);
        } return PF_Err_NONE;
    case PF_Arbitrary_COMPARE_FUNC:
        return CompareArb(&ex->u.compare_func_params.a_arbH,&ex->u.compare_func_params.b_arbH,ex->u.compare_func_params.compareP);
    case PF_Arbitrary_INTERP_FUNC:
        // Preserve the left gradient for topology changes; interpolate matching stops.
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
static void SortStops(GradientData* g) {
    std::sort(g->stops,g->stops+g->count,[](const Stop&a,const Stop&b){return a.position<b.position;});
}
static float StopX(const PF_Rect* f,float p){return float(f->left+10)+p*float(f->right-f->left-20);}
static PF_Err Draw(PF_InData* in,PF_OutData* out,PF_ParamDef* params[],PF_EventExtra* ex) {
    if(ex->effect_win.area!=PF_EA_CONTROL||(*ex->contextH)->w_type!=PF_Window_EFFECT||ex->effect_win.index!=kGradientUiParam)return PF_Err_NONE;
    DRAWBOT_DrawRef dr=nullptr; DRAWBOT_Suites db{};
    PF_Err err=AcquireDrawbotSuites(in_data,&db);
    PF_EffectCustomUISuite2* cui=nullptr;
    if(!err)err=in->pica_basicP->AcquireSuite(kPFEffectCustomUISuite,kPFEffectCustomUISuiteVersion2,(const void**)&cui);
    if(!err&&cui){err=cui->PF_GetDrawingReference(ex->contextH,&dr);in->pica_basicP->ReleaseSuite(kPFEffectCustomUISuite,kPFEffectCustomUISuiteVersion2);}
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
        PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);
    }
    ReleaseDrawbotSuites(in_data,&db);ex->evt_out_flags|=PF_EO_HANDLED_EVENT;return PF_Err_NONE;
}
static PF_Err Click(PF_InData* in,PF_OutData* out,PF_ParamDef* params[],PF_EventExtra* ex) {
    if(ex->effect_win.area!=PF_EA_CONTROL||ex->effect_win.index!=kGradientUiParam)return PF_Err_NONE;
    auto* g=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));if(!g)return PF_Err_NONE;
    const PF_Rect* f=&ex->effect_win.current_frame;float x=float(ex->u.do_click.screen_point.h),y=float(ex->u.do_click.screen_point.v);
    float left=float(f->left+10),right=float(f->right-10),top=float(f->top+10),bottom=top+44;int hit=-1;
    if(y>=top+30&&y<=bottom)for(int i=0;i<g->count;++i)if(std::fabs(x-StopX(f,g->stops[i].position))<9){hit=i;break;}
    bool dirty=false,drag=false;int dragIndex=-1;
    if(hit>=0&&(ex->u.do_click.modifiers&PF_Mod_OPT_ALT_KEY)&&g->count>kMinStops){
        for(int i=hit;i<g->count-1;++i)g->stops[i]=g->stops[i+1];--g->count;g->selected=std::min(g->selected,g->count-1);dirty=true;
    }else if(hit>=0){g->selected=hit;drag=true;dragIndex=hit;}
    else if(x>=left&&x<=right&&y>=top&&y<=top+30&&g->count<kMaxStops){
        float t=Clamp01((x-left)/(right-left)),r,gg,b;Sample(g,t,&r,&gg,&b);int idx=0;while(idx<g->count&&g->stops[idx].position<t)++idx;for(int j=g->count;j>idx;--j)g->stops[j]=g->stops[j-1];g->stops[idx]={t,.5f,r,gg,b,1};++g->count;g->selected=idx;dirty=true;drag=true;dragIndex=idx;
    }
    PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);
    if(dirty)params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;
    if(dirty||drag){AEGP_SuiteHandler suites(in->pica_basicP);suites.AppSuite4()->PF_InvalidateRect(ex->contextH,&ex->effect_win.current_frame);}
    if(drag){ex->u.do_click.send_drag=TRUE;ex->u.do_click.continue_refcon[1]=dragIndex;}
    ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;return PF_Err_NONE;
}
static PF_Err Drag(PF_InData* in,PF_OutData*,PF_ParamDef* params[],PF_EventExtra* ex) {
    if(ex->effect_win.area!=PF_EA_CONTROL||ex->effect_win.index!=kGradientUiParam)return PF_Err_NONE;
    int idx=(int)ex->u.do_click.continue_refcon[1];auto* g=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));if(!g)return PF_Err_NONE;
    bool changed=false;const PF_Rect* f=&ex->effect_win.current_frame;
    if(idx>=0&&idx<g->count){float t=Clamp01((float(ex->u.do_click.screen_point.h)-float(f->left+10))/float(std::max(1L,f->right-f->left-20)));float lo=idx?g->stops[idx-1].position+.001f:0;float hi=idx+1<g->count?g->stops[idx+1].position-.001f:1;g->stops[idx].position=std::max(lo,std::min(hi,t));changed=true;}
    PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);
    if(changed){params[kGradientUiParam]->uu.change_flags|=PF_ChangeFlag_CHANGED_VALUE;AEGP_SuiteHandler suites(in->pica_basicP);suites.AppSuite4()->PF_InvalidateRect(ex->contextH,&ex->effect_win.current_frame);}
    ex->evt_out_flags|=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;return PF_Err_NONE;
}
PF_Err HandleEvent(PF_InData* in,PF_OutData* out,PF_ParamDef* params[],PF_LayerDef*,PF_EventExtra* ex) {
    if(!ex)return PF_Err_NONE;
    switch(ex->e_type){case PF_Event_DRAW:return Draw(in,out,params,ex);case PF_Event_DO_CLICK:return Click(in,out,params,ex);case PF_Event_DRAG:return Drag(in,out,params,ex);default:return PF_Err_NONE;}
}
std::string PaletteHex(PF_ParamDef** params) {
    if(!params||!params[kGradientUiParam]||!params[kGradientUiParam]->u.arb_d.value)return {};
    auto* g=static_cast<GradientData*>(PF_LOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value));if(!g)return {};
    std::ostringstream out;for(int i=0;i<g->count;++i){char h[8];std::snprintf(h,sizeof(h),"#%02X%02X%02X",int(Clamp01(g->stops[i].r)*255+.5f),int(Clamp01(g->stops[i].g)*255+.5f),int(Clamp01(g->stops[i].b)*255+.5f));if(i)out<<' ';out<<h;}
    PF_UNLOCK_HANDLE(params[kGradientUiParam]->u.arb_d.value);return out.str();
}
}
