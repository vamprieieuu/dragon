const fs=require('fs');
const p=JSON.parse(fs.readFileSync(process.argv[2] || 'data/presets.json','utf8'));
const expected=['Golden Grimoire','Pixel Crypt','Arcade Tomb','CRT Ghost','Blood Fraktur','Paper Fraktur','Green Terminal','Matrix Hex','VHS Blocks','Game Boy','Macintosh 1-bit','Synthwave','Riso Print','8-bit Hero','Game Boy Sprite','Pico Dungeon','Glitch Terminal','VHS Static','Newsprint','Braille Ghost','Crosshatch Crypt','Neon Rings','Engraving'];
if(expected.some((name,index)=>Object.keys(p)[index]!==name))throw new Error('Original preset names/order differ from Dungeon/js/presets.js');
console.log(`PASS: ${expected.length} original presets retained.`);
