// Les notes que joue la page : web/couches.js, avec un faux haut-parleur qui les écrit.
import { cpSync, mkdtempSync, writeFileSync } from 'node:fs'; import { tmpdir } from 'node:os'; import { join } from 'node:path'; import { pathToFileURL } from 'node:url';
const d = mkdtempSync(join(tmpdir(), 'hachure-')), web = new URL('../../web/', import.meta.url).pathname;
for (const f of ['etat.js', 'couches.js']) cpSync(web + f, join(d, f)); writeFileSync(join(d, 'package.json'), '{"type":"module"}');
writeFileSync(join(d, 'son.js'), `export const son={},vif=()=>true,maint=()=>0,L=[];const e=(k,t,f,d,a,b=0)=>L.push([k,t.toFixed(6),f.toFixed(4),d.toFixed(6),a.toFixed(5),b].join(' '));export const tenu=()=>{},sinus=(t,f,d,a)=>e(0,t,f,d,a),bruit=(t,d,a,f=7000)=>e(1,t,f,d,a),impulsion=(t,f,a,d=.13)=>e(3,t,f,d,a),donnee=(t,b,d,a)=>e(4,t,0,d,a,b.reduce((s,v,i)=>s|v<<i,0));`);
const u = f => import(pathToFileURL(join(d, f))), { S, alea, pas16 } = await u('etat.js'), { COD, TRA, SIG, ENS, FORME, montreFile } = await u('couches.js'), { L } = await u('son.js');
S.num = parseInt(process.argv[2], 16); S.vue = +process.argv[3]; S.bruit = +process.argv[4];
[COD, TRA, SIG, ENS, FORME].forEach((c, i) => c.cree(alea(S.num * 31 + i + 1))); let pr = 0, hz = 0;
while (FORME.n < 1536) { if (hz < pr) { TRA.avance(hz, pr); hz = pr; } COD.pas(pr); SIG.pas(pr); FORME.n++; const l = pr + 1e-9; pr += pas16(); TRA.avance(hz, l); hz = l; montreFile(1e9); }
console.log(L.join('\n'));
