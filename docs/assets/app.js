(function () {
  "use strict";

  var cfg = window.GLIM_DOCS;
  var pages = [];
  cfg.sections.forEach(function (s) { s.pages.forEach(function (p) { pages.push({ slug: p[0], title: p[1], section: s.title }); }); });
  var bySlug = {};
  pages.forEach(function (p, i) { p.index = i; bySlug[p.slug] = p; });

  var $ = function (id) { return document.getElementById(id); };
  var docEl = $("doc"), sidebar = $("sidebar"), tocEl = $("toc"), pager = $("pager");
  var cache = {};   // slug -> markdown text
  var tocObserver = null;

  // ---------- sidebar ----------
  function buildSidebar() {
    var html = "";
    cfg.sections.forEach(function (s) {
      html += "<h4>" + s.title + "</h4>";
      s.pages.forEach(function (p) { html += '<a href="#/' + p[0] + '" data-slug="' + p[0] + '">' + p[1] + "</a>"; });
    });
    sidebar.innerHTML = html;
  }

  // ---------- helpers ----------
  function slugify(text) {
    return text.toLowerCase().replace(/[^\w\s-]/g, "").trim().replace(/\s+/g, "-");
  }

  function fetchPage(slug) {
    if (cache[slug] !== undefined) return Promise.resolve(cache[slug]);
    return fetch("pages/" + slug + ".md").then(function (r) {
      if (!r.ok) throw new Error("HTTP " + r.status);
      return r.text();
    }).then(function (t) { cache[slug] = t; return t; });
  }

  function parseRoute() {
    var parts = location.hash.replace(/^#\/?/, "").split("/");
    return { slug: parts[0] || "introduction", anchor: parts[1] || "" };
  }

  // ---------- rendering ----------
  function render(slug, anchor) {
    var page = bySlug[slug];
    if (!page) {
      docEl.innerHTML = "<h1>Page not found</h1><p>There is no page called <code>" + slug.replace(/[<>&]/g, "") + '</code>. Pick one from the sidebar or go to the <a href="#/introduction">introduction</a>.</p>';
      tocEl.innerHTML = ""; pager.innerHTML = "";
      return;
    }

    fetchPage(slug).then(function (md) {
      docEl.innerHTML = marked.parse(md, { gfm: true });
      postProcess(slug);
      document.title = page.title + " - GLIM Docs";
      markCurrent(slug);
      buildPager(page);
      buildToc();
      if (anchor) {
        var target = document.getElementById(anchor);
        if (target) target.scrollIntoView();
      } else {
        window.scrollTo(0, 0);
      }
    }).catch(function (err) {
      docEl.innerHTML = "<h1>Could not load this page</h1><p>" + err.message + "</p>" +
        "<p>If you opened <code>index.html</code> directly from disk, browsers block loading the Markdown files. " +
        "Serve the folder instead, for example <code>python -m http.server</code> inside <code>docs/</code>, " +
        "then open <code>http://localhost:8000</code>.</p>";
      tocEl.innerHTML = ""; pager.innerHTML = "";
    });
  }

  function postProcess(slug) {
    // headings: ids and anchor links
    var used = {};
    docEl.querySelectorAll("h1, h2, h3, h4").forEach(function (h) {
      var id = slugify(h.textContent) || "section";
      if (used[id]) { used[id]++; id += "-" + used[id]; } else { used[id] = 1; }
      h.id = id;
      if (h.tagName !== "H1") {
        var a = document.createElement("a");
        a.className = "anchor"; a.href = "#/" + slug + "/" + id; a.textContent = "#";
        a.setAttribute("aria-label", "Link to this section");
        h.appendChild(a);
      }
    });

    // links between pages: foo.md#bar -> #/foo/bar
    docEl.querySelectorAll("a[href]").forEach(function (a) {
      var href = a.getAttribute("href");
      var m = href.match(/^(?:\.\/)?([\w-]+)\.md(?:#([\w-]+))?$/);
      if (m) a.setAttribute("href", "#/" + m[1] + (m[2] ? "/" + m[2] : ""));
      else if (/^https?:/.test(href)) { a.target = "_blank"; a.rel = "noopener"; }
      else if (href.charAt(0) === "#" && href.charAt(1) !== "/") a.setAttribute("href", "#/" + slug + "/" + href.slice(1));
    });

    // callouts from GitHub-style alerts:  > [!NOTE]
    docEl.querySelectorAll("blockquote").forEach(function (bq) {
      var p = bq.querySelector("p");
      var m = p && p.innerHTML.match(/^\s*\[!(NOTE|TIP|WARNING|IMPORTANT|CAUTION)\]\s*(?:<br\s*\/?>)?\s*/i);
      if (!m) return;
      var kind = m[1].toLowerCase();
      p.innerHTML = p.innerHTML.slice(m[0].length);
      if (!p.innerHTML.trim()) p.remove();
      var box = document.createElement("div");
      box.className = "callout " + kind;
      var title = document.createElement("p");
      title.className = "callout-title";
      title.textContent = kind.charAt(0).toUpperCase() + kind.slice(1);
      box.appendChild(title);
      while (bq.firstChild) box.appendChild(bq.firstChild);
      bq.replaceWith(box);
    });

    // tables scroll inside their own box
    docEl.querySelectorAll("table").forEach(function (t) {
      var w = document.createElement("div"); w.className = "table-wrap";
      t.replaceWith(w); w.appendChild(t);
    });

    // code blocks: highlight + copy button
    docEl.querySelectorAll("pre").forEach(function (pre) {
      var code = pre.querySelector("code");
      if (!code) return;
      if (/language-(text|txt|plain)/.test(code.className)) code.className = "language-plaintext";
      try { hljs.highlightElement(code); } catch (e) { }
      var btn = document.createElement("button");
      btn.className = "copy-btn"; btn.type = "button"; btn.textContent = "Copy";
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
      pre.appendChild(btn);
    });
  }

  function markCurrent(slug) {
    sidebar.querySelectorAll("a").forEach(function (a) {
      a.classList.toggle("current", a.getAttribute("data-slug") === slug);
      if (a.classList.contains("current")) a.setAttribute("aria-current", "page"); else a.removeAttribute("aria-current");
    });
    var cur = sidebar.querySelector("a.current");
    if (cur && cur.scrollIntoView) cur.scrollIntoView({ block: "nearest" });
  }

  function buildPager(page) {
    var prev = pages[page.index - 1], next = pages[page.index + 1], html = "";
    html += prev ? '<a class="prev" href="#/' + prev.slug + '"><small>Previous</small>' + prev.title + "</a>" : "<span></span>";
    html += next ? '<a class="next" href="#/' + next.slug + '"><small>Next</small>' + next.title + "</a>" : "<span></span>";
    pager.innerHTML = html;
  }

  function buildToc() {
    if (tocObserver) tocObserver.disconnect();
    var heads = docEl.querySelectorAll("h2, h3");
    if (heads.length < 2) { tocEl.innerHTML = ""; return; }
    var slug = parseRoute().slug, html = "<b>On this page</b>";
    heads.forEach(function (h) {
      var text = h.textContent.replace(/#$/, "");
      html += '<a class="' + (h.tagName === "H3" ? "sub" : "") + '" href="#/' + slug + "/" + h.id + '" data-id="' + h.id + '">' + text + "</a>";
    });
    tocEl.innerHTML = html;

    if (!("IntersectionObserver" in window)) return;
    tocObserver = new IntersectionObserver(function (entries) {
      entries.forEach(function (e) {
        if (!e.isIntersecting) return;
        tocEl.querySelectorAll("a").forEach(function (a) { a.classList.toggle("current", a.getAttribute("data-id") === e.target.id); });
      });
    }, { rootMargin: "-70px 0px -70% 0px" });
    heads.forEach(function (h) { tocObserver.observe(h); });
  }

  // ---------- routing ----------
  var lastSlug = null;
  function route() {
    var r = parseRoute();
    closeMenu();
    if (r.slug === lastSlug && docEl.children.length) {
      // same page, only the anchor changed
      var t = r.anchor && document.getElementById(r.anchor);
      if (t) t.scrollIntoView();
      return;
    }
    lastSlug = r.slug;
    render(r.slug, r.anchor);
  }

  // ---------- mobile menu ----------
  function closeMenu() { document.body.classList.remove("menu-open"); $("scrim").hidden = true; }
  $("menu-btn").addEventListener("click", function () {
    var open = document.body.classList.toggle("menu-open");
    $("scrim").hidden = !open;
  });
  $("scrim").addEventListener("click", closeMenu);

  // ---------- theme ----------
  $("theme-btn").addEventListener("click", function () {
    var root = document.documentElement;
    var current = root.getAttribute("data-theme") ||
      (window.matchMedia && matchMedia("(prefers-color-scheme: dark)").matches ? "dark" : "light");
    var next = current === "dark" ? "light" : "dark";
    root.setAttribute("data-theme", next);
    try { localStorage.setItem("glim-theme", next); } catch (e) { }
  });

  $("repo-link").href = cfg.repo;

  // ---------- search ----------
  var searchInput = $("search"), results = $("search-results"), index = null, indexing = null;

  function buildIndex() {
    if (index) return Promise.resolve(index);
    if (indexing) return indexing;
    indexing = Promise.all(pages.map(function (p) {
      return fetchPage(p.slug).catch(function () { return ""; }).then(function (md) {
        var sections = [], cur = { heading: p.title, id: "", text: "" };
        md.split("\n").forEach(function (line) {
          var h = line.match(/^(#{2,3})\s+(.*)$/);
          if (h) { sections.push(cur); cur = { heading: h[2].replace(/[`*]/g, ""), id: slugify(h[2].replace(/[`*]/g, "")), text: "" }; }
          else cur.text += " " + line.replace(/[`*_>|#]/g, " ");
        });
        sections.push(cur);
        return sections.map(function (s) { return { page: p, heading: s.heading, id: s.id, text: s.text.replace(/\s+/g, " ").trim() }; });
      });
    })).then(function (all) { index = [].concat.apply([], all); return index; });
    return indexing;
  }

  function escapeHtml(s) { return s.replace(/[&<>]/g, function (c) { return { "&": "&amp;", "<": "&lt;", ">": "&gt;" }[c]; }); }

  function runSearch() {
    var q = searchInput.value.trim().toLowerCase();
    if (q.length < 2) { results.hidden = true; return; }
    var words = q.split(/\s+/);
    buildIndex().then(function (idx) {
      var scored = [];
      idx.forEach(function (s) {
        var h = s.heading.toLowerCase(), t = s.text.toLowerCase(), score = 0, ok = true;
        words.forEach(function (w) {
          var inH = h.indexOf(w) !== -1, inT = t.indexOf(w) !== -1, inP = s.page.title.toLowerCase().indexOf(w) !== -1;
          if (!inH && !inT && !inP) ok = false;
          score += (inH ? 6 : 0) + (inP ? 3 : 0) + (inT ? 1 : 0);
        });
        if (ok) scored.push({ s: s, score: score });
      });
      scored.sort(function (a, b) { return b.score - a.score; });
      var html = "";
      scored.slice(0, 8).forEach(function (r) {
        var s = r.s, pos = s.text.toLowerCase().indexOf(words[0]);
        var start = Math.max(0, pos - 40);
        var snippet = s.text.slice(start, start + 110);
        var href = "#/" + s.page.slug + (s.id ? "/" + s.id : "");
        html += '<a href="' + href + '"><b>' + escapeHtml(s.page.title) + (s.id ? " / " + escapeHtml(s.heading) : "") +
          "</b><small>" + escapeHtml(snippet) + "</small></a>";
      });
      results.innerHTML = html || '<div class="empty">No matches.</div>';
      results.hidden = false;
    });
  }

  searchInput.addEventListener("input", runSearch);
  searchInput.addEventListener("focus", function () { buildIndex(); runSearch(); });
  searchInput.addEventListener("keydown", function (e) {
    if (e.key === "Escape") { results.hidden = true; searchInput.blur(); }
    if (e.key === "Enter") { var a = results.querySelector("a"); if (a) { location.hash = a.getAttribute("href"); results.hidden = true; searchInput.blur(); } }
  });
  results.addEventListener("click", function () { results.hidden = true; });
  document.addEventListener("click", function (e) { if (!e.target.closest(".search")) results.hidden = true; });
  document.addEventListener("keydown", function (e) {
    if (e.key === "/" && !/^(INPUT|TEXTAREA)$/.test(document.activeElement.tagName)) { e.preventDefault(); searchInput.focus(); }
  });

  // ---------- start ----------
  buildSidebar();
  window.addEventListener("hashchange", route);
  route();
})();
