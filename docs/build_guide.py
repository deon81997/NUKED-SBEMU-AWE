#!/usr/bin/env python3
"""Turn a GitHub wiki clone into the "Guide" pages of this repo's GitHub Pages site.

    python3 docs/build_guide.py PATH/TO/REPO.wiki   (default: ../REPO.wiki next to this repo)

Writes docs/guide/<Page>.html for every wiki page, with the wiki's _Sidebar.md as the
menu and _Footer.md as the footer. Wiki links ([[Page]], .../wiki/Page) become links to
the guide pages, and the wiki's raw.githubusercontent art is pointed at docs/90s/ when
the file is there. Needs Python 3 and the "markdown" package (pip install markdown).
"""
import html
import os
import re
import sys
import unicodedata

import markdown

HERE = os.path.dirname(os.path.abspath(__file__))           # docs/
REPO_ROOT = os.path.dirname(HERE)
OUT = os.path.join(HERE, "guide")
OWNER = "deon81997"

# Every site in the webring, so links to the other projects' wikis stay on github.io.
SITES = {
    "NUKED-SBEMU": "https://deon81997.github.io/NUKED-SBEMU/",
    "NUKED-SBEMU-AWE": "https://deon81997.github.io/NUKED-SBEMU-AWE/",
    "framelog": "https://deon81997.github.io/framelog/",
}

CONFIG = {
    "NUKED-SBEMU": dict(title="NUKED SB-EMU", mascot="port220-small.gif"),
    "NUKED-SBEMU-AWE": dict(title="NUKED SB-EMU AWE32 Edition", mascot="port220-small.gif"),
    "framelog": dict(title="FRAMELOG", mascot="vee-small.gif"),
}


def repo_name():
    """The GitHub repo this checkout belongs to, from the origin URL."""
    try:
        with open(os.path.join(REPO_ROOT, ".git", "config")) as f:
            m = re.search(r"github\.com[/:]%s/([^/\s]+?)(?:\.git)?\s" % OWNER, f.read(), re.I)
            if m:
                name = m.group(1)
                for k in SITES:
                    if k.lower() == name.lower():
                        return k
    except OSError:
        pass
    return os.path.basename(REPO_ROOT)


def page_slug(name):
    """Wiki page name -> file stem, the way GitHub wikis name their files."""
    return re.sub(r"\s+", "-", name.strip())


def gh_anchor(value, separator="-"):
    """Heading id the way GitHub makes it, so #links from the wiki keep working."""
    value = unicodedata.normalize("NFKC", value).strip().lower()
    value = re.sub(r"<[^>]+>", "", value)
    value = re.sub(r"[^\w\- ]", "", value)
    return value.replace(" ", separator)


