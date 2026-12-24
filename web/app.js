// L’instrument : horloge, doigts, commandes, dessin.
import { W, H, S, cl, tilt, doigts, alea, melange, hex, pas16, mot, dire } from './etat.js';
import { son, vif, maint, demarre, regle, enregistre, noeuds } from './son.js';
import { COD, TRA, SIG, PHA, ENS, COUCHES, FORME, trace, montreFile, videFile } from './couches.js';
import { affiche } from './affiche.js';

const $ = i => document.getElementById(i), BL = '#FFF';
let mort = matchMedia('(prefers-reduced-motion:reduce)').matches, muet = false;
const info = t => { $('info').textContent = t; };
const VUES = [ENS, ...COUCHES, PHA];
const EXP = [
  'Les trois couches jouent ensemble sur un seul écran, découpé d’après le numéro. Elles entrent et sortent au fil du morceau. Touchez une zone pour jouer de sa couche.',
  'Seize pas, cinq voix, impulsion grave en bas, sinus aigu en haut. Tracez des barres\u00a0: la mesure suivante est calculée depuis la vôtre. Dessous, les mesures passées.',
  'Deux grilles, deux sinus presque égaux. Leur écart fait battre le son et glisser le moiré à la même vitesse, calée sur le tempo. De bas en haut, la hauteur.',
  'La fréquence fait la rayure\u00a0: large pour un son grave, fine pour un son aigu. Quatre rythmes de 16, 12, 10 et 7 pas. Tenez une bande, le son devient continu.',
  'Deux peignes identiques jouent le même rythme. L’un dérive, le motif se défait, puis se recale\u00a0; au milieu, on ne voit que leur écart. Une basse longue marque chaque recalage. Un doigt vers la gauche ou la droite règle la dérive, vers le haut la hauteur. Deux doigts la tiennent.',
];

/* ---------- le numéro ---------- */
function charge(num) {
  leve(); S.num = num & 0xFFFFF;
  [COD, TRA, SIG, ENS, FORME, PHA].forEach((c, i) => c.cree(alea(S.num * 31 + i + 1)));
  $('num').value = hex(S.num); cale(); forme(true);
}
const suivant = () => charge(melange(S.num + 1));

/* ---------- horloge : tout est programmé 90 ms à l’avance ---------- */
let pr = 0, hz = 0;
function cale() { const t = maint() + .05; pr = hz = t; videFile(); TRA.vt = t; SIG.b.forEach(b => b.fin = -1); }
function programme() {
  if (mort) return; const t = maint(), lim = t + .09;
  if (hz < t - .3) cale();
  while (pr < lim) {
    if (FORME.n >= 1536) { if (S.fige) FORME.n = 0; else { suivant(); return; } }   // fin du morceau : le suivant
    COD.pas(pr); SIG.pas(pr); PHA.pas(pr); FORME.n++; pr += pas16() / (1 + (S.vue === 1 ? tilt.x * .5 : 0));
  }
  if (hz < lim) { TRA.avance(hz, lim); hz = lim; }
  if (vif()) { TRA.son(); SIG.son(); }
}
function allume(v) {
  son.on = v; if (v) mort = false; $('son').textContent = v ? 'Couper' : 'Écouter'; $('son').setAttribute('aria-pressed', v);
  demarre().then(() => { cale(); regle(); }); if (!v) { regle(); cale(); }
}
$('son').onclick = () => { muet = son.on; allume(!son.on); };
const reveille = () => { if (!muet && !son.on) allume(true); mort = false; };

