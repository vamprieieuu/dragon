#define NOMINMAX
#include "AEConfig.h"
#include "entry.h"
#include "AE_Effect.h"
#include "AE_EffectCB.h"
#include "AE_Macros.h"
#include "Param_Utils.h"
#include "dragon/engine.hpp"
#include "dragon/text_shaper.hpp"
#include <windows.h>
#include <gdiplus.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#pragma comment(lib,"gdiplus.lib")
enum{INPUT_LAYER=0,ENG,CELL,ASPECT,CHARSET,DEPTH,DITHER,DAMT,PIXEL,ALGO,PAL,CHROMA,THRESH,STR,SHAPE,MINSZ,MAXSZ,STROKE,LEVELS,CMODE,FG,BGMODE,BGCOLOR,BRIGHT,CONTRAST,GAMMA,EMPTY,ALPHACUT,INVERT,SEED,GRAIN,DISP,DISPAMT,DISPSCALE,ABER,ABEROP,BLOOM,BLOOMRAD,BLOOMINT,PXSIZE,PXPAL,COLORS,PXALGO,CLEAN,OUTLINE,OUTCOLOR,NP};
static ULONG_PTR gt=0;static void initGdi(){if(!gt){Gdiplus::GdiplusStartupInput i;Gdiplus::GdiplusStartup(&gt,&i,nullptr);}}
static PF_Err About(PF_InData*in_data,PF_OutData*o,PF_ParamDef*[],PF_LayerDef*){PF_SPRINTF(o->return_msg,"DRAGON Native 2.0\rFour native image engines");return PF_Err_NONE;}
static PF_Err Setup(PF_InData*,PF_OutData*o,PF_ParamDef*[],PF_LayerDef*){o->my_version=PF_VERSION(5,6,0,PF_Stage_DEVELOP,2);o->out_flags=0;o->out_flags2=PF_OutFlag2_SUPPORTS_THREADED_RENDERING;return PF_Err_NONE;}
#define F(n,a,b,d,id) do{AEFX_CLR_STRUCT(def);PF_ADD_FLOAT_SLIDERX(n,a,b,a,b,d,2,0,0,id);}while(0)
#define P(n,c,d,s,id) do{AEFX_CLR_STRUCT(def);PF_ADD_POPUP(n,c,d,s,id);}while(0)
#define C(n,r,g,b,id) do{AEFX_CLR_STRUCT(def);PF_ADD_COLOR(n,r,g,b,id);}while(0)
static PF_Err Params(PF_InData*in_data,PF_OutData*out_data,PF_ParamDef*params[],PF_LayerDef*output){PF_Err e=PF_Err_NONE;PF_ParamDef def;(void)params;(void)output;
P("Engine",4,1,"ASCII|Dither|Shapes|Pixel Art",ENG);F("Cell Size",1,40,6,CELL);F("Cell Width",.3,1.5,.8,ASPECT);
P("Character Set",9,4,"Standard|Dense|Blocks|Fraktur|Capitals|Binary|Hex|Symbols|Slashes",CHARSET);F("Depth",.3,3,1,DEPTH);
P("Dither",16,5,"None|Bayer 2|Bayer 4|Bayer 8|Bayer 16|Halftone|Radial|Horizontal|Vertical|Diagonal|White Noise|Blue Noise|Floyd|Atkinson|Stucki|Sierra Lite",DITHER);F("Dither Amount",0,1.5,.8,DAMT);
F("Dither Pixel",.25,30,3,PIXEL);P("Algorithm",15,4,"Bayer 2|Bayer 4|Bayer 8|Bayer 16|Halftone|Radial|Horizontal|Vertical|Diagonal|White Noise|Blue Noise|Floyd|Atkinson|Stucki|Sierra Lite",ALGO);
P("Palette",12,2,"Mono|Grey 4|Grey 8|Game Boy|CGA 0|CGA 1|Pico-8|RGB 3|Sepia|Risograph|Cyber|Custom",PAL);P("Chroma",2,1,"Luminance|Nearest Colour",CHROMA);F("Threshold",-.5,.5,0,THRESH);F("Strength",0,1.5,1,STR);
P("Shape",9,1,"Dots|Squares|Diamonds|Crosses|Rings|Horizontal Lines|Vertical Lines|Diagonal Lines|Braille",SHAPE);F("Minimum Size",0,1,0,MINSZ);F("Maximum Size",.1,1.6,1,MAXSZ);F("Stroke",.05,.5,.18,STROKE);F("Size Steps",0,8,0,LEVELS);
P("Colour Mode",3,1,"Single|Original|Palette",CMODE);C("Ink Colour",238,55,69,FG);P("Background",2,1,"Transparent|Colour",BGMODE);C("Background Colour",255,255,255,BGCOLOR);
F("Brightness",-.6,.6,0,BRIGHT);F("Contrast",.2,4,1,CONTRAST);F("Gamma",.3,3,1,GAMMA);F("Empty Below",0,.95,.05,EMPTY);F("Alpha Cut",0,1,.02,ALPHACUT);
AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Invert","On",0,0,INVERT);F("Seed",1,99,7,SEED);F("Grain",0,1,0,GRAIN);
P("Displacement",4,1,"None|Noise|Wave|Glitch",DISP);F("Displace Amount",0,80,12,DISPAMT);F("Displace Scale",4,300,60,DISPSCALE);F("Chromatic Aberration",0,12,0,ABER);F("Aberration Opacity",0,1,.8,ABEROP);
AEFX_CLR_STRUCT(def);PF_ADD_CHECKBOX("Bloom","On",0,0,BLOOM);F("Bloom Radius",.5,30,4,BLOOMRAD);F("Bloom Intensity",0,2,.8,BLOOMINT);
F("Pixel Art Size",2,40,10,PXSIZE);P("Pixel Palette",12,1,"Auto|Mono|Grey 4|Grey 8|Game Boy|CGA 0|CGA 1|Pico-8|RGB 3|Sepia|Risograph|Cyber",PXPAL);F("Pixel Colours",2,32,8,COLORS);
P("Pixel Dither",16,1,"None|Bayer 2|Bayer 4|Bayer 8|Bayer 16|Halftone|Radial|Horizontal|Vertical|Diagonal|White Noise|Blue Noise|Floyd|Atkinson|Stucki|Sierra Lite",PXALGO);F("Cleanup",0,3,1,CLEAN);P("Outline",3,1,"None|Darkest|Custom",OUTLINE);C("Outline Colour",0,0,0,OUTCOLOR);
out_data->num_params=NP;return e;}
static double v(PF_ParamDef**p,int i){return p[i]->u.fs_d.value;}static int pop(PF_ParamDef**p,int i){return p[i]->u.pd.value;}static bool ck(PF_ParamDef**p,int i){return p[i]->u.bd.value!=0;}
static std::string hex(PF_ParamDef**p,int i){auto c=p[i]->u.cd.value;char b[16];std::snprintf(b,sizeof(b),"#%02x%02x%02x",c.red,c.green,c.blue);return b;}
static const char* dith(int i){static const char*n[]={"none","bayer2","bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"};return n[std::max(0,std::min(15,i-1))];}
static const char* pals(int i){static const char*n[]={"mono","grey4","grey8","gameboy","cga0","cga1","pico8","rgb3","sepia","riso","cyber","custom"};return n[std::max(0,std::min(11,i-1))];}
static bool color(const std::string&s,BYTE&r,BYTE&g,BYTE&b){if(s.size()!=7)return false;unsigned z=0;try{z=std::stoul(s.substr(1),nullptr,16);}catch(...){return false;}r=z>>16;g=z>>8;b=z;return true;}
static void pathSvg(const std::string&d,Gdiplus::GraphicsPath&gp){size_t i=0;char cmd=0;double x=0,y=0,sx=0,sy=0;auto num=[&](){while(i<d.size()&&(d[i]==' '||d[i]==','))i++;char*e=nullptr;double a=std::strtod(d.c_str()+i,&e);if(e==d.c_str()+i)return 0.;i=e-d.c_str();return a;};while(i<d.size()){if(std::isalpha((unsigned char)d[i]))cmd=d[i++];if(!cmd)break;bool rel=std::islower((unsigned char)cmd);char c=std::toupper((unsigned char)cmd);if(c=='Z'){gp.CloseFigure();x=sx;y=sy;cmd=0;continue;}if(c=='M'||c=='L'){double a=num(),b=num();if(rel){a+=x;b+=y;}if(c=='M'){x=sx=a;y=sy=b;gp.StartFigure();cmd=rel?'l':'L';}else{gp.AddLine((Gdiplus::REAL)x,(Gdiplus::REAL)y,(Gdiplus::REAL)a,(Gdiplus::REAL)b);x=a;y=b;}}else if(c=='H'){double a=num();if(rel)a+=x;gp.AddLine((Gdiplus::REAL)x,(Gdiplus::REAL)y,(Gdiplus::REAL)a,(Gdiplus::REAL)y);x=a;}else if(c=='V'){double b=num();if(rel)b+=y;gp.AddLine((Gdiplus::REAL)x,(Gdiplus::REAL)y,(Gdiplus::REAL)x,(Gdiplus::REAL)b);y=b;}else if(c=='Q'){double a=num(),b=num(),u=num(),z=num();if(rel){a+=x;b+=y;u+=x;z+=y;}gp.AddBezier((Gdiplus::REAL)x,(Gdiplus::REAL)y,(Gdiplus::REAL)(x+2*(a-x)/3),(Gdiplus::REAL)(y+2*(b-y)/3),(Gdiplus::REAL)(u+2*(a-u)/3),(Gdiplus::REAL)(z+2*(b-z)/3),(Gdiplus::REAL)u,(Gdiplus::REAL)z);x=u;y=z;}else if(c=='C'){double a=num(),b=num(),u=num(),z=num(),m=num(),n=num();if(rel){a+=x;b+=y;u+=x;z+=y;m+=x;n+=y;}gp.AddBezier((Gdiplus::REAL)x,(Gdiplus::REAL)y,(Gdiplus::REAL)a,(Gdiplus::REAL)b,(Gdiplus::REAL)u,(Gdiplus::REAL)z,(Gdiplus::REAL)m,(Gdiplus::REAL)n);x=m;y=n;}else if(c=='A'){double rx=num(),ry=num(),rot=num(),la=num(),sw=num(),u=num(),z=num();if(rel){u+=x;z+=y;}double rad=std::max(rx,ry);int steps=24;double a0=std::atan2(y-(z),x-u);for(int k=1;k<=steps;k++){double a=a0+(sw?1:-1)*3.141592653589793*k/steps;double xx=(x+u)/2+rad*std::cos(a),yy=(y+z)/2+rad*std::sin(a);gp.AddLine((Gdiplus::REAL)x,(Gdiplus::REAL)y,(Gdiplus::REAL)xx,(Gdiplus::REAL)yy);x=xx;y=yy;}x=u;y=z;}}}
static PF_Err Render(PF_InData*,PF_OutData*,PF_ParamDef**p,PF_LayerDef*out){if(!p||!out||!out->data||!p[INPUT_LAYER]->u.ld.data)return PF_Err_BAD_CALLBACK_PARAM;auto*src=&p[INPUT_LAYER]->u.ld;int w=std::min<int>(src->width,out->width),h=std::min<int>(src->height,out->height);dragon::Image im;im.width=w;im.height=h;im.pixels.resize(size_t(w)*h);for(int y=0;y<h;y++){auto*r=(PF_Pixel*)((char*)src->data+y*src->rowbytes);for(int x=0;x<w;x++)im.pixels[y*w+x]={r[x].red,r[x].green,r[x].blue,r[x].alpha};}
 dragon::Settings s;s.engine=pop(p,ENG)==1?"ascii":pop(p,ENG)==2?"dither":pop(p,ENG)==3?"shapes":"pixel";s.cell=v(p,CELL);s.aspect=v(p,ASPECT);s.depth=v(p,DEPTH);s.dither=dith(pop(p,DITHER));s.ditherStrength=v(p,DAMT);s.pixel=v(p,PIXEL);s.algo=dith(pop(p,ALGO)+1);s.palette=pals(pop(p,PAL));s.chroma=pop(p,CHROMA)==2?"nearest":"luma";s.threshold=v(p,THRESH);s.strength=v(p,STR);
 static const char*sh[]={"dot","square","diamond","cross","ring","lineH","lineV","lineD","braille"};s.shape=sh[std::max(0,std::min(8,pop(p,SHAPE)-1))];s.minSize=v(p,MINSZ);s.maxSize=v(p,MAXSZ);s.stroke=v(p,STROKE);s.levels=v(p,LEVELS);s.colorMode=pop(p,CMODE)==2?"original":pop(p,CMODE)==3?"palette":"single";s.fg=hex(p,FG);s.bg=pop(p,BGMODE)==2?"color":"none";s.bgColor=hex(p,BGCOLOR);
 s.brightness=v(p,BRIGHT);s.contrast=v(p,CONTRAST);s.gamma=v(p,GAMMA);s.emptyBelow=v(p,EMPTY);s.alphaCut=v(p,ALPHACUT);s.invert=ck(p,INVERT);s.seed=v(p,SEED);s.grain=v(p,GRAIN);
 static const char*dp[]={"none","noise","wave","glitch"};s.dispType=dp[std::max(0,std::min(3,pop(p,DISP)-1))];s.dispAmount=v(p,DISPAMT);s.dispScale=v(p,DISPSCALE);s.aberration=v(p,ABER);s.aberrationOpacity=v(p,ABEROP);s.bloom=ck(p,BLOOM);s.bloomRadius=v(p,BLOOMRAD);s.bloomIntensity=v(p,BLOOMINT);
 s.pxSize=v(p,PXSIZE);s.pxPalette=pop(p,PXPAL)==1?"auto":pals(pop(p,PXPAL)-1);s.colors=v(p,COLORS);s.pxAlgo=pop(p,PXALGO)==1?"none":dith(pop(p,PXALGO)-1);s.cleanup=v(p,CLEAN);s.outline=pop(p,OUTLINE)==2?"dark":pop(p,OUTLINE)==3?"color":"none";s.outlineColor=hex(p,OUTCOLOR);
 std::vector<dragon::Glyph>glyphs;if(s.engine=="ascii"){static const std::wstring ramps[]={L" .:-=+*#%@",L" .'^\",:;Il!i><~+_-?][}{1)(|\\/tfjrxnuvczXYUJCLQ0OZmwqpdbkhao*#MW&8%B@$",L" ░▒▓█",L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz",L"ABCDEFGHIJKLMNOPQRSTUVWXYZ",L" 01",L" 0123456789ABCDEF",L" ·:+×*#",L" .-/\\|X#"};glyphs=dragon::shapeTextWindows(ramps[std::max(0,std::min(8,pop(p,CHARSET)-1))],L"",s.cell*s.aspect,s.cell,.96,"fill","simple",6,true);}
 auto res=dragon::build(im,w,h,s,glyphs);initGdi();Gdiplus::Bitmap bm(w,h,PixelFormat32bppARGB);Gdiplus::Graphics g(&bm);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);g.Clear(Gdiplus::Color(0,0,0,0));BYTE r,gg,b;if(s.bg=="color"&&color(s.bgColor,r,gg,b)){Gdiplus::SolidBrush bg(Gdiplus::Color(255,r,gg,b));g.FillRectangle(&bg,0,0,w,h);}
 for(auto&l:res.layers){if(!color(l.color,r,gg,b))continue;Gdiplus::SolidBrush br(Gdiplus::Color(255,r,gg,b));for(auto&band:l.bands){Gdiplus::GraphicsPath gp(Gdiplus::FillModeWinding);pathSvg(band.d,gp);g.FillPath(&br,&gp);}}
 Gdiplus::Rect rc(0,0,w,h);Gdiplus::BitmapData bd{};if(bm.LockBits(&rc,Gdiplus::ImageLockModeRead,PixelFormat32bppARGB,&bd)!=Gdiplus::Ok)return PF_Err_INTERNAL_STRUCT_DAMAGED;std::vector<unsigned char>buf(size_t(w)*h*4);for(int y=0;y<h;y++)std::memcpy(buf.data()+size_t(y)*w*4,(BYTE*)bd.Scan0+y*bd.Stride,size_t(w)*4);bm.UnlockBits(&bd);
 if(s.bloom&&s.bloomIntensity>0){int rad=std::max(1,std::min(30,int(std::round(s.bloomRadius))));std::vector<unsigned char>blur=buf,tmp=buf;for(int pass=0;pass<2;pass++){for(int y=0;y<h;y++)for(int x=0;x<w;x++){unsigned sums[4]={0,0,0,0};int count=0;for(int k=-rad;k<=rad;k++){int xx=pass?x:x+k,yy=pass?y+k:y;if(xx<0||xx>=w||yy<0||yy>=h)continue;size_t j=(size_t(yy)*w+xx)*4;for(int c=0;c<4;c++)sums[c]+=blur[j+c];count++;}size_t j=(size_t(y)*w+x)*4;for(int c=0;c<4;c++)tmp[j+c]=(unsigned char)(sums[c]/std::max(1,count));}blur.swap(tmp);}for(size_t i=0;i<buf.size();i+=4){for(int c=0;c<3;c++){double glow=blur[i+c]*s.bloomIntensity;buf[i+c]=(unsigned char)std::min(255.,255.-(255.-buf[i+c])*(255.-glow)/255.);}buf[i+3]=(unsigned char)std::max<double>(buf[i+3],blur[i+3]*s.bloomIntensity);}}if(s.aberration>0){int d=std::max(1,int(s.aberration));auto old=buf;for(int y=0;y<h;y++)for(int x=0;x<w;x++){size_t i=(size_t(y)*w+x)*4;buf[i]=old[(size_t(y)*w+std::max(0,x-d))*4];buf[i+2]=old[(size_t(y)*w+std::min(w-1,x+d))*4+2];}}
 for(int y=0;y<h;y++){auto*dst=(PF_Pixel*)((char*)out->data+y*out->rowbytes);for(int x=0;x<w;x++){size_t i=(size_t(y)*w+x)*4;dst[x].blue=buf[i];dst[x].green=buf[i+1];dst[x].red=buf[i+2];dst[x].alpha=buf[i+3];}}return PF_Err_NONE;}
extern "C" DllExport PF_Err PluginDataEntryFunction2(PF_PluginDataPtr in,PF_PluginDataCB2 cb,SPBasicSuite*,const char*,const char*){return PF_REGISTER_EFFECT_EXT2(in,cb,"DRAGON","DRAGON Native","Stylize",AE_RESERVED_INFO,"EffectMain","https://github.com/vamprieieuu/dragon");}
PF_Err EffectMain(PF_Cmd c,PF_InData*i,PF_OutData*o,PF_ParamDef*p[],PF_LayerDef*l,void*){switch(c){case PF_Cmd_ABOUT:return About(i,o,p,l);case PF_Cmd_GLOBAL_SETUP:return Setup(i,o,p,l);case PF_Cmd_PARAMS_SETUP:return Params(i,o,p,l);case PF_Cmd_RENDER:return Render(i,o,p,l);default:return PF_Err_NONE;}}