class Converter:
    def __init__(self, repo, wiki_dir):
        self.repo = repo
        self.wiki_dir = wiki_dir
        self.pages = sorted(f[:-3] for f in os.listdir(wiki_dir)
                            if f.endswith(".md") and not f.startswith("_"))
        self.local_art = set(os.listdir(os.path.join(HERE, "90s")))
        self.lower_pages = {p.lower(): p for p in self.pages}

    # ---- link rewriting -------------------------------------------------------------
    def local_page(self, name):
        stem = page_slug(name.split("#")[0])
        anchor = name.split("#", 1)[1] if "#" in name else ""
        real = self.lower_pages.get(stem.lower(), stem)
        return real + ".html" + ("#" + gh_anchor(anchor) if anchor else "")

    def fix_links(self, text):
        # [[Text|Page]] and [[Page]]
        def wikilink(m):
            inner = m.group(1)
            label, _, target = inner.partition("|")
            if not target:
                target = label
            return "[%s](%s)" % (label.strip(), self.local_page(target.strip()))
        text = re.sub(r"\[\[([^\]]+)\]\]", wikilink, text)

        # https://github.com/OWNER/REPO/wiki[/Page][#anchor]
        def wikiurl(m):
            repo, page, anchor = m.group(1), m.group(2), m.group(3) or ""
            site = next((k for k in SITES if k.lower() == repo.lower()), None)
            if site is None:
                return m.group(0)
            page = page or "Home"
            if site == self.repo:
                return self.local_page(page) + anchor
            return SITES[site] + "guide/" + page_slug(page) + ".html" + anchor
        text = re.sub(r"https://github\.com/%s/([\w.-]+)/wiki(?:/([\w.%%-]+))?(#[\w-]+)?" % OWNER,
                      wikiurl, text)

        # raw.githubusercontent art -> our own copy when we have it
        def art(m):
            fname = m.group(2)
            return "../90s/" + fname if fname in self.local_art else m.group(0)
        text = re.sub(r"https://raw\.githubusercontent\.com/%s/([\w.-]+)/main/docs/90s/([\w.-]+)" % OWNER,
                      art, text)
        # the How It Works diagrams (docs/diagrams/*.svg) -> our own copy
        diagrams = os.path.join(HERE, "diagrams")
        local_dg = set(os.listdir(diagrams)) if os.path.isdir(diagrams) else set()
        text = re.sub(r"https://raw\.githubusercontent\.com/%s/([\w.-]+)/main/docs/diagrams/([\w.-]+)" % OWNER,
                      lambda m: "../diagrams/" + m.group(2) if m.group(2) in local_dg else m.group(0), text)

        # Relative links into the repo (README.md, docs/…, sc55-pack/…) -> GitHub
        def rel(m):
            url = m.group(2)
            if re.match(r"^(https?:|mailto:|#|\.\./90s/|\.\./diagrams/|[\w.-]+\.html)", url):
                return m.group(0)
            return "%s(https://github.com/%s/%s/blob/main/%s)" % (m.group(1), OWNER, self.repo, url.lstrip("./"))
        text = re.sub(r"(\]\s?)\(([^)\s]+)\)", rel, text)
        return text

    # ---- GitHub-flavoured extras ----------------------------------------------------
    @staticmethod
    def alerts(text):
        """> [!NOTE] blocks -> a styled box."""
        out, lines, i = [], text.split("\n"), 0
        while i < len(lines):
            m = re.match(r"^>\s*\[!(NOTE|TIP|IMPORTANT|WARNING|CAUTION)\]\s*$", lines[i])
            if m:
                kind = m.group(1).lower()
                body = []
                i += 1
                while i < len(lines) and lines[i].startswith(">"):
                    body.append(re.sub(r"^>\s?", "", lines[i]))
                    i += 1
                out.append('<div class="alert alert-%s" markdown="1">\n<b>%s</b>\n\n%s\n</div>'
                           % (kind, kind.upper(), "\n".join(body)))
                continue
            out.append(lines[i])
            i += 1
        return "\n".join(out)

    @staticmethod
    def html_blocks_markdown(text):
        """Let markdown inside <div>/<details>/<td> blocks render, like GitHub does."""
        return re.sub(r"<(div|details|summary|td|p)(\s[^>]*)?>",
                      lambda m: m.group(0) if "markdown=" in m.group(0)
                      else "<%s%s markdown=\"1\">" % (m.group(1), m.group(2) or ""), text)

    @staticmethod
    def list_breaks(text):
        """GitHub starts a list right after a line of text; Python-Markdown needs a blank line."""
        out, in_code = [], False
        for line in text.split("\n"):
            if line.lstrip().startswith("```"):
                in_code = not in_code
            if (not in_code and re.match(r"^\s*(?:[-*+]|\d+\.)\s", line) and out and out[-1].strip()
                    and not re.match(r"^\s*(?:[-*+]|\d+\.)\s", out[-1]) and not out[-1].startswith((" ", "\t", ">", "|"))):
                out.append("")
            out.append(line)
        return "\n".join(out)

    def render(self, md_text):
        text = self.list_breaks(self.fix_links(md_text))
        text = self.alerts(text)
        text = self.html_blocks_markdown(text)
        md = markdown.Markdown(
            extensions=["tables", "fenced_code", "md_in_html", "sane_lists", "attr_list",
                        "toc"],
            extension_configs={"toc": {"slugify": gh_anchor}},
        )
        body = md.convert(text)
        body = re.sub(r"<table>", '<div class="tablewrap"><table class="grid">', body)
        body = body.replace("</table>", "</table></div>")
        return body

    # ---- page assembly --------------------------------------------------------------
    def read(self, name):
        path = os.path.join(self.wiki_dir, name + ".md")
        if not os.path.exists(path):
            return ""
        with open(path, encoding="utf-8") as f:
            return f.read()

    def page_title(self, page, md_text):
        m = re.search(r"^#\s+(.+)$", md_text, re.M)
        if m:
            return re.sub(r"<[^>]+>", "", m.group(1)).strip()
        return page.replace("-", " ")

    def build(self):
        cfg = CONFIG.get(self.repo, dict(title=self.repo, mascot="star.gif"))
        os.makedirs(OUT, exist_ok=True)
        sidebar = self.render(self.read("_Sidebar"))
        footer = self.render(self.read("_Footer"))
        for page in self.pages:
            src = self.read(page)
            body = self.render(src)
            title = "Home" if page == "Home" else self.page_title(page, src)
            nav = re.sub(r'href="%s"' % re.escape(page + ".html"),
                         'href="%s.html" class="here"' % page, sidebar)
            doc = TEMPLATE.format(
                title=html.escape(title), site=html.escape(cfg["title"]),
                mascot=cfg["mascot"], nav=nav, body=body, footer=footer,
                repo=self.repo, owner=OWNER, page=page,
            )
            if "btn-top.gif" not in self.local_art:
                doc = doc.replace('<img src="../90s/btn-top.gif" width="88" alt="back to top">',
                                  "^ back to top ^")
            with open(os.path.join(OUT, page + ".html"), "w", encoding="utf-8") as f:
                f.write(doc)
        # guide/ on its own opens the wiki's Home page
        with open(os.path.join(OUT, "index.html"), "w", encoding="utf-8") as f:
            f.write('<!DOCTYPE html><meta charset="utf-8"><title>Guide</title>'
                    '<meta http-equiv="refresh" content="0; url=Home.html">'
                    '<a href="Home.html">Guide home</a>\n')
        self.update_homepage(cfg)
        return self.pages

    def update_homepage(self, cfg):
        """Put the guide's table of contents on docs/index.html and point wiki links at the guide."""
        index = os.path.join(HERE, "index.html")
        if not os.path.exists(index):
            return
        with open(index, encoding="utf-8") as f:
            page = f.read()
        # Menu entries, in the wiki sidebar's order, then any page the sidebar leaves out.
        side = self.fix_links(self.read("_Sidebar"))
        entries, seen = [], set()
        for label, href in re.findall(r"\[([^\]]+)\]\(([\w.-]+\.html)\)", side):
            if href not in seen:
                seen.add(href)
                entries.append((label, href))
        for p_ in self.pages:
            if p_ + ".html" not in seen:
                entries.append((p_.replace("-", " "), p_ + ".html"))
        items = "\n".join('    <li><a href="guide/%s">%s</a></li>' % (h, html.escape(l)) for l, h in entries)
        block = (GUIDE_START + "\n<section id=\"guide\">\n"
                 '<h2><img src="90s/star.gif" alt="*"> The Guide <img src="90s/star.gif" alt="*"></h2>\n'
                 "<p>Everything from the wiki, right here: install steps, every switch, troubleshooting and more. "
                 "Start at <a href=\"guide/Home.html\"><b>the guide's front page</b></a> or jump straight in:</p>\n"
                 '  <ul class="guide-toc">\n%s\n  </ul>\n</section>\n' % items + GUIDE_END)
        if GUIDE_START in page:
            page = re.sub(re.escape(GUIDE_START) + ".*?" + re.escape(GUIDE_END), lambda m: block, page, flags=re.S)
        elif '<section id="news"' in page:
            page = page.replace('<section id="news"', block + "\n\n" + '<section id="news"', 1)
        # Links to this project's GitHub wiki -> the guide
        page = re.sub(r'https://github\.com/%s/%s/wiki(?:/([\w.-]+))?' % (OWNER, re.escape(self.repo)),
                      lambda m: "guide/" + (m.group(1) or "Home") + ".html", page)
        page = page.replace("~ Read the WIKI ~", "~ Read the GUIDE ~")
        with open(index, "w", encoding="utf-8") as f:
            f.write(page)