/* ---------- doigts ---------- */
const ec = $('ec'), pt = e => { const r = ec.getBoundingClientRect(); return [cl((e.clientX - r.left) / r.width * W, 0, W), cl((e.clientY - r.top) / r.height * H, 0, H)]; };
const joue = (p, e) => { [p.x, p.y] = pt(e); if (S.vue === 0) { p.z ??= ENS.zone(p); ENS.local(p, p.z); } p.c ??= S.vue === 0 ? COUCHES[p.z] : VUES[S.vue]; p.c.pose(p); };
ec.addEventListener('pointerdown', e => {
  if (doigts.size > 1) return; e.preventDefault(); ec.focus({ preventScroll: true }); try { ec.setPointerCapture(e.pointerId); } catch {}
  const p = {}; doigts.set(e.pointerId, p); reveille(); joue(p, e);
});
ec.addEventListener('pointermove', e => { const p = doigts.get(e.pointerId); if (!p) return; const c = e.getCoalescedEvents?.() || []; for (const q of c.length ? c : [e]) joue(p, q); });
function leve() { for (const p of doigts.values()) p.c?.leve?.(p); doigts.clear(); }
for (const n of ['pointerup', 'pointercancel', 'lostpointercapture']) ec.addEventListener(n, e => {
  const p = doigts.get(e.pointerId); if (!p) return; p.c?.leve?.(p); doigts.delete(e.pointerId);
  if (son.on && son.ac.state !== 'running') son.ac.resume().then(() => { cale(); regle(); });
});
const begaie = v => { S.begaie = v; $('beg').classList.toggle('on', v); if (v) reveille(); };
$('beg').addEventListener('pointerdown', e => { $('beg').setPointerCapture(e.pointerId); begaie(true); });
for (const n of ['pointerup', 'pointercancel', 'blur']) $('beg').addEventListener(n, () => begaie(false));
addEventListener('keydown', e => {
  const c = e.target; if (c.id === 'num' || e.metaKey || e.ctrlKey || e.altKey) return;
  if (e.key === ' ' && (c === ec || c === document.body || c === $('beg'))) { e.preventDefault(); if (!e.repeat) begaie(true); }
  else if (+e.key >= 1 && +e.key <= 9 && !e.repeat) { reveille(); (S.vue ? VUES[S.vue] : COD).touche(+e.key - 1); }
});
addEventListener('keyup', e => { if (e.key === ' ') begaie(false); });
addEventListener('blur', () => begaie(false));

/* ---------- inclinaison : croix, ou vrai capteur ---------- */
const pen = $('pen'), mt = () => { pen.style.setProperty('--x', tilt.x * pen.clientWidth / 2 + 'px'); pen.style.setProperty('--y', tilt.y * pen.clientHeight / 2 + 'px'); };
let tp = null; const pm = e => { const r = pen.getBoundingClientRect(); tilt.x = cl((e.clientX - r.left) / r.width * 2 - 1, -1, 1); tilt.y = cl((e.clientY - r.top) / r.height * 2 - 1, -1, 1); mt(); };
pen.addEventListener('pointerdown', e => { e.preventDefault(); tp = e.pointerId; pen.setPointerCapture(tp); pen.focus({ preventScroll: true }); pm(e); });
pen.addEventListener('pointermove', e => { if (e.pointerId === tp) pm(e); });
const lache = () => { tp = null; tilt.x = tilt.y = 0; mt(); }; for (const n of ['pointerup', 'pointercancel', 'blur']) pen.addEventListener(n, lache);
const FL = { ArrowLeft: ['x', -1], ArrowRight: ['x', 1], ArrowUp: ['y', -1], ArrowDown: ['y', 1] };
pen.addEventListener('keydown', e => { const f = FL[e.key]; if (f) { e.preventDefault(); tilt[f[0]] = f[1] * .7; mt(); } });
pen.addEventListener('keyup', e => { const f = FL[e.key]; if (f) { tilt[f[0]] = 0; mt(); } });

const permission = async n => { const p = await Promise.race([window.claude?.use?.('permissions') ?? null, new Promise(r => setTimeout(r, 2500, null))]).catch(() => null); if (p) await p.request([n]); };
let capteur = false, der = null;
const penche = e => { if (e.gamma == null) return; der ??= { b: e.beta, g: e.gamma }; if (tp === null) { tilt.x = cl((e.gamma - der.g) / 35, -1, 1); tilt.y = cl((e.beta - der.b) / 35, -1, 1); mt(); } };
if (matchMedia('(pointer:coarse)').matches) $('cap').hidden = false;
$('cap').onclick = async () => {
  if (capteur) { removeEventListener('deviceorientation', penche); capteur = false; der = null; lache(); $('cap').setAttribute('aria-pressed', false); return; }
  try {
    const d = window.DeviceOrientationEvent; let ios = d?.requestPermission?.().catch(() => null); await permission('motion'); await ios; der = null;
    addEventListener('deviceorientation', penche); await new Promise(r => setTimeout(r, 1200)); if (!der) throw 0;
    capteur = true; $('cap').setAttribute('aria-pressed', true); info('Capteur actif. La position actuelle est le zéro.');
  } catch { removeEventListener('deviceorientation', penche); info('Le capteur ne répond pas ici. Essayez dans le navigateur du téléphone plutôt que dans l’appli Claude.'); }
};

