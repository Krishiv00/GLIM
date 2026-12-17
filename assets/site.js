(function () {
  "use strict";

  var $ = function (id) { return document.getElementById(id); };
  var root = document.documentElement.getAttribute("data-root") || "";
  var sidebar = $("sidebar"), tocEl = $("toc");

  document.querySelectorAll("#doc pre code").forEach(function (code) {
    try { hljs.highlightElement(code); } catch (e) { }
  });

  document.querySelectorAll("#doc pre").forEach(function (pre) {
    var code = pre.querySelector("code");
    if (!code) return;
    var btn = document.createElement("button");
    btn.className = "copy-btn"; btn.type = "button"; btn.textContent = "Copy";
    pre.appendChild(btn);
    btn.addEventListener("click", function () {
      var text = code.textContent;
      var done = function () { btn.textContent = "Copied"; setTimeout(function () { btn.textContent = "Copy"; }, 1400); };
      if (navigator.clipboard && navigator.clipboard.writeText) navigator.clipboard.writeText(text).then(done, fallback);
      else fallback();
      function fallback() {
        var ta = document.createElement("textarea");
        ta.value = text; document.body.appendChild(ta); ta.select();
        try { document.execCommand("copy"); done(); } catch (e) { }
        ta.remove();
      }
    });
  });

  var cur = sidebar && sidebar.querySelector("a.current");
  if (cur) {
    var r = cur.getBoundingClientRect(), s = sidebar.getBoundingClientRect();
    if (r.top < s.top || r.bottom > s.bottom) sidebar.scrollTop += r.top - s.top - s.height / 3;
  }

  function closeMenu() { document.body.classList.remove("menu-open"); $("scrim").hidden = true; }
  $("menu-btn").addEventListener("click", function () {
    var open = document.body.classList.toggle("menu-open");
    $("scrim").hidden = !open;
  });
  $("scrim").addEventListener("click", closeMenu);
  window.addEventListener("hashchange", closeMenu);

  $("theme-btn").addEventListener("click", function () {
    var el = document.documentElement;
    var current = el.getAttribute("data-theme") ||
      (window.matchMedia && matchMedia("(prefers-color-scheme: dark)").matches ? "dark" : "light");
    var next = current === "dark" ? "light" : "dark";
    el.setAttribute("data-theme", next);
    try { localStorage.setItem("glim-theme", next); } catch (e) { }
  });

  if (tocEl && "IntersectionObserver" in window) {
    var heads = document.querySelectorAll("#doc h2, #doc h3");
    if (heads.length) {
      var observer = new IntersectionObserver(function (entries) {
        entries.forEach(function (e) {
          if (!e.isIntersecting) return;
          tocEl.querySelectorAll("a").forEach(function (a) { a.classList.toggle("current", a.getAttribute("data-id") === e.target.id); });
        });
      }, { rootMargin: "-70px 0px -70% 0px" });
      heads.forEach(function (h) { observer.observe(h); });
    }
  }

  var searchInput = $("search"), results = $("search-results"), index = null, loading = null;

  function loadIndex() {
    if (index) return Promise.resolve(index);
    if (!loading) {
      loading = fetch(root + "search.json").then(function (r) {
        if (!r.ok) throw new Error("HTTP " + r.status);
        return r.json();
      }).then(function (d) { index = d; return d; }).catch(function () { loading = null; return []; });
    }
    return loading;
  }

  function escapeHtml(s) { return s.replace(/[&<>]/g, function (c) { return { "&": "&amp;", "<": "&lt;", ">": "&gt;" }[c]; }); }

  function runSearch() {
    var q = searchInput.value.trim().toLowerCase();
    if (q.length < 2) { results.hidden = true; return; }
    var words = q.split(/\s+/);
    loadIndex().then(function (idx) {
      var scored = [];
      idx.forEach(function (s) {
        var h = s.h.toLowerCase(), t = s.x.toLowerCase(), pt = s.t.toLowerCase(), score = 0, ok = true;
        words.forEach(function (w) {
          var inH = h.indexOf(w) !== -1, inT = t.indexOf(w) !== -1, inP = pt.indexOf(w) !== -1;
          if (!inH && !inT && !inP) ok = false;
          score += (inH ? 6 : 0) + (inP ? 3 : 0) + (inT ? 1 : 0);
        });
        if (ok) scored.push({ s: s, score: score });
      });
      scored.sort(function (a, b) { return b.score - a.score; });
      var html = "";
      scored.slice(0, 8).forEach(function (r) {
        var s = r.s, pos = s.x.toLowerCase().indexOf(words[0]);
        var snippet = s.x.slice(Math.max(0, pos - 40), Math.max(0, pos - 40) + 110);
        html += '<a href="' + ((root + s.u) || "./") + '"><b>' + escapeHtml(s.t) + (s.i ? " / " + escapeHtml(s.h) : "") +
          "</b><small>" + escapeHtml(snippet) + "</small></a>";
      });
      results.innerHTML = html || '<div class="empty">No matches.</div>';
      results.hidden = false;
    });
  }

  searchInput.addEventListener("input", runSearch);
  searchInput.addEventListener("focus", function () { loadIndex(); runSearch(); });
  searchInput.addEventListener("keydown", function (e) {
    if (e.key === "Escape") { results.hidden = true; searchInput.blur(); }
    if (e.key === "Enter") { var a = results.querySelector("a"); if (a) { location.href = a.href; } }
  });
  document.addEventListener("click", function (e) { if (!e.target.closest(".search")) results.hidden = true; });
  document.addEventListener("keydown", function (e) {
    if (e.key === "/" && !/^(INPUT|TEXTAREA)$/.test(document.activeElement.tagName)) { e.preventDefault(); searchInput.focus(); }
  });
})();
