// ApiSens, page for the beekeeper (RF-07; simplified after S-01: only the
// hive, in plain words). Reads /api/status, /api/readings and /api/alerts from
// apisensd on the same device. No external libraries: works without Internet.
// The technical view (metrics, full log) is equipo.html, behind the PIN.
"use strict";

const POLL_MS = 5000;
const WHAT = { temp: "la temperatura", weight: "el peso" };
const OF = { temp: "de la temperatura", weight: "del peso" };
let kind = "temp";
let lastOk = 0;
let lastPoints = [];

const $ = (sel, root = document) => root.querySelector(sel);

function fmtClock(ms) {
  return new Date(ms).toLocaleTimeString("es-CO", { hour: "2-digit", minute: "2-digit" });
}
function fmtDay(ms) {
  const d = new Date(ms), today = new Date();
  const same = d.toDateString() === today.toDateString();
  return same ? `hoy ${fmtClock(ms)}` : `${d.toLocaleDateString("es-CO", { day: "numeric", month: "short" })} ${fmtClock(ms)}`;
}
function fmtAgo(s) {
  if (s == null) return "";
  if (s < 90) return "hace un momento";
  if (s < 3600) return `hace ${Math.round(s / 60)} min`;
  return `hace ${Math.round(s / 3600)} h`;
}
function cap(s) { return s.charAt(0).toUpperCase() + s.slice(1); }

async function getJSON(url) {
  const r = await fetch(url, { cache: "no-store" });
  if (!r.ok) throw new Error(`${url}: ${r.status}`);
  return r.json();
}

// What the beekeeper needs to know, in one sentence
function renderStatus(s) {
  if (s.configured === false) { // RF-09: not installed yet: the wizard first
    location.replace("setup.html");
    return;
  }
  $("#hive").textContent = s.hive || "Mi colmena";
  $("#apiary").textContent = s.apiary || "";
  const alerts = [], silent = [], waiting = [];
  for (const n of s.nodes) {
    const card = $(`#card-${n.kind}`);
    if (!card) continue;
    card.hidden = !n.installed;
    if (!n.installed) continue;
    const f = (name) => $(`[data-f="${name}"]`, card);
    const digits = n.kind === "weight" ? 2 : 1;
    const has = n.value != null && n.fresh;
    f("value").textContent = has ? n.value.toFixed(digits) : "—";
    card.style.opacity = has ? 1 : 0.75;
    if (n.state === "unreachable") {
      f("when").textContent = "El sensor no contesta.";
      silent.push(WHAT[n.kind]);
    } else if (!has) {
      f("when").textContent = n.kind === "weight" ? "Todavía sin medición (la báscula necesita calibración)."
        : "Todavía sin medición.";
      waiting.push(OF[n.kind]);
    } else {
      f("when").textContent = `Medido ${fmtAgo(n.age_s)}`;
    }
    const on = n.alerts.filter((a) => a.active).map((a) => a.name);
    card.classList.toggle("alerting", on.length > 0);
    alerts.push(...on);
  }
  const box = $("#summary");
  box.className = "summary";
  if (alerts.length) {
    box.classList.add("bad");
    $("#summary-title").textContent = alerts.length === 1 ? `Aviso: ${alerts[0]}` : `Hay ${alerts.length} avisos`;
    $("#summary-text").textContent = (alerts.length > 1 ? `${alerts.map(cap).join(" · ")}. ` : "") +
      "Puede ser momento de revisar la colmena. La luz del sensor parpadea en rojo.";
  } else if (silent.length) {
    box.classList.add("warn");
    $("#summary-title").textContent = `No llega ${silent.join(" ni ")}`;
    $("#summary-text").textContent = "Revise que el sensor esté enchufado y cerca del equipo.";
  } else {
    box.classList.add("ok");
    $("#summary-title").textContent = "Todo normal";
    $("#summary-text").textContent = waiting.length
      ? `Sin avisos. Aún no hay medición ${waiting.join(" ni ")}.`
      : "Sin avisos. Le avisaremos aquí y con la luz del sensor si algo cambia.";
  }
}

function renderAlerts(list) {
  const ol = $("#alerts");
  ol.replaceChildren();
  if (!list.length) {
    ol.append(Object.assign(document.createElement("li"), { textContent: "No ha habido avisos." }));
    return;
  }
  for (const a of list) {
    const li = document.createElement("li");
    const t = document.createElement("time");
    t.textContent = fmtDay(a.t);
    const what = document.createElement("span");
    what.className = a.raised ? "k-alert_raised" : "k-alert_cleared";
    what.textContent = a.raised ? cap(a.what) : `Se normalizó: ${a.what}`;
    li.append(t, what);
    ol.append(li);
  }
}

