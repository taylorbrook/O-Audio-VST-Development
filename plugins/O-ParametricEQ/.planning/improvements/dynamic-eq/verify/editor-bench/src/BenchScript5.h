#pragma once

// dynamic-eq Task 5.3 + W5 polish: bench helpers for the E-dyn-* rows. Injected
// after kBenchScript ... kBenchScript41 (same document-start user script). The
// page is the real index.html, unmodified.
//
// A paint log of the plot canvas (#curve): while on, every path the page builds
// (moveTo / lineTo points, arcs, rects) and every stroke / fill / clip of it is
// recorded with the context's state (style normalised to [r, g, b, a], line
// width, dash, the clip in force, a sequence number). One frame = the ops from
// one draw()'s clearRect to the next. The page's module scope is not reachable,
// so the rows read what the page PAINTS: rings, polylines, clips.
static const char* kBenchScript5 = R"JS(
(function () {
  const BENCH_ID = -987654321;
  const P = (type, extra) => {
    try {
      const o = Object.assign({ type: type, pnow: performance.now() }, extra || {});
      window.__benchRawPost(JSON.stringify({ eventId: '__juce__invoke',
        payload: { name: 'benchReport', params: [o], resultId: BENCH_ID } }));
    } catch (e) {}
  };
  const raf = () => new Promise((r) => requestAnimationFrame(r));
  const raf2 = () => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r)));
  const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
  const Q = window.__benchQ;
  const curve = () => document.getElementById('curve');

  // Colour normalisation through a scratch context.
  const nc = document.createElement('canvas').getContext('2d');
  const rgbaOf = (s) => {
    if (typeof s !== 'string') return null;              // gradient / pattern
    nc.fillStyle = '#000'; nc.fillStyle = s;
    const v = nc.fillStyle;
    if (v[0] === '#') return [parseInt(v.slice(1, 3), 16), parseInt(v.slice(3, 5), 16), parseInt(v.slice(5, 7), 16), 1];
    const m = v.match(/rgba?\(([^)]+)\)/);
    if (!m) return null;
    const p = m[1].split(',').map(Number);
    return [p[0], p[1], p[2], p.length > 3 ? p[3] : 1];
  };

  const L = { on: false, started: false, ops: [], seq: 0, cur: null, clip: null, stack: [], onFrame: null };
  window.__benchL = L;
  const C = CanvasRenderingContext2D.prototype;
  const mine = (ctx) => L.on && ctx.canvas && ctx.canvas.id === 'curve';
  // The wrappers are installed only while a log is running (L.install /
  // L.uninstall): wrapping moveTo / lineTo costs every point of every path,
  // which would charge the bench's own overhead to E-fps / E-dyn-fps.
  const wrappers = [];
  const wrap = (name, fn) => { wrappers.push([name, function () { if (mine(this)) fn(this, arguments); return wrappers.orig[name].apply(this, arguments); }]); };
  wrappers.orig = {};
  L.installed = false;
  L.install = () => { if (L.installed) return; for (const [n, f] of wrappers) { wrappers.orig[n] = C[n]; C[n] = f; } L.installed = true; };
  L.uninstall = () => { if (!L.installed) return; for (const [n] of wrappers) C[n] = wrappers.orig[n]; L.installed = false; };
  // draw() runs synchronously inside its rAF callback, so a microtask queued at
  // its clearRect runs when that draw() has returned: the frame ends there.
  wrap('clearRect', () => {
    if (L.started) return;
    L.started = true; L.ops = []; L.seq = 0; L.cur = { pts: [], arcs: [], rect: false }; L.clip = null; L.stack = [];
    queueMicrotask(() => { L.on = false; L.started = false; if (L.onFrame) L.onFrame(); });
  });
  wrap('beginPath', () => { L.cur = { pts: [], arcs: [], rect: false }; });
  wrap('moveTo', (c, a) => { if (L.cur) L.cur.pts.push([a[0], a[1]]); });
  wrap('lineTo', (c, a) => { if (L.cur) L.cur.pts.push([a[0], a[1]]); });
  wrap('arc', (c, a) => { if (L.cur) L.cur.arcs.push([a[0], a[1], a[2]]); });
  wrap('rect', () => { if (L.cur) L.cur.rect = true; });
  wrap('save', () => { L.stack.push(L.clip); });
  wrap('restore', () => { L.clip = L.stack.length ? L.stack.pop() : null; });
  wrap('clip', (c, a) => { if (L.cur) L.clip = { rule: a[0] || 'nonzero', rect: L.cur.rect, radii: L.cur.arcs.map((x) => x[2]) }; });
  wrap('stroke', (c) => { if (L.cur && L.started) L.ops.push({ k: 's', seq: L.seq++, style: rgbaOf(c.strokeStyle), lw: c.lineWidth,
      dash: c.getLineDash().length > 0, pts: L.cur.pts, arcs: L.cur.arcs.slice(), clip: L.clip }); });
  wrap('fill', (c) => { if (L.cur && L.started) L.ops.push({ k: 'f', seq: L.seq++, style: rgbaOf(c.fillStyle), pts: L.cur.pts, arcs: L.cur.arcs.slice(), clip: L.clip }); });

  // y of a polyline at x (first segment spanning x), or null.
  const yAt = (pts, x) => {
    for (let i = 1; i < pts.length; i++) {
      const [x0, y0] = pts[i - 1], [x1, y1] = pts[i];
      if ((x0 <= x && x <= x1) || (x1 <= x && x <= x0)) return x1 === x0 ? y0 : y0 + (y1 - y0) * (x - x0) / (x1 - x0);
    }
    return null;
  };

  // One frame's log: forces a draw (resize -> requestRender) and waits for it.
  const logFrame = () => new Promise((res0) => {
    L.install();
    const res = (v) => { L.uninstall(); res0(v); };
    L.onFrame = () => { L.onFrame = null; res(L.ops.slice()); };
    L.started = false; L.on = true;
    window.dispatchEvent(new Event('resize'));
    const mineCb = L.onFrame;
    setTimeout(() => { if (L.onFrame === mineCb && !L.started) { L.on = false; L.onFrame = null; res(L.ops.slice()); } }, 500);
  });

  // Summary: every arc op (stroked or filled), and every stroked polyline of
  // >= 20 points with its y at each of xs.
  const summary = (ops, xs) => ({
    nOps: ops.length,
    arcs: ops.filter((o) => o.arcs.length).map((o) => ({ k: o.k, seq: o.seq, style: o.style, lw: o.lw, dash: o.dash,
            arcs: o.arcs, clip: o.clip })),
    lines: ops.filter((o) => o.k === 's' && o.pts.length >= 20).map((o) => ({ seq: o.seq, style: o.style, lw: o.lw, dash: o.dash,
            n: o.pts.length, ys: xs.map((x) => yAt(o.pts, x)) })),
  });

  const ptr = (type, x, y) => {
    const r = curve().getBoundingClientRect();
    curve().dispatchEvent(new PointerEvent(type, { bubbles: true, cancelable: true, composed: true, button: 0,
      buttons: type === 'pointerup' || type === 'pointermove' ? 0 : 1, pointerId: 11, pointerType: 'mouse', isPrimary: true,
      clientX: r.left + x, clientY: r.top + y }));
  };

  let liveWatch = null;
  Object.assign(window.__bench, {
    // One frame's paint log, summarised at the plot-local xs.
    dynFrame: async (tag, xs) => {
      await raf2();
      const ops = await logFrame();
      P('dynFrame', Object.assign({ id: tag }, summary(ops, xs)));
    },

    // Hover at (x, y): the plot's cursor ('grab' over a handle, 'crosshair' else).
    cursorAt: async (tag, x, y) => {
      ptr('pointermove', x, y);
      await raf2();
      const c = curve().style.cursor;
      curve().dispatchEvent(new PointerEvent('pointerleave', { bubbles: false, pointerId: 11 }));
      await raf();
      P('cursor', { id: tag, cursor: c });
    },

    // Press and release at (x, y), no movement.
    pressAt: async (tag, x, y) => { ptr('pointerdown', x, y); ptr('pointerup', x, y); await raf2(); P('done', { id: tag }); },

    // E-dyn-live: for `ms`, every frame: was there a draw, and the y at x of the
    // stroked polyline whose colour is `rgb` with alpha `a` (+-0.02).
    liveWatch: async (tag, ms, x, rgb, a) => { try { await liveWatch(tag, ms, x, rgb, a); } catch (e) { L.uninstall(); P('liveWatch', { id: tag, error: String(e && e.stack || e) }); } },
    liveWatchRaw: async (tag, ms, x, rgb, a) => {
      const rows = []; L.install(); const t0 = performance.now();
      while (performance.now() - t0 < ms) {
        // Each wait owns its onFrame: a stale timeout must not cancel the next wait.
        const ops = await new Promise((res) => { const mineCb = () => { L.onFrame = null; res(L.ops.slice()); };
                                                  L.onFrame = mineCb; L.started = false; L.on = true;
                                                  setTimeout(() => { if (L.onFrame === mineCb && !L.started) { L.on = false; L.onFrame = null; res(null); } }, 40); });
        if (!ops) { rows.push({ t: performance.now() - t0, draw: false }); continue; }
        const line = ops.find((o) => o.k === 's' && o.pts.length >= 20 && o.style && Math.abs(o.style[0] - rgb[0]) <= 1
                                     && Math.abs(o.style[1] - rgb[1]) <= 1 && Math.abs(o.style[2] - rgb[2]) <= 1 && Math.abs(o.style[3] - a) <= 0.02);
        rows.push({ t: performance.now() - t0, draw: true, y: line ? yAt(line.pts, x) : null });
      }
      L.uninstall();
      const draws = rows.filter((r) => r.draw), ys = draws.map((r) => r.y).filter((y) => y !== null);
      let changed = 0; for (let i = 1; i < ys.length; i++) if (Math.abs(ys[i] - ys[i - 1]) > 1e-6) changed++;
      const eqWith = Q.eq.filter((e) => e.t >= performance.now() - ms && e.bands.indexOf(3) >= 0).length;
      P('liveWatch', { id: tag, ms, frames: rows.length, draws: draws.length, withLine: ys.length, changed,
                       yMin: Math.min(...ys), yMax: Math.max(...ys), eqWithBand: eqWith });
    },

    // E-dyn-fps: the bench's eqSections log without its own JSON.parse.
    light: async (tag, on) => { Q.light = !!on; P('done', { id: tag }); },

    // E-dyn-off: row 2's state.
    dynRow: async (tag) => {
      await raf2();
      const row = document.getElementById('dyn-row'), r = row.getBoundingClientRect(), cs = getComputedStyle(row);
      const f = (id) => { const el = document.getElementById(id), rr = el.getBoundingClientRect(), c = getComputedStyle(el);
        return { off: el.classList.contains('off'), aria: el.getAttribute('aria-disabled'), text: el.textContent.trim(),
                 visible: rr.width > 0 && rr.height > 0 && c.visibility !== 'hidden' && c.display !== 'none' }; };
      P('dynRow', { id: tag, rowH: r.height, rowDisplay: cs.display, rowVis: cs.visibility,
                    fields: ['field-dyn_threshold', 'field-dyn_range', 'field-dyn_attack', 'field-dyn_release'].map(f),
                    auto: f('btn-dyn-auto'), loz: (document.getElementById('band-loz') || {}).textContent || null });
    },

    // E-dyn-auto: a field's shown text (number + unit), optionally after a language re-apply.
    fieldText: async (tag, id, reapply) => {
      await raf2();
      const el = document.getElementById(id), fv = el.querySelector('.fv'), u = el.querySelector('.u');
      let uSync = null;      // the unit right after the re-apply, before any re-render repaints it
      if (reapply) { window.__setLanguage(document.documentElement.lang || 'en'); uSync = u ? u.textContent : null; await raf2(); }
      P('fieldText', { id: tag, fv: fv ? fv.textContent : null, u: u ? u.textContent : null, uSync, unitI18n: u && u.dataset.i18n || null,
                       aria: el.getAttribute('aria-valuetext') });
    },
  });
  liveWatch = window.__bench.liveWatchRaw;
})();
)JS";
