// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Charles Vestal
// Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
// SEED's installer, made from fm1-base's web/installer.html (commit 548a2b0), once in German and once in English, the package read from a ZIP, without
// m-bootloader, resources and the crash report. build.py puts fm1ports.js, fm1pkg.js and fm1ota.js in front of it.
const PRODUCT = "FM-1_1516000804", VERSION = "0.084", SHA = "{{SHA}}";
const EN = {
  nomidi: "This browser cannot install. Open the page on a computer in Chrome or Edge.",
  loadfail: "The firmware could not be loaded. Reload the page. ",
  badpkg: "The firmware that was loaded is damaged. Reload the page.",
  start: "Here we go", verify: "Checking", loader: "Changing to the update mode", write: "Writing", reboot: "Restarting",
  done: "Done. SEED is running on your FM-1.",
  stockdone: "Done. The FM-1 is back on its original firmware.",
  stopped: "Stopped. Plug the USB cable in again and press the button once more.",
  error: "Error: ",
  denied: "The browser may not use MIDI. Allow MIDI in the site settings (the icon left in the address bar) and press the button once more.",
  notfound: "No FM-1 found. Check that the cable carries data, close other programs and browser tabs that use MIDI, and press the button once more.",
  model: "The device that is connected is not an FM-1.",
  lost: "The USB connection broke off. Plug the cable in again and press the button once more.",
  noloader: "The FM-1 does not answer in its update mode. Plug the cable in again and press the button once more. It waits until then.",
  noreturn: "The FM-1 did not answer after writing. Switch it off and on again.",
  mismatch: "Written, but the FM-1 reports another version: ",
  open: "The FM-1 runs M-VAVE's Open firmware. Install the original firmware first (further down), then SEED. The FM-1 reports: ",
  foreign: "The FM-1 waits in the original firmware's update mode. Nothing was written. Finish that update with M-VAVE's updater first, or install the original firmware (further down). The FM-1 reports: ",
  stockok: "This is M-VAVE's firmware, its checksum is right. You can install it now.",
  stockunknown: "This is M-VAVE's firmware in a version whose checksum this page does not know. The FM-1 checks it itself before writing.",
  stockbad: "This is not M-VAVE's firmware for the FM-1. Take the file from the link above.",
  stockdamaged: "The file is damaged. Download it again.",
  stockmodified: "The file is not M-VAVE's, its checksum is wrong. Download it again from the link above.",
  loading: "Loading the firmware …", ready: "Ready.", again: "Try", none: "No other MIDI devices are connected.", asking: "Asking …",
  noanswer: (n) => `${n} does not answer as an FM-1.`, found: (n) => `FM-1 found on ${n}. Press the button once more.`,
};
const FAILS = new Set(["nomidi", "loadfail", "badpkg", "stopped", "error", "denied", "notfound", "model", "lost", "noloader",
                       "noreturn", "mismatch", "open", "foreign"]);
