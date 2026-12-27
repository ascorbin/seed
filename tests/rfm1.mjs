// SEED's .rfm1 driven as a host app does.   node tests/rfm1.mjs FILE.rfm1
import { readFileSync } from "node:fs";
const mod = new WebAssembly.Module(readFileSync(process.argv[2]));
let bad = 0;
const ok = (c, s) => { console.log(c ? "ok  " : "FAIL", s); if (!c) bad++; };
ok(WebAssembly.Module.imports(mod).length === 0, "needs nothing from its host");
function boot(img) {
    const x = new WebAssembly.Instance(mod, {}).exports, L = (i) => x.rfm1_layout(i), M = () => new DataView(x.memory.buffer);
    const u = () => new Uint8Array(x.memory.buffer);
    const p = M().getUint32(x.rfm1_get(6) + L(30), true);
    if (img) { const q = x.rfm1_alloc(img.length); u().set(img, q); x.rfm1_flash_stage(q, img.length); } else x.rfm1_flash_stage(0, 0);
    x.rfm1_init(0);
    const a = x.rfm1_alloc(512), S = { x, ms: 0, due: 0, peak: 0, clip: 0, sq: 0, n: 0 };
    S.run = (t) => { S.peak = S.sq = S.n = S.clip = 0;
        for (const e = S.ms + t; S.ms < e; S.ms++) {
            x.rfm1_tick(S.ms); if (S.ms % 15 === 0) x.rfm1_frame(); else x.rfm1_idle();
            for (; S.due <= S.ms; S.due += 128000 / 44100) { x.rfm1_audio(a, 128);
                for (const v of new Int16Array(x.memory.buffer, a, 256)) { S.peak = Math.max(S.peak, Math.abs(v)); if (Math.abs(v) >= 32767) S.clip++; S.sq += v * v; S.n++; } } } };
    S.btn = (i, t = 60) => { const id = u()[p + L(13) + i]; M().setUint32(p + L(2), 1 << id, true); S.run(t); M().setUint32(p + L(2), 0, true); S.run(60); };
    S.enc = (i, d) => { M().setInt32(p + L(5) + 4 * u()[p + L(14) + i], d, true); S.run(40); };
    S.keys = (m, v) => { for (let k = 0; k < 27; k++) u()[p + L(7) + k] = v; M().setUint32(p + L(1), m, true); };
    S.leds = () => u().subarray(p + L(9), p + L(9) + 44).filter((v) => v).length;
    S.lcd = () => u().slice(p + L(11), p + L(11) + 115200);
    S.image = () => { x.rfm1_flash_sync(); return new Uint8Array(x.memory.buffer, x.rfm1_flash(), 0x100000).slice(); };
    return S;
}
const PLAY = 10, REC = 11, same = (a, b) => a.every((v, i) => v === b[i]);
const A = boot(); A.run(4000);
ok(A.x.rfm1_flash_dirty() > 0 && new DataView(A.image().buffer).getUint32(4, true) === 909, "starts with 909, composed and kept");
A.run(500); ok(A.peak < 300, "silent until PLAY");
const l0 = A.lcd(); A.enc(0, 3); A.enc(1, 2); A.enc(2, 7); A.run(1500); ok(!same(l0, A.lcd()), "the knobs turn the number");
A.btn(REC); A.run(4000); const n = new DataView(A.image().buffer).getUint32(4, true); ok(n === 7002912, "REC composes it: " + n);
A.btn(PLAY); const t0 = process.hrtime.bigint(); let peak = 0, clip = 0; for (let i = 0; i < 60; i++) { A.run(1000); peak = Math.max(peak, A.peak); clip += A.clip; }
console.log(`     60 s of it took ${(Number(process.hrtime.bigint() - t0) / 1e9).toFixed(2)} s here`);
ok(peak > 8000 && !clip && A.leds() > 0, `it plays, peak ${(peak / 32768).toFixed(2)}, PLAY is lit`);
A.btn(PLAY); A.run(3000); A.run(500); ok(A.peak < 300, "PLAY stops it");
A.keys(1 << 9, 110); A.run(500); ok(A.peak > 500, "a key plays on top"); A.keys(0, 0); A.run(3000); A.btn(6); A.enc(6, -127); A.enc(6, -127); A.run(500); const l1 = A.lcd();
const B = boot(A.image()); B.run(4000); ok(same(l1, B.lcd()), "the number and its song are back after a restart");
A.btn(7); A.btn(5); A.enc(4, 1); A.enc(5, 1); A.btn(3); A.btn(3); A.run(300); const m = new DataView(A.image().buffer); ok(m.getUint32(8, true) === 4 && m.getUint32(12, true) >>> 0 === 0xC0000006 && m.getUint32(24, true) === 0x40000000 + n, "SAVE and GLOBAL are kept");
const C = boot(A.image()); C.run(4000); C.btn(3); C.btn(3); C.run(500); ok(same(A.lcd(), C.lcd()), "favorites are back after a restart");
const old = new Uint8Array(0x100000), od = new DataView(old.buffer); od.setUint32(0, 0x314D4445, true); od.setUint32(4, n, true); od.setUint32(8, ~n >>> 0, true); const O = boot(old); O.run(4000); ok(same(l1, O.lcd()), "an image from v0.03 is understood");
const D = boot(new Uint8Array(0x100000).fill(7)); D.run(4000); ok(same(l0, D.lcd()), "a foreign image: starts as new");
console.log(bad ? `${bad} FAILED` : "all ok"); process.exit(bad ? 1 : 0);
