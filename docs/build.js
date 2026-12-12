"use strict";

const fs = require("fs");
const path = require("path");
const { marked } = require("marked");
const cheerio = require("cheerio");
const config = require("./site.config.js");

const ROOT = __dirname;
const OUT = path.join(ROOT, "_site");
const SITE = config.siteUrl.replace(/\/*$/, "/");
const REPO = config.repo.replace(/\/*$/, "");

const esc = (s) => String(s).replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;").replace(/"/g, "&quot;");

function slugify(text) {
  return text.toLowerCase().replace(/[^\w\s-]/g, "").trim().replace(/\s+/g, "-");
}

const errors = [];
const fail = (msg) => errors.push(msg);

const pages = [];
const bySlug = {};

config.sections.forEach((section) => {
  section.pages.forEach((entry) => {
    const [slug, label] = Array.isArray(entry) ? entry : [entry, ""];

    if (!/^[\w-]+$/.test(slug)) return fail(`bad slug "${slug}" (use letters, digits, - and _)`);
    if (bySlug[slug]) return fail(`duplicate slug "${slug}" in site.config.js`);

    const page = { slug, label, title: label || slug, section: section.title, index: pages.length };
    pages.push(page);
    bySlug[slug] = page;
  });
});

if (!bySlug[config.home]) fail(`config.home "${config.home}" is not in the page list`);

const mdDir = path.join(ROOT, "pages");
fs.readdirSync(mdDir).filter((f) => f.endsWith(".md")).forEach((f) => {
  const slug = f.slice(0, -3);
  if (!bySlug[slug]) fail(`pages/${f} exists but is not listed in site.config.js`);
});
pages.forEach((p) => {
  if (!fs.existsSync(path.join(mdDir, p.slug + ".md"))) fail(`"${p.slug}" is listed in site.config.js but pages/${p.slug}.md is missing`);
});

if (errors.length) done();

const isHome = (slug) => slug === config.home;
const pathOf = (slug) => (isHome(slug) ? "" : slug + "/");
const prefixOf = (slug) => (isHome(slug) ? "" : "../");
const hrefTo = (prefix, slug, anchor) => (prefix + pathOf(slug) || "./") + (anchor ? "#" + anchor : "");
const absUrl = (slug) => SITE + pathOf(slug);

const MARK = /^\s*\[!(NOTE|TIP|WARNING|IMPORTANT|CAUTION)\]\s*(?:<br\s*\/?>)?\s*/i;

function processPage(page) {
  const md = fs.readFileSync(path.join(mdDir, page.slug + ".md"), "utf8").replace(/\r\n/g, "\n");
  const $ = cheerio.load(marked.parse(md, { gfm: true }), null, false);
  const links = [];

  const top = $.root().children();
  if (!top.length || top.get(0).tagName !== "h1" || !top.get(1) || top.get(1).tagName !== "p") {
    fail(`pages/${page.slug}.md must start with "# Title" followed by an intro paragraph`);
    return;
  }
  page.heading = $(top.get(0)).text().trim();
  if (!page.label) page.title = page.heading;
  page.intro = $(top.get(1)).text().replace(/\s+/g, " ").trim().replace(/:$/, ".");

  const used = {};
  const toc = [];
  const ids = new Set();
  $("h1, h2, h3, h4").each((_, el) => {
    const h = $(el);
    let id = slugify(h.text()) || "section";
    if (used[id]) { used[id]++; id += "-" + used[id]; } else { used[id] = 1; }
    h.attr("id", id);
    ids.add(id);
    if (el.tagName === "h2" || el.tagName === "h3") toc.push({ id, text: h.text().trim(), sub: el.tagName === "h3" });
  });

  const sections = [];
  let cur = { heading: page.title, id: "", text: "" };
  const heads = [];
  let seenSection = false;
  $.root().children().each((_, el) => {
    const node = $(el);
    if (el.tagName === "h2" || el.tagName === "h3") {
      sections.push(cur);
      cur = { heading: node.text().trim(), id: node.attr("id"), text: "" };
      if (el.tagName === "h2") heads.push(cur.heading);
      seenSection = true;
    } else {
      cur.text += " " + node.text().replace(MARK, "");
    }
  });
  sections.push(cur);
  const search = sections.map((s) => ({
    p: page.slug,
    t: page.title,
    h: s.heading,
    i: s.id,
    u: pathOf(page.slug) + (s.id ? "#" + s.id : ""),
    x: s.text.replace(/\s+/g, " ").trim(),
  }));

  $("a[href]").each((_, el) => {
    const a = $(el);
    const href = a.attr("href");
    const m = href.match(/^(?:\.\/)?([\w-]+)\.md(?:#([\w-]+))?$/);
    if (m) {
      links.push({ from: page.slug, to: m[1], anchor: m[2] || "", href });
      if (bySlug[m[1]]) {
        a.attr("href", m[1] === page.slug && m[2] ? "#" + m[2] : hrefTo(prefixOf(page.slug), m[1], m[2]));
      }
    } else if (/^https?:/.test(href)) {
      a.attr("target", "_blank");
      a.attr("rel", "noopener");
    } else if (href.startsWith("#")) {
      links.push({ from: page.slug, to: page.slug, anchor: href.slice(1), href });
    } else if (!/^(mailto|tel):/.test(href)) {
      const repoPath = path.posix.normalize(path.posix.join("docs/pages", href));
      if (repoPath.startsWith("..")) {
        fail(`${page.slug}: link "${href}" points outside the repository`);
      } else {
        a.attr("href", `${REPO}/blob/${config.repoBranch || "main"}/${repoPath}`);
        a.attr("target", "_blank");
        a.attr("rel", "noopener");
      }
    }
  });

  $("blockquote").each((_, el) => {
    const bq = $(el);
    const p = bq.find("p").first();
    if (!p.length) return;
    const inner = p.html() || "";
    const m = inner.match(MARK);
    if (!m) return;
    const kind = m[1].toLowerCase();
    p.html(inner.slice(m[0].length));
    if (!(p.html() || "").trim()) p.remove();
    const box = $(`<div class="callout ${kind}"></div>`);
    box.append(`<p class="callout-title">${kind.charAt(0).toUpperCase() + kind.slice(1)}</p>`);
    box.append(bq.contents());
    bq.replaceWith(box);
  });

  $("table").each((_, el) => { $(el).wrap('<div class="table-wrap"></div>'); });

  $("pre code").each((_, el) => {
    const code = $(el);
    if (/language-(text|txt|plain)/.test(code.attr("class") || "")) code.attr("class", "language-plaintext");
  });

  $("h2, h3, h4").each((_, el) => {
    const h = $(el);
    h.append(`<a class="anchor" href="#${h.attr("id")}" aria-label="Link to this section">#</a>`);
  });

  page.html = $.html();
  page.toc = toc;
  page.ids = ids;
  page.links = links;
  page.search = search;
  page.heads = heads;
}

pages.forEach(processPage);
if (errors.length) done();

pages.forEach((p) => {
  p.links.forEach((l) => {
    const target = bySlug[l.to];
    if (!target) return fail(`${l.from}: link "${l.href}" points to a page that is not in site.config.js`);
    if (l.anchor && !target.ids.has(l.anchor)) fail(`${l.from}: link "${l.href}" points to a heading that does not exist`);
  });
});

if (errors.length) done();

function sidebarHtml(prefix, currentSlug) {
  let html = "";
  config.sections.forEach((s) => {
    html += `<h4>${esc(s.title)}</h4>`;
    s.pages.forEach((entry) => {
      const slug = Array.isArray(entry) ? entry[0] : entry;
      const cur = slug === currentSlug;
      html += `<a href="${hrefTo(prefix, slug)}" data-slug="${slug}"${cur ? ' class="current" aria-current="page"' : ""}>${esc(bySlug[slug].title)}</a>`;
    });
  });
  return html;
}

function tocHtml(page) {
  if (page.toc.length < 2) return "";
  return "<b>On this page</b>" + page.toc.map((t) =>
    `<a${t.sub ? ' class="sub"' : ""} href="#${t.id}" data-id="${t.id}">${esc(t.text)}</a>`).join("");
}

function pagerHtml(prefix, page) {
  const prev = pages[page.index - 1], next = pages[page.index + 1];
  const left = prev ? `<a class="prev" href="${hrefTo(prefix, prev.slug)}"><small>Previous</small>${esc(prev.title)}</a>` : "<span></span>";
  const right = next ? `<a class="next" href="${hrefTo(prefix, next.slug)}"><small>Next</small>${esc(next.title)}</a>` : "<span></span>";
  return left + right;
}

function pointerHtml() {
  let html = '<div class="llm-index" aria-hidden="true">\n';
  html += "<h2>Documentation index</h2>\n";
  html += "<p>Every page of the GLIM documentation and what it covers. Fetch only the page that matches the problem.</p>\n";
  config.sections.forEach((s) => {
    html += `<h3>${esc(s.title)}</h3>\n<ul>\n`;
    s.pages.forEach((entry) => {
      const p = bySlug[Array.isArray(entry) ? entry[0] : entry];
      let line = `<li><a href="${absUrl(p.slug)}">${esc(p.title)}</a>: ${esc(p.intro)}`;
      if (p.heads.length) line += ` Sections: ${esc(p.heads.join("; "))}.`;
      html += line + "</li>\n";
    });
    html += "</ul>\n";
  });
  return html + "</div>\n";
}

function layout({ prefix, currentSlug, title, description, canonical, article, toc, pager, pointer }) {
  const brandHref = prefix || "./";
  return `<!DOCTYPE html>
<html lang="en" data-root="${esc(prefix)}">

<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>${esc(title)}</title>
  <meta name="description" content="${esc(description)}">
  <link rel="canonical" href="${esc(canonical)}">
  <link rel="stylesheet" href="${prefix}assets/style.css">
  <script>
    try {
      var t = localStorage.getItem('glim-theme');
      if (t) document.documentElement.setAttribute('data-theme', t);
    } catch (e) { }
  </script>
</head>

<body>
  <header class="topbar">
    <button id="menu-btn" class="icon-btn menu-btn" aria-label="Open navigation">Menu</button>
    <a class="brand" href="${brandHref}">GLIM <span>docs</span></a>
    <div class="search">
      <input id="search" type="search" placeholder="Search docs  ( / )" autocomplete="off"
        aria-label="Search the documentation">
      <div id="search-results" class="search-results" hidden></div>
    </div>
    <a class="icon-btn" href="${esc(REPO)}" id="repo-link" title="Repository">GitHub</a>
    <button id="theme-btn" class="icon-btn" aria-label="Toggle light and dark theme">Theme</button>
  </header>

  <div class="layout">
    <nav id="sidebar" class="sidebar" aria-label="Documentation">${sidebarHtml(prefix, currentSlug)}</nav>
    <div id="scrim" class="scrim" hidden></div>

    <main class="content">
${pointer || ""}      <article id="doc" class="doc" tabindex="-1">
${article}
      </article>
      <nav id="pager" class="pager" aria-label="Previous and next page">${pager}</nav>
    </main>

    <aside id="toc" class="toc" aria-label="On this page">${toc}</aside>
  </div>

  <script src="https://cdnjs.cloudflare.com/ajax/libs/highlight.js/11.9.0/highlight.min.js"></script>
  <script src="https://cdnjs.cloudflare.com/ajax/libs/highlight.js/11.9.0/languages/glsl.min.js"></script>
  <script src="https://cdnjs.cloudflare.com/ajax/libs/highlight.js/11.9.0/languages/cmake.min.js"></script>
  <script src="${prefix}assets/site.js"></script>
</body>

</html>
`;
}

fs.rmSync(OUT, { recursive: true, force: true });
fs.mkdirSync(path.join(OUT, "assets"), { recursive: true });

function write(rel, content) {
  const file = path.join(OUT, rel);
  fs.mkdirSync(path.dirname(file), { recursive: true });
  fs.writeFileSync(file, content);
}

pages.forEach((p) => {
  const prefix = prefixOf(p.slug);
  write(path.join(pathOf(p.slug), "index.html"), layout({
    prefix,
    currentSlug: p.slug,
    title: `${p.title} - GLIM Docs`,
    description: p.intro.length > 300 ? p.intro.slice(0, 297).replace(/\s+\S*$/, "") + "..." : p.intro,
    canonical: absUrl(p.slug),
    article: p.html,
    toc: tocHtml(p),
    pager: pagerHtml(prefix, p),
    pointer: isHome(p.slug) ? pointerHtml() : "",
  }));
});

write("404.html", layout({
  prefix: SITE,
  currentSlug: "",
  title: "Page not found - GLIM Docs",
  description: "Page not found.",
  canonical: SITE,
  article: `<h1>Page not found</h1>\n<p>There is no page at this address. Pick one from the sidebar or go to the <a href="${SITE}">introduction</a>.</p>`,
  toc: "",
  pager: "",
}));

write("search.json", JSON.stringify([].concat(...pages.map((p) => p.search))));
write(".nojekyll", "");
["style.css", "site.js"].forEach((f) => fs.copyFileSync(path.join(ROOT, "assets", f), path.join(OUT, "assets", f)));

console.log(`built ${pages.length} pages into _site/`);
done();

function done() {
  if (errors.length) {
    console.error("\nBuild failed:\n  - " + errors.join("\n  - "));
    process.exit(1);
  }
}