let writing = false;                             /* one of the two at a time */
function installer(prefix, T) {
const $ = (id) => document.getElementById(prefix + id);
let lastKey = null, lastPct = null, saidAt = 0;
function sayK(k, arg = "") {
  lastKey = k; lastPct = null;
  $("status").textContent = FAILS.has(k) ? "" : T[k] + arg;
  $("alert").textContent = FAILS.has(k) ? T[k] + arg : "";
}
/* a step with its share done: said when the step changes, then every 10 percent or 2 seconds at most */
function sayPct(k, pct) {
  pct = Math.max(0, Math.min(100, Math.round(pct)));
  const now = performance.now();
  if (k === lastKey && lastPct != null && pct < lastPct + 10 && (now - saidAt < 2000 || pct === lastPct)) return;
  sayK(k, `: ${pct} %`);
  lastPct = pct; saidAt = now;
}
const log = (t) => { const el = $("log"); el.append(t + "\n"); el.scrollTop = el.scrollHeight; };

/* the one file of a ZIP (stored or deflated) */
async function unzip(b) {
  const v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  let e = b.length - 22;
  while (e >= 0 && v.getUint32(e, true) !== 0x06054b50) e--;
  if (e < 0) throw new Error("ZIP");
  const c = v.getUint32(e + 16, true);
  const how = v.getUint16(c + 10, true), size = v.getUint32(c + 20, true), at = v.getUint32(c + 42, true);
  const from = at + 30 + v.getUint16(at + 26, true) + v.getUint16(at + 28, true);
  const part = b.subarray(from, from + size);
  if (how === 0) return part;
  const s = new Blob([part]).stream().pipeThrough(new DecompressionStream("deflate-raw"));
  return new Uint8Array(await new Response(s).arrayBuffer());
}

/* how often SEED was installed from this page: the site counts, and is told nothing but "one more" */
const COUNT = "/wp-json/seed/v1/installs";
async function count(one) {
  try {
    const r = await fetch(COUNT, { method: one ? "POST" : "GET", cache: "no-store" });
    const n = (await r.json()).n;
    if (!r.ok || !(n >= 0)) return;
    $("count").textContent = n === 1 ? "Installed once from this page." : `Installed ${n.toLocaleString("en")} times from this page.`;
    $("count").hidden = false;
  } catch (_) { /* no counter, then */ }
}
count(false);

let image = null, stock = null;
$("bakok").addEventListener("change", () => { $("confirmgo").disabled = !$("bakok").checked; });
window.addEventListener("beforeunload", (e) => { if (writing) { e.preventDefault(); e.returnValue = "x"; } });

(async () => {
  if (!navigator.requestMIDIAccess) { sayK("nomidi"); return; }
  $("status").textContent = T.loading;
  try {
    const r = await fetch(document.getElementById("sd").dataset.fw);
    if (!r.ok) throw new Error(`HTTP ${r.status}`);
    const pkg = await unzip(new Uint8Array(await r.arrayBuffer()));
    if (productOf(pkg) !== PRODUCT || (await sha256hex(pkg)) !== SHA) { sayK("badpkg"); return; }
    const img = logicalImage(pkg);
    try { checkUfw(img); } catch (_) { sayK("badpkg"); return; }
    image = img;
    $("status").textContent = T.ready;
    $("go").disabled = false;
  } catch (e) { sayK("loadfail", `(${e.message})`); }
})();

const sayStock = (t) => { $("stockstatus").textContent = t; };
$("stockfile").addEventListener("change", async (e) => {
  stock = null;
  $("stockgo").disabled = true;
  const f = e.target.files && e.target.files[0];
  if (!f) return;
  try {
    const raw = new Uint8Array(await f.arrayBuffer());
    const hex = await sha256hex(raw);
    let product = "";
    try { product = productOf(raw); } catch (_) { /* too short */ }
    if (!IS_STOCK(product)) { sayStock(T.stockbad); return; }
    const img = logicalImage(raw);
    try { checkUfw(img); } catch (_) { sayStock(T.stockdamaged); return; }
    let known = false;
    try { known = stockChecksum(product, raw.length, hex); } catch (_) { sayStock(T.stockmodified); return; }
    if (!navigator.requestMIDIAccess) { sayStock(T.nomidi); return; }
    stock = { image: img, product, sha256: hex };
    $("stockgo").disabled = writing;
    sayStock(known ? T.stockok : T.stockunknown);
  } catch (err) { sayStock(T.error + (err && err.message)); }
});

/* ports the user picked although their names are none of the usual ones, kept in this browser */
const PICKED = "fm1-ports";
let picked = [];
try { picked = JSON.parse(localStorage.getItem(PICKED) || "[]").filter((x) => typeof x === "string"); } catch (_) { /* none */ }
const updater = (midi, lg) => { const up = new Updater(midi, lg); up.setNames(["seed", "edm machine", "ghost beat", "om-2", "om-1"]); picked.forEach((n) => up.allow(n)); return up; };
function remember(names) {
  const add = [...names].filter((n) => !picked.includes(n));
  if (!add.length) return;
  picked.push(...add);
  try { localStorage.setItem(PICKED, JSON.stringify(picked)); } catch (_) { /* until the page is closed */ }
}
function showPorts(midi) {
  const up = updater(midi);
  const names = up.ports().filter((n) => !up.askable(n));
  $("portlist").replaceChildren(...names.map((n) => {
    const b = document.createElement("button"), d = document.createElement("div"), s = document.createElement("span");
    b.type = "button"; b.className = "plain"; b.textContent = T.again;
    b.setAttribute("aria-label", `${T.again}: ${n}`);
    b.addEventListener("click", () => tryPort(midi, n, b));
    d.className = "sd-port"; s.textContent = n;
    d.append(s, b);
    return d;
  }));
  if (!names.length) $("portlist").textContent = T.none;
  $("portpick").hidden = false;
}
async function tryPort(midi, name, button) {
  if (writing) return;
  button.disabled = true;
  $("pickstatus").textContent = T.asking;
  let id = null;
  try { id = await updater(midi).probe(name); } catch (_) { /* no answer */ }
  button.disabled = false;
  if (!id) { $("pickstatus").textContent = T.noanswer(name); return; }
  remember([name]);
  showPorts(midi);
  $("pickstatus").textContent = T.found(name);
}

function confirmed() {
  const d = $("confirm");
  $("bakok").checked = false;                    /* asked every time */
  $("confirmgo").disabled = true;
  d.returnValue = "";
  d.showModal();
  return new Promise((r) => d.addEventListener("close", () => r(d.returnValue === "go"), { once: true }));
}

async function run(img, product, isStock, sha256) {
  if (writing || !(await confirmed())) return;
  if (isStock) $("bar").scrollIntoView({ block: "center" });
  let midi;
  try { midi = await navigator.requestMIDIAccess({ sysex: true }); }
  catch (e) { sayK("denied"); return; }
  writing = true;
  $("portpick").hidden = true;
  $("bar").value = 0;
  $("go").disabled = $("stockgo").disabled = true;
  let up = null;
  let counted = false;
  const good = () => {
    $("bar").value = 100;
    sayK(isStock ? "stockdone" : "done");
    if (!isStock && !counted) { counted = true; count(true); }
  };
  try {
    up = updater(midi, log);
    /* progress: the bytes the device reads, against what it reads for this package (fm1-base's installer) */
    const ent = ufwEntries(img), fl = ent[0], ldr = ent[100];
    const CHECK = 0x400 + 0x400 + (ldr ? ldr.len - 0x20 : 0);
    const WRITE = fl && fl.len > 0x4000 && fl.len <= 0x100000 ? 0x400 + 0x20 + fl.len + (fl.len - 0x4000) : img.length;
    const total = CHECK + WRITE;
    const step = (k, a, b, pct) => {
      if (k !== "write" && k !== "verify") log(`${k} ${a ?? ""}`);
      if (k === "start" || k === "loader" || k === "reboot") sayK(k);
      if (k === "verify") { $("bar").value = (Math.min(b, CHECK) / total) * 100; sayPct("verify", $("bar").value); }
      if (k === "write") {
        $("bar").value = Math.min(99, ((CHECK + (pct == null ? b : (pct / 100) * WRITE)) / total) * 100);
        sayPct("write", $("bar").value);
      }
      if (k === "done") good();
    };
    const ota = await up.find(IS_OTA);
    if (ota) {
      ota.link.close();
      if (await up.resume(img, step, product)) good(); else sayK("stopped");
    } else await up.install(img, product, step, sha256);
  } catch (e) {
    if (isStock && e && e.code === "mismatch") good();   /* stock names itself its own way */
    else if (e && e.code && T[e.code]) sayK(e.code, e.detail || "");
    else sayK("error", e && e.message);
    if (e && e.code === "notfound") showPorts(midi);
    log(String(e && e.message || e));
  }
  remember(up ? up.answered : []);
  writing = false;
  $("go").disabled = !image;
  $("stockgo").disabled = !stock;
}
$("go").addEventListener("click", () => run(image, PRODUCT, false));
$("stockgo").addEventListener("click", () => { if (stock) run(stock.image, stock.product, true, stock.sha256); });
}
installer("sd-", EN);
