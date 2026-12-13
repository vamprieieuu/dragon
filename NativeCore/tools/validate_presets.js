const fs = require('fs');
const path = require('path');
const assert = require('assert');
const nativePath = path.resolve(process.argv[2] || 'data/presets.json');
const sourcePath = path.resolve(process.argv[3] || 'Dungeon/js/presets.js');
const native = JSON.parse(fs.readFileSync(nativePath, 'utf8'));
global.window = {};
require(sourcePath);
const source = global.window.ASP || {};
const expected = ['Golden Grimoire','Pixel Crypt','Arcade Tomb','CRT Ghost','Blood Fraktur','Paper Fraktur','Green Terminal','Matrix Hex','VHS Blocks','Game Boy','Macintosh 1-bit','Synthwave','Riso Print','8-bit Hero','Game Boy Sprite','Pico Dungeon','Glitch Terminal','VHS Static','Newsprint','Braille Ghost','Crosshatch Crypt','Neon Rings','Engraving','Alien Signal','Crossword','Matrix 2','Motherboard','Mosaic','Thermal Blueprint','Moonlit Etching','Prism Mosaic'];
const names = Object.keys(native);
if (expected.some((name, index) => names[index] !== name)) throw new Error('Original preset names/order differ from Dungeon/js/presets.js');
const stable = value => Array.isArray(value) ? value.map(stable) : value && typeof value === 'object' ? Object.fromEntries(Object.keys(value).sort().map(key => [key, stable(value[key])])) : value;
for (const name of expected) {
  if (!source[name]) throw new Error('Missing source JavaScript preset: ' + name);
  assert.deepStrictEqual(stable(native[name]), stable(source[name]), 'Native preset differs from original JavaScript preset: ' + name);
}

const pluginPath = path.resolve(process.argv[4] || 'DRAGONPlugin/src/Dragon.cpp');
const headerPath = path.resolve(process.argv[5] || 'DRAGONPlugin/src/GradientStudio.h');
const plugin = fs.readFileSync(pluginPath, 'utf8');
const registry = plugin.match(/static const char\*names\[\]=\{([^}]*)\}/);
if (!registry) throw new Error('Native Choose a Spell registry was not found');
const registryNames = [...registry[1].matchAll(/"([^"]+)"/g)].map(match => match[1]);
assert.deepStrictEqual(registryNames, expected, 'Native C++ Choose a Spell registry differs from the preset data order');
if (!plugin.includes('presetIndex>32')) throw new Error('Native Choose a Spell preset index limit does not include all 31 built-in spells');
const header = fs.readFileSync(headerPath, 'utf8');
const enumBody = plugin.match(/enum\{([^}]*)\};/);
if (!enumBody) throw new Error('Native parameter enum was not found');
const enumIds = enumBody[1].split(',').map((name, index) => [name.trim(), index]);
const idMap = Object.fromEntries(enumIds);
const headerPairs = {
  kGradientUiParam: 'GRADIENT_UI', kImportGrdParam: 'IMPORT_GRD', kStopColorParam: 'STOP_COLOR',
  kGradientSmoothnessParam: 'GRADIENT_SMOOTHNESS', kGradientOpacityParam: 'GRADIENT_OPACITY',
  kGradientReverseParam: 'GRADIENT_REVERSE', kGradientDitherParam: 'GRADIENT_DITHER',
  kGradientEnableParam: 'GRADIENT_ENABLED', kRemoveGradientParam: 'REMOVE_GRADIENT',
  kRemoveAllImportedParam: 'REMOVE_ALL_GRADIENTS', kMainColorsEnabledParam: 'MAIN_COLORS_ENABLED',
  kRandomGradientEnabledParam: 'RANDOM_GRADIENT', kGradientTargetParam: 'GRADIENT_TARGET',
  kGradientLibraryParam: 'GRADIENT_LIBRARY', kMapChannelParam: 'MAP_CHANNEL',
  kMapModeParam: 'MAP_MODE', kMapHardnessParam: 'MAP_HARDNESS',
  kMapNonlinearityParam: 'MAP_NONLINEARITY', kMapStopOpacityParam: 'MAP_STOP_OPACITY'
};
for (const [constant, enumName] of Object.entries(headerPairs)) {
  const match = header.match(new RegExp(constant + '\\s*=\\s*(\\d+)'));
  if (!match || Number(match[1]) !== idMap[enumName]) throw new Error('Gradient Studio parameter ID mismatch: ' + constant + ' must equal ' + idMap[enumName]);
}
const mosaicPreset = source['Mosaic'];
const prismPreset = source['Prism Mosaic'];
if (!mosaicPreset || mosaicPreset.engine !== 'mosaic' || mosaicPreset.mosaic !== true ||
    !mosaicPreset.charset || !mosaicPreset.font) {
  throw new Error('Mosaic JavaScript source must retain its ASCII overlay settings alongside Mosaic');
}
if (!prismPreset || prismPreset.engine !== 'mosaic' || prismPreset.mosaic !== true ||
    prismPreset.charset || prismPreset.font) {
  throw new Error('Prism Mosaic must remain a Mosaic-only preset');
}
if (!plugin.includes('m["mosaic"]=="true"&&m.count("charset")&&m.count("font")') ||
    !plugin.includes('s.mosaic&&m.count("charset")&&m.count("font")')) {
  throw new Error('Native Mosaic/ASCII preset routing does not match the JavaScript preset data');
}
if (!plugin.includes('(m["colorMode"]=="palette")?2:1')) {
  throw new Error('Native preset color mode must follow each JavaScript preset');
}
console.log('PASS: all 31 native presets exactly match JavaScript; Mosaic retains its ASCII overlay and Prism Mosaic remains Mosaic-only.');
