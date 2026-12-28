// Hydra, without a browser. Hydra's own generator (npm hydra-synth, by Olivia Jack and others, AGPL v3) turns code into shaders; this
// file stands in for the page around it, so that Twinlane Video can run the result. HydraPlayer.cpp calls the __functions at the end.
import Generator from './package/src/generator-factory.js'
import ArrayUtils from './package/src/lib/array-utils.js'
import glslFunctions from './package/src/glsl/glsl-functions.js'

const G = globalThis
let said = ''
const say = (...a) => { const t = a.map(x => x && x.message ? x.message : String(x)).join(' '); if (!said && t) said = t }
G.console = { log: () => {}, info: () => {}, debug: () => {}, warn: say, error: say }
G.window = G
ArrayUtils.init()
for (const k of ['fast', 'smooth', 'ease', 'offset', 'fit']) Object.defineProperty(Array.prototype, k, { enumerable: false }) // for..in over an array stays what it was

class Output {
  constructor (id) { this.id = id; this.precision = 'highp'; this.uniforms = {}; this.pass = null }
  render (passes) { this.pass = passes[0] || null }
  getTexture () { return this } // both may stand where a picture is wanted
  getCurrent () { return this }
  resize () {}
}
const noCamera = 'Put the camera or video on a layer below this clip, and use s0: it is everything that is below'
class Source {
  constructor (id) { this.id = 4 + id }
  getTexture () { return this }
  clear () {}
  resize () {}
  init () { throw new Error(noCamera) } initCam () { throw new Error(noCamera) } initVideo () { throw new Error(noCamera) }
  initImage () { throw new Error(noCamera) } initScreen () { throw new Error(noCamera) } initStream () { throw new Error(noCamera) }
}
const o = [0, 1, 2, 3].map(i => new Output(i)), s = [0, 1, 2, 3].map(i => new Source(i))
let shown = 0, bins = 4, cut = 2, scale = 10, smooth = 0.4, last = []
const audio = {
  fft: [0, 0, 0, 0], vol: 0,
  setBins (n) { bins = Math.max(1, Math.min(64, Math.round(n))); last = new Array(bins).fill(0); this.fft = new Array(bins).fill(0) },
  setCutoff (c) { cut = c }, setScale (c) { scale = c }, setSmooth (c) { smooth = Math.max(0, Math.min(0.99, c)) }, show () {}, hide () {}, onBeat () {}
}
last = [0, 0, 0, 0]
const generator = new Generator({ defaultOutput: o[0], defaultUniforms: {}, changeListener: ({ type, method, synth }) => { if (type === 'add') G[method] = synth.generators[method] } })
const names = glslFunctions().map(f => ({ name: f.name, type: f.type, in: f.inputs.map(i => [i.name, typeof i.default === 'number' ? i.default : null]) }))

Object.assign(G, {
  o0: o[0], o1: o[1], o2: o[2], o3: o[3], s0: s[0], s1: s[1], s2: s[2], s3: s[3], a: Object.assign(G.a || {}, audio),
  time: 0, beat: 0, bpm: 120, speed: 1, fps: undefined, width: 1280, height: 720, k1: 0, k2: 0, k3: 0, k4: 0, mouse: { x: 0, y: 0 }, stats: { fps: 60 },
  update: () => {}, afterUpdate: () => {}, setFunction: f => generator.setFunction(f), setResolution () {}, screencap () {}, loop () {},
  render: x => { shown = x instanceof Output ? x.id : -1 }, // -1: the four of them side by side
  hush: () => { o.forEach(x => G.solid(0, 0, 0, 0).out(x)); shown = 0; G.update = () => {}; G.afterUpdate = () => {} },
  loadScript () { throw new Error('Other scripts cannot be loaded here: there is no web page. Paste the functions you need, with setFunction') },
  setTimeout () { return 0 }, setInterval () { return 0 }, clearTimeout () {}, clearInterval () {}, requestAnimationFrame () { return 0 }, alert () {}
})
G.synth = G