GUIDE_START = "<!-- guide:start (made by build_guide.py) -->"
GUIDE_END = "<!-- guide:end -->"


TEMPLATE = """<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{title} ~ {site} Guide</title>
<link rel="icon" href="../90s/{mascot}">
<link rel="stylesheet" href="../site.css">
<script src="../bg.js" defer></script>
</head>
<body>
<!-- Made by docs/build_guide.py from the GitHub wiki. Edit the wiki, then run the script again. -->
<div class="page guide">
  <div class="guide-top">
    <a href="../index.html" class="guide-home"><img src="../90s/{mascot}" width="40" alt=""> <b>{site}</b></a>
    <span class="guide-crumbs"><a href="../index.html">Homepage</a> &raquo; <a href="Home.html">Guide</a> &raquo; {title}</span>
    <span class="guide-links"><a href="https://github.com/{owner}/{repo}/releases/latest">Latest download</a> &middot; <a href="https://github.com/{owner}/{repo}/wiki/{page}">This page on GitHub</a></span>
  </div>
  <div class="guide-cols">
    <nav class="guide-nav">
      <details open class="guide-menu"><summary><b>~ Guide menu ~</b></summary>
{nav}
      </details>
    </nav>
    <main class="guide-body wiki">
{body}
      <div class="top"><a href="#"><img src="../90s/btn-top.gif" width="88" alt="back to top"></a></div>
    </main>
  </div>
  <footer class="guide-footer">
{footer}
  </footer>
</div>
<script>
// Phones: start with the guide menu folded so the page text comes first.
if (window.matchMedia && matchMedia("(max-width: 760px)").matches) {{
  var m = document.querySelector(".guide-menu"); if (m) m.open = false;
}}
</script>
</body>
</html>
"""

