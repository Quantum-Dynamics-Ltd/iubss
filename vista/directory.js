/* directory.js - the service families below the vista: live search across every family, the sticky family bar
   that follows the scroll, and the cards revealed as they come into view. (c) Quantum Dynamics Ltd 2026 */
(function () {
  'use strict';
  var q = document.getElementById('q'), cnt = document.getElementById('cnt');
  var fams = Array.prototype.slice.call(document.querySelectorAll('section.fam'));
  var bar = document.querySelectorAll('.fam-bar a'), none = document.querySelector('.dir-none');
  if (!q || !fams.length) return;
  var total = cnt ? cnt.textContent : '';

  /* search: every card matched on its words; a family with none is hidden, and its chip dimmed */
  function filter() {
    var t = q.value.toLowerCase().trim(), n = 0;
    fams.forEach(function (f, i) {
      var any = 0;
      f.querySelectorAll('a.svc').forEach(function (a) {
        var ok = !t || (a.getAttribute('data-s') || '').indexOf(t) >= 0;
        a.hidden = !ok; if (ok) { any++; n++; }
      });
      f.hidden = !any;
      if (bar[i]) bar[i].classList.toggle('off', !any);
    });
    if (cnt) cnt.textContent = t ? n + ' found' : total;
    if (none) none.hidden = n > 0;
  }
  q.addEventListener('input', filter);

  /* the family in view is lit on the bar */
  var io = new IntersectionObserver(function (es) {
    es.forEach(function (e) {
      if (!e.isIntersecting) return;
      var i = fams.indexOf(e.target);
      bar.forEach(function (b, k) { b.classList.toggle('on', k === i); });
      var b = bar[i], row = b && b.parentNode;
      if (row && row.scrollWidth > row.clientWidth) {   // only when the chip is out of sight
        var l = b.offsetLeft - row.offsetLeft, r = l + b.offsetWidth;
        if (l < row.scrollLeft || r > row.scrollLeft + row.clientWidth) row.scrollTo({ left: Math.max(0, l - 24), behavior: 'smooth' });
      }
    });
  }, { rootMargin: '-45% 0px -50% 0px' });
  fams.forEach(function (f) { io.observe(f); });

  /* cards rise in as their family arrives */
  var rv = new IntersectionObserver(function (es) {
    es.forEach(function (e) { if (e.isIntersecting) { e.target.classList.add('in'); rv.unobserve(e.target); } });
  }, { threshold: .12 });
  fams.forEach(function (f) {
    f.querySelectorAll('a.svc').forEach(function (a, i) { a.style.transitionDelay = Math.min(i, 8) * 45 + 'ms'; });
    rv.observe(f);
  });
})();
