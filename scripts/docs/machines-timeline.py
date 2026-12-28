# Draws docs/images/machines-timeline.svg. Run from the repository root: python scripts/docs/machines-timeline.py
lanes=[
 ("Commodore","#2f6fb3",[(1977,"PET"),(1980,"VIC-20"),(1982,"C64"),(1984,"Plus/4, C16"),(1985,"C128, Amiga"),(1987,"Amiga 500")]),
 ("Apple","#6b6b6b",[(1977,"Apple II"),(1983,"Apple IIe"),(1984,"Macintosh"),(1987,"Macintosh SE")]),
 ("Atari","#c0392b",[(1979,"400 / 800"),(1985,"ST"),(1989,"STE, Lynx")]),
 ("PC","#1f8a70",[(1981,"IBM PC"),(1983,"Compaq Portable")]),
 ("Acorn","#3f8f2f",[(1981,"BBC Micro"),(1986,"Master 128"),(1987,"Archimedes"),(1994,"Risc PC"),(1995,"A7000")]),
 ("Sinclair, Amstrad, Oric","#8e44ad",[(1982,"ZX Spectrum, Oric-1"),(1984,"CPC 464, Atmos"),(1986,"Telestrat")]),
 ("Other computers","#b9770e",[(1978,"Exidy Sorcerer"),(1981,"Osborne 1"),(1983,"MSX, TRS-80 M4"),(1985,"MSX2")]),
 ("Consoles, handhelds","#d6336c",[(1983,"NES (Famicom)"),(1985,"Master System"),(1988,"Mega Drive"),(1989,"Game Boy"),(1990,"Game Gear"),(1998,"Game Boy Color")]),
]
W,LEFT,RIGHT,Y0,Y1=1600,210,90,1976,1999
def x(y): return LEFT+(y-Y0)*(W-LEFT-RIGHT)/(Y1-Y0)
rows=[];top=90
for name,col,items in lanes:
    ends=[];placed=[]
    for year,label in items:
        width=len(label)*7.6+14; l=x(year)-width/2
        for i,e in enumerate(ends):
            if l>e+6: ends[i]=l+width;break
        else: ends.append(l+width);i=len(ends)-1
        placed.append((year,label,i))
    h=34+len(ends)*22
    rows.append((name,col,placed,top,h));top+=h
H=top+40
o=[f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="{W}" height="{H}" font-family="Segoe UI, Helvetica, Arial, sans-serif">',
f'<rect width="{W}" height="{H}" fill="#ffffff"/>',
'<text x="20" y="34" font-size="22" font-weight="600" fill="#1b1b1b">The machines of ClassicStudio, 1977 to 1998</text>']
for i,(name,col,placed,t,h) in enumerate(rows):
    if i%2==0:o.append(f'<rect x="0" y="{t}" width="{W}" height="{h}" fill="#f4f4f6"/>')
for y in range(1977,1999):
    o.append(f'<line x1="{x(y):.0f}" y1="78" x2="{x(y):.0f}" y2="{top}" stroke="#dcdce0"/>')
    for yy in (70,top+22):o.append(f'<text x="{x(y):.0f}" y="{yy}" font-size="12" text-anchor="middle" fill="#666">{y}</text>')
for name,col,placed,t,h in rows:
    a=t+18
    o.append(f'<text x="20" y="{a+5}" font-size="14" font-weight="600" fill="{col}">{name}</text>')
    o.append(f'<line x1="{x(placed[0][0]):.0f}" y1="{a}" x2="{x(placed[-1][0]):.0f}" y2="{a}" stroke="{col}" stroke-width="3"/>')
    for year,label,i in placed:
        ly=a+24+i*22
        if i:o.append(f'<line x1="{x(year):.0f}" y1="{a}" x2="{x(year):.0f}" y2="{ly-13}" stroke="{col}" stroke-dasharray="2 3"/>')
        o.append(f'<circle cx="{x(year):.0f}" cy="{a}" r="6" fill="{col}" stroke="#fff" stroke-width="2"/>')
        o.append(f'<text x="{x(year):.0f}" y="{ly}" font-size="13" text-anchor="middle" fill="#1b1b1b">{label}</text>')
o.append('</svg>')
open('docs/images/machines-timeline.svg','w',encoding='utf-8',newline='\n').write('\n'.join(o))
print(W,H)
