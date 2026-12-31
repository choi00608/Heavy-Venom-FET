"""Summarise the native DspCheck export as a static SVG."""
import csv
import json
from pathlib import Path

docs = Path(__file__).resolve().parents[1] / "docs"
version = json.loads((docs.parent / 'version.json').read_text())['version']
rows = list(csv.DictReader((docs / f'DSP_{version}.csv').open()))
svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1100" height="655" viewBox="0 0 1100 655">',
       '<title>Heavy Venom FET · static level, transient and recovery measurements</title>',
       '<rect width="1100" height="655" fill="#172027"/>',
       '<style>text{font:16px Helvetica,Arial,sans-serif;font-variant-numeric:tabular-nums}</style>']
ink, accent, soft = '#f6f0df', '#ffb45e', '#a9d8da'

def text(x, y, msg, col=ink, size=16, anchor='start'):
    svg.append(f'<text x="{x}" y="{y}" text-anchor="{anchor}" style="font-size:{size}px" fill="{col}">{msg}</text>')

def line(x, y, a, b, col, w=1):
    svg.append(f'<path d="M{x},{y} L{a},{b}" stroke="{col}" stroke-width="{w}"/>')

text(32, 41, f'Heavy Venom FET   /   DSP    {version}', accent, 23)
text(1065, 41, '48 kHz    ·    Attack 4    ·    Release 5    ·    4×', soft, 16, 'end')
line(30, 63, 1070, 63, '#475862')
text(40, 105, 'Output vs input', ink, 20)
text(541, 105, 'Ratio')
text(720, 105, 'Peak¹', ink, 16, 'end')
text(783, 105, 'Recovery²')
text(1062, 105, 'ms', ink, 16, 'end')
levels = [-36,-30,-24,-18,-12,-6]
for lev in levels:
    x, y = 72 + (lev+36)*14, 559 - (lev+36)*14
    line(x, 139, x, 559, '#33414b')
    line(72, y, 492, y, '#33414b')
    text(x, 583, lev, soft, 14, 'middle')
    text(57, y+5, lev, soft, 14, 'end')
line(72, 559, 492, 139, '#5c6871')
for i, r in enumerate(rows):
    y = 145 + i*40
    col = [soft,'#a0adff','#cc93ea','#f6d489','#82c792'][i] if i<5 else accent if i==10 else '#9dabb6'
    pts = ' '.join(f'{72+(v+36)*14},{559-(float(r[f"out_{v}"])+36)*14:.2f}' for v in levels)
    if i<5 or i==10:
        svg.append(f'<polyline points="{pts}" stroke="{col}" fill="none" stroke-width="2.6"/>')
        line(519, y-5, 533, y-5, col, 3)
    text(541, y, r['ratio'], col)
    text(720, y, f"{float(r['pk_1ms_dBFS']):.2f}", ink, 16, 'end')
    short, long = int(r['recovery_10ms']), int(r['recovery_2s'])
    line(780,y-5,780+long*.26,y-5,accent,11)
    line(780,y-5,780+short*.26,y-5,soft,11)
    text(1063,y,long,ink,16,'end')
text(72, 624, 'Input / output in dBFS     ·     1 kHz', soft)
text(518, 596, '¹ First 1 ms, −12 dBFS step')
text(518, 624, '² Gain loss 6 dB', ink)
text(690, 624, '10 ms burst', soft)
text(842, 624, '2 s burst', accent)
svg.append('</svg>')
(docs/f'DSP_{version}.svg').write_text('\n'.join(svg))