GUIDE_CSS = """
/* ~ Guide pages (docs/guide/, made by build_guide.py from the wiki) ~ */
.guide-top { display: flex; flex-wrap: wrap; gap: 6px 18px; align-items: center; justify-content: space-between;
  border-bottom: 2px dashed #ff00cc; padding-bottom: 8px; font-size: 14px; }
.guide-home { text-decoration: none; font-family: "Comic Sans MS", "Comic Neue", cursive; font-size: 20px; color: #ffff00; }
.guide-crumbs { color: #ccccff; }
.guide-cols { display: flex; gap: 18px; align-items: flex-start; margin-top: 12px; }
.guide-nav { flex: 0 0 210px; position: sticky; top: 10px; max-height: calc(100vh - 20px); overflow-y: auto;
  background: #000055; border: 3px ridge #c0c0c0; padding: 8px 10px; font-size: 14px; }
.guide-nav summary { cursor: pointer; color: #ffff00; }
.guide-nav ul { list-style: none; padding-left: 4px; margin: 6px 0; }
.guide-nav li { margin: 3px 0; }
.guide-nav li::before { content: "\\2605  "; color: #ff66ff; }
.guide-nav a.here { color: #000; background: #ffff00; padding: 0 3px; text-decoration: none; }
.guide-body { flex: 1 1 auto; min-width: 0; }
.wiki h1 { font-size: 30px; border-bottom: 2px dashed #ff00cc; padding-bottom: 4px; }
.wiki h2 { font-size: 24px; margin-top: 28px; border-bottom: 1px dotted #8080c0; }
.wiki h3 { font-size: 19px; }
.wiki pre { background: #000; color: #c0c0c0; border: 3px inset #808080; padding: 10px 12px; overflow-x: auto; font-size: 14px; }
.wiki pre code { color: inherit; }
.wiki blockquote { border-left: 4px solid #ffcc00; margin: 10px 0; padding: 4px 12px; background: #1a1a00; }
.wiki details { border: 2px groove #8080c0; padding: 4px 10px; margin: 10px 0; background: #00002a; }
.wiki summary { cursor: pointer; color: #ffcc66; }
.tablewrap { overflow-x: auto; }
.wiki table.grid { width: auto; min-width: 60%; }
.wiki table.grid td, .wiki table.grid th { overflow-wrap: normal; word-break: normal; }
.wiki table.grid td:first-child, .wiki table.grid th:first-child { white-space: nowrap; }
.alert { border: 2px solid; padding: 6px 12px; margin: 12px 0; }
.alert-note, .alert-tip { border-color: #66ffff; background: #001a1a; }
.alert-important { border-color: #ff66ff; background: #1a001a; }
.alert-warning, .alert-caution { border-color: #ff6600; background: #1a0a00; }
.guide-toc { columns: 3 190px; list-style: none; padding: 0; margin: 10px 0; }
.guide-toc li { break-inside: avoid; margin: 4px 0; }
.guide-toc li::before { content: "\\2605  "; color: #ff66ff; }
.newsitem { margin: 12px 0; }
.newsitem .date { color: #ffcc66; font-weight: bold; }
.guide-footer { border-top: 2px dashed #ff00cc; margin-top: 24px; padding-top: 10px; }
@media (max-width: 760px) {
  .guide-cols { flex-direction: column; align-items: stretch; }
  .guide-body { width: 100%; }
  .guide-nav { position: static; max-height: none; width: auto; flex: none; align-self: stretch; }
}
"""


