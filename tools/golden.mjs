// Writes what the JavaScript version grows, for tests/test_treegen.cpp to compare with.
//
//   node native/treegen/tools/golden.mjs game                  the plants, grasses and soils of the game
//   node native/treegen/tools/golden.mjs "Common Poppy" "Sea Holly"   some species, seen from close by
//   node native/treegen/tools/golden.mjs kind:fern:20          the first 20 species of a kind (shrub, grass, flower,
//                                                              crop, fern, tree, nature, rock)
//   node native/treegen/tools/golden.mjs maps:tree:40 "maps:tree:40:balanced"   only the pictures of trees or shrubs,
//                                                              128 texels wide, as maps-<name> or far-<name>
//
// Run it from the folder of the RPG. The files land in native/cache/golden. Pictures are 256 texels wide.
import { existsSync, mkdirSync, writeFileSync } from 'node:fs'
import { createGrassTile, createTree, generateGroundMaps, generateMaps, groundSettings, presets } from 'threejs-tree-gen'
import { GROUND } from '../../../game/scene/ground.js'
import { SPECIES } from '../../../game/scene/species.js'
import { TURF } from '../../../game/scene/turf.js'

const { plantKind } = await import('file:///D:/TreeGen/src/plants/catalog.js')
const { props } = await import('file:///D:/TreeGen/src/nature/catalog.js')
const { rockPresets } = await import('file:///D:/TreeGen/src/rocks/catalog.js')
const OUT = 'native/cache/golden/'
mkdirSync(OUT, { recursive: true })

class Output {
  chunks = []
  bytes(data) {
    this.chunks.push(Buffer.from(data.buffer, data.byteOffset, data.byteLength))
  }
  words(...values) {
    this.bytes(Uint32Array.from(values))
  }
  text(value) {
    const letters = Buffer.from(value)
    this.words(letters.length)
    this.chunks.push(letters, Buffer.alloc((4 - (letters.length % 4)) % 4))
  }
  save(name) {
    writeFileSync(`${OUT}${name}.bin`, Buffer.concat(this.chunks))
  }
}

function image(file, texture) {
  if (!texture) return file.words(0, 0)
  const levels = [texture.image.data, ...texture.mipmaps.slice(1).map((mip) => mip.data)]
  file.words(texture.image.width, levels.length)
  for (const level of levels) file.bytes(level)
}

function mesh(file, geometry) {
  const { position, normal, uv, color } = geometry.attributes
  file.words(position.count, geometry.index.count)
  for (const { array } of [position, normal, color, uv]) file.bytes(Float32Array.from(array))
  file.bytes(Uint32Array.from(geometry.index.array))
}

const settingsOf = (recipe) => Object.entries(recipe).map(([key, value]) => `${key}=${typeof value === 'number' ? value : "'" + value}`).join('\n')

function plant(name, recipe) {
  const whole = { detail: 'closeup', resolution: 256, barkResolution: 256, ...recipe }
  const file = new Output()
  file.text('plant')
  file.text(settingsOf(whole))
  const tree = createTree(whole)
  const meshes = tree.children.filter((child) => child.geometry.index.count)
  file.words(meshes.length)
  for (const child of meshes) {
    file.words(child.name === 'leaf' && tree.parameters.asset !== 'nature' ? 1 : 0)
    mesh(file, child.geometry)
    const { albedo, normal, orm } = tree.maps[child.name]
    for (const map of [albedo, normal, orm]) image(file, map)
  }
  file.save(name)
  tree.dispose()
}

function pictures(name, recipe) {
  const whole = { resolution: 128, ...recipe }
  const file = new Output()
  file.text('maps')
  file.text(settingsOf(whole))
  for (const kind of ['bark', 'leaf']) {
    const { albedo, normal, orm } = generateMaps(whole, kind)
    for (const map of [albedo, normal, orm]) image(file, map)
  }
  file.save(name)
}

function grass(name, recipe) {
  const whole = { quality: 'high', size: 3, ...recipe }
  const file = new Output()
  file.text('grass')
  file.text(settingsOf(whole))
  mesh(file, createGrassTile(whole, 64).children.find((child) => child.name === 'Grass').geometry)
  file.save(name)
}

function soil(name, recipe) {
  const file = new Output()
  file.text('ground')
  file.text(settingsOf(recipe))
  const maps = generateGroundMaps(groundSettings(recipe), 256)
  for (const map of [maps.albedo, maps.normal, maps.orm]) image(file, map)
  file.save(name)
}

const jobs = []
for (const word of process.argv.slice(2)) {
  if (word === 'game') {
    for (const [name, { recipe }] of Object.entries(SPECIES)) jobs.push([name, () => plant(name, recipe)])
    for (const [name, { recipe }] of Object.entries(TURF)) jobs.push(['turf-' + name, () => grass('turf-' + name, recipe)])
    for (const [name, recipe] of Object.entries(GROUND)) jobs.push(['soil-' + name, () => soil('soil-' + name, recipe)])
  } else if (/^(kind|maps):/.test(word)) {
    const [what, kind, count = 10, detail = 'closeup'] = word.split(':')
    const kindOf = (name) => (rockPresets[name] ? 'rock' : props[name] || presets[name]?.asset ? 'nature' : (plantKind[name] ?? 'tree'))
    const names = [...Object.keys(presets), ...Object.keys(props), ...Object.keys(rockPresets)].filter((name) => kindOf(name) === kind)
    const prefix = detail === 'closeup' ? 'maps-' : 'far-'
    for (const species of names.slice(0, count))
      jobs.push(what === 'kind' ? [species, () => plant(species, { species })] : [prefix + species, () => pictures(prefix + species, { species, detail })])
  } else jobs.push([word, () => plant(word, { species: word })])
}
for (const [name, run] of jobs) {
  if (existsSync(`${OUT}${name}.bin`)) continue
  try {
    run()
  } catch (error) {
    console.log(`${name}: ${error.message}`)
  }
}
console.log(`${jobs.length} files are there`)
