const path = require('path');
const { spawnSync } = require('child_process');
const enginePath = path.resolve(process.cwd(), process.argv[2] || path.resolve(__dirname, '../../Dungeon/js/engine.js'));
const binaryPath = process.argv[3] ? path.resolve(process.cwd(), process.argv[3]) : null;
if (!binaryPath) throw new Error('Pass the compiled dragon_engine_fixture executable path.');
const E = require(enginePath);
function fixture(){const width=32,height=24,data=new Uint8ClampedArray(width*height*4);for(let y=0;y<height;y++)for(let x=0;x<width;x++){let i=(y*width+x)*4;data[i]=(x*7+y*3)&255;data[i+1]=((x^y)*9)&255;data[i+2]=(x*5+y*11)&255;data[i+3]=(x<2||y<2||x>=width-2||y>=height-2)?0:255;}return {width,height,data};}
const glyphs=[{ch:' ',cmds:[],ink:0},{ch:'.',cmds:[{type:'M',x:-1,y:-1},{type:'L',x:1,y:-1},{type:'L',x:1,y:1},{type:'L',x:-1,y:1},{type:'Z'}],ink:.1},{ch:'+',cmds:[{type:'M',x:-2,y:-.5},{type:'L',x:2,y:-.5},{type:'L',x:2,y:.5},{type:'L',x:-2,y:.5},{type:'Z'},{type:'M',x:-.5,y:-2},{type:'L',x:.5,y:-2},{type:'L',x:.5,y:2},{type:'L',x:-.5,y:2},{type:'Z'}],ink:.5},{ch:'#',cmds:[{type:'M',x:-2,y:-2},{type:'L',x:2,y:-2},{type:'L',x:2,y:2},{type:'L',x:-2,y:2},{type:'Z'}],ink:.9}];
const img=fixture();
const defaults={brightness:0,contrast:1,gamma:1,invert:false,emptyBelow:.05,alphaCut:.02,seed:7,charset:'fraktur',customChars:' .:-=+*#%@',autoSort:true,fit:'fill',cell:6,aspect:.8,glyphScale:.96,depth:1,offset:0,dither:'bayer4',ditherStrength:.8,jitter:0,glitch:0,pixel:3,algo:'bayer8',palette:'grey4',customPalette:'#02031e #ed1438 #f6eddb',chroma:'luma',threshold:0,strength:1,dropColor:'lightest',shape:'dot',minSize:0,maxSize:1,stroke:.18,levels:0,colorMode:'single',fg:'#ee3745',bg:'none',bgColor:'#ffffff',grain:0,dispType:'none',dispAmount:12,dispScale:60,aberration:0,aberrationOpacity:.8,aberrationBlend:'screen',pxSize:10,pxPalette:'auto',colors:8,pxAlgo:'none',cleanup:1,outline:'none',outlineColor:'#000000'};
const cases=[
['ascii',{engine:'ascii',charset:'custom',customChars:' .+#',cell:4,aspect:.8,dither:'bayer4',ditherStrength:.8,fg:'#ee3745'},glyphs],
['mosaic',{engine:'ascii',mosaic:true,charset:'custom',customChars:' .+#',cell:4,aspect:.8,dither:'bayer4',ditherStrength:.8,colorMode:'palette',palette:'custom',customPalette:'#0a1424 #1c2d44 #3c536b #edf4fa',bg:'color',bgColor:'#0b1424',invert:true,emptyBelow:0,autoSort:false},glyphs],
['mosaic-grid-off',{engine:'ascii',mosaic:true,mosaicGrid:false,charset:'custom',customChars:' .+#',cell:4,aspect:.8,dither:'bayer4',ditherStrength:.8,colorMode:'palette',palette:'custom',customPalette:'#0a1424 #1c2d44 #3c536b #edf4fa',bg:'color',bgColor:'#0b1424',invert:true,emptyBelow:0,autoSort:false},glyphs],
['mosaic-grid-custom',{engine:'ascii',mosaic:true,mosaicGrid:true,mosaicGridColor:'#ff00ff',charset:'custom',customChars:' .+#',cell:4,aspect:.8,dither:'bayer4',ditherStrength:.8,colorMode:'palette',palette:'custom',customPalette:'#0a1424 #1c2d44 #3c536b #edf4fa',bg:'color',bgColor:'#0b1424',invert:true,emptyBelow:0,autoSort:false},glyphs],
['dither',{engine:'dither',pixel:2,algo:'floyd',palette:'grey4',chroma:'luma',strength:1,dropColor:'none'}],
['shapes',{engine:'shapes',shape:'dot',cell:4,maxSize:1.2,colorMode:'palette',palette:'grey4'}],
['braille',{engine:'shapes',shape:'braille',cell:4,maxSize:.8,dither:'bayer4'}],
['pixel',{engine:'pixel',pxSize:3,pxPalette:'auto',pxAlgo:'none',colors:6,cleanup:1,dropColor:'none'}],
['dither-fx',{engine:'dither',pixel:2,algo:'blue',palette:'riso',chroma:'nearest',strength:.9,dropColor:'lightest',dispType:'wave',dispAmount:2,dispScale:9}],
...['bayer2','bayer4','bayer8','bayer16','halftone','radial','linesH','linesV','linesD','white','blue','floyd','atkinson','stucki','sierraLite'].map(a=>['dither-'+a,{engine:'dither',pixel:2.5,algo:a,palette:'pico8',chroma:'luma',strength:.85,dropColor:'none'}]),
...['dot','square','diamond','cross','ring','lineH','lineV','lineD'].map(a=>['shape-'+a,{engine:'shapes',shape:a,cell:3.5,minSize:.1,maxSize:1.2,stroke:.16,depth:1.1,colorMode:'palette',palette:'cyber',levels:4,dither:'bayer4',ditherStrength:.8}]),
['neon-rings',{engine:'shapes',shape:'ring',cell:8,minSize:.15,maxSize:1,stroke:.14,levels:0,depth:1,invert:true,colorMode:'palette',palette:'cyber',bg:'color',bgColor:'#0d0221',dither:'halftone'}],
...['noise','glitch'].map(a=>['disp-'+a,{engine:'dither',pixel:2.25,algo:'atkinson',palette:'grey8',dispType:a,dispAmount:4.5,dispScale:7,seed:13}]),
['ascii-source',{engine:'ascii',charset:'custom',customChars:' .+#',cell:4,aspect:.8,dither:'bayer4',ditherStrength:.8,colorMode:'source'},glyphs],
['dither-shuffle',{engine:'dither',pixel:2,algo:'blue',palette:'cyber',chroma:'nearest',strength:.8,randomShuffle:.25,seed:17}],
['shape-shuffle',{engine:'shapes',shape:'dot',cell:4,minSize:.05,maxSize:1.2,randomShuffle:.3,seed:13}],
...['alien','circuits1','circuits2','typewriter'].map(c=>['ascii-'+c,{engine:'ascii',charset:c,cell:4,aspect:.8,dither:'bayer4',ditherStrength:.8,colorMode:'source'},glyphs]),
...['monitorGlow','gameBoyDMG','oil6','retrotronic','gothicBit','curiosities','cgaPalette1','cgaPalette1Bright','cgaPalette0Bright'].map(p=>['s1-palette-'+p,{engine:'dither',pixel:2,algo:'blue',palette:p,chroma:'nearest',strength:.85,dropColor:'none'}])
];
const expected=[];
function pathHash(r){let h=14695981039346656037n;const prime=1099511628211n,mask=(1n<<64n)-1n;const add=v=>{for(const b of Buffer.from(v,'utf8')){h^=BigInt(b);h=(h*prime)&mask;}};for(const l of r.layers){add(l.color);add('\0');for(const b of l.bands){add(b.d);add('\0');}}return h.toString(16).padStart(16,'0');}
for(const [name,ss,g] of cases){let s={...defaults,...ss};let r=E.build(img,32,24,s,g||[]);expected.push([name,r.cols,r.rows,r.count,r.points,r.layers.length,pathHash(r)]);}
const actualRun=spawnSync(binaryPath,[],{encoding:'utf8'});if(actualRun.status!==0)throw new Error(actualRun.stderr||'C++ fixture failed');
const actual=actualRun.stdout.trim().split(/\r?\n/).map(line=>{const a=line.trim().split(/\s+/);return [a[0],...a.slice(1,6).map(Number),a[6]];});
if(JSON.stringify(actual)!==JSON.stringify(expected)){console.error('C++ / JavaScript reference mismatch');console.error('Expected:',JSON.stringify(expected));console.error('Actual:  ',JSON.stringify(actual));process.exit(1);}
console.log('PASS: C++ engine metrics match JavaScript reference for',expected.length,'fixtures.');
