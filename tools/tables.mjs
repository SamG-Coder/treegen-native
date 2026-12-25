// Turns tables of the JavaScript version into C++ data, so that nobody has to type them.
//
//   npm install            once, in this folder
//   node tools/tables.mjs
//
// A table becomes src/data/<table>.cpp and is read with
// tables::<table>("Common Poppy"), see src/table.hpp. Objects inside of a row are flattened: habit.root.
import { readFileSync, readdirSync, writeFileSync } from 'node:fs'
import { fileURLToPath } from 'node:url'
import { TREEGEN } from './treegen.mjs'

const OUT = fileURLToPath(new URL('../src/data/', import.meta.url))

// Objects of rows in the JavaScript version, and which of their columns are used. Without columns: all.
const TABLES = {
  nature: ['nature/catalog.js', 'nature'],
  shrubs: ['plants/catalog.js', 'shrubs'],
  cover: ['plants/catalog.js', 'cover'],
  plant_kind: ['plants/catalog.js', 'plantKind'],
  woody_shrubs: ['plants/woody.js', 'woodyShrubs'],
  country_trees: ['plants/countries/index.js', 'countryTrees', 'shape'],
  leaf_profiles: ['foliage.js', 'foliageProfiles'],
  shrub_leaves: ['plants/shrub-styles.js', 'shrubLeaves'],
  shrub_styles: ['plants/shrub-styles.js', 'shrubStyles'],
  shrub_habits: ['plants/shrub-styles.js', 'shrubHabits'],
  broadleaves: ['plants/broadleaves.js', 'broadleaves', 'crown,blade'],
  evergreens: ['plants/evergreens.js', 'evergreenPresets', 'barkType'],
  crowns: ['plants/woodlands.js', 'woodlandCrowns'],
  scaffolds: ['plants/australian-trees.js', 'australianCrowns'],
  fronds: ['plants/fronds.js', 'fronds'],
  seed_heads: ['plants/seed-heads.js', 'seedHeads'],
  leafy_shoots: ['plants/seed-heads.js', 'leafyShoots'],
  tussocks: ['plants/seed-heads.js', 'tussocks'],
  bark_sheets: ['plants/sheet-bark.js', 'skins'],
  bark_flakes: ['plants/sheet-bark.js', 'flaked'],
  bark_plates: ['plants/sheet-bark.js', 'planes'],
  bark_canes: ['plants/sheet-bark.js', 'canes'],
}

const quote = (text) => JSON.stringify(text).replace(/[^\x20-\x7e]/g, (c) => [...Buffer.from(c)].map((b) => '\\' + b.toString(8).padStart(3, '0')).join(''))

// A table of a module, also one that it keeps to itself.
async function tableOf(module, name) {
  const url = new URL(module, TREEGEN), exported = (await import(url))[name]
  if (exported) return exported
  const source = readFileSync(url, 'utf8').replace(/from '(\..*?)'/g, (_, path) => `from '${new URL(path, url)}'`)
  return (await import('data:text/javascript,' + encodeURIComponent(`${source}\nexport { ${name} }`)))[name]
}

function cellsOf(row, prefix = '') {
  return Object.entries(row).flatMap(([key, value]) => {
    if (value === undefined || value === null || typeof value === 'function') return []
    if (Array.isArray(value)) return cellsOf(Object.fromEntries(value.entries()), `${prefix}${key}.`).concat(`${prefix}${key}.length=${value.length}`)
    if (typeof value === 'object') return cellsOf(value, `${prefix}${key}.`)
    if (typeof value === 'string') return `${prefix}${key}='${value}`
    return `${prefix}${key}=${Number(value)}`
  })
}

function write(table, rows, comment, more = '') {
  const lines = Object.entries(rows).map(([name, row]) => '    ' + quote([name, ...cellsOf(typeof row === 'object' ? row : { value: row })].join('\t')) + ',')
  writeFileSync(
    `${OUT}${table}.cpp`,
    `// ${comment} Written by tools/tables.mjs.\n#include "table.hpp"\n\nnamespace treegen::tables {\n\nstatic const char* const rows[] = {\n${lines.join('\n')}\n};\n\nstatic const Table& whole() {\n  static const Table table(rows);\n  return table;\n}\n\nconst Row& ${table}(std::string_view name) { return whole()[name]; }\n${more}\n}  // namespace treegen::tables\n`,
  )
  console.log(`${table}: ${lines.length} rows`)
}