/* ---------- la pièce : vrai micro ---------- */
let mic = null;
$('mic').onclick = async () => {
  if (mic) { mic.flux.getTracks().forEach(t => t.stop()); clearInterval(mic.h); mic = null; $('mic').setAttribute('aria-pressed', false); info('Micro coupé.'); return; }
  try {
    await permission('microphone'); const flux = await navigator.mediaDevices.getUserMedia({ audio: { echoCancellation: true, noiseSuppression: false, autoGainControl: false } });
    await demarre(); const a = son.ac.createAnalyser(); a.fftSize = 1024; son.ac.createMediaStreamSource(flux).connect(a); const d = new Float32Array(1024);
    mic = { flux, h: setInterval(() => { a.getFloatTimeDomainData(d); const r = Math.sqrt(d.reduce((s, v) => s + v * v, 0) / 1024), v = cl((20 * Math.log10(r + 1e-6) + 58) / 40, 0, 1); S.bruit += (v - S.bruit) * (v > S.bruit ? .5 : .08); $('bru').value = S.bruit * 100; }, 50) };
    $('mic').setAttribute('aria-pressed', true); info('Micro ouvert. Seul le niveau sonore est lu, rien n’est enregistré ni envoyé. Avec un casque, l’instrument ne s’entend pas lui-même.');
  } catch { info('Le micro n’est pas disponible ici. Le curseur « Bruit de la pièce » fait la même chose à la main.'); }
};

/* ---------- commandes ---------- */
const montre = () => {
  [...$('ch').children].forEach((b, i) => b.setAttribute('aria-pressed', i === S.vue)); $('exp').textContent = EXP[S.vue];
  $('tem').value = S.tempo; $('otem').textContent = S.tempo; $('den').value = S.dens * 100; $('bru').value = S.bruit * 100; $('vol').value = S.vol * 100; $('fig').setAttribute('aria-pressed', S.fige); regle();
};
[...$('ch').children].forEach((b, i) => b.onclick = () => { leve(); S.vue = i; montre(); });
$('tem').oninput = e => { S.tempo = +e.target.value; $('otem').textContent = S.tempo; }; $('den').oninput = e => S.dens = e.target.value / 100;
$('bru').oninput = e => S.bruit = e.target.value / 100; $('vol').oninput = e => { S.vol = e.target.value / 100; regle(); };
$('fig').onclick = () => { S.fige = !S.fige; montre(); }; $('neuf').onclick = suivant;
const lis = () => { const v = $('num').value.trim(); if (/^[0-9a-f]{1,5}$/i.test(v)) charge(parseInt(v, 16)); else { $('num').value = hex(S.num); info('Un numéro s’écrit avec cinq caractères, de 0 à 9 et de A à F.'); } };
$('fn').onsubmit = e => { e.preventDefault(); $('num').blur(); }; $('num').onchange = lis;
$('num').onkeydown = e => { if (e.key === 'Enter') { e.preventDefault(); $('num').blur(); } };
$('ple').onclick = () => document.fullscreenElement ? document.exitFullscreen() : $('mod').requestFullscreen?.().catch(() => info('Le plein écran est refusé ici.'));

