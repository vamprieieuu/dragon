const fs = require('fs');
const path = require('path');
const assert = require('assert');
const nativePath = path.resolve(process.argv[2] || 'data/presets.json');
const sourcePath = path.resolve(process.argv[3] || 'Dungeon/js/presets.js');
const native = JSON.parse(fs.readFileSync(nativePath, 'utf8'));
global.window = {};
require(sourcePath);
const source = global.window.ASP || {};
const expected = ['Golden Grimoire','Pixel Crypt','Arcade Tomb','CRT Ghost','Blood Fraktur','Paper Fraktur','Green Terminal','Matrix Hex','VHS Blocks','Game Boy','Macintosh 1-bit','Synthwave','Riso Print','8-bit Hero','Game Boy Sprite','Pico Dungeon','Glitch Terminal','VHS Static','Newsprint','Braille Ghost','Crosshatch Crypt','Neon Rings','Engraving','Alien Signal','Crossword','Matrix 2','Motherboard','Mosaic'];
const names = Object.keys(native);
if (expected.some((name, index) => names[index] !== name)) throw new Error('Original preset names/order differ from Dungeon/js/presets.js');
const stable = value => Array.isArray(value) ? value.map(stable) : value && typeof value === 'object' ? Object.fromEntries(Object.keys(value).sort().map(key => [key, stable(value[key])])) : value;
for (const name of expected) {
  if (!source[name]) throw new Error('Missing source JavaScript preset: ' + name);
  assert.deepStrictEqual(stable(native[name]), stable(source[name]), 'Native preset differs from original JavaScript preset: ' + name);
}

console.log('PASS: all 28 native Choose a Spell presets exactly match Dungeon/js/presets.js.');
