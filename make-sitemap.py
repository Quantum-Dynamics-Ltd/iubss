# make-sitemap.py - writes sitemap.xml listing every page of the guide. Run from the UBSHTMLGUIDE folder after adding pages.
import os, datetime
base = 'https://quantum-dynamics-ltd.github.io/iubss/'
pages = []
for root, dirs, files in os.walk('.'):
    if '.git' in root:
        continue
    for f in files:
        if f.endswith('.html'):
            pages.append(os.path.relpath(os.path.join(root, f), '.').replace(os.sep, '/'))
pages.sort(key=lambda p: (p != 'index.html', p.count('/'), p))
today = datetime.date.today().isoformat()
with open('sitemap.xml', 'w', encoding='utf-8', newline='\n') as out:
    out.write('<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n')
    for p in pages:
        loc = base if p == 'index.html' else base + p
        out.write('<url><loc>%s</loc><lastmod>%s</lastmod></url>\n' % (loc, today))
    out.write('</urlset>\n')
print(len(pages), 'pages')
