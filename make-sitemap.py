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
    out.write('<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9" xmlns:image="http://www.google.com/schemas/sitemap-image/1.1">\n')
    for p in pages:
        loc = base + (p[:-len('index.html')] if p.endswith('index.html') else p)
        img = ''
        if p == 'index.html':
            img = ''.join('<image:image><image:loc>%simages/brand/%s</image:loc></image:image>' % (base, f) for f in ('quantum-dynamics-logo.png', 'qd-logo-white.png'))
        out.write('<url><loc>%s</loc><lastmod>%s</lastmod>%s</url>\n' % (loc, today, img))
    out.write('</urlset>\n')
print(len(pages), 'pages')
