/* vista.js - the UBS connection vista: a scroll-driven map of every UBS service around the UBS core.
   React 18 with htm (no build step). The services are read from the guide's own directory below, so the
   map never goes out of step with it. (c) Quantum Dynamics Ltd 2026 */
(function () {
  'use strict';
  if (!window.React || !window.ReactDOM || !window.htm) return;
  var React = window.React, h = window.htm.bind(React.createElement);
  var useState = React.useState, useEffect = React.useEffect, useRef = React.useRef,
      useMemo = React.useMemo, useCallback = React.useCallback, useDeferredValue = React.useDeferredValue;
  var REDUCED = window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches;
  var FORCE = (location.hash.match(/vxp=([0-9.]+)/) || [])[1];   // #vxp=0.5 holds the expansion at a stage (previews)
  FORCE = FORCE ? parseFloat(FORCE) : null;

  /* ---------- data: the directory's groups and services ---------- */
  function readData() {
    var seen = {}, groups = [];
    document.querySelectorAll('section.fam, details.cat').forEach(function (d, gi) {
      var st = d.getAttribute('style') || '';
      var c1 = (st.match(/--c1:\s*(#[0-9a-f]{3,6})/i) || [])[1] || '#6f9fd8';
      var c2 = (st.match(/--c2:\s*(#[0-9a-f]{3,6})/i) || [])[1] || c1;
      var name = d.getAttribute('data-name') || (d.querySelector('summary b') || {}).textContent || 'Services';
      var icon = d.getAttribute('data-icon') || (d.querySelector('summary .ci') || {}).textContent || '';
      var blurb = d.getAttribute('data-blurb') || (d.querySelector('summary small') || {}).textContent || '';
      icon = icon.trim(); if (icon && icon.indexOf('\uFE0F') < 0) icon += '\uFE0F';   // drawn as colour emoji, not a dark text glyph
      var g = { id: gi, name: name.trim(), icon: icon, blurb: blurb.trim(), c1: c1, c2: c2, svcs: [] };
      d.querySelectorAll('a.svc').forEach(function (a) {
        var href = a.getAttribute('href');
        if (!href || seen[href]) return;
        seen[href] = 1;
        var key = (href.match(/services\/([a-z0-9]+)\.html$/i) || [])[1] || '';
        g.svcs.push({ href: href, key: key, name: ((a.querySelector('b') || {}).textContent || '').trim(),
          desc: ((a.querySelector('span') || {}).textContent || '').trim(),
          s: (a.getAttribute('data-s') || '').toLowerCase(), g: g });
      });
      if (g.svcs.length) groups.push(g);
    });
    return groups;
  }

  /* ---------- geometry ---------- */
  function clamp(x, a, b) { return x < a ? a : x > b ? b : x; }
  function ease(t) { t = clamp(t, 0, 1); return t < .5 ? 4 * t * t * t : 1 - Math.pow(-2 * t + 2, 3) / 2; }
  function span(p, a, b) { return ease((p - a) / (b - a)); }

  function layout(groups, w, hgt) {
    var dock = hgt > 560 ? 150 : 110;                              // the search dock's room at the bottom
    var cx = w / 2, cy = (hgt - dock) / 2 + 18;
    var base = Math.min(w / 2, (hgt - dock) / 2) - 14;
    var sx = clamp((w / hgt) * 0.92, 1, 1.55);                 // stretch across a wide screen
    var R1 = base * 0.40, n = groups.length, nodes = [], hubs = [];
    groups.forEach(function (g, i) {
      var ang = -Math.PI / 2 + (i / n) * Math.PI * 2;
      var hub = { g: g, ang: ang, x: cx + Math.cos(ang) * R1 * sx, y: cy + Math.sin(ang) * R1 };
      hubs.push(hub);
      var sector = (Math.PI * 2 / n) * 0.84, per = 6, rows = Math.ceil(g.svcs.length / per);
      g.svcs.forEach(function (s, j) {
        var row = Math.floor(j / per), inRow = Math.min(per, g.svcs.length - row * per), k = j % per;
        var off = inRow === 1 ? 0 : (k / (inRow - 1) - 0.5) * sector * (0.55 + row * 0.18);
        var r = base * (0.62 + row * 0.13);
        var a = ang + off + (row % 2 ? sector * 0.04 : 0);
        nodes.push({ s: s, hub: hub, x: cx + Math.cos(a) * r * sx, y: cy + Math.sin(a) * r, d: j / g.svcs.length });
      });
      hub.rows = rows;
    });
    return { cx: cx, cy: cy, R1: R1, base: base, sx: sx, hubs: hubs, nodes: nodes };
  }

  var CHAINS = [
    { title: 'Figures to the boardroom', steps: [['msoffice', 'Excel works out the sums'], ['ai', 'the AI writes the summary'], ['newreport', 'a PDF report is built'], ['newmail', 'it is emailed to the team']] },
    { title: 'Find, read, summarise', steps: [['filesearch', 'the files are found'], ['newpdf', 'each PDF is read'], ['ai', 'the AI picks out what matters'], ['newmail', 'the findings are sent']] },
    { title: 'Show and tell', steps: [['capture', 'the screen is captured'], ['voice', 'a voice reads the script'], ['mediacentre', 'an MP4 video is made']] },
    { title: 'Web data to a database', steps: [['whttpget', 'a web service is called'], ['jsonread', 'its JSON is read'], ['odbc', 'the rows go into the database'], ['newreport', 'a report shows the result']] },
    { title: 'Ask, then act', steps: [['inputdialog', 'the user is asked a question'], ['csvreadall', 'a CSV file is read'], ['msoffice', 'Word is filled in'], ['messagebox', 'the user is told it is done']] }
  ];

  var CAPS = [
    { step: 'The core', title: 'One binding point', text: 'UBS sits in the middle. Programs, screens, databases, devices, Office and AI all plug into it the same way, and talk to each other through it.' },
    { step: 'Any platform', title: 'One machine, every computer', text: 'The same bindings run on Windows, Linux, Mac and Android. A solution is not tied to one kind of computer.' },
    { step: 'The families', title: '{G} families of services', text: 'Office, files, data, web and AI, windows, voice and video, other programs. Each family plugs into the core.' },
    { step: 'Everything connected', title: '{N} services, one way to bind them', text: 'Every point of light is a service you bind by name. Add your own as UBSBindables, which AI can write for you. Hover, search or follow a chain.' }
  ];

  /* ---------- typewriter ---------- */
  function Typer() {
    var lines = ['excel  →  ai  →  pdf report  →  email', 'screen  →  voice  →  video', 'web service  →  json  →  database',
                 'heart rate  →  gym machine  →  session', 'your program  →  UBS  →  anything'];
    var st = useState(REDUCED ? lines[4] : ''), text = st[0], set = st[1];
    useEffect(function () {
      if (REDUCED) return;
      var li = 0, ci = 0, del = false, t;
      function tick() {
        var L = lines[li];
        if (!del) { ci++; set(L.slice(0, ci)); if (ci >= L.length) { del = true; t = setTimeout(tick, 1700); return; } }
        else { ci -= 2; set(L.slice(0, Math.max(ci, 0))); if (ci <= 0) { del = false; li = (li + 1) % lines.length; } }
        t = setTimeout(tick, del ? 22 : 55);
      }
      t = setTimeout(tick, 600);
      return function () { clearTimeout(t); };
    }, []);
    var parts = text.split('→');
    return h`<div class="vx-type" aria-label="Connections UBS makes">${parts.map(function (p, i) {
      return h`<span key=${i}>${i ? h`<b>→</b>` : null}${p}</span>`; })}<i class="vx-caret"></i></div>`;
  }

  /* ---------- the map ---------- */
  function Vista(props) {
    var groups = props.groups;
    var total = props.stated;
    var trackRef = useRef(null), stageRef = useRef(null), canvasRef = useRef(null), worldRef = useRef(null);
    var sz = useState({ w: 1200, h: 800 }), size = sz[0], setSize = sz[1];
    var pr = useState(FORCE !== null ? FORCE : REDUCED ? 1 : 0), p = pr[0], setP = pr[1];
    var hv = useState(null), hover = hv[0], setHover = hv[1];
    var qs = useState(''), query = qs[0], setQuery = qs[1];
    var dq = useDeferredValue(query);
    var fg = useState(-1), focusG = fg[0], setFocusG = fg[1];
    var ch = useState({ i: 0, lit: 0 }), chain = ch[0], setChain = ch[1];
    var live = useRef({ p: p, hover: null, match: null, chainKeys: null, visible: true });

    var L = useMemo(function () { return layout(groups, size.w, size.h); }, [groups, size.w, size.h]);
    var byKey = useMemo(function () { var m = {}; L.nodes.forEach(function (n) { if (n.s.key && !m[n.s.key]) m[n.s.key] = n; }); return m; }, [L]);

    /* a preview held at a stage (#vxp=) shows the map alone, unscrolled */
    useEffect(function () { if (FORCE !== null) document.body.classList.add('vx-preview'); }, []);

    /* size: ResizeObserver on the stage */
    useEffect(function () {
      var el = stageRef.current; if (!el) return;
      var ro = new ResizeObserver(function (es) { var r = es[0].contentRect; setSize({ w: Math.round(r.width), h: Math.round(r.height) }); });
      ro.observe(el); return function () { ro.disconnect(); };
    }, []);

    /* scroll progress through the tall track, throttled to animation frames */
    useEffect(function () {
      if (REDUCED || FORCE !== null) return;
      var raf = 0;
      function read() {
        raf = 0; var el = trackRef.current; if (!el) return;
        var r = el.getBoundingClientRect(), vh = window.innerHeight;
        setP(clamp(-r.top / Math.max(1, r.height - vh), 0, 1));
      }
      function on() { if (!raf) raf = requestAnimationFrame(read); }
      window.addEventListener('scroll', on, { passive: true }); window.addEventListener('resize', on); read();
      return function () { window.removeEventListener('scroll', on); window.removeEventListener('resize', on); if (raf) cancelAnimationFrame(raf); };
    }, []);

    /* pointer parallax: the world tilts toward the pointer */
    useEffect(function () {
      var st = stageRef.current, w = worldRef.current; if (!st || !w || REDUCED) return;
      function mv(e) { var r = st.getBoundingClientRect(), x = (e.clientX - r.left) / r.width - .5, y = (e.clientY - r.top) / r.height - .5;
        w.style.transform = 'rotateY(' + (x * 7).toFixed(2) + 'deg) rotateX(' + (-y * 6).toFixed(2) + 'deg)'; }
      function lv() { w.style.transform = ''; }
      st.addEventListener('pointermove', mv); st.addEventListener('pointerleave', lv);
      return function () { st.removeEventListener('pointermove', mv); st.removeEventListener('pointerleave', lv); };
    }, []);

    var phA = .35 + .65 * span(p, 0, .2),   /* the core already glows before the first scroll */
         phB = span(p, .16, .48), phC = span(p, .42, .78), explore = p > .8;
    var capIx = p < .14 ? 0 : p < .34 ? 1 : p < .62 ? 2 : 3;

    var match = useMemo(function () {
      var t = dq.trim().toLowerCase(); if (!t) return null;
      var m = {}, n = 0; L.nodes.forEach(function (nd) { if (nd.s.s.indexOf(t) >= 0 || nd.s.name.toLowerCase().indexOf(t) >= 0) { m[nd.s.href] = 1; n++; } });
      m.__n = n; return m;
    }, [dq, L]);

    /* chains cycle once the map is open and nothing else has the user's attention */
    var idle = explore && !hover && !match && focusG < 0;
    useEffect(function () {
      if (!idle) return;
      var t = setInterval(function () {
        setChain(function (c) { var steps = CHAINS[c.i].steps.length;
          return c.lit < steps + 2 ? { i: c.i, lit: c.lit + 1 } : { i: (c.i + 1) % CHAINS.length, lit: 0 }; });
      }, REDUCED ? 2200 : 950);
      return function () { clearInterval(t); };
    }, [idle]);
    var chainNodes = useMemo(function () {
      if (!idle) return null;
      return CHAINS[chain.i].steps.slice(0, Math.min(chain.lit, CHAINS[chain.i].steps.length)).map(function (s) { return byKey[s[0]]; }).filter(Boolean);
    }, [idle, chain, byKey]);

    /* the canvas: stars, beams and signals; it reads the latest state from a ref, not from React */
    live.current.p = p; live.current.hover = hover; live.current.match = match; live.current.chainNodes = chainNodes; live.current.focusG = focusG;
    useEffect(function () {
      var cv = canvasRef.current, st = stageRef.current; if (!cv || !st) return;
      var ctx = cv.getContext('2d'), dpr = Math.min(window.devicePixelRatio || 1, 2), raf = 0, t0 = performance.now();
      cv.width = size.w * dpr; cv.height = size.h * dpr; ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
      var stars = []; for (var i = 0; i < 170; i++) stars.push({ x: Math.random() * size.w, y: Math.random() * size.h, r: Math.random() * 1.3 + .2, tw: Math.random() * 6 });
      var sparks = [];
      var io = new IntersectionObserver(function (es) { live.current.visible = es[0].isIntersecting; if (live.current.visible && !raf) raf = requestAnimationFrame(frame); }, { threshold: 0 });
      io.observe(st);
      function curve(ax, ay, bx, by, bend) { var mx = (ax + bx) / 2, my = (ay + by) / 2, dx = by - ay, dy = ax - bx; return [mx + dx * bend, my + dy * bend]; }
      function qpt(ax, ay, cx, cy, bx, by, t) { var u = 1 - t; return [u * u * ax + 2 * u * t * cx + t * t * bx, u * u * ay + 2 * u * t * cy + t * t * by]; }
      function frame(now) {
        raf = 0; if (!live.current.visible || document.hidden) return;
        var s = live.current, time = (now - t0) / 1000, P = s.p, A = .35 + .65 * span(P, 0, .2), B = span(P, .16, .48), C = span(P, .42, .78);
        ctx.clearRect(0, 0, size.w, size.h);
        /* stars drift with the scroll, like flying out of the core */
        stars.forEach(function (sr) { var a = .25 + .35 * Math.abs(Math.sin(time * .6 + sr.tw));
          var dx = (sr.x - L.cx) * (1 + P * .08), dy = (sr.y - L.cy) * (1 + P * .08);
          ctx.fillStyle = 'rgba(190,210,255,' + a.toFixed(3) + ')'; ctx.beginPath(); ctx.arc(L.cx + dx, L.cy + dy, sr.r, 0, 7); ctx.fill(); });
        /* the core's halo */
        var pulse = 1 + Math.sin(time * 2.2) * .06, R = (28 + L.base * .07) * (.4 + A * .6) * pulse;
        var g = ctx.createRadialGradient(L.cx, L.cy, 0, L.cx, L.cy, R * 4.2);
        g.addColorStop(0, 'rgba(255,255,255,' + (.55 * A) + ')'); g.addColorStop(.25, 'rgba(111,159,216,' + (.35 * A) + ')'); g.addColorStop(1, 'rgba(111,159,216,0)');
        ctx.fillStyle = g; ctx.beginPath(); ctx.arc(L.cx, L.cy, R * 4.2, 0, 7); ctx.fill();
        /* platform orbit */
        var oa = A * (1 - C * .15), orx = L.R1 * .55 * L.sx, ory = L.R1 * .55;
        if (oa > .01) {
          ctx.strokeStyle = 'rgba(143,184,255,' + (.18 * oa) + ')'; ctx.lineWidth = 1; ctx.setLineDash([3, 6]);
          ctx.beginPath(); ctx.ellipse(L.cx, L.cy, orx, ory, 0, 0, 7); ctx.stroke(); ctx.setLineDash([]);
          ['Windows', 'Linux', 'Mac', 'Android'].forEach(function (nm, k) {
            var a = time * (REDUCED ? 0 : .18) + k * Math.PI / 2, x = L.cx + Math.cos(a) * orx, y = L.cy + Math.sin(a) * ory;
            ctx.fillStyle = 'rgba(200,16,46,' + (.9 * oa) + ')'; ctx.beginPath(); ctx.arc(x, y, 4, 0, 7); ctx.fill();
            ctx.font = '600 11px Segoe UI, Arial'; ctx.fillStyle = 'rgba(230,238,255,' + (.85 * oa) + ')'; ctx.textAlign = 'center'; ctx.fillText(nm, x, y - 9);
          });
        }
        var hot = {}; if (s.hover) hot[s.hover.s ? s.hover.s.href : 'g' + s.hover.g.id] = 1;
        var chainSet = {}; (s.chainNodes || []).forEach(function (n) { chainSet[n.s.href] = 1; });
        /* beams core to hub */
        L.hubs.forEach(function (hb) {
          var on = s.focusG < 0 || s.focusG === hb.g.id, k = B * (on ? 1 : .25);
          if (k <= .01) return;
          var ex = L.cx + (hb.x - L.cx) * B, ey = L.cy + (hb.y - L.cy) * B, c = curve(L.cx, L.cy, ex, ey, .12);
          var lg = ctx.createLinearGradient(L.cx, L.cy, ex, ey); lg.addColorStop(0, 'rgba(255,255,255,' + (.35 * k) + ')'); lg.addColorStop(1, hexa(hb.g.c2, .7 * k));
          ctx.strokeStyle = lg; ctx.lineWidth = 1.6; ctx.beginPath(); ctx.moveTo(L.cx, L.cy); ctx.quadraticCurveTo(c[0], c[1], ex, ey); ctx.stroke();
        });
        /* beams hub to service, and the signals that travel them */
        L.nodes.forEach(function (nd, i) {
          var hb = nd.hub, on = (s.focusG < 0 || s.focusG === hb.g.id) && (!s.match || s.match[nd.s.href]);
          var appear = clamp((C - nd.d * .35) / .65, 0, 1); if (appear <= .01) return;
          var lit = hot[nd.s.href] || chainSet[nd.s.href] || (s.match && s.match[nd.s.href]) || hot['g' + hb.g.id];
          var a = appear * (on ? (lit ? .9 : .32) : .06);
          var ex = hb.x + (nd.x - hb.x) * appear, ey = hb.y + (nd.y - hb.y) * appear, c = curve(hb.x, hb.y, ex, ey, .18);
          ctx.strokeStyle = hexa(hb.g.c1, a); ctx.lineWidth = lit ? 1.6 : .8; ctx.beginPath(); ctx.moveTo(hb.x, hb.y); ctx.quadraticCurveTo(c[0], c[1], ex, ey); ctx.stroke();
          if (!REDUCED && on && appear > .9 && Math.random() < (lit ? .09 : .012)) sparks.push({ ax: ex, ay: ey, cx: c[0], cy: c[1], bx: hb.x, by: hb.y, t: 0, v: lit ? .028 : .014, col: hb.g.c2, toCore: hb });
        });
        /* chain beams: each step goes through the core to the next */
        var cn = s.chainNodes || [];
        for (var j = 0; j < cn.length; j++) {
          var n1 = cn[j], tt = (time * .9 + j * .3) % 1;
          ctx.strokeStyle = 'rgba(255,107,129,.85)'; ctx.lineWidth = 2.2; ctx.setLineDash([8, 7]); ctx.lineDashOffset = -time * 40;
          ctx.beginPath(); ctx.moveTo(n1.x, n1.y); ctx.lineTo(L.cx, L.cy); ctx.stroke(); ctx.setLineDash([]);
          var px = n1.x + (L.cx - n1.x) * tt, py = n1.y + (L.cy - n1.y) * tt;
          ctx.fillStyle = '#ffd1d9'; ctx.beginPath(); ctx.arc(px, py, 3.2, 0, 7); ctx.fill();
        }
        /* signals: service to hub, then hub to core */
        for (var q = sparks.length - 1; q >= 0; q--) {
          var sp = sparks[q]; sp.t += sp.v;
          if (sp.t >= 1) { if (sp.toCore) { var hb2 = sp.toCore, c2 = curve(hb2.x, hb2.y, L.cx, L.cy, -.12);
              sparks[q] = { ax: hb2.x, ay: hb2.y, cx: c2[0], cy: c2[1], bx: L.cx, by: L.cy, t: 0, v: .02, col: sp.col, toCore: null }; continue; }
            sparks.splice(q, 1); continue; }
          var pt = qpt(sp.ax, sp.ay, sp.cx, sp.cy, sp.bx, sp.by, sp.t);
          var rg = ctx.createRadialGradient(pt[0], pt[1], 0, pt[0], pt[1], 6); rg.addColorStop(0, hexa(sp.col, .95)); rg.addColorStop(1, hexa(sp.col, 0));
          ctx.fillStyle = rg; ctx.beginPath(); ctx.arc(pt[0], pt[1], 6, 0, 7); ctx.fill();
        }
        if (sparks.length > 420) sparks.splice(0, sparks.length - 420);
        raf = requestAnimationFrame(frame);
      }
      raf = requestAnimationFrame(frame);
      function vis() { if (!document.hidden && !raf) raf = requestAnimationFrame(frame); }
      document.addEventListener('visibilitychange', vis);
      return function () { if (raf) cancelAnimationFrame(raf); io.disconnect(); document.removeEventListener('visibilitychange', vis); };
    }, [size.w, size.h, L]);

    var go = useCallback(function (href) { window.location.href = href; }, []);
    var cardPos = hover ? { left: clamp(hover.x + 18, 12, size.w - 300), top: clamp(hover.y - 20, 70, size.h - 170) } : { left: 0, top: 0 };

    /* labels: only for what matters now, so the map stays readable */
    var labelFor = useCallback(function (nd) {
      if (hover && hover.s === nd.s) return true;
      if (chainNodes && chainNodes.indexOf(nd) >= 0) return true;
      if (match && match[nd.s.href] && match.__n <= 28) return true;
      if (focusG === nd.hub.g.id) return true;
      return false;
    }, [hover, chainNodes, match, focusG]);

    var cap = CAPS.map(function (c) { return { step: c.step, title: c.title.replace('{G}', groups.length).replace('{N}', total), text: c.text }; });
    var C0 = CHAINS[chain.i];

    return h`
      <div class="vx-track" ref=${trackRef}>
        <div class="vx-stage" ref=${stageRef}>
          <div class="vx-world" ref=${worldRef}>
            <canvas class="vx-canvas" ref=${canvasRef} aria-hidden="true"></canvas>
            <svg class="vx-svg" viewBox=${'0 0 ' + size.w + ' ' + size.h} role="group" aria-label=${'Map of ' + total + ' UBS services around the UBS core'}>
              <defs>
                <radialGradient id="vxcore"><stop offset="0" stop-color="#ffffff"/><stop offset=".55" stop-color="#9cc6ff"/><stop offset="1" stop-color="#0d2f66"/></radialGradient>
                <filter id="vxglow" x="-50%" y="-50%" width="200%" height="200%"><feGaussianBlur stdDeviation="3.2" result="b"/><feMerge><feMergeNode in="b"/><feMergeNode in="SourceGraphic"/></feMerge></filter>
              </defs>
              ${L.nodes.map(function (nd, i) {
                var hb = nd.hub, appear = clamp((phC - nd.d * .35) / .65, 0, 1); if (appear <= .02) return null;
                var dim = (focusG >= 0 && focusG !== hb.g.id) || (match && !match[nd.s.href]);
                var lit = (hover && hover.s === nd.s) || (chainNodes && chainNodes.indexOf(nd) >= 0) || (match && match[nd.s.href]);
                var x = hb.x + (nd.x - hb.x) * appear, y = hb.y + (nd.y - hb.y) * appear, r = (lit ? 7 : 4.6) * (.5 + appear * .5);
                return h`<g key=${nd.s.href} class="vx-node" tabindex=${explore ? 0 : -1} role="link" aria-label=${nd.s.name + ': ' + nd.s.desc}
                  opacity=${dim ? .18 : 1} onMouseEnter=${function () { setHover(nd); }} onMouseLeave=${function () { setHover(null); }}
                  onFocus=${function () { setHover(nd); }} onBlur=${function () { setHover(null); }}
                  onClick=${function () { go(nd.s.href); }} onKeyDown=${function (e) { if (e.key === 'Enter') go(nd.s.href); }}>
                  <circle cx=${x} cy=${y} r=${14} fill="transparent"/>
                  <circle class="ring" cx=${x} cy=${y} r=${r + 3} fill="none" stroke=${hb.g.c2} stroke-opacity=${lit ? .9 : .35}/>
                  <circle cx=${x} cy=${y} r=${r} fill=${lit ? '#fff' : hb.g.c2} filter=${lit ? 'url(#vxglow)' : null}/>
                  ${labelFor(nd) ? h`<text class="vx-svclabel" x=${x} y=${y - r - 7} text-anchor="middle">${nd.s.name}</text>` : null}
                </g>`;
              })}
              ${L.hubs.map(function (hb) {
                var x = L.cx + (hb.x - L.cx) * phB, y = L.cy + (hb.y - L.cy) * phB; if (phB <= .02) return null;
                var dim = focusG >= 0 && focusG !== hb.g.id, out = hb.ang, co = Math.cos(out), si = Math.sin(out);
                var lx = x + co * 34, ly = y + si * 34 + 4;
                if (Math.abs(co) < .45) { lx = x + co * 14; ly = y + (si > 0 ? 40 + (hb.g.id % 2) * 15 : -30 - (hb.g.id % 2) * 15); }   // top and bottom labels clear each other
                return h`<g key=${'h' + hb.g.id} class="vx-node" opacity=${dim ? .25 : phB} tabindex=${explore ? 0 : -1} role="button"
                  aria-label=${hb.g.name + ', ' + hb.g.svcs.length + ' services'}
                  onMouseEnter=${function () { setHover({ g: hb.g, x: x, y: y }); }} onMouseLeave=${function () { setHover(null); }}
                  onClick=${function () { setFocusG(focusG === hb.g.id ? -1 : hb.g.id); }}
                  onKeyDown=${function (e) { if (e.key === 'Enter') setFocusG(focusG === hb.g.id ? -1 : hb.g.id); }}>
                  <circle cx=${x} cy=${y} r="21" fill="#061430" stroke=${hb.g.c2} stroke-width="2" filter="url(#vxglow)"/>
                  <text x=${x} y=${y + 6} text-anchor="middle" font-size="16">${hb.g.icon}</text>
                  ${size.w < 640 && focusG !== hb.g.id ? null : h`<text class="vx-hubtitle" x=${lx} y=${ly} text-anchor=${Math.abs(co) < .45 ? 'middle' : co > 0 ? 'start' : 'end'}>${hb.g.name}</text>`}
                </g>`;
              })}
              <g opacity=${phA} transform=${'translate(' + L.cx + ' ' + L.cy + ') scale(' + (.6 + phA * .4) + ')'}>
                <circle r="44" fill="url(#vxcore)" filter="url(#vxglow)"/>
                <circle r="54" fill="none" stroke="#c8102e" stroke-width="2" stroke-dasharray="4 7"/>
                <text y="8" text-anchor="middle" font-size="24" font-family="Georgia, serif" fill="#06183a" font-weight="700">UBS</text>
              </g>
            </svg>
          </div>

          <div class="vx-cap" aria-live="polite">
            ${cap.map(function (c, i) { return h`<div key=${i} class=${'vx-capitem' + (i === capIx && !explore ? ' on' : '')}>
              <span class="step">${(i + 1) + ' / 4 · ' + c.step}</span><h3>${c.title}</h3><p>${c.text}</p></div>`; })}
          </div>

          <div class="vx-rail" aria-hidden="true">${[0, 1, 2, 3].map(function (i) {
            var f = clamp((p - i * .22) / .22, 0, 1); return h`<i key=${i} style=${{ '--f': f }}><b></b></i>`; })}</div>

          <div class=${'vx-chain' + (idle && chainNodes ? ' on' : '')} aria-live="polite">
            <span class="step">A chain through UBS</span><h4>${C0.title}</h4>
            <ol>${C0.steps.map(function (s, i) { return h`<li key=${i} class=${i < chain.lit ? 'lit' : ''}><code>${s[0]}</code>: ${s[1]}</li>`; })}</ol>
          </div>

          <div class=${'vx-card' + (hover ? ' on' : '')} style=${cardPos} role="tooltip">
            ${hover && hover.s ? h`<small><i style=${{ background: hover.hub.g.c2 }}></i>${hover.hub.g.name}</small><b>${hover.s.name}</b><span>${hover.s.desc}</span><em>Click to open the service</em>`
              : hover ? h`<small><i style=${{ background: hover.g.c2 }}></i>${hover.g.svcs.length} services</small><b>${hover.g.icon} ${hover.g.name}</b><span>${hover.g.blurb}</span><em>Click to light up this family</em>` : null}
          </div>

          <div class=${'vx-dock' + (explore ? ' on' : '')}>
            <label class="vx-search">
              <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="11" cy="11" r="7"/><path d="M20 20l-4-4"/></svg>
              <input type="search" value=${query} placeholder="Connect to... try email, Excel, video, database, AI" aria-label="Search the services on the map"
                onInput=${function (e) { setQuery(e.target.value); }} />
              <span class="n">${match ? match.__n + ' found' : total + ' services'}</span>
            </label>
            <div class="vx-chips">${groups.map(function (g) {
              return h`<button key=${g.id} type="button" class=${'vx-chip' + (focusG === g.id ? ' on' : '')} onClick=${function () { setFocusG(focusG === g.id ? -1 : g.id); }}>
                <i style=${{ background: g.c2 }}></i>${g.name}</button>`; })}</div>
          </div>

          <div class="vx-hint" style=${{ opacity: p < .06 && !REDUCED ? 1 : 0 }} aria-hidden="true">Scroll to open the machine<i></i></div>
        </div>
      </div>`;
  }

  function hexa(hex, a) {
    var m = hex.replace('#', ''); if (m.length === 3) m = m.replace(/./g, '$&$&');
    var n = parseInt(m, 16); return 'rgba(' + (n >> 16 & 255) + ',' + (n >> 8 & 255) + ',' + (n & 255) + ',' + clamp(a, 0, 1).toFixed(3) + ')';
  }

  /* ---------- the stats that close the vista ---------- */
  function Close(props) {
    var ref = useRef(null), st = useState(false), seen = st[0], set = st[1];
    useEffect(function () { var io = new IntersectionObserver(function (es) { if (es[0].isIntersecting) { set(true); io.disconnect(); } }, { threshold: .25 });
      if (ref.current) io.observe(ref.current); return function () { io.disconnect(); }; }, []);
    var items = [[props.total, 'services, each bound by name'], [props.groups, 'families: Office, data, web, AI, screens, voice, video and more'],
                 ['4', 'platforms: Windows, Linux, Mac and Android'], ['1', 'interface: every service, and every one you add, binds the same way']];
    return h`<div class="vx-close" ref=${ref}>${items.map(function (it, i) {
      return h`<div key=${i} class=${'vx-stat' + (seen ? ' in' : '')} style=${{ transitionDelay: (i * 120) + 'ms' }}><b>${it[0]}</b><span>${it[1]}</span></div>`; })}</div>`;
  }

  function App() {
    var groups = useMemo(readData, []);
    var stated = parseInt(((document.getElementById('cnt') || {}).textContent || '').replace(/\D/g, ''), 10);   // the guide's own count
    var total = stated || groups.reduce(function (n, g) { return n + g.svcs.length; }, 0);
    return h`<div>
      <div class="vx-open">
        <span class="vx-eyebrow">The universal connection machine</span>
        <h2 class="vx-title">Everything plugs in.<br/><em>Anything connects to anything.</em></h2>
        <p class="vx-sub">UBS is not one more program. It is the machine between programs. Scroll down and watch it open up: the core, the platforms, the families, then every one of the ${total} services, all bound the same way.</p>
        <${Typer} />
      </div>
      <${Vista} groups=${groups} stated=${total} />
      <${Close} total=${total} groups=${groups.length} />
      <p class="vx-skip">Prefer a list? <a href="#services">Every service, grouped, with search &darr;</a></p>
    </div>`;
  }

  var root = document.getElementById('vista-root');
  if (root) ReactDOM.createRoot(root).render(h`<${App} />`);
})();
