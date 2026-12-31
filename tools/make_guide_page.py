#!/usr/bin/env python3
"""make_guide_page.py [outdir]

Builds the web copy of both guides, the site GitHub Pages serves
(.github/workflows/pages.yml): outdir/index.html (default build/site)
links to them, outdir/logo/ is the Logo guide (docs/guide),
outdir/forth/ the Forth guide (docs/forth-guide) and outdir/forth/reference/
the Forth word reference (docs/forth-reference). In each, README.md
and every NN-*.md chapter, in order, become one page (index.html) with
the pictures beside it in img/. Links between chapters become links
within the page, and links to another page's folder (SITE), or to one
of its chapters, link to that page (and that chapter in it). Only the Markdown the guides use is understood:
headings, paragraphs, lists, tables, fenced code, images, links,
`code`, **bold**, *italic*. Needs only Python (no Pillow)."""
import glob, html, os, re, shutil, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'build', 'site')

# what differs between the pages (the rest is TEMPLATE); dir is the
# page's place in the site, links extra links in its header
GUIDES = {
    'logo': dict(
        src=os.path.join(ROOT, 'docs', 'guide'), dir='logo',
        title='Learning X16 Logo',
        about="A beginner's guide to programming the Commander X16 computer in Logo: "
              'turtle drawings, colour, sound and music, words and lists, finding mistakes, '
              'and advanced graphics and sound, every example shown as code to type with '
              'pictures of the results.',
        lead='Programming the Commander X16 from the first <code>?</code> prompt to '
             'drawings, colour, music and turtles that move by themselves.',
        image='colour-tree.png',
        alt='A tree drawn by the turtle, brown branches ending in green twigs',
        footer="First draft of the beginner's guide to X16 Logo. The pictures were made "
               "by running each chapter's examples in X16 Logo itself."),
    'forth': dict(
        src=os.path.join(ROOT, 'docs', 'forth-guide'), dir='forth',
        links=[('reference/', 'The X16 Forth word reference')],
        title='Learning X16 Forth',
        about="A beginner's guide to Forth on the Commander X16 computer: the stack, "
              'your own words, memory, text and how Forth works, then pictures, the '
              'turtle, sound, sprites and files, every example run in X16 Forth.',
        lead='Forth on the Commander X16, from the first <code>ok</code> to words of '
             'your own, fast graphics, sound, sprites and files.',
        image='forth-tree.png',
        alt='A tree drawn by the turtle from Forth',
        footer="First draft of the beginner's guide to X16 Forth. Every example was run "
               "in X16 Forth, and the pictures were made from each chapter's examples."),
    'forth-ref': dict(
        src=os.path.join(ROOT, 'docs', 'forth-reference'), dir='forth/reference',
        links=[('../', 'Learning X16 Forth')],
        title='X16 Forth word reference',
        about='Every word in X16 Forth for the Commander X16, with its stack picture, '
              'what it does and an example: the language, then pictures, the turtle, '
              'sound, joysticks and sprites.',
        lead='Every word in X16 Forth, each with its stack picture and an example. The same '
             'text is in X16 Forth itself: type <code>HELP</code> and a word.',
        image=None, alt='',
        footer='First draft of the X16 Forth word reference. Every example was run in X16 '
               'Forth.'),
}
# each source folder's page, for links between pages
SITE = {g['src']: g['dir'] for g in GUIDES.values()}
CURRENT = None   # the page being built (its key), for inline's links


def anchor(md_name):
    return 'ch-' + md_name[:-3] if md_name != 'README.md' else 'top'


def inline(text):
    parts = re.split(r'(`[^`]+`)', text)
    out = []
    for p in parts:
        if p.startswith('`') and p.endswith('`') and len(p) > 1:
            out.append('<code>' + html.escape(p[1:-1]) + '</code>')
            continue
        p = html.escape(p, quote=False)
        p = re.sub(r'!\[([^\]]*)\]\(([^)]+)\)',
                   lambda m: f'<img src="{m.group(2)}" alt="{html.escape(m.group(1))}" loading="lazy">', p)

        def link(m):
            label, target = m.group(1), m.group(2)
            name, _, frag = target.partition('#')
            if re.fullmatch(r'(\d\d-[\w-]+|README)\.md', name):
                return f'<a href="#{frag or anchor(name)}">{label}</a>'
            if target.startswith('http'):
                return f'<a href="{target}">{label}</a>'
            g = GUIDES[CURRENT]
            there = os.path.normpath(os.path.join(g['src'], name))
            base, folder = os.path.basename(there), os.path.dirname(there)
            if folder in SITE and (base == 'README.md' or re.fullmatch(r'\d\d-[\w-]+\.md', base)):
                url = os.path.relpath(SITE[folder], g['dir']) + '/'
                if base != 'README.md':   # a chapter of another page
                    url += '#' + (frag or anchor(base))
                return f'<a href="{url}">{label}</a>'   # another page of the site
            return label   # a repo file: no page to link to
        p = re.sub(r'\[([^\]]+)\]\(([^)]+)\)', link, p)
        p = re.sub(r'\*\*([^*]+)\*\*', r'<strong>\1</strong>', p)
        p = re.sub(r'(?<![\w*])\*([^*\s][^*]*)\*(?![\w*])', r'<em>\1</em>', p)
        out.append(p)
    return ''.join(out)