const { presets, rules } = await import(TREEGEN + 'rules.js')
const countries = TREEGEN + 'plants/countries/'
const { countryDraw, countryFlowers } = await import(countries + 'index.js')
// Group the custom drawings by their source module, not by form: unrelated plants can share a form.
const drawings = new Map()
for (const file of readdirSync(new URL(countries)).sort()) {
  if (!/^(cz|uk)-\w+\.js$/.test(file)) continue
  const { plants } = await import(countries + file)
  const draw = 'draw' + file.slice(0, -3).split('-').map(word => word[0].toUpperCase() + word.slice(1)).join('')
  for (const p of plants) if (p.draw && countryDraw[p.name] === p.draw) drawings.set(p.name, draw)
}
// The tussocks of New Zealand share one function.
const { newZealand } = await import(countries + 'new-zealand/index.js')
for (const p of newZealand) if (p.draw && countryDraw[p.name] === p.draw) drawings.set(p.name, 'drawNewZealandTussock')
for (const name of Object.keys(countryDraw)) {
  if (!drawings.has(name)) throw new Error(`Missing drawing for ${name}`)
}
writeFileSync(`${OUT}country_draw.cpp`, `// Custom geometry from countryDraw in plants/countries/index.js. Written by tools/tables.mjs.
#include "plants/flowers.hpp"

#include <unordered_map>

namespace treegen {

${[...new Set(drawings.values())].map(draw => `CountryDraw ${draw};`).join('\n')}

CountryDraw* countryDraw(std::string_view species) {
  static const std::unordered_map<std::string_view, CountryDraw*> drawings = {
${[...drawings].map(([name, draw]) => `      {${quote(name)}, ${draw}},`).join('\n')}
  };
  const auto found = drawings.find(species);
  return found == drawings.end() ? nullptr : found->second;
}

}  // namespace treegen
`)
const generic = Object.entries(countryFlowers).filter(([name]) => !drawings.has(name))
write('country_flowers', Object.fromEntries(generic.map(([name, { form }]) => [name, { form }])),
      'From \`countryFlowers\` in plants/countries/index.js.')
