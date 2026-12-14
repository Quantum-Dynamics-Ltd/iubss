/* directory.js - the service families below the vista. The families are listed on the left; clicking one shows
   its services on the right. Searching shows the matching services of every family at once, with each family's
   matches counted on the left. Without JavaScript every family is shown. (c) Quantum Dynamics Ltd 2026 */
(function () {
  'use strict';
  var q = document.getElementById('q'), cnt = document.getElementById('cnt');
  var fams = Array.prototype.slice.call(document.querySelectorAll('section.fam'));
  var links = Array.prototype.slice.call(document.querySelectorAll('.fam-bar a'));
  var none = document.querySelector('.dir-none'), stage = document.querySelector('.fam-stage');
  if (!q || !fams.length || !stage) return;
  document.documentElement.classList.add('dir-js');
  var total = cnt ? cnt.textContent : '';
  var counts = links.map(function (a) { var b = a.querySelector('b'); return b ? b.textContent : ''; });
  var current = fams[0].id;

  function show(id, scroll) {
    if (!document.getElementById(id)) id = fams[0].id;
    current = id;
    if (q.value.trim()) { q.value = ''; filter(); }
    fams.forEach(function (f) { var on = f.id === id; f.classList.toggle('shown', on); if (on) reveal(f); });
    links.forEach(function (a) { var on = a.getAttribute('data-fam') === id; a.classList.toggle('on', on); a.setAttribute('aria-current', on ? 'true' : 'false'); });
    if (scroll) {
      var top = stage.getBoundingClientRect().top + window.scrollY - 70;
      if (window.scrollY > top) window.scrollTo({ top: top, behavior: 'smooth' });
    }
  }

  /* cards rise in, one after another, each time a family is shown */
  function reveal(f) {
    f.classList.remove('in');
    f.querySelectorAll('a.svc').forEach(function (a, i) { a.style.transitionDelay = Math.min(i, 10) * 40 + 'ms'; });
    requestAnimationFrame(function () { requestAnimationFrame(function () { f.classList.add('in'); }); });
  }

  /* search: every family's matching cards at once; the left counts what each family matched */
  function filter() {
    var t = q.value.toLowerCase().trim(), n = 0;
    stage.classList.toggle('searching', !!t);
    fams.forEach(function (f, i) {
      var any = 0;
      f.querySelectorAll('a.svc').forEach(function (a) {
        var ok = !t || (a.getAttribute('data-s') || '').indexOf(t) >= 0;
        a.hidden = !ok; if (ok) { any++; n++; }
      });
      f.classList.toggle('hit', !!t && any > 0);
      if (t && any) reveal(f);
      var b = links[i] && links[i].querySelector('b');
      if (b) b.textContent = t ? any : counts[i];
      if (links[i]) links[i].classList.toggle('off', !!t && !any);
    });
    if (cnt) cnt.textContent = t ? n + ' found' : total;
    if (none) none.hidden = !t || n > 0;
  }
  q.addEventListener('input', filter);

  links.forEach(function (a) {
    a.addEventListener('click', function (e) {
      e.preventDefault();
      show(a.getAttribute('data-fam'), true);
      if (history.replaceState) history.replaceState(null, '', '#' + a.getAttribute('data-fam'));
    });
  });

  /* a link to a family (#fam-...) opens that family */
  var h = (location.hash || '').slice(1);
  show(h.indexOf('fam-') === 0 ? h : current, false);
  window.addEventListener('hashchange', function () { var k = location.hash.slice(1); if (k.indexOf('fam-') === 0) show(k, true); });
})();