let dl = null; Promise.resolve(window.claude?.use?.('downloads')).then(d => { dl = d; $('aff').hidden = $('enr').hidden = !d; }).catch(() => {});
const sauve = async (filename, data) => { try { await dl.save({ filename, data }); info(filename + ' est prêt.'); } catch (e) { info(e?.code === 'declined' ? 'Enregistrement annulé.' : 'Le fichier n’a pas pu être enregistré ici.'); } };
$('aff').onclick = () => sauve(`hachure-${hex(S.num)}.svg`, affiche());
let enr = null;
$('enr').onclick = async () => {
  if (enr) { const r = enr; enr = null; $('enr').setAttribute('aria-pressed', false); $('enr').textContent = 'Enregistrer le son'; sauve(`hachure-${r.num}.${r.ext}`, await r.arrete()); return; }
  reveille(); await demarre(); enr = enregistre(); if (!enr) return info('Ce navigateur ne sait pas enregistrer le son.');
  enr.num = hex(S.num); $('enr').setAttribute('aria-pressed', true); $('enr').textContent = 'Arrêter et garder';
};

/* ---------- dessin ---------- */
const tc = [...document.querySelectorAll('#ch canvas')].map(c => c.getContext('2d')), gx = ec.getContext('2d'), pc = $('par'), pg = pc.getContext('2d'); let im = 0;
function rend(g, v, t) { const k = g.canvas.width / W; g.setTransform(k, 0, 0, k, 0, 0); g.globalCompositeOperation = 'source-over'; g.fillStyle = '#000'; g.fillRect(0, 0, W, H); v.dessin(g, t); }
const taille = () => { const d = devicePixelRatio || 1; pc.width = pc.clientWidth * d; pc.height = pc.clientHeight * d; }; const ro = new ResizeObserver(taille); ro.observe(pc);
function partition(t) { const w = pc.width, h = pc.height, d = devicePixelRatio || 1, v = 110 * d; pg.clearRect(0, 0, w, h); pg.fillStyle = '#000'; for (const [a, y, q, l] of trace) { const x = w - (t - a) * v; if (a <= t && x > -40) pg.fillRect(Math.round(x), y * h, Math.max(1, l * d), q * h); } }
function forme(neuve) {
  const f = $('forme'), k = Math.floor(FORME.n / 128) % 12;
  if (neuve) f.innerHTML = FORME.parties.map(p => `<i style="height:${Math.round(p.e * 100)}%"></i>`).join('');
  [...f.children].forEach((e, i) => { e.className = i < k ? 'fait' : i === k ? 'la' : ''; }); f.children[k].style.setProperty('--p', (FORME.n % 128) / 1.28 + '%');
  const s = FORME.n * pas16() | 0, tot = 1536 * pas16() | 0, mn = x => (x / 60 | 0) + ':' + String(x % 60).padStart(2, '0'), n = ['Code', 'Trame', 'Signal'].filter((_, i) => FORME.part().c[i]);
  $('tps').textContent = `${mn(s)} sur ${mn(tot)}` + (S.vue ? '' : `, ${n.join(' + ')}`); ENS.on = FORME.part().c;
}
function tour() {
  const t = mort ? TRA.vt : maint(); montreFile(t); rend(gx, VUES[S.vue], t);
  if (performance.now() / 1000 < mot.fin) { gx.font = '500 26px "Inter Tight",Helvetica,Arial,sans-serif'; const w = gx.measureText(mot.t).width + 32; gx.fillStyle = '#000'; gx.fillRect((W - w) / 2 - 8, 32, w + 16, 62); gx.fillStyle = BL; gx.fillRect((W - w) / 2, 40, w, 46); gx.fillStyle = '#000'; gx.textAlign = 'center'; gx.fillText(mot.t, W / 2, 72); }
  if (im % 3 === 0) VUES.forEach((v, i) => rend(tc[i], v, t)); if (im % 10 === 0) forme(); im++; partition(t); requestAnimationFrame(tour);
}
const lance = d => {
  const n = new Date; charge(d?.S ? d.S.num : melange(n.getFullYear() * 1e4 + n.getMonth() * 3100 + n.getDate() * 24 + n.getHours()));
  if (d?.S) Object.assign(S, d.S, { begaie: false }); montre(); setInterval(programme, 25); requestAnimationFrame(tour);
};
const hot = window.claude?.hot; hot?.snapshot?.(() => ({ S: { ...S } })); hot?.ready ? hot.ready(lance) : lance(hot?.data);
if (location.hostname === 'localhost') window.__h = { S, COD, TRA, SIG, PHA, ENS, FORME, charge, affiche, noeuds, son, trace, programme, tilt };