def convert(md, ch):
    lines = md.split('\n')
    out, i = [], 0
    para = []

    def flush():
        if para:
            out.append('<p>' + inline(' '.join(para)) + '</p>')
            para.clear()
    while i < len(lines):
        line = lines[i]
        s = line.strip()
        if s.startswith('<!--'):
            i += 1
            continue
        m = re.match(r'^```(\S*)\s*(.*)$', line)
        if m:
            flush()
            lang, opts = m.group(1), m.group(2)
            i += 1
            code = []
            while i < len(lines) and not lines[i].startswith('```'):
                code.append(lines[i])
                i += 1
            i += 1
            kind = 'out' if lang == 'text' else 'code'
            fname = re.search(r'\bfile=(\S+)', opts) if lang == 'forth' else None
            if fname:   # a Forth chapter's file, for FORTHLOAD (check_guide.py)
                out.append(f'<p class="file">{html.escape(fname.group(1))}</p>')
            out.append(f'<pre class="{kind}"><code>' + html.escape('\n'.join(code)) + '</code></pre>')
            continue
        m = re.match(r'^(#{1,3}) (.*)$', line)
        if m:
            flush()
            level, title = len(m.group(1)), m.group(2)
            if level == 1:
                out.append(f'<h2 id="{ch}">{inline(title)}</h2>')
            else:
                out.append(f'<h{level + 1}>{inline(title)}</h{level + 1}>')
            i += 1
            continue
        if s.startswith('|'):
            flush()
            rows = []
            while i < len(lines) and lines[i].strip().startswith('|'):
                rows.append([c.strip() for c in lines[i].strip().strip('|').split('|')])
                i += 1
            head, body = rows[0], [r for r in rows[2:]]
            t = '<div class="scroll"><table><thead><tr>' + ''.join(f'<th>{inline(c)}</th>' for c in head) + '</tr></thead><tbody>'
            for r in body:
                t += '<tr>' + ''.join(f'<td>{inline(c)}</td>' for c in r) + '</tr>'
            out.append(t + '</tbody></table></div>')
            continue
        m = re.match(r'^(\s*)(- |\d+\. )(.*)$', line)
        if m:
            flush()
            ordered = m.group(2)[0].isdigit()
            items = []
            while i < len(lines):
                m = re.match(r'^(- |\d+\. )(.*)$', lines[i])
                if m:
                    items.append(m.group(2))
                elif lines[i].startswith('  ') and lines[i].strip() and items:
                    items[-1] += ' ' + lines[i].strip()
                else:
                    break
                i += 1
            tag = 'ol' if ordered else 'ul'
            out.append(f'<{tag}>' + ''.join(f'<li>{inline(t)}</li>' for t in items) + f'</{tag}>')
            continue
        if not s:
            flush()
        elif s.startswith('![') and not para:
            out.append('<figure>' + inline(s) + '</figure>')
        else:
            para.append(s)
        i += 1
    flush()
    return '\n'.join(out)