const { rockPresets } = await import(TREEGEN + 'rocks/catalog.js')
const { props } = await import(TREEGEN + 'nature/catalog.js')
const { limits, plantLimits } = await import(TREEGEN + 'rules.js')
const { assetCatalog } = await import(TREEGEN + 'index.js')
// The first native release enumerated plants, props and rocks separately. Keep its numbers,
// then append new releases in catalog order, regardless of the kind of asset.
const original = new Set(assetCatalog.filter(asset => asset.id < 1536).map(asset => asset.name))
const names = [...Object.keys(presets), ...Object.keys(props), ...Object.keys(rockPresets)]
const rows = {}
for (const species of names) if (original.has(species)) rows[species] ??= rules({ species })
if (Object.keys(rows).length !== 1536) throw new Error('Incomplete original native catalog')
for (const { name, id } of assetCatalog) {
  if (original.has(name)) continue
  if (id !== Object.keys(rows).length) throw new Error(`Unexpected catalog id ${id} for ${name}`)
  rows[name] = rules({ species: name })
}
// Woody plants have many settings, most of which are the same for all. Only the others are written down.
const usual = {}
const woody = Object.values(rows).filter((row) => !row.asset && !row.planes)
for (const key of Object.keys(woody[0])) {
  const counts = new Map()
  // Keep the compression defaults stable as new woody species are added.
  for (const row of woody) if (original.has(row.species)) counts.set(row[key], (counts.get(row[key]) ?? 0) + 1)
  usual[key] = [...counts].sort((a, b) => b[1] - a[1])[0][0]
}
for (const row of woody) {
  for (const key of Object.keys(usual)) if (row[key] === usual[key]) delete row[key]
  row.woody = 1
}
write('recipes', { woody: usual, ...rows }, 'The usual recipe of every species. Those marked `woody` build on the one of that name.', 'const std::vector<std::string_view>& species() { return whole().names(); }\n')
const bounds = {}
const kinds = { tree: 'English Oak', shrub: 'Common Hazel', flower: 'Oxeye Daisy', fern: 'Bracken', crop: 'Cabbage', grass: 'Common Reed', nature: 'Cotton Grass', rock: 'Granite Boulder' }
for (const [kind, species] of Object.entries(kinds)) {
  bounds[kind] = {}
  for (const key of new Set([...Object.keys(limits), ...Object.keys(rows[species])])) {
    const range = plantLimits(species, key)
    if (range) Object.assign(bounds[kind], { [key + '.low']: range[0], [key + '.high']: range[1] })
  }
}
write('limits', bounds, 'How far a recipe may be changed, for every kind of plant.')
// `flowers` in tree-flowers.js, together with what a recipe needs to bear them: the amount, size and colour of its
// organs, unless they are its native ones.
const { flowerSpecies, flowerOrgans, treeFlower } = await import(TREEGEN + 'tree-flowers.js')
write('tree_flowers', Object.fromEntries(flowerSpecies.map((species) => {
  const own = flowerOrgans[species]
  const flower = { ...treeFlower({ species, organ: own ? 'flower' : 'native', shape: 'bloom' }), own }
  // An empty word tells what flowers seen from afar go without.
  if (flower.far) flower.far = Object.fromEntries(Object.entries(flower.far).map(([key, value]) => [key, value ?? '']))
  return [species, flower]
})), 'From \`flowers\` and \`flowerOrgans\` in tree-flowers.js.')
const { fruitingTrees, treeFruit } = await import(TREEGEN + 'plants/tree-fruit.js')
write('tree_fruit', Object.fromEntries(fruitingTrees.map((species) => [species, treeFruit(rules({ species }))])),
      'From \`specs\` in plants/tree-fruit.js.')
// `timbers` in cut-wood.js, which keeps them to itself, and the one of every tree and shrub that is not plain.
const { timberFor } = await import(TREEGEN + 'cut-wood.js')
const [, timbers] = readFileSync(new URL('cut-wood.js', TREEGEN), 'utf8').match(/^const timbers = (\{.*?^\})/ms)
write('timbers', new Function(`return ${timbers}`)(), 'From \`timbers\` in cut-wood.js.')
write('timber_of', Object.fromEntries(Object.keys(rows).filter((species) => rows[species].woody).map((species) => [species, timberFor(species)]).filter(([, timber]) => timber !== 'plain')),
      'The timber of a species, from \`timberFor\` in cut-wood.js.')
for (const [table, [module, name, columns]] of Object.entries(TABLES)) {
  const rows = await tableOf(module, name)
  const plain = rows instanceof Map ? Object.fromEntries(rows) : { ...rows }
  if (columns) for (const [key, row] of Object.entries(plain)) plain[key] = Object.fromEntries(columns.split(',').map((column) => [column, row[column]]))
  write(table, plain, `From \`${name}\` in ${module}.`)
}
// An outline is one word, `x,y,nerve x,y,nerve ...`, and a function only a mark: plants/wild_draws.cpp has it.
const { wildPlans } = await import(TREEGEN + 'plants/wild-plans.js')
const { outlines } = await import(TREEGEN + 'plants/wild-organs.js')
const plain = (value, key) => {
  if (typeof value === 'function') return 1
  if (key === 'outline') return (outlines[value] ?? value).map((point) => point.join()).join(' ')
  if (Array.isArray(value)) return value.map((item) => plain(item))
  if (value && typeof value === 'object') return Object.fromEntries(Object.entries(value).map(([key, item]) => [key, plain(item, key)]))
  return value
}
write('wild_plans', plain(wildPlans), 'From `wildPlans` in plants/wild-plans.js.')
