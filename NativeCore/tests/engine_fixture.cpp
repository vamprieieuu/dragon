#include "dragon/engine.hpp"
#include <iostream>
#include <string>
#include <cstdint>
#include <iomanip>
#include <sstream>
using namespace dragon;
static Image fixture(){Image im;im.width=32;im.height=24;im.pixels.resize(im.width*im.height);for(int y=0;y<im.height;y++)for(int x=0;x<im.width;x++){Pixel p;p.r=(x*7+y*3)&255;p.g=((x^y)*9)&255;p.b=(x*5+y*11)&255;p.a=(x<2||y<2||x>=im.width-2||y>=im.height-2)?0:255;im.pixels[y*im.width+x]=p;}return im;}
static std::vector<Glyph> glyphs(){std::vector<Glyph> g;g.push_back({" ",{},0});g.push_back({".",{{'M',-1,-1},{'L',1,-1},{'L',1,1},{'L',-1,1},{'Z'}},.1});g.push_back({"+",{{'M',-2,-.5},{'L',2,-.5},{'L',2,.5},{'L',-2,.5},{'Z'},{'M',-.5,-2},{'L',.5,-2},{'L',.5,2},{'L',-.5,2},{'Z'}},.5});g.push_back({"#",{{'M',-2,-2},{'L',2,-2},{'L',2,2},{'L',-2,2},{'Z'}},.9});return g;}
static uint64_t pathHash(const Result&r){uint64_t h=14695981039346656037ull;auto add=[&](const std::string&s){for(unsigned char c:s){h^=c;h*=1099511628211ull;}};for(const auto&l:r.layers){add(l.color);add(std::string(1,'\0'));for(const auto&b:l.bands){add(b.d);add(std::string(1,'\0'));}}return h;}
static void emit(const char*n,const Result&r){std::ostringstream h;h<<std::hex<<std::setfill('0')<<std::setw(16)<<pathHash(r);std::cout<<n<<" "<<r.cols<<" "<<r.rows<<" "<<r.count<<" "<<r.points<<" "<<r.layers.size()<<" "<<h.str()<<"\n";}
int main(){auto im=fixture();auto gl=glyphs();Settings s;s.engine="ascii";s.charset="custom";s.customChars=" .+#";s.cell=4;s.aspect=.8;s.dither="bayer4";s.ditherStrength=.8;s.fg="#ee3745";emit("ascii",build(im,32,24,s,gl));
Settings gradientAscii;gradientAscii.engine="ascii";gradientAscii.charset="custom";gradientAscii.customChars=" .+#";gradientAscii.cell=4;gradientAscii.aspect=.8;gradientAscii.emptyBelow=0;gradientAscii.colorMode="palette";gradientAscii.palette="custom";gradientAscii.customPalette="#ff0000 #00ff00 #0000ff";gradientAscii.gradientPalette=true;gradientAscii.gradientTarget="ascii";gradientAscii.fg="#eeeeee";auto gradientAsciiResult=build(im,32,24,gradientAscii,gl);bool gradientReachedGlyphs=false;for(const auto&layer:gradientAsciiResult.layers)if(layer.color=="#ff0000"||layer.color=="#00ff00"||layer.color=="#0000ff")gradientReachedGlyphs=true;if(!gradientReachedGlyphs)return 8;
s=Settings{};s.engine="dither";s.pixel=2;s.algo="floyd";s.palette="grey4";s.chroma="luma";s.strength=1;s.dropColor="none";emit("dither",build(im,32,24,s));
s=Settings{};s.engine="shapes";s.shape="dot";s.cell=4;s.maxSize=1.2;s.colorMode="palette";s.palette="grey4";emit("shapes",build(im,32,24,s));
s=Settings{};s.engine="shapes";s.shape="braille";s.emptyBelow=0;s.cell=4;s.maxSize=.8;s.dither="bayer4";s.ditherStrength=.8;emit("braille",build(im,32,24,s));
s=Settings{};s.engine="pixel";s.pxSize=3;s.pxPalette="auto";s.pxAlgo="none";s.colors=6;s.cleanup=1;s.dropColor="none";emit("pixel",build(im,32,24,s));
s=Settings{};s.engine="dither";s.pixel=2;s.algo="blue";s.palette="riso";s.chroma="nearest";s.strength=.9;s.dropColor="lightest";s.dispType="wave";s.dispAmount=2;s.dispScale=9;emit("dither-fx",build(im,32,24,s));
const std::vector<std::string> algos={"bayer2","bayer4","bayer8","bayer16","halftone","radial","linesH","linesV","linesD","white","blue","floyd","atkinson","stucki","sierraLite"};
for(const auto&a:algos){Settings q;q.engine="dither";q.pixel=2.5;q.algo=a;q.palette="pico8";q.chroma="luma";q.strength=.85;q.dropColor="none";std::string nm="dither-"+a;emit(nm.c_str(),build(im,32,24,q));}
const std::vector<std::string> shapes={"dot","square","diamond","cross","ring","lineH","lineV","lineD"};
for(const auto&a:shapes){Settings q;q.engine="shapes";q.shape=a;q.cell=3.5;q.minSize=.1;q.maxSize=1.2;q.stroke=.16;q.depth=1.1;q.colorMode="palette";q.palette="cyber";q.levels=4;q.dither="bayer4";q.ditherStrength=.8;std::string nm="shape-"+a;emit(nm.c_str(),build(im,32,24,q));}
Settings neon;neon.engine="shapes";neon.shape="ring";neon.cell=8;neon.minSize=.15;neon.maxSize=1;neon.stroke=.14;neon.levels=0;neon.depth=1;neon.invert=true;neon.colorMode="palette";neon.palette="cyber";neon.bg="color";neon.bgColor="#0d0221";neon.dither="halftone";neon.shapeDither="halftone";emit("neon-rings",build(im,32,24,neon));
for(const auto&a:std::vector<std::string>{"noise","glitch"}){Settings q;q.engine="dither";q.pixel=2.25;q.algo="atkinson";q.palette="grey8";q.dispType=a;q.dispAmount=4.5;q.dispScale=7;q.seed=13;std::string nm="disp-"+a;emit(nm.c_str(),build(im,32,24,q));}
s=Settings{};s.engine="ascii";s.charset="custom";s.customChars=" .+#";s.cell=4;s.aspect=.8;s.dither="bayer4";s.ditherStrength=.8;s.colorMode="source";emit("ascii-source",build(im,32,24,s,gl));
s=Settings{};s.engine="dither";s.pixel=2;s.algo="blue";s.palette="cyber";s.chroma="nearest";s.strength=.8;s.randomShuffle=.25;s.seed=17;emit("dither-shuffle",build(im,32,24,s));
s=Settings{};s.engine="shapes";s.shape="dot";s.cell=4;s.minSize=.05;s.maxSize=1.2;s.randomShuffle=.3;s.seed=13;emit("shape-shuffle",build(im,32,24,s));
for(const auto&a:std::vector<std::string>{"alien","circuits1","circuits2","typewriter"}){Settings q;q.engine="ascii";q.charset=a;q.cell=4;q.aspect=.8;q.dither="bayer4";q.ditherStrength=.8;q.colorMode="source";std::string nm="ascii-"+a;emit(nm.c_str(),build(im,32,24,q,gl));}
for(const auto&a:std::vector<std::string>{"monitorGlow","gameBoyDMG","oil6","retrotronic","gothicBit","curiosities","cgaPalette1","cgaPalette1Bright","cgaPalette0Bright"}){Settings q;q.engine="dither";q.pixel=2;q.algo="blue";q.palette=a;q.chroma="nearest";q.strength=.85;q.dropColor="none";std::string nm="s1-palette-"+a;emit(nm.c_str(),build(im,32,24,q));}
Settings stack;stack.useEngineStack=true;stack.asciiEnabled=true;stack.ditherEnabled=true;stack.shapesEnabled=true;stack.pixelEnabled=true;stack.asciiCell=4;stack.shapeCell=4;stack.cell=4;stack.pixel=2;stack.pxSize=2;stack.pxPalette="auto";stack.pxAlgo="none";stack.colors=6;stack.cleanup=1;stack.palette="grey4";stack.algo="bayer4";stack.shape="dot";auto allEngines=build(im,32,24,stack,gl);if(allEngines.cells.empty()||allEngines.layers.size()<4)return 7;
Settings edge;edge.engine="ascii";edge.cell=4;edge.aspect=.8;edge.edgeMode=1;edge.edgeThreshold=.01;edge.edgeStrokeWidth=2;auto edgeOnly=buildAscii(im,32,24,edge,gl);if(edgeOnly.count<=0)return 3;edge.edgeMode=2;auto edgeFill=buildAscii(im,32,24,edge,gl);if(edgeFill.count<edgeOnly.count)return 4;
Settings news;news.engine="shapes";news.shape="dot";news.cell=6;news.maxSize=1.35;news.fg="#151515";if(buildShapes(im,32,24,news).count<=0)return 5;
Settings engraving;engraving.engine="shapes";engraving.shape="lineH";engraving.cell=4;engraving.maxSize=1;if(buildShapes(im,32,24,engraving).count<=0)return 6;
}
