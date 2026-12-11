#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <usp10.h>
#include "dragon/text_shaper.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cwctype>
#include <fstream>
#include <iterator>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <vector>

namespace dragon { namespace {
static uint16_t be16(const unsigned char*p){return uint16_t((p[0]<<8)|p[1]);}
static uint32_t be32(const unsigned char*p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];}
static std::wstring fontFamilyFromFile(const std::wstring&path){
 std::ifstream f(path,std::ios::binary);if(!f)return L"Arial";std::vector<unsigned char>b((std::istreambuf_iterator<char>(f)),{});if(b.size()<12)return L"Arial";int n=be16(&b[4]);size_t nameOff=0,nameLen=0;for(int i=0;i<n;i++){size_t p=12+i*16;if(p+16>b.size())break;if(std::string(reinterpret_cast<char*>(&b[p]),4)=="name"){nameOff=be32(&b[p+8]);nameLen=be32(&b[p+12]);break;}}if(!nameOff||nameOff+nameLen>b.size()||nameLen<6)return L"Arial";uint16_t count=be16(&b[nameOff+2]),strOff=be16(&b[nameOff+4]);std::wstring fallback;for(int i=0;i<count;i++){size_t p=nameOff+6+i*12;if(p+12>b.size())break;uint16_t platform=be16(&b[p]),nameId=be16(&b[p+6]),len=be16(&b[p+8]),off=be16(&b[p+10]);if(nameId!=1||platform!=3||nameOff+strOff+off+len>b.size()||len<2)continue;std::wstring s;for(size_t j=0;j+1<len;j+=2)s.push_back(wchar_t(be16(&b[nameOff+strOff+off+j])));if(!s.empty())return s;}return fallback.empty()?L"Arial":fallback;
}
static double fx(const FIXED&v){return double(v.value)+double(v.fract)/65536.;}
static Point pt(const POINTFX&p){return {fx(p.x),-fx(p.y)};}
static void parseOutline(const std::vector<unsigned char>&buf,std::vector<PathCmd>&out){
 size_t off=0;while(off+sizeof(TTPOLYGONHEADER)<=buf.size()){const auto*ph=reinterpret_cast<const TTPOLYGONHEADER*>(buf.data()+off);if(ph->cb<sizeof(TTPOLYGONHEADER)||off+ph->cb>buf.size())break;Point start=pt(ph->pfxStart),cur=start;out.push_back({'M',start.x,start.y});size_t q=off+sizeof(TTPOLYGONHEADER),end=off+ph->cb;while(q+sizeof(TTPOLYCURVE)<=end){const auto*pc=reinterpret_cast<const TTPOLYCURVE*>(buf.data()+q);if(pc->cpfx==0)break;const POINTFX*points=pc->apfx;if(pc->wType==TT_PRIM_LINE){for(int i=0;i<pc->cpfx;i++){cur=pt(points[i]);out.push_back({'L',cur.x,cur.y});}}else if(pc->wType==TT_PRIM_QSPLINE){for(int i=0;i<pc->cpfx;i++){Point c=pt(points[i]),e;if(i+1<pc->cpfx){Point nx=pt(points[i+1]);e={(c.x+nx.x)/2.,(c.y+nx.y)/2.};}else e=c;out.push_back({'Q',e.x,e.y,c.x,c.y});cur=e;}}else if(pc->wType==TT_PRIM_CSPLINE){for(int i=0;i+2<pc->cpfx;i+=3){Point c1=pt(points[i]),c2=pt(points[i+1]),e=pt(points[i+2]);out.push_back({'C',e.x,e.y,c1.x,c1.y,c2.x,c2.y});cur=e;}}size_t bytes=sizeof(TTPOLYCURVE)+(pc->cpfx-1)*sizeof(POINTFX);if(bytes==0)break;q+=bytes;}out.push_back({'Z'});off+=ph->cb;}
}
static std::string utf8(const std::wstring&s){if(s.empty())return {};int n=WideCharToMultiByte(CP_UTF8,0,s.data(),int(s.size()),nullptr,0,nullptr,nullptr);std::string o(n,'\0');WideCharToMultiByte(CP_UTF8,0,s.data(),int(s.size()),o.data(),n,nullptr,nullptr);return o;}
static std::vector<std::vector<Point>> flatten(const std::vector<PathCmd>&cmds,int qn=8){std::vector<std::vector<Point>> polys;std::vector<Point>*p=nullptr;Point cur{};for(const auto&c:cmds){if(c.type=='M'){polys.emplace_back();p=&polys.back();cur={c.x,c.y};p->push_back(cur);}else if(!p)continue;else if(c.type=='L'){cur={c.x,c.y};p->push_back(cur);}else if(c.type=='Q'){Point a=cur;for(int i=1;i<=qn;i++){double t=double(i)/qn,u=1-t;p->push_back({u*u*a.x+2*u*t*c.x1+t*t*c.x,u*u*a.y+2*u*t*c.y1+t*t*c.y});}cur={c.x,c.y};}else if(c.type=='C'){Point a=cur;for(int i=1;i<=qn;i++){double t=double(i)/qn,u=1-t;p->push_back({u*u*u*a.x+3*u*u*t*c.x1+3*u*t*t*c.x2+t*t*t*c.x,u*u*u*a.y+3*u*u*t*c.y1+3*u*t*t*c.y2+t*t*t*c.y});}cur={c.x,c.y};}else if(c.type=='Z'){if(p->size()>2&&((*p)[0].x!=p->back().x||(*p)[0].y!=p->back().y))p->push_back(p->front());p=nullptr;}}return polys;}
static double segDist(Point p,Point a,Point b){double dx=b.x-a.x,dy=b.y-a.y,L=std::hypot(dx,dy);return L>1e-8?std::abs((p.x-a.x)*dy-(p.y-a.y)*dx)/L:std::hypot(p.x-a.x,p.y-a.y);}
static void rdp(const std::vector<Point>&p,int a,int b,double tol,std::vector<char>&keep){double best=0;int bi=-1;for(int i=a+1;i<b;i++){double d=segDist(p[i],p[a],p[b]);if(d>best){best=d;bi=i;}}if(bi>=0&&best>tol){keep[bi]=1;rdp(p,a,bi,tol,keep);rdp(p,bi,b,tol,keep);}}
static std::vector<PathCmd> simplify(const std::vector<PathCmd>&cmds,double tol){auto polys=flatten(cmds,8);std::vector<PathCmd>o;for(auto&p:polys){if(p.size()<3)continue;std::vector<char>k(p.size());k.front()=k.back()=1;rdp(p,0,int(p.size())-1,tol,k);bool first=true;for(size_t i=0;i<p.size();i++)if(k[i]){o.push_back({first?'M':'L',p[i].x,p[i].y});first=false;}o.push_back({'Z'});}return o;}
static int windingAt(const std::vector<std::vector<Point>>&polys,double x,double y){int w=0;for(const auto&p:polys){for(size_t i=1;i<p.size();i++){const Point&a=p[i-1],&b=p[i];if(a.y<=y){if(b.y>y&&(b.x-a.x)*(y-a.y)-(x-a.x)*(b.y-a.y)>0)w++;}else if(b.y<=y&&(b.x-a.x)*(y-a.y)-(x-a.x)*(b.y-a.y)<0)w--;}}return w;}
static double coverageFlat(const std::vector<std::vector<Point>>&polys,double x,double y,double w,double h,int samples=4){int hit=0;for(int sy=0;sy<samples;sy++)for(int sx=0;sx<samples;sx++){double px=(x+(sx+.5)/samples)*w,py=(y+(sy+.5)/samples)*h;if(windingAt(polys,px,py)!=0)hit++;}return double(hit)/(samples*samples);}
static double coverage(const std::vector<PathCmd>&cmds,double x,double y,double w,double h,int samples=4){return coverageFlat(flatten(cmds,8),x,y,w,h,samples);}
static std::vector<PathCmd> pixelize(const std::vector<PathCmd>&cmds,double cw,double ch,int gx){int gy=std::max(2,int(std::round(gx*ch/cw))),sub=4;auto polys=flatten(cmds,8);std::vector<char>on(gx*gy);for(int y=0;y<gy;y++)for(int x=0;x<gx;x++){double sum=0;for(int yy=0;yy<sub;yy++)for(int xx=0;xx<sub;xx++)sum+=coverageFlat(polys,(x*sub+xx+.5)/(gx*sub),(y*sub+yy+.5)/(gy*sub),cw,ch,1);on[y*gx+x]=sum/(sub*sub)>.28;}std::vector<PathCmd>o;struct Run{int x0,x1,y0,h;};std::map<std::pair<int,int>,Run>open;for(int y=0;y<=gy;y++){std::map<std::pair<int,int>,Run>runs;if(y<gy)for(int x=0;x<gx;){if(!on[y*gx+x]){x++;continue;}int x0=x;while(x<gx&&on[y*gx+x])x++;runs[{x0,x}]={x0,x,y,1};}for(auto it=open.begin();it!=open.end();){auto f=runs.find(it->first);if(f!=runs.end()){it->second.h++;runs.erase(f);++it;}else{auto r=it->second;double x=r.x0*cw/gx,y0=r.y0*ch/gy,w=(r.x1-r.x0)*cw/gx,h=r.h*ch/gy;o.push_back({'M',x,y0});o.push_back({'L',x+w,y0});o.push_back({'L',x+w,y0+h});o.push_back({'L',x,y0+h});o.push_back({'Z'});it=open.erase(it);}}for(auto&kv:runs)open[kv.first]=kv.second;}return o;}
struct RunData{SCRIPT_ANALYSIS analysis{};int start=0,len=0;std::vector<WORD> glyphs,clusters;std::vector<ABC> abc;std::vector<int> advances;std::vector<GOFFSET> offsets;int glyphCount=0;};
static std::vector<PathCmd> outlineGlyph(HDC dc,WORD glyph,int em){MAT2 mat{};mat.eM11.value=1;mat.eM22.value=1;GLYPHMETRICS gm{};DWORD n=GetGlyphOutlineW(dc,glyph,GGO_NATIVE|GGO_GLYPH_INDEX,&gm,0,nullptr,&mat);if(n==GDI_ERROR||!n)return {};std::vector<unsigned char>b(n);if(GetGlyphOutlineW(dc,glyph,GGO_NATIVE|GGO_GLYPH_INDEX,&gm,n,b.data(),&mat)==GDI_ERROR)return {};std::vector<PathCmd>o;parseOutline(b,o);return o;}
static std::vector<PathCmd> cachedOutlineGlyph(HDC dc,WORD glyph,int em,const std::wstring&fontKey){static std::mutex cacheMutex;static std::map<std::pair<std::wstring,WORD>,std::vector<PathCmd>> cache;auto key=std::make_pair(fontKey,glyph);{std::lock_guard<std::mutex>lock(cacheMutex);auto it=cache.find(key);if(it!=cache.end())return it->second;}auto outline=outlineGlyph(dc,glyph,em);{std::lock_guard<std::mutex>lock(cacheMutex);if(cache.size()>4096)cache.clear();cache.emplace(std::move(key),outline);}return outline;}
static void translate(std::vector<PathCmd>&p,double dx,double dy,double scale){for(auto&c:p){c.x=c.x*scale+dx;c.y=c.y*scale+dy;c.x1=c.x1*scale+dx;c.y1=c.y1*scale+dy;c.x2=c.x2*scale+dx;c.y2=c.y2*scale+dy;}}
}
static std::vector<Glyph> shapeTextWindowsSingle(const std::wstring&text,const std::wstring&fontFile,double cellW,double cellH,double glyphScale,const std::string&fit,const std::string&detail,int pixelResolution,bool sortByInk){
 std::vector<Glyph>out;if(text.empty()||cellW<=0||cellH<=0)return out;bool systemFont=fontFile.rfind(L"system:",0)==0;std::wstring lower=fontFile;for(auto&ch:lower)ch=static_cast<wchar_t>(towlower(ch));bool forceBold=lower.find(L"|bold")!=std::wstring::npos;std::wstring family=systemFont?fontFile.substr(7,(forceBold?fontFile.size()-12:std::wstring::npos)):fontFamilyFromFile(fontFile);int added=systemFont?0:AddFontResourceExW(fontFile.c_str(),FR_PRIVATE,nullptr);HDC dc=CreateCompatibleDC(nullptr);bool hasArabic=std::any_of(text.begin(),text.end(),[](wchar_t ch){unsigned u=static_cast<unsigned>(ch);return (u>=0x0600&&u<=0x06FF)||(u>=0x0750&&u<=0x077F)||(u>=0x08A0&&u<=0x08FF)||(u>=0xFB50&&u<=0xFDFF)||(u>=0xFE70&&u<=0xFEFF)||(u>=0x1EE00&&u<=0x1EEFF);});BYTE fontCharset=hasArabic?ARABIC_CHARSET:DEFAULT_CHARSET;LONG weight=(forceBold||lower.find(L"bold")!=std::wstring::npos||lower.find(L"black")!=std::wstring::npos||lower.find(L"heavy")!=std::wstring::npos)?FW_BOLD:FW_NORMAL;HFONT font=CreateFontW(-1000,0,0,0,weight,FALSE,FALSE,FALSE,fontCharset,OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH|FF_DONTCARE,family.c_str());HGDIOBJ old=SelectObject(dc,font);TEXTMETRICW tm{};GetTextMetricsW(dc,&tm);
 int len=int(text.size()),maxItems=len+2;std::vector<SCRIPT_ITEM>items(maxItems);int itemCount=0;SCRIPT_CONTROL control{};SCRIPT_STATE state{};HRESULT hr=ScriptItemize(text.c_str(),len,maxItems,&control,&state,items.data(),&itemCount);if(FAILED(hr)||itemCount<=0)goto cleanup;
 {std::vector<RunData>runs(itemCount);for(int ri=0;ri<itemCount;ri++){auto&r=runs[ri];r.start=items[ri].iCharPos;r.len=items[ri+1].iCharPos-r.start;r.analysis=items[ri].a;if(r.len<=0)continue;int cap=r.len*3/2+16;r.glyphs.resize(cap);r.clusters.resize(r.len);std::vector<SCRIPT_VISATTR>vis(cap);SCRIPT_CACHE cache=nullptr;hr=ScriptShape(dc,&cache,text.data()+r.start,r.len,cap,&r.analysis,r.glyphs.data(),r.clusters.data(),vis.data(),&r.glyphCount);if(FAILED(hr)){ScriptFreeCache(&cache);continue;}r.glyphs.resize(r.glyphCount);r.advances.resize(r.glyphCount);r.offsets.resize(r.glyphCount);r.abc.resize(r.glyphCount);hr=ScriptPlace(dc,&cache,r.glyphs.data(),r.glyphCount,vis.data(),&r.analysis,r.advances.data(),r.offsets.data(),r.abc.data());ScriptFreeCache(&cache);if(FAILED(hr))continue;}
  std::vector<int>logicalToVisual(itemCount),visualToLogical(itemCount);std::vector<BYTE>levels(itemCount);for(int i=0;i<itemCount;i++)levels[i]=BYTE(runs[i].analysis.s.uBidiLevel);ScriptLayout(itemCount,levels.data(),visualToLogical.data(),logicalToVisual.data());
  // Preserve logical text order for the character ramp while using the already-shaped visual glyph clusters.
  for(int ri=0;ri<itemCount;ri++){auto&r=runs[ri];if(r.glyphCount<=0)continue;
std::map<int,std::vector<int>>clusterChars;for(int ci=0;ci<r.len;ci++)clusterChars[r.clusters[ci]].push_back(ci);std::vector<int>starts;for(auto&kv:clusterChars)starts.push_back(kv.first);std::sort(starts.begin(),starts.end());std::vector<std::pair<int,int>>logicalClusters;for(auto&kv:clusterChars)logicalClusters.push_back({kv.second.empty()?r.len:*std::min_element(kv.second.begin(),kv.second.end()),kv.first});std::sort(logicalClusters.begin(),logicalClusters.end());for(auto logical:logicalClusters){int start=logical.second;auto&charIndices=clusterChars[start];int end=r.glyphCount;for(int next:starts)if(next>start){end=next;break;}start=std::max(0,std::min(start,r.glyphCount));end=std::max(start,std::min(end,r.glyphCount));if(start>=end)continue;bool missing=false;for(int gi=start;gi<end;gi++)if(r.glyphs[gi]==0)missing=true;std::wstring label;for(int ci:charIndices)label.push_back(text[r.start+ci]);if(missing){Glyph mg;mg.label=utf8(label);mg.ink=-1;out.push_back(std::move(mg));continue;}Glyph g;g.label=utf8(label);double advance=0;for(int gi=start;gi<end;gi++)advance+=r.advances[gi];double scale=(cellH*glyphScale)/1000.;std::vector<PathCmd>raw;double pen=0;for(int gi=start;gi<end;gi++){auto p=cachedOutlineGlyph(dc,r.glyphs[gi],1000,fontFile);double dx=pen+r.offsets[gi].du,dy=-r.offsets[gi].dv;translate(p,dx,dy,1);raw.insert(raw.end(),p.begin(),p.end());pen+=r.advances[gi];}
   if(raw.empty()){bool whitespace=true;for(wchar_t ch:label)if(!std::iswspace(ch)){whitespace=false;break;}g.ink=whitespace?0.0:-1.0;out.push_back(std::move(g));continue;}double minx=1e30,miny=1e30,maxx=-1e30,maxy=-1e30;auto flat=flatten(raw);for(auto&poly:flat)for(auto&p:poly){minx=std::min(minx,p.x);miny=std::min(miny,p.y);maxx=std::max(maxx,p.x);maxy=std::max(maxy,p.y);}double bw=std::max(1e-6,maxx-minx),bh=std::max(1e-6,maxy-miny);double tx=0,ty=0;if(fit=="grid"){tx=-advance/2;ty=(tm.tmAscent-tm.tmDescent)/2.;translate(raw,tx*scale,ty*scale,scale);}else{double k=std::min(cellW*glyphScale/bw,cellH*glyphScale/bh);translate(raw,-(minx+maxx)/2.*k,-(miny+maxy)/2.*k,k);}
   if(detail=="simple")g.commands=simplify(raw,std::max(cellW,cellH)*.02);else if(detail=="pixel"){g.commands=pixelize(raw,cellW,cellH,pixelResolution);if(g.commands.empty())g.commands=simplify(raw,std::max(cellW,cellH)*.02);}else g.commands=std::move(raw);
   // Match the source's 48px glyph-coverage sort metric using supersampled non-zero winding coverage.
   auto metricPolys=flatten(g.commands,8);double sc=48./std::max(cellW,cellH),sum=0;for(int py=0;py<48;py++)for(int px=0;px<48;px++){double x=(px+.5-24.)/sc,y=(py+.5-24.)/sc;sum+=coverageFlat(metricPolys,x/cellW+.5,y/cellH+.5,cellW,cellH,4);}g.ink=sum/std::max(1.,cellW*sc*cellH*sc);out.push_back(std::move(g));}}
 }
 if(sortByInk)std::stable_sort(out.begin(),out.end(),[](const Glyph&a,const Glyph&b){return a.ink<b.ink;});
cleanup:
 if(old)SelectObject(dc,old);if(font)DeleteObject(font);if(dc)DeleteDC(dc);if(added)RemoveFontResourceExW(fontFile.c_str(),FR_PRIVATE,nullptr);return out;
}
std::vector<Glyph> shapeTextWindows(const std::wstring&text,const std::wstring&fontFile,double cellW,double cellH,double glyphScale,const std::string&fit,const std::string&detail,int pixelResolution,bool sortByInk,bool connectArabicWords,bool combineWholeText){
 std::vector<Glyph> out;if(text.empty())return out;
 if(combineWholeText){
  if(text.empty())return out;
  const int maxChars=std::max(8,std::min(64,int(std::sqrt(double(text.size())*std::max(1.0,cellW)/std::max(1.0,cellH))*1.45)));
  std::vector<std::wstring> lineTexts;std::wstring current;
  for(wchar_t ch:text){
   if(ch==L'\r')continue;
   if(ch==L'\n'){lineTexts.push_back(current);current.clear();continue;}
   if(std::iswspace(ch)){if(!current.empty()&&current.back()!=L' ')current.push_back(L' ');continue;}
   if(int(current.size())>=maxChars){
    size_t split=current.find_last_of(L' ');
    if(split!=std::wstring::npos&&split>0){lineTexts.push_back(current.substr(0,split));current=current.substr(split+1);}
    else{lineTexts.push_back(current);current.clear();}
   }
   current.push_back(ch);
  }
  while(!current.empty()&&current.back()==L' ')current.pop_back();if(!current.empty()||lineTexts.empty())lineTexts.push_back(current);
  auto shapeLines=[&](const std::wstring&font){
   std::vector<std::vector<Glyph>> all;all.reserve(lineTexts.size());
   for(const auto&line:lineTexts)all.push_back(line.empty()?std::vector<Glyph>{}:shapeTextWindowsSingle(line,font,cellW,cellH,glyphScale,fit,detail,pixelResolution,false));
   return all;
  };
  auto invalidLines=[&](const std::vector<std::vector<Glyph>>&v){for(size_t i=0;i<v.size();++i){if(!lineTexts[i].empty()&&v[i].empty())return true;for(const auto&g:v[i])if(g.ink<0)return true;}return false;};
  auto shaped=shapeLines(fontFile);if(invalidLines(shaped))shaped=shapeLines(L"system:Segoe UI");if(invalidLines(shaped))shaped=shapeLines(L"system:Arial");
  struct Part{std::vector<PathCmd>cmds;double cx=0,cy=0,w=0,h=0;bool space=false;};
  struct Line{std::vector<Part>parts;double width=0,height=0;};
  std::vector<Line> lines;double maxWidth=0,totalHeight=0;
  for(const auto&glyphLine:shaped){
   Line line;line.height=cellH*.62;
   for(const auto&g:glyphLine){
    Part p;
    if(g.commands.empty()){p.space=true;p.w=cellW*.24;p.h=line.height;}
    else{
     double minx=1e30,miny=1e30,maxx=-1e30,maxy=-1e30;auto polys=flatten(g.commands,8);
     for(const auto&poly:polys)for(const auto&q:poly){minx=std::min(minx,q.x);miny=std::min(miny,q.y);maxx=std::max(maxx,q.x);maxy=std::max(maxy,q.y);}
     p.cmds=g.commands;p.cx=(minx+maxx)*.5;p.cy=(miny+maxy)*.5;p.w=std::max(.01,maxx-minx);p.h=std::max(.01,maxy-miny);line.height=std::max(line.height,p.h);
    }
    line.width+=p.w;line.parts.push_back(std::move(p));
   }
   maxWidth=std::max(maxWidth,line.width);totalHeight+=line.height;lines.push_back(std::move(line));
  }
  if(lines.empty()||maxWidth<=0||totalHeight<=0)return out;
  const double lineGap=cellH*.025;totalHeight+=lineGap*std::max(0,int(lines.size())-1);
  const double scale=std::min(cellW*glyphScale/maxWidth,cellH*glyphScale/std::max(.01,totalHeight));
  Glyph combined;combined.label=utf8(text);double top=-totalHeight*.5;
  bool rtl=false;for(wchar_t ch:text){unsigned u=static_cast<unsigned>(ch);if((u>=0x0600&&u<=0x06FF)||(u>=0x0750&&u<=0x077F)||(u>=0x08A0&&u<=0x08FF)||(u>=0xFB50&&u<=0xFDFF)||(u>=0xFE70&&u<=0xFEFF)||(u>=0x1EE00&&u<=0x1EEFF)){rtl=true;break;}if((ch>=L'A'&&ch<=L'Z')||(ch>=L'a'&&ch<=L'z'))break;}
  for(const auto&line:lines){
   const double centerY=top+line.height*.5;double pen=rtl?line.width*.5:-line.width*.5;
   for(const auto&p:line.parts){
    if(p.space){pen+=rtl?-p.w:p.w;continue;}
    const double centerX=rtl?pen-p.w*.5:pen+p.w*.5;auto cmds=p.cmds;
    translate(cmds,(-p.cx+centerX)*scale,(centerY-p.cy)*scale,scale);
    combined.commands.insert(combined.commands.end(),cmds.begin(),cmds.end());pen+=rtl?-p.w:p.w;
   }
   top+=line.height+lineGap;
  }
  auto polys=flatten(combined.commands,8);double sc=48./std::max(cellW,cellH),sum=0;
  for(int py=0;py<48;py++)for(int px=0;px<48;px++){double x=(px+.5-24.)/sc,y=(py+.5-24.)/sc;sum+=coverageFlat(polys,x/cellW+.5,y/cellH+.5,cellW,cellH,4);}
  combined.ink=sum/std::max(1.,cellW*sc*cellH*sc);out.push_back(std::move(combined));return out;
 }
 auto arabic=[](wchar_t c){unsigned u=static_cast<unsigned>(c);return (u>=0x0600&&u<=0x06FF)||(u>=0x0750&&u<=0x077F)||(u>=0x08A0&&u<=0x08FF)||(u>=0xFB50&&u<=0xFDFF)||(u>=0xFE70&&u<=0xFEFF)||(u>=0x1EE00&&u<=0x1EEFF);};
 auto combining=[](wchar_t c){unsigned u=static_cast<unsigned>(c);return (u>=0x0300&&u<=0x036F)||(u>=0x064B&&u<=0x065F)||(u>=0x0670&&u<=0x0670)||(u>=0x06D6&&u<=0x06ED);};
 for(size_t pos=0;pos<text.size();){
  bool scriptArabic=arabic(text[pos]);size_t end=pos+1;
  while(end<text.size()){if(combining(text[end])){end++;continue;}if(arabic(text[end])!=scriptArabic)break;end++;}
  std::wstring part=text.substr(pos,end-pos);
  auto shapePart=[&](const std::wstring&font){
   std::vector<Glyph> result;
   if(scriptArabic&&connectArabicWords){
    auto clusters=shapeTextWindowsSingle(part,font,cellW,cellH,glyphScale,fit,detail,pixelResolution,false);
    bool bad=clusters.empty()||std::any_of(clusters.begin(),clusters.end(),[](const Glyph&g){return g.ink<0;});
    if(bad){clusters.clear();for(size_t ci=0;ci<part.size();){size_t ce=ci+1;while(ce<part.size()&&combining(part[ce]))ce++;std::wstring unit=part.substr(ci,ce-ci);auto one=shapeTextWindowsSingle(unit,font,cellW,cellH,glyphScale,fit,detail,pixelResolution,false);auto invalid=[](const std::vector<Glyph>&v){return v.empty()||std::any_of(v.begin(),v.end(),[](const Glyph&g){return g.ink<0;});};if(invalid(one))one=shapeTextWindowsSingle(unit,L"system:Segoe UI",cellW,cellH,glyphScale,fit,detail,pixelResolution,false);if(invalid(one))one=shapeTextWindowsSingle(unit,L"system:Arial",cellW,cellH,glyphScale,fit,detail,pixelResolution,false);clusters.insert(clusters.end(),std::make_move_iterator(one.begin()),std::make_move_iterator(one.end()));ci=ce;}if(clusters.empty()||std::any_of(clusters.begin(),clusters.end(),[](const Glyph&g){return g.ink<0;}))return clusters;}
    Glyph word;word.label=utf8(part);std::vector<double>widths;double total=0,maxHeight=0;
    for(const auto&g:clusters){if(g.commands.empty())continue;double minx=1e30,miny=1e30,maxx=-1e30,maxy=-1e30;auto polys=flatten(g.commands,8);for(const auto&poly:polys)for(const auto&pt:poly){minx=std::min(minx,pt.x);miny=std::min(miny,pt.y);maxx=std::max(maxx,pt.x);maxy=std::max(maxy,pt.y);}double w=std::max(.01,maxx-minx),h=std::max(.01,maxy-miny);widths.push_back(w);total+=w;maxHeight=std::max(maxHeight,h);}if(widths.empty())return clusters;
    double scale=std::min(cellW*glyphScale/std::max(.01,total),cellH*glyphScale/std::max(.01,maxHeight));double pen=total*.5;
    size_t wi=0;for(size_t i=0;i<clusters.size();++i){if(clusters[i].commands.empty())continue;auto cmds=clusters[i].commands;double center=pen-widths[wi]*.5;translate(cmds,center*scale,0,scale);word.commands.insert(word.commands.end(),cmds.begin(),cmds.end());pen-=widths[wi];wi++;}
    auto metric=flatten(word.commands,8);double sc=48./std::max(cellW,cellH),sum=0;for(int py=0;py<48;py++)for(int px=0;px<48;px++){double x=(px+.5-24.)/sc,y=(py+.5-24.)/sc;sum+=coverageFlat(metric,x/cellW+.5,y/cellH+.5,cellW,cellH,4);}word.ink=sum/std::max(1.,cellW*sc*cellH*sc);result.push_back(std::move(word));
   }else if(scriptArabic){for(size_t ci=0;ci<part.size();){size_t ce=ci+1;while(ce<part.size()&&combining(part[ce]))ce++;auto one=shapeTextWindowsSingle(part.substr(ci,ce-ci),font,cellW,cellH,glyphScale,fit,detail,pixelResolution,false);result.insert(result.end(),std::make_move_iterator(one.begin()),std::make_move_iterator(one.end()));ci=ce;}std::reverse(result.begin(),result.end());}
   else result=shapeTextWindowsSingle(part,font,cellW,cellH,glyphScale,fit,detail,pixelResolution,false);
   return result;
  };
  std::vector<Glyph> shaped=shapePart(fontFile);
  bool missing=std::any_of(shaped.begin(),shaped.end(),[](const Glyph&g){return g.ink<0;});
  if(missing){
   auto fallback=shapePart(L"system:Segoe UI");
   bool fallbackMissing=std::any_of(fallback.begin(),fallback.end(),[](const Glyph&g){return g.ink<0;});
   if(!fallback.empty()&&!fallbackMissing)shaped=std::move(fallback);
   else{auto alternate=shapePart(L"system:Arial");bool alternateMissing=std::any_of(alternate.begin(),alternate.end(),[](const Glyph&g){return g.ink<0;});if(!alternate.empty()&&!alternateMissing)shaped=std::move(alternate);}
  }
  out.insert(out.end(),std::make_move_iterator(shaped.begin()),std::make_move_iterator(shaped.end()));pos=end;
 }
 if(sortByInk)std::stable_sort(out.begin(),out.end(),[](const Glyph&a,const Glyph&b){return a.ink<b.ink;});
 return out;
}
}
#endif