def build(key, out):
    """one guide's page in out/ (index.html, img/); gives its chapter count"""
    global CURRENT
    CURRENT = key
    g = GUIDES[key]
    files = [os.path.join(g['src'], 'README.md')] + sorted(glob.glob(os.path.join(g['src'], '[0-9][0-9]-*.md')))
    chapters, nav, parts = [], [], []
    for f in files:
        name = os.path.basename(f)
        md = open(f, encoding='utf-8').read()
        if name == 'README.md':
            md = re.sub(r'^# .*\n', '', md, count=1)   # the page's own title
            parts = re.findall(r'^## (Part \d+: .*)$', md, re.M)
            intro = convert(md, 'top')
            continue
        title = re.match(r'# (.*)', md).group(1)
        if not re.match(r'\d+\. ', title):   # the Forth guide's titles have no number
            title = f'{int(name[:2])}. {title}'
            md = re.sub(r'^# .*', lambda m: '# ' + title, md, count=1)
        nav.append((anchor(name), title))
        chapters.append(f'<section>{convert(md, anchor(name))}</section>')
    os.makedirs(os.path.join(out, 'img'), exist_ok=True)
    for png in glob.glob(os.path.join(g['src'], 'img', '*.png')):
        shutil.copy(png, os.path.join(out, 'img'))
    navhtml = ''.join(f'<a href="#{a}">{html.escape(t)}</a>' for a, t in nav)
    partshtml = ''.join(f'<p>{html.escape(p)}</p>' for p in parts)
    up = os.path.relpath('.', g['dir']) + '/'
    home = f'<a href="{up}">X16 Logo and Forth guides</a>' + ''.join(
        f' · <a href="{u}">{html.escape(t)}</a>' for u, t in g.get('links', ()))
    monitor = (f'<div class="monitor"><img src="img/{g["image"]}" alt="{html.escape(g["alt"])}">'
               '<div></div></div>') if g['image'] else ''
    page = TEMPLATE
    for k, v in (('@TITLE@', html.escape(g['title'])), ('@ABOUT@', html.escape(g['about'])),
                 ('@LEAD@', g['lead']), ('@PARTS@', partshtml), ('@HOME@', home),
                 ('@MONITOR@', monitor), ('@SOLO@', '' if g['image'] else ' solo'), ('@FOOTER@', html.escape(g['footer'])),
                 ('@NAV@', navhtml), ('@INTRO@', intro), ('@CHAPTERS@', '\n'.join(chapters))):
        page = page.replace(k, v)   # (the chapters last: their text is never searched)
    open(os.path.join(out, 'index.html'), 'w', encoding='utf-8').write(page)
    return len(nav)


def main():
    counts = {key: build(key, os.path.join(OUT, GUIDES[key]['dir'])) for key in GUIDES}
    page = HOME
    for key in GUIDES:
        page = page.replace(f'@{key.upper().replace("-", "")}@', str(counts[key]))
    open(os.path.join(OUT, 'index.html'), 'w', encoding='utf-8').write(page)
    open(os.path.join(OUT, '.nojekyll'), 'w').close()   # Pages: serve the files as they are
    print(os.path.join(OUT, 'index.html'))


