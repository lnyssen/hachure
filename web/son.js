// Le son : sinus, clic, bruit, impulsion, donnée. Rien d’enregistré, tout est calculé.
import { S } from './etat.js';

export const son = { ac: null, on: false };
let entree, volume, bus, sortie, bruitB, cap;

export const vif = () => son.on && son.ac?.state === 'running';
export const maint = () => vif() ? son.ac.currentTime : performance.now() / 1000;

export function demarre() {
  if (!son.ac) {
    const ac = son.ac = new (window.AudioContext || window.webkitAudioContext)({ latencyHint: 'interactive' });
    volume = ac.createGain(); volume.gain.value = 0;
    const net = ac.createBiquadFilter(); net.type = 'highpass'; net.frequency.value = 18;
    const c = ac.createDynamicsCompressor(); c.threshold.value = -10; c.attack.value = .001; c.release.value = .06;
    const lim = ac.createGain(); lim.gain.value = .36;
    sortie = ac.createWaveShaper();       // limite douce : jamais de saturation en sortie
    sortie.curve = Float32Array.from({ length: 1025 }, (_, i) => Math.tanh(i / 256 - 2) / Math.tanh(2) * .95);
    entree = ac.createGain(); entree.connect(volume);
    bus = ac.createGain(); bus.connect(entree);   // sons tenus, que l’impulsion écarte
    volume.connect(net).connect(c).connect(lim).connect(sortie).connect(ac.destination);
    bruitB = ac.createBuffer(1, ac.sampleRate, ac.sampleRate);
    const d = bruitB.getChannelData(0); for (let i = 0; i < d.length; i++) d[i] = Math.random() * 2 - 1;
  }
  return son.ac.resume();
}
export const noeuds = () => ({ ac: son.ac, sortie });
export function regle() { if (son.ac) volume.gain.setTargetAtTime(son.on ? S.vol ** 1.5 * 1.4 : 0, son.ac.currentTime, .008); }

export function tenu() {                  // un oscillateur qui reste ouvert
  const o = son.ac.createOscillator(), g = son.ac.createGain(); g.gain.value = 0;
  o.connect(g).connect(bus); o.start(); return { o, g };
}
const quand = t => Math.max(t, son.ac.currentTime);
function env(t, d, a) {                   // attaque 0,5 ms, coupe 1 ms : sec
  const g = son.ac.createGain(); g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(a, t + .0005);
  g.gain.setValueAtTime(a, Math.max(t + .0006, t + d - .001)); g.gain.linearRampToValueAtTime(0, t + d);
  g.connect(entree); return g;
}
export function sinus(t, f, d, a) {
  if (!vif()) return; t = quand(t);
  const o = son.ac.createOscillator(), g = env(t, d, a); o.frequency.value = f;
  o.connect(g); o.start(t); o.stop(t + d + .005); o.onended = () => g.disconnect();
}
export function bruit(t, d, a, fc = 7000, type = 'highpass') {
  if (!vif()) return; t = quand(t);
  const s = son.ac.createBufferSource(), q = son.ac.createBiquadFilter(), g = env(t, d, a);
  s.buffer = bruitB; q.type = type; q.frequency.value = fc;
  s.connect(q).connect(g); s.start(t, Math.random() * .8, d + .01); s.onended = () => g.disconnect();
}
export function impulsion(t, f, a, d = .13) {
  if (!vif()) return; t = quand(t);
  const o = son.ac.createOscillator(), g = son.ac.createGain();
  o.frequency.setValueAtTime(f * 3, t); o.frequency.exponentialRampToValueAtTime(f, t + .018);
  g.gain.setValueAtTime(a, t); g.gain.setValueAtTime(a, t + d * .55); g.gain.linearRampToValueAtTime(0, t + d);
  o.connect(g).connect(entree); o.start(t); o.stop(t + d + .01); o.onended = () => g.disconnect();
  bus.gain.setValueAtTime(.12, t); bus.gain.linearRampToValueAtTime(1, t + .2);
}
// Un mot binaire lu à voix haute, comme un modem : 1 = 1 200 Hz, 0 = 2 200 Hz.
export function donnee(t, bits, d, a) {
  if (!vif()) return; t = quand(t);
  const o = son.ac.createOscillator(), n = bits.length, g = env(t, n * d, a);
  bits.forEach((b, i) => o.frequency.setValueAtTime(b ? 1200 : 2200, t + i * d));
  o.connect(g); o.start(t); o.stop(t + n * d + .005); o.onended = () => g.disconnect();
}

// Enregistrement de ce qui sort.
export function enregistre() {
  const type = ['audio/mp4', 'audio/webm'].find(t => window.MediaRecorder?.isTypeSupported(t));
  if (!type) return null;
  const d = son.ac.createMediaStreamDestination(); sortie.connect(d);
  const r = new MediaRecorder(d.stream, { mimeType: type, audioBitsPerSecond: 256000 }), m = [];
  r.ondataavailable = e => e.data.size && m.push(e.data); r.start(1000); cap = true;
  return { ext: type === 'audio/mp4' ? 'm4a' : 'webm', arrete: () => new Promise(ok => { r.onstop = () => { sortie.disconnect(d); ok(new Blob(m, { type })); }; r.stop(); }) };
}