function renderChart(points) {
  const svg = $("#chart");
  const W = Math.max(280, Math.round(svg.clientWidth || 600)), H = 220, L = 48, R = 10, T = 10, B = 26;
  svg.setAttribute("viewBox", `0 0 ${W} ${H}`);
  svg.replaceChildren();
  const note = $("#chart-note");
  if (points.length < 2) {
    note.textContent = "Todavía no hay suficientes mediciones para la gráfica.";
    return;
  }
  const xs = points.map((p) => p[0]), ys = points.map((p) => p[1]);
  const x0 = xs[0], x1 = xs[xs.length - 1];
  let y0 = Math.min(...ys), y1 = Math.max(...ys);
  if (y1 - y0 < (kind === "temp" ? 1 : 0.2)) { const m = (y0 + y1) / 2, h = kind === "temp" ? 0.5 : 0.1; y0 = m - h; y1 = m + h; }
  const sx = (x) => L + ((x - x0) / Math.max(1, x1 - x0)) * (W - L - R);
  const sy = (y) => T + (1 - (y - y0) / (y1 - y0)) * (H - T - B);
  const ns = "http://www.w3.org/2000/svg";
  const el = (name, attrs, text) => {
    const e = document.createElementNS(ns, name);
    for (const [k, v] of Object.entries(attrs)) e.setAttribute(k, v);
    if (text != null) e.textContent = text;
    svg.append(e);
    return e;
  };
  const step = (y1 - y0) / 4;
  const digits = step >= 1 ? 0 : step >= 0.1 ? 1 : 2;
  for (let i = 0; i <= 4; i++) {
    const y = y0 + step * i;
    el("line", { class: "grid", x1: L, x2: W - R, y1: sy(y), y2: sy(y) });
    el("text", { class: "axis", x: L - 6, y: sy(y) + 4, "text-anchor": "end" }, y.toFixed(digits));
  }
  el("text", { class: "axis", x: L, y: H - 6 }, fmtDay(x0));
  el("text", { class: "axis", x: W - R, y: H - 6, "text-anchor": "end" }, fmtDay(x1));
  const d = points.map((p, i) => `${i ? "L" : "M"}${sx(p[0]).toFixed(1)},${sy(p[1]).toFixed(1)}`).join("");
  el("path", { class: "area", d: `${d}L${sx(x1).toFixed(1)},${H - B}L${sx(x0).toFixed(1)},${H - B}Z` });
  el("path", { class: "line", d });
  const unit = kind === "temp" ? "°C" : "kg", dg = kind === "temp" ? 1 : 2;
  note.textContent = `Entre ${Math.min(...ys).toFixed(dg)} y ${Math.max(...ys).toFixed(dg)} ${unit} desde ${fmtDay(x0)}`;
}

// Every 5 s only the small status (~0.7 KB); the history (~17 KB) and the
// alerts every 30 s or when the tab changes. Several phones on the device's
// Wi-Fi share little airtime (S-01, 27 Nov: the page felt slow far from the Pi).
const SLOW_MS = 30000;
let lastSlow = 0;

async function refresh(force) {
  try {
    const slow = force === true || Date.now() - lastSlow >= SLOW_MS;
    const [s, r, a] = await Promise.all([
      getJSON("api/status"),
      slow ? getJSON(`api/readings?kind=${kind}&limit=720`) : null,
      slow ? getJSON("api/alerts") : null,
    ]);
    renderStatus(s);
    if (slow) {
      lastSlow = Date.now();
      lastPoints = r.points;
      renderChart(r.points);
      renderAlerts(a.alerts);
    }
    lastOk = Date.now();
    const c = $("#conn");
    c.textContent = `Actualizado ${fmtClock(lastOk)}`;
    c.classList.remove("off");
  } catch (err) {
    const c = $("#conn");
    c.textContent = "Sin conexión con el equipo: revise que su celular siga en la red ApiSens.";
    c.classList.add("off");
  }
}

for (const b of document.querySelectorAll(".tabs button")) {
  b.addEventListener("click", () => {
    kind = b.dataset.kind;
    for (const o of document.querySelectorAll(".tabs button")) o.setAttribute("aria-selected", String(o === b));
    refresh(true);
  });
}
window.addEventListener("resize", () => renderChart(lastPoints));

// How to come back: the phone's "sign in to network" notice goes away after
// the first tap, so the page explains the other ways (shown until dismissed).
function tipSeen() { try { return localStorage.getItem("apisens-tip") === "1"; } catch (e) { return false; } }
$("#reopen").hidden = tipSeen();
$("#hide-tip").addEventListener("click", () => {
  $("#reopen").hidden = true;
  try { localStorage.setItem("apisens-tip", "1"); } catch (e) { /* private mode: ask again next time */ }
});
$("#show-tip").addEventListener("click", (ev) => {
  ev.preventDefault();
  $("#reopen").hidden = false;
  $("#reopen").scrollIntoView({ behavior: "smooth" });
});
// «Calibración de la báscula», paso 1 (E5): «Ajustar cero». The page only
// asks; apisensd sends it to the weight node over CoAPS (PUT /cal/zero) and the
// node checks the readings are steady (noise and trend over 10 s windows)
// before saving the new tare. The factor k is never changed here.
const ZERO_FAST_MS = 2000;
let zeroTimer = null, zeroAsked = false;

