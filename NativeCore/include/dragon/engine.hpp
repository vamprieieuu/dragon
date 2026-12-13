#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include <map>

namespace dragon {
struct Pixel { uint8_t r=0,g=0,b=0,a=255; };
struct Image { int width=0,height=0; std::vector<Pixel> pixels; };
struct Point { double x=0,y=0; };
struct PathCmd { char type='M'; double x=0,y=0,x1=0,y1=0,x2=0,y2=0; };
struct Glyph { std::string label; std::vector<PathCmd> commands; double ink=0; };
struct Band { double y0=0,y1=0; std::string d; };
struct Layer { std::string color; std::vector<Band> bands; };
struct Result { double W=0,H=0; std::vector<Layer> layers; int count=0,points=0,cols=0,rows=0; std::string text; std::vector<std::vector<std::pair<std::string,std::string>>> cells; double ox=0,oy=0,cw=0,ch=0; std::vector<std::string> palette; };
struct Settings {
 std::string engine="ascii", asciiDither="", shapeDither="", pxPalette="auto", pxAlgo="none", detail="simple", bloomMode="baked", charset="fraktur", customChars=" .:-=+*#%@", fit="fill", dither="bayer4", algo="bayer8", palette="grey4", customPalette="#02031e #ed1438 #f6eddb", mosaicPalette="", mosaicGridColor="#000000", chroma="luma", dropColor="lightest", shape="dot", colorMode="single", gradientTarget="ascii", gradientChannel="lightness", gradientMode="linear", fg="#ee3745", bg="none", bgColor="#ffffff", dispType="none", outline="none", outlineColor="#000000", aberrationBlend="screen", bloomBlend="screen";
 double animationTime=0,randomShuffle=0,randomSpeed=0,asciiCell=0,shapeCell=0,mosaicCell=60,mosaicTone=.6,asciiDitherStrength=-1,shapeDitherStrength=-1,edgeThreshold=.25,edgeStrokeWidth=1,gradientHardness=0,gradientNonlinearity=0,gradientOriginOffset=0,gradientSymmetricalOffset=0,gradientOffset=0,gradientBlendOriginal=0,gradientOpacity=100,mosaicStrength=100; int edgeMode=0; double brightness=0,contrast=1,gamma=1,emptyBelow=.05,alphaCut=.02,cell=6,aspect=.8,glyphScale=.96,depth=1,offset=0,ditherStrength=.8,jitter=0,glitch=0,pixel=3,threshold=0,strength=1,minSize=0,maxSize=1,stroke=.18,levels=0,grain=0,dispAmount=12,dispScale=60,mosaicGap=.035,aberration=0,aberrationOpacity=.8,bloomRadius=4,bloomIntensity=.8,pxSize=10,colors=8,cleanup=1;
 int seed=7,pixelRes=6; bool invert=false,autoSort=true,bloom=false,reverseOrder=false,gradientDither=false,gradientPalette=false,wholeTextLayout=false,mosaic=false,mosaicGrid=true,gradientClamp=true,gradientSymmetry=false,gradientMirrorCycle=false,gradientCycle=false,gradientBlendAlpha=true,gradientBlendIn=false; std::vector<std::string> preparedPalette; bool useEngineStack=false,asciiEnabled=true,ditherEnabled=false,shapesEnabled=false,pixelEnabled=false,mosaicEnabled=false;
};
struct Grid { int cols=0,rows=0; double ox=0,oy=0,cw=0,ch=0; std::vector<float> ink,alpha,rgb; };
std::vector<std::string> charsets();
std::vector<std::string> palettes();
Grid sample(const Image&,double Wpt,double Hpt,double cw,double ch,const Settings&);
std::vector<int> quantize(const std::vector<float>&,int cols,int rows,int n,const std::string& algo,double strength,int seed);
Image displace(const Image&,double Wpt,const Settings&);
Result buildAscii(const Image&,double Wpt,double Hpt,const Settings&,const std::vector<Glyph>&,bool emitPaths=true);
Result buildDither(const Image&,double Wpt,double Hpt,const Settings&);
Result buildShapes(const Image&,double Wpt,double Hpt,const Settings&);
Result buildPixel(const Image&,double Wpt,double Hpt,const Settings&);
Result build(const Image&,double Wpt,double Hpt,const Settings&,const std::vector<Glyph>& glyphs={});
std::string toSvg(const Result&,const Settings&);
}