TEMPLATE = r'''<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>@TITLE@</title>
<meta name="description" content="@ABOUT@">
<link rel="preconnect" href="https://fonts.googleapis.com">
<link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>
<link href="https://fonts.googleapis.com/css2?family=Chakra+Petch:wght@600;700&family=Atkinson+Hyperlegible:ital,wght@0,400;0,700;1,400&family=IBM+Plex+Mono:wght@400;600&display=swap" rel="stylesheet">
<style>
:root{color-scheme:light dark;--bg:light-dark(#fbfaf6,#0b0f24);--ink:light-dark(#16182b,#e9ebf7);--soft:light-dark(#55597a,#a9adc9);--line:light-dark(#dcdbe8,#262b4d);--blue:#1b2a9c;--screen:#0d1240;--scrink:#dfe6ff;--accent:light-dark(#c22a6b,#ff7fb0);--card:light-dark(#ffffff,#121839)}
:root[data-theme=light]{color-scheme:light}:root[data-theme=dark]{color-scheme:dark}
*{box-sizing:border-box;min-width:0}
body{margin:0;background:var(--bg);color:var(--ink);font:17px/1.6 "Atkinson Hyperlegible",system-ui,sans-serif;overflow-x:clip}
pre,.scroll{overflow-x:auto}.scroll a{flex:none}code{overflow-wrap:anywhere}html{scroll-padding-top:72px;scroll-behavior:smooth}
@media(prefers-reduced-motion:reduce){html{scroll-behavior:auto}}
header{background:var(--blue);color:#fff;position:relative;overflow:hidden}
.rainbow{display:grid;grid-template-rows:repeat(7,6px)}
.rainbow i:nth-child(1){background:#8a3ffc}.rainbow i:nth-child(2){background:#3f6bff}.rainbow i:nth-child(3){background:#19c3e6}.rainbow i:nth-child(4){background:#29c46b}.rainbow i:nth-child(5){background:#ffd23f}.rainbow i:nth-child(6){background:#ff8a2a}.rainbow i:nth-child(7){background:#ee3b3b}
.hero{position:relative;max-width:1240px;margin:0 auto;padding:56px 20px 48px;display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1.1fr);gap:40px;align-items:center}
h1{font:700 clamp(38px,6vw,64px)/1.02 "Chakra Petch",sans-serif;margin:0 0 16px;letter-spacing:-.5px}
.hero p{margin:0 0 12px;max-width:34em;color:#d9defc}
.home{margin:0 0 14px!important}.home a{color:#d9defc;font-size:15px}
.parts p{margin:0 0 4px;font-size:15px}
.draft{display:inline-block;background:#fff;color:var(--blue);font-weight:700;border-radius:4px;padding:2px 10px;margin-bottom:18px;font-size:15px}
.monitor{background:#2b2f45;border-radius:18px;padding:16px 16px 26px;box-shadow:0 24px 60px rgba(0,0,0,.45)}
.monitor img{display:block;width:100%;height:auto;border-radius:6px;image-rendering:pixelated;background:#000}
.monitor div{height:6px;width:40%;margin:12px auto 0;border-radius:3px;background:#444a68}
nav{position:sticky;top:0;z-index:5;background:var(--bg);border-bottom:1px solid var(--line)}
nav .scroll{display:flex;gap:4px;max-width:1240px;margin:0 auto;padding:8px 16px;white-space:nowrap}
nav a{color:var(--ink);text-decoration:none;padding:8px 12px;border-radius:6px;font-size:15px}
nav a:hover,nav a:focus-visible{background:var(--line);outline:none}
.solo{grid-template-columns:minmax(0,1fr)}
@media(max-width:900px){nav{position:static}.hero{grid-template-columns:minmax(0,1fr);padding-top:40px}}
main{max-width:820px;margin:0 auto;padding:12px 20px 80px}
section{padding-top:28px;border-top:1px solid var(--line);margin-top:44px}
.intro h2{margin-top:36px}
h2{font:700 clamp(30px,4vw,42px)/1.08 "Chakra Petch",sans-serif;margin:0 0 18px;color:var(--ink)}
h3{font:700 24px/1.2 "Chakra Petch",sans-serif;margin:36px 0 10px}
h4{font-size:19px;margin:24px 0 8px}
a{color:var(--accent)}
p,li{max-width:70ch}
code{font:600 .9em "IBM Plex Mono",monospace;background:light-dark(#ececf6,#1e2550);padding:1px 5px;border-radius:4px}
pre{position:relative;background:var(--screen);color:var(--scrink);border-radius:10px;padding:16px 18px;margin:16px 0;border-left:6px solid #3f6bff}
pre code{background:none;padding:0;font:400 15px/1.55 "IBM Plex Mono",monospace;white-space:pre}
pre.out{background:light-dark(#eef0f8,#151b40);color:var(--ink);border-left-color:var(--soft)}
p.file{margin:1.2em 0 -0.6em;font:600 .85em ui-monospace,monospace;color:var(--soft)}
.copy{position:absolute;top:8px;right:8px;font:600 13px "Atkinson Hyperlegible",sans-serif;background:#2c3a9e;color:#fff;border:0;border-radius:6px;padding:8px 12px;min-height:36px;cursor:pointer}
.copy:focus-visible{outline:3px solid #ffd23f}
figure{margin:20px 0}
figure img,p img{display:block;width:100%;max-width:640px;height:auto;border-radius:8px;image-rendering:pixelated;background:#000;border:8px solid #2b2f45}
table{border-collapse:collapse;margin:16px 0;font-size:16px}
th,td{border-bottom:1px solid var(--line);padding:6px 12px;text-align:left;vertical-align:top}
th{font-weight:700}
footer{max-width:820px;margin:0 auto;padding:0 20px 60px;color:var(--soft);font-size:15px}
</style>
</head>
<body>
<header>
<div class="hero@SOLO@">
<div class="text">
<span class="draft">First draft</span>
<p class="home">@HOME@</p>
<h1>@TITLE@</h1>
<p>@LEAD@</p>
<div class="parts">@PARTS@</div>
</div>
@MONITOR@
</div>
<div class="rainbow" aria-hidden="true"><i></i><i></i><i></i><i></i><i></i><i></i><i></i></div>
</header>
<nav aria-label="Chapters"><div class="scroll">@NAV@</div></nav>
<main>
<div class="intro">@INTRO@</div>
@CHAPTERS@
</main>
<footer>@FOOTER@</footer>
<script>
{
for (const pre of document.querySelectorAll('pre.code')) {
  const b = document.createElement('button');
  b.className = 'copy'; b.type = 'button'; b.textContent = 'Copy';
  b.addEventListener('click', async () => {
    try { await navigator.clipboard.writeText(pre.querySelector('code').textContent); b.textContent = 'Copied'; }
    catch (e) { b.textContent = 'Select and copy'; }
    setTimeout(() => { b.textContent = 'Copy'; }, 1500);
  });
  pre.appendChild(b);
}
}
</script>
</body>
</html>
'''