const isPicture = v => v instanceof Output || v instanceof Source
let plan = []
G.__names = () => JSON.stringify(names)
G.__run = (code) => {
  said = ''; shown = 0; o.forEach(x => { x.pass = null })
  if (/^\s*(await|import)\b/m.test(code)) code = code.replace(/^(\s*)await\s+/gm, '$1') // so that the reason is the script it wants, not the word
  let error = '', line = 0
  try { (new Function(code))() } catch (e) { error = (e && e.name ? e.name + ': ' : '') + (e && e.message !== undefined ? e.message : String(e)); const m = /<(?:input|eval|anonymous)>:(\d+)/.exec(e && e.stack || ''); if (m) line = Math.min(code.split('\n').length, Math.max(1, Number(m[1]) - 2))
    if (/not a function/.test(error)) { const known = new Set([...names.map(f => f.name), 'out', 'glsl']); for (const f of code.replace(/\/\/.*$/gm, '').matchAll(/\.\s*([A-Za-z_]\w*)\s*\(/g)) if (!known.has(f[1]) && !(f[1] in Array.prototype) && !(f[1] in Math) && !(f[1] in G.a) && !(f[1] in String.prototype) && !(f[1] in Number.prototype)) { error = 'There is no ' + f[1] + ' here'; line = code.slice(0, code.indexOf(f[0])).split('\n').length; break } } }
  if (!error && said) error = said.replace('shader could not compile ', '')
  plan = []
  const outs = o.map(x => {
    if (!x.pass) return null
    const kinds = {}; for (const m of x.pass.frag.matchAll(/uniform\s+(\w+)\s+(\w+)\s*;/g)) kinds[m[2]] = m[1]
    const u = Object.keys(x.pass.uniforms).filter(n => n !== 'time' && n !== 'resolution' && n !== 'prevBuffer' && kinds[n])
    plan.push([x.pass.uniforms, u]); return { out: x.id, frag: x.pass.frag, uniforms: u.map(n => [n, kinds[n]]), last: u.some(n => kinds[n] === 'sampler2D' && typeof x.pass.uniforms[n] === 'function' && x.pass.uniforms[n]() instanceof Output) }
  }).filter(x => x)
  if (!error && !outs.length && code.trim()) error = 'Nothing is shown yet: end a line with .out()'
  return JSON.stringify({ error, line, outs, shown })
}
// t: seconds, dt: milliseconds, k: four knobs, then how loud everything is and 32 bands of the sound, low to high
G.__tick = (t, beat, dt, w, h, nums) => {
  const v = nums.split(',').map(Number)
  G.time = t; G.beat = beat; G.width = w; G.height = h; G.k1 = v[0]; G.k2 = v[1]; G.k3 = v[2]; G.k4 = v[3]
  const A = G.a, raw = v.slice(5); A.vol = v[4]
  if (dt > 0 || !A.fft.length) for (let i = 0; i < bins; ++i) {
    const from = Math.floor(i * raw.length / bins), to = Math.max(from + 1, Math.floor((i + 1) * raw.length / bins)); let m = 0; for (let j = from; j < to; ++j) m = Math.max(m, raw[j])
    last[i] = (last[i] || 0) * smooth + m * (1 - smooth); A.fft[i] = Math.max(0, Math.min(1, (last[i] - cut / 40) * scale / 10))
  }
  try { if (typeof G.update === 'function') G.update(dt) } catch (e) { say(e) }
  const props = { time: t, bpm: G.bpm, mouse: G.mouse, resolution: [w, h] }, r = []
  for (const [u, n] of plan) for (const k of n) { let x = u[k]; if (typeof x === 'function') { try { x = x(null, props) } catch (e) { say(e); x = 0 } } r.push(isPicture(x) ? x.id : typeof x === 'number' && isFinite(x) ? x : 0) }
  try { if (typeof G.afterUpdate === 'function') G.afterUpdate(dt) } catch (e) { say(e) }
  return r.join(',')
}
G.__begin = (bpm) => { G.bpm = bpm; last = new Array(bins).fill(0) }
G.__speed = () => String(Number(G.speed) || 0)
G.__shown = () => String(shown)
G.__said = () => { const t = said; said = ''; return t }