NEWS_START = "<!-- news:start (made by build_guide.py from README.md) -->"
NEWS_END = "<!-- news:end -->"


def gif_width(path):
    """Width of a GIF from its header (no Pillow needed)."""
    try:
        with open(path, "rb") as f:
            head = f.read(10)
        return int.from_bytes(head[6:8], "little") if head[:3] == b"GIF" else None
    except OSError:
        return None


def readme_news(repo, count=5):
    """The newest entries of the README's "What's New" section, as HTML for the homepage."""
    path = os.path.join(REPO_ROOT, "README.md")
    if not os.path.exists(path):
        return None
    with open(path, encoding="utf-8") as f:
        text = f.read()
    m = re.search(r"^## .*What's (?:NEW|New).*$", text, re.M)
    if not m:
        return None
    sec = text[m.end():]
    nxt = re.search(r"^## |<details>", sec, re.M)
    sec = sec[:nxt.start()] if nxt else sec
    md = markdown.Markdown(extensions=["sane_lists"])
    out = []
    pat = r"\*\*([0-9/]+): ([^*]+?)\.\*\*\s*\*\*(.+?)\*\*(.*?)(?=<picture><img[^>]*new\.gif|\Z)"
    for e in re.finditer(pat, sec, re.S):
        date, ver, head, body = (x.strip() for x in e.groups())
        body = re.sub(r"<picture>.*?</picture>", "", body, flags=re.S).strip()
        # Keep the first few sentences; the full notes are one click away.
        if len(body) > 420:
            cut = body[:420]
            end = max(cut.rfind(". "), cut.rfind(": "))
            body = (cut[:end + 1] if end > 120 else cut.rsplit(" ", 1)[0]) + " &hellip;"
        def fix(t):
            t = re.sub(r"\]\((?!https?:|#)([^)\s]+)\)",
                       lambda m_: "](https://github.com/%s/%s/blob/main/%s)" % (OWNER, repo, m_.group(1).lstrip("./")), t)
            t = re.sub(r'src="(?!https?:)docs/', 'src="', t)
            t = re.sub(r"\]\(#", "](https://github.com/%s/%s#" % (OWNER, repo), t)
            return md.reset().convert(t).replace("<p>", "").replace("</p>", "")
        out.append(
            '<p class="newsitem"><span class="new">NEW</span> <span class="date">%s: %s.</span> <b>%s</b> %s</p>'
            % (html.escape(date), html.escape(ver), fix(head), fix(body)))
        if len(out) >= count:
            break
    if not out:
        return None
    return "\n".join(out)


def update_homepage_news(repo):
    index = os.path.join(HERE, "index.html")
    if not os.path.exists(index):
        return 0
    with open(index, encoding="utf-8") as f:
        page = f.read()
    if NEWS_START not in page:
        return 0
    news = readme_news(repo)
    if not news:
        return 0
    page = re.sub(re.escape(NEWS_START) + ".*?" + re.escape(NEWS_END),
                  lambda m: NEWS_START + "\n<div class=\"news\">\n" + news + "\n</div>\n" + NEWS_END, page, flags=re.S)
    with open(index, "w", encoding="utf-8") as f:
        f.write(page)
    return news.count('class="newsitem"')


def main():
    repo = repo_name()
    wiki_dir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(REPO_ROOT), repo + ".wiki")
    if not os.path.isdir(wiki_dir):
        sys.exit("No wiki clone at %s.\nClone it with: git clone https://github.com/%s/%s.wiki.git"
                 % (wiki_dir, OWNER, repo))
    pages = Converter(repo, wiki_dir).build()
    css = os.path.join(HERE, "site.css")
    with open(css, encoding="utf-8") as f:
        have = f.read()
    marker = "/* ~ Guide pages"
    if marker in have:
        have = have[:have.index(marker)].rstrip() + "\n"
    with open(css, "w", encoding="utf-8") as f:
        f.write(have + GUIDE_CSS)
    n = update_homepage_news(repo)
    star = gif_width(os.path.join(HERE, "90s", "star.gif"))
    if star:
        with open(css, "a", encoding="utf-8") as f:
            f.write("section > h2 img[src$=\"star.gif\"], .wiki h1 img[src$=\"star.gif\"] { width: %dpx; }\n"
                    % min(star, 40))
    print("%s: wrote %d guide pages to %s, %d news entries on the homepage" % (repo, len(pages), OUT, n))


if __name__ == "__main__":
    main()