# the site's front page: the two guides (@LOGO@ @FORTH@: their chapter counts)
HOME = r'''<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>X16 Logo and Forth</title>
<meta name="description" content="Beginner's guides to Logo and Forth on the Commander X16 computer.">
<link rel="preconnect" href="https://fonts.googleapis.com">
<link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>
<link href="https://fonts.googleapis.com/css2?family=Chakra+Petch:wght@600;700&family=Atkinson+Hyperlegible:wght@400;700&display=swap" rel="stylesheet">
<style>
:root{color-scheme:light dark;--bg:light-dark(#fbfaf6,#0b0f24);--ink:light-dark(#16182b,#e9ebf7);--soft:light-dark(#55597a,#a9adc9);--line:light-dark(#dcdbe8,#262b4d);--blue:#1b2a9c;--card:light-dark(#ffffff,#121839);--accent:light-dark(#c22a6b,#ff7fb0)}
*{box-sizing:border-box;min-width:0}
body{margin:0;background:var(--bg);color:var(--ink);font:17px/1.6 "Atkinson Hyperlegible",system-ui,sans-serif}
header{background:var(--blue);color:#fff}
.rainbow{display:grid;grid-template-rows:repeat(7,6px)}
.rainbow i:nth-child(1){background:#8a3ffc}.rainbow i:nth-child(2){background:#3f6bff}.rainbow i:nth-child(3){background:#19c3e6}.rainbow i:nth-child(4){background:#29c46b}.rainbow i:nth-child(5){background:#ffd23f}.rainbow i:nth-child(6){background:#ff8a2a}.rainbow i:nth-child(7){background:#ee3b3b}
.hero{max-width:1040px;margin:0 auto;padding:56px 16px 44px}
h1{font:700 clamp(36px,6vw,60px)/1.05 "Chakra Petch",sans-serif;margin:0 0 12px}
.hero p{margin:0;max-width:36em;color:#d9defc}
main{max-width:1040px;margin:0 auto;padding:40px 16px 72px;display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,320px),1fr));gap:28px}
a.card{display:block;background:var(--card);border:1px solid var(--line);border-radius:14px;overflow:hidden;color:var(--ink);text-decoration:none}
a.card:hover,a.card:focus-visible{border-color:var(--accent);outline:none}
a.card img{display:block;width:100%;height:auto;image-rendering:pixelated;background:#000}
.card div{padding:18px 22px 22px}
h2{font:700 28px/1.15 "Chakra Petch",sans-serif;margin:0 0 8px}
.card p{margin:0;color:var(--soft)}
.more{grid-column:1/-1;margin:0}a{color:var(--accent)}
footer{max-width:1040px;margin:0 auto;padding:0 16px 48px;color:var(--soft);font-size:15px}
</style>
</head>
<body>
<header>
<div class="hero">
<h1>X16 Logo and Forth</h1>
<p>Beginner's guides to programming the Commander X16 in two languages. You don't need to know anything about programming to start either one.</p>
</div>
<div class="rainbow" aria-hidden="true"><i></i><i></i><i></i><i></i><i></i><i></i><i></i></div>
</header>
<main>
<a class="card" href="logo/"><img src="logo/img/colour-tree.png" alt="A tree drawn by the turtle in Logo"><div>
<h2>Learning X16 Logo</h2>
<p>@LOGO@ chapters: turtle drawings, colour, sound and music, words and lists, finding mistakes, and advanced graphics and sound.</p>
</div></a>
<a class="card" href="forth/"><img src="forth/img/forth-tree.png" alt="A tree drawn by the turtle in Forth"><div>
<h2>Learning X16 Forth</h2>
<p>@FORTH@ chapters: the stack, your own words, memory and how Forth works, then pictures, the turtle, sound, sprites and files.</p>
</div></a>
<p class="more"><a href="forth/reference/">The X16 Forth word reference</a>: every word in X16 Forth, in @FORTHREF@ groups, each with its stack picture and an example.</p>
</main>
<footer>First drafts. Every example in both guides was run on the X16, in its emulator, and the pictures were made from the chapters' examples.</footer>
</body>
</html>
'''

if __name__ == '__main__':
    main()
