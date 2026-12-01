"""Regenerate the editable documentation vectors; standard library only."""
from pathlib import Path
from math import pi,cos,sin
from html import escape
p=Path(__file__).resolve().parents[1]/'docs/assets';p.mkdir(exist_ok=True,parents=True)
def txt(x,y,s,size=14,fill='#183044',weight='normal'):
    return f'<text x="{x}" y="{y}" font-family="DejaVu Sans Mono, monospace" font-size="{size}" fill="{fill}" font-weight="{weight}">{escape(s)}</text>'
def svg(name,w,h,body):
    (p/name).write_text(f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}"><rect width="{w}" height="{h}" fill="#fff"/>{body}</svg>')
body=txt(18,24,'OLED 128 x 64 | Display states',18,weight='bold')
for k,(label,v) in enumerate([('Live 9.99',9.99),('Live 14.20',14.2),('Link lost',None),('Recovered 17.76',17.76)]):
    x=15+(k%2)*355;y=40+(k//2)*184
    body+=f'<g transform="translate({x},{y})">'+txt(0,15,label,14,weight='bold')+'<rect x="0" y="24" width="256" height="128" rx="3" fill="#091219"/><g transform="translate(0,24) scale(2)"><rect width="128" height="10" fill="#cceffa"/>'
    body+=txt(2,8,'GAS / STANDARD FLOW',7,'#091219')
    for i in range(11):
        a=pi*(1+i/10);r=19 if i%5==0 else 22
        body+=f'<line x1="{31+26*cos(a):.2f}" y1="{44+26*sin(a):.2f}" x2="{31+r*cos(a):.2f}" y2="{44+r*sin(a):.2f}" stroke="#cceffa" stroke-width=".8"/>'
    if v is not None:
        a=pi*(1+v/30);body+=f'<line x1="31" y1="44" x2="{31+19*cos(a):.2f}" y2="{44+19*sin(a):.2f}" stroke="#cceffa"/><circle cx="31" cy="44" r="2" fill="#cceffa"/>'
    body+=txt(4,53,'0',7,'#cceffa')+txt(29,53,'30',7,'#cceffa')+txt(64,31,f'{v:.2f}' if v is not None else '--',14,'#cceffa')+txt(64,44,'Nm3/h',7,'#cceffa')+'<path d="M0 54H128" stroke="#cceffa" stroke-width=".5"/>'+txt(1,63,'LIVE 100ms  #2' if v is not None else 'STALE / timeout',7,'#cceffa')+'</g></g>'
svg('oled.svg',720,410,body)
body=txt(15,22,'Live acquisition path | fixed profile',18,weight='bold')
for i,(x,y,w,h,lines) in enumerate([(18,45,190,64,['RS485 FC03','0..11 / 9600 8N1']),(255,45,190,64,['Frame checks','CRC / ID / length']),(492,45,190,64,['Decode CDAB','6 floats / double total']),(255,155,190,64,['Latest sample','age / seq / quality']),(18,265,190,64,['Serial + LittleFS','NDJSON / bounded']),(255,265,190,64,['OLED HMI','live or stale / paused']),(492,265,190,64,['NVS settings','no sample restore'])]):
    body+=f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="8" fill="#eef4f5" stroke="#638691"/>'+txt(x+10,y+25,lines[0],14,weight='bold')+txt(x+10,y+46,lines[1],11)
body+='<g stroke="#496172" fill="none" stroke-width="2"><path d="M208 77H255 M445 77H492 M587 109V132H350V155 M350 219V242H113V265 M350 242V265 M587 265V242H445"/></g>'+txt(18,355,'Error: invalidate live display; retry automatically with bounded backoff.',12)
svg('architecture.svg',710,375,body)