function grams(uv, k) {
  return uv != null && k ? Math.abs(uv / k) * 1000 : null;
}
function zeroShow(part) {
  for (const id of ["zero-idle", "zero-ask", "zero-run"]) $(`#${id}`).hidden = id !== part;
}
async function zeroPost(path, body) {
  const r = await fetch(path, {
    method: "POST", cache: "no-store",
    headers: { "Content-Type": "application/x-www-form-urlencoded" }, body: body || "",
  });
  const j = await r.json().catch(() => ({}));
  if (!r.ok) throw new Error(j.error || `Error ${r.status}`);
  return j;
}
function renderZero(t) {
  $("#scale").hidden = !t.weight_installed;
  const running = t.pending === "start" || t.following;
  const res = $("#zero-result");
  if (running) {
    zeroShow("zero-run");
    const sd = grams(t.sd_uv, t.k_uv_per_kg), tr = grams(t.trend_uv, t.k_uv_per_kg);
    const sdx = grams(t.sd_max_uv, t.k_uv_per_kg), trx = grams(t.trend_max_uv, t.k_uv_per_kg);
    $("#zero-prog").max = t.max || 9;
    $("#zero-prog").value = t.windows || 0;
    let d;
    if (t.pending === "start" || !t.have || t.state !== "measuring") d = "Enviando el pedido a la báscula…";
    else if (t.windows < t.need) d = `Midiendo: ${t.windows * 10} s de al menos ${t.need * 10} s.`;
    else d = `Esperando que se quede quieta: fluctuación ${sd.toFixed(0)} g (máx. ${sdx.toFixed(0)}), ` +
      `deriva ${tr.toFixed(0)} g (máx. ${trx.toFixed(0)}). ${t.windows * 10} s de ${t.max * 10} s.`;
    if (t.unconfirmed) d = "Se perdió la comunicación con la báscula. Al reconectar se confirma qué cero quedó.";
    $("#zero-detail").textContent = d;
    res.textContent = "";
    return;
  }
  zeroShow(zeroAsked ? "zero-ask" : "zero-idle");
  // Only a job followed during this visit shows its result (not one from before)
  if (!zeroTimer || !t.have) return;
  const k = t.k_uv_per_kg;
  if (t.state === "saved") {
    const moved = t.new_uv != null && t.prev_uv != null && k ? ((t.new_uv - t.prev_uv) / k) * 1000 : null;
    res.textContent = "Cero ajustado y guardado en la báscula" +
      (moved != null ? ` (se corrigió ${moved >= 0 ? "+" : ""}${moved.toFixed(0)} g).` : ".");
    res.className = "ok-text";
  } else if (t.state === "unstable") {
    res.textContent = "La lectura no se quedó quieta: se conservó el cero anterior. Revise que nada toque la plataforma e intente de nuevo.";
    res.className = "warn-text";
  } else if (t.state === "cancelled") {
    res.textContent = "Ajuste cancelado: se conservó el cero anterior.";
    res.className = "";
  } else if (t.state === "failed") {
    res.textContent = "La báscula no pudo medir o guardar: se conservó el cero anterior.";
    res.className = "warn-text";
  }
  zeroStop();
}
async function zeroRefresh() {
  try { renderZero(await getJSON("api/tare")); } catch (e) { /* the status line already says it */ }
}
function zeroFast() {
  if (!zeroTimer) zeroTimer = setInterval(zeroRefresh, ZERO_FAST_MS);
}
function zeroStop() {
  if (zeroTimer) { clearInterval(zeroTimer); zeroTimer = null; }
  zeroAsked = false;
}
$("#zero-btn").addEventListener("click", () => { zeroAsked = true; $("#zero-result").textContent = ""; zeroShow("zero-ask"); });
$("#zero-no").addEventListener("click", () => { zeroAsked = false; zeroShow("zero-idle"); });
$("#zero-yes").addEventListener("click", async () => {
  try {
    await zeroPost("api/tare/start", "confirm=VACIA");
    zeroShow("zero-run");
    $("#zero-detail").textContent = "Enviando el pedido a la báscula…";
    zeroFast();
  } catch (e) {
    $("#zero-result").textContent = e.message;
    zeroShow("zero-idle");
  }
});
$("#zero-cancel").addEventListener("click", async () => {
  try { await zeroPost("api/tare/cancel"); } catch (e) { $("#zero-result").textContent = e.message; }
});
zeroRefresh().then(() => { if (!$("#zero-run").hidden) zeroFast(); });
setInterval(() => { if (!zeroTimer) zeroRefresh().then(() => { if (!$("#zero-run").hidden) zeroFast(); }); }, POLL_MS);

getJSON("api/wifi").then((w) => {
  for (const e of document.querySelectorAll(".ssid")) e.textContent = w.ssid;
}).catch(() => {});
refresh();
setInterval(refresh, POLL_MS);
