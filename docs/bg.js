/* ~*~ Animated backgrounds for the 90s homepages ~*~
   A little "Background:" picker sits in the bottom-left corner. The choice is remembered in this
   browser, separately for each site. Defaults: FRAMELOG the Windows 95 "Starfield" warp, the two
   NUKED SB-EMU sites the green falling 0s and 1s. Visitors who asked their computer for less motion get
   the plain stars unless they pick something else. Same file in NUKED-SBEMU, NUKED-SBEMU-AWE and
   framelog: docs/bg.js, with the tiles docs/90s/bg-glitter.gif and docs/90s/bg-eq.gif. */
(function () {
  var OPTS = [
    ['warp', 'Starfield warp (Win95)'],
    ['bin', 'Falling 0s and 1s (cyan)'],
    ['bing', 'Falling 0s and 1s (green)'],
    ['film', 'Falling Matrix letters'],
    ['dos', 'Falling DOS hex'],
    ['twinkle', 'Twinkling stars'],
    ['glitter', 'Glitter stars'],
    ['eq', 'Equalizer'],
    ['static', 'Plain stars (still)']
  ];
  // Each site starts on its own background and remembers its own choice.
  var SITE = (location.pathname.split('/')[1] || '').toLowerCase();
  var DEFAULTS = { 'nuked-sbemu': 'bing', 'nuked-sbemu-awe': 'bing', 'framelog': 'warp' };
  var DEFAULT = DEFAULTS[SITE] || 'warp', KEY = 'bg90s:' + SITE;
  var reduce = window.matchMedia && matchMedia('(prefers-reduced-motion: reduce)').matches;
  var base = (document.currentScript && document.currentScript.src || '').replace(/bg\.js(\?.*)?$/, '');

  function load() { try { return localStorage.getItem(KEY); } catch (e) { return null; } }
  function save(k) { try { localStorage.setItem(KEY, k); } catch (e) {} }

  var css = document.createElement('style');
  css.textContent =
    '#bg90s{position:fixed;inset:0;z-index:-1;pointer-events:none;background:#000}' +
    '#bg90s canvas{position:absolute;inset:0;width:100%;height:100%}' +
    '#bg90s.bg-glitter{background:#000018 url(' + base + '90s/bg-glitter.gif) repeat}' +
    '#bg90s.bg-eq{background:#00000a url(' + base + '90s/bg-eq.gif) repeat}' +
    '#bg90s.bg-static{display:none}' +
    '#bg90s.bg-twinkle{background-color:#000018;background-image:radial-gradient(1px 1px at 20px 30px,#fff 50%,transparent 51%),radial-gradient(1px 1px at 120px 80px,#ffd 50%,transparent 51%),radial-gradient(1px 1px at 170px 170px,#aaf 50%,transparent 51%),radial-gradient(2px 2px at 60px 140px,#fff 50%,transparent 51%),radial-gradient(2px 2px at 190px 60px,#ffa 50%,transparent 51%),radial-gradient(2px 2px at 40px 90px,#fff 50%,transparent 51%);background-size:200px 200px,200px 200px,200px 200px,300px 300px,300px 300px,300px 300px;animation:bg90drift 60s linear infinite}' +
    '#bg90s.bg-twinkle::before{content:"";position:absolute;inset:0;background-image:radial-gradient(2px 2px at 50px 50px,#fff 50%,transparent 51%),radial-gradient(2px 2px at 150px 120px,#ffe 50%,transparent 51%),radial-gradient(3px 3px at 230px 200px,#cff 50%,transparent 51%);background-size:260px 260px;animation:bg90twinkle 2.4s ease-in-out infinite alternate}' +
    '@keyframes bg90drift{to{background-position:-200px 0,-200px 0,-200px 0,-600px 0,-600px 0,-600px 0}}' +
    '@keyframes bg90twinkle{from{opacity:.15}to{opacity:1}}' +
    '#bgpick{position:fixed;left:8px;bottom:8px;z-index:50;background:#c0c0c0;color:#000;border:3px outset #fff;' +
    'font:bold 12px Verdana,Tahoma,sans-serif;padding:3px 6px;display:flex;gap:6px;align-items:center}' +
    '#bgpick select{font:12px Verdana,Tahoma,sans-serif;min-height:28px;background:#fff;color:#000;border:2px inset #808080}' +
    '#bgpick select:focus-visible{outline:3px solid #ff0}' +
    '@media print{#bgpick,#bg90s{display:none}}';
  document.head.appendChild(css);

  var layer = document.createElement('div');
  layer.id = 'bg90s';
  layer.setAttribute('aria-hidden', 'true');
  var cv = document.createElement('canvas');
  layer.appendChild(cv);
  var ctx = cv.getContext('2d');
  var W = 0, H = 0, D = 1;
  function size() {
    D = Math.min(window.devicePixelRatio || 1, 2);
    W = cv.width = Math.max(1, innerWidth * D | 0);
    H = cv.height = Math.max(1, innerHeight * D | 0);
    if (engine && engine.reset) engine.reset();
  }

  // ---- Windows 95 "Starfield" warp
  function Warp() {
    var S = [];
    for (var i = 0; i < 320; i++) S.push({ x: Math.random() * 2 - 1, y: Math.random() * 2 - 1, z: Math.random() });
    this.reset = function () { ctx.fillStyle = '#000'; ctx.fillRect(0, 0, W, H); };
    this.step = function (dt) {
      ctx.fillStyle = 'rgba(0,0,0,0.35)'; ctx.fillRect(0, 0, W, H);
      var cx = W / 2, cy = H / 2, f = Math.max(W, H) * 0.25;
      for (var i = 0; i < S.length; i++) {
        var s = S[i], pz = s.z;
        s.z -= dt * 0.00025;
        if (s.z <= 0.02) { s.x = Math.random() * 2 - 1; s.y = Math.random() * 2 - 1; s.z = 1; continue; }
        var x = cx + s.x / s.z * f, y = cy + s.y / s.z * f, px = cx + s.x / pz * f, py = cy + s.y / pz * f;
        if (x < 0 || x > W || y < 0 || y > H) { s.z = 1; continue; }
        var b = Math.min(1, (1 - s.z) * 1.4);
        ctx.strokeStyle = 'rgba(255,255,255,' + b + ')'; ctx.lineWidth = Math.max(1, (1 - s.z) * 3 * D);
        ctx.beginPath(); ctx.moveTo(px, py); ctx.lineTo(x, y); ctx.stroke();
      }
    };
  }

  // ---- Falling text
  var SETS = {
    bin: { ch: '01', head: '#e0ffff', body: '0,220,255' },
    bing: { ch: '01', head: '#e8ffe8', body: '0,255,70' },
    film: { ch: 'ｱｲｳｴｵｶｷｸｹｺｻｼｽｾｿﾀﾁﾂﾃﾄﾅﾆﾇﾈﾉﾊﾋﾌﾍﾎﾏﾐﾑﾒﾓﾔﾕﾖﾗﾘﾙﾚﾛﾜﾝ0123456789', head: '#e8ffe8', body: '0,255,70' },
    dos: { ch: '0123456789ABCDEF░▒▓│┤╡╢╖╕╣║╗╝╜╛┐└┴┬├─┼╞╟╚╔╩╦╠═╬■', head: '#fff2c0', body: '255,176,0' }
  };
  function Rain(set) {
    var cols = [], fs = 16, acc = 0;
    this.reset = function () {
      fs = 16 * D;
      var n = Math.ceil(W / fs);
      for (var i = 0; i < n; i++) if (cols[i] === undefined) cols[i] = Math.random() * -H / fs;
      cols.length = n;
      ctx.fillStyle = '#000'; ctx.fillRect(0, 0, W, H);
    };
    this.reset();
    this.step = function (dt) {
      acc += dt; if (acc < 55) return; acc = 0;
      ctx.fillStyle = 'rgba(0,0,0,0.09)'; ctx.fillRect(0, 0, W, H);
      ctx.font = fs + 'px "MS Gothic","Courier New",monospace'; ctx.textBaseline = 'top';
      for (var i = 0; i < cols.length; i++) {
        var y = cols[i] * fs;
        ctx.fillStyle = 'rgba(' + set.body + ',0.85)';
        ctx.fillText(set.ch[Math.random() * set.ch.length | 0], i * fs, y - fs);
        ctx.fillStyle = set.head;
        ctx.fillText(set.ch[Math.random() * set.ch.length | 0], i * fs, y);
        cols[i] += 1;
        if (y > H && Math.random() > 0.975) cols[i] = Math.random() * -20;
      }
    };
  }

  var engine = null, last = 0, running = false;
  function loop(t) {
    if (!engine) { running = false; return; }
    var dt = Math.min(50, t - (last || t)); last = t;
    engine.step(dt);
    if (reduce) { running = false; return; }  // one still frame for less-motion visitors
    requestAnimationFrame(loop);
  }

  function apply(k) {
    if (!OPTS.some(function (o) { return o[0] === k; })) k = DEFAULT;
    layer.className = 'bg-' + k;
    cv.hidden = !(k === 'warp' || SETS[k]);
    engine = k === 'warp' ? new Warp() : (SETS[k] ? new Rain(SETS[k]) : null);
    if (engine) {
      size();
      if (reduce) { for (var i = 0; i < 60; i++) engine.step(60); }
      else if (!running) { running = true; last = 0; requestAnimationFrame(loop); }
    }
    if (sel) sel.value = k;
  }

  var sel = null;
  function start() {
    document.body.insertBefore(layer, document.body.firstChild);
    var box = document.createElement('div');
    box.id = 'bgpick';
    var lab = document.createElement('label');
    lab.htmlFor = 'bgsel'; lab.textContent = 'Background:';
    sel = document.createElement('select');
    sel.id = 'bgsel';
    OPTS.forEach(function (o) {
      var op = document.createElement('option'); op.value = o[0]; op.textContent = o[1]; sel.appendChild(op);
    });
    sel.addEventListener('change', function () { save(sel.value); apply(sel.value); });
    box.appendChild(lab); box.appendChild(sel);
    document.body.appendChild(box);
    window.addEventListener('resize', size);
    apply(load() || (reduce ? 'static' : DEFAULT));
  }
  if (document.body) start(); else document.addEventListener('DOMContentLoaded', start);
})();
