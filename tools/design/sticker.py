# Der Sticker auf dem Horn: python3 sticker.py -> sticker.png. Schriften (OFL): npm pack @fontsource/chakra-petch @fontsource/dela-gothic-one, nach /tmp/f entpackt;
# /tmp/jp.txt = Liste (Datei, 'U+30D6') je Zeichen aus dem Dela-Paket
import glob,random,sys
random.seed(8)
ch=glob.glob('/tmp/f/*chakra*/package/files/chakra-petch-latin-700-italic.woff2')[0]; chn=ch.replace('italic','normal')
jp=''.join("@font-face{font-family:JP;src:url(file://%s);unicode-range:%s}"%(f,r) for f,r in JPF) if (JPF:=eval(open('/tmp/jp.txt').read())) else ''
O='#ff681c';K='#0b0c0f';W='#efe9dc';C='#25e0ee'
shape='M70,24 H1500 L1530,54 H1740 L1776,90 V470 L1722,524 H1010 L984,498 H610 L584,524 H60 L24,488 V70 Z'
bars='';x=1392
while x<1700:
    w=random.choice((3,3,5,8,12)); bars+=f'<rect x="{x}" y="414" width="{w}" height="62" fill="{K}"/>'; x+=w+random.choice((4,5,8))
name=f'<text x="410" y="318" font-family="CP" font-size="292" textLength="1310" lengthAdjust="spacingAndGlyphs" stroke-width="4" stroke-linejoin="miter" paint-order="stroke"'
cuts=[(60,152,0),(152,172,-16),(172,234,0),(234,248,22),(248,340,0)]
clips=''.join(f'<clipPath id="c{i}"><rect x="0" y="{a}" width="1800" height="{b-a}"/></clipPath>' for i,(a,b,d) in enumerate(cuts))
def layer(col,dx,only=None): return ''.join(f'<g clip-path="url(#c{i})"><g transform="translate({d+dx*(1.6 if d else 1)},0)">{name} fill="{col}" stroke="{col}">BRUMMBÄR</text></g></g>' for i,(a,b,d) in enumerate(cuts) if only is None or i in only)
bear=f'''<g transform="translate(212,232)">
<path fill="{K}" d="M-150,-96 L-128,-160 L-70,-166 L-44,-128 H44 L70,-166 L128,-160 L150,-96 L126,-58 L138,20 L92,92 L58,150 H-58 L-92,92 L-138,20 L-126,-58 Z"/>
<path fill="{O}" d="M-118,-104 L-108,-138 L-80,-140 L-66,-118 Z M118,-104 L108,-138 L80,-140 L66,-118 Z"/>
<path fill="{C}" d="M-108,-34 L-30,-6 L-38,18 L-96,-4 Z M108,-34 L30,-6 L38,18 L96,-4 Z"/>
<path fill="{O}" d="M-34,46 H34 L20,72 H-20 Z"/><path fill="{W}" d="M-50,98 L-38,98 L-44,124 Z M50,98 L38,98 L44,124 Z"/>
<path stroke="{O}" stroke-width="6" fill="none" d="M0,72 V98 M-58,98 H58 M0,-128 V-52 M-20,-112 V-70 M20,-112 V-70"/></g>'''
html=f'''<html><style>{jp}@font-face{{font-family:CP;src:url(file://{ch})}}@font-face{{font-family:CN;src:url(file://{chn})}}body{{margin:0;background:transparent}}</style><body>
<svg width="1800" height="548" viewBox="0 0 1800 548" xmlns="http://www.w3.org/2000/svg"><defs>{clips}<clipPath id="in"><path d="{shape}"/></clipPath></defs>
<path d="{shape}" fill="{W}" stroke="{W}" stroke-width="22" stroke-linejoin="round"/><path d="{shape}" fill="{O}"/>
<g clip-path="url(#in)">
{bear}
{layer(C,-9,(1,3))}{layer(W,9,(1,3))}{layer(K,0)}
<path fill="{K}" d="M410,372 H1360 L1330,548 H380 Z"/>
<text x="446" y="462" font-family="JP" font-size="84" fill="{O}" textLength="500">ブルムベア</text>
<text x="990" y="424" font-family="CN" font-size="44" fill="{W}">LOW END UNIT // 4</text>
<text x="984" y="474" font-family="CN" font-size="44" fill="{C}">DO NOT FEED</text>
{bars}
<g fill="{K}">{''.join(f'<path d="M{x},548 l40,-70 h34 l-40,70 z"/>' for x in range(20,350,74))}</g>
</g></svg></body></html>'''
open('/tmp/sticker.html','w').write(html)
from playwright.sync_api import sync_playwright
with sync_playwright() as p:
    b=p.chromium.launch(); g=b.new_page(viewport={'width':1800,'height':548}); g.goto('file:///tmp/sticker.html'); g.evaluate('document.fonts.ready'); g.wait_for_timeout(500); g.screenshot(path='/tmp/sticker.png',omit_background=True); b.close()
# abgenutzt: Schnittkante hell gerieben, ein paar Kratzer, abgeriebene Stellen am Rand
import cv2,numpy as np
im=cv2.imread('/tmp/sticker.png',-1); h,w=im.shape[:2]; R=np.random.default_rng(4); a=im[...,3]
def noise(s,seed):
    r=np.random.default_rng(seed); n=np.zeros((h,w),np.float32)
    for k,g in ((s,1),(s/3,.55),(s/9,.35),(s/24,.2)): n+=g*cv2.resize(r.normal(size=(max(2,int(h/k)),max(2,int(w/k)))).astype(np.float32),(w,h),interpolation=cv2.INTER_CUBIC)
    return n
d=cv2.distanceTransform((a>128).astype(np.uint8),cv2.DIST_L2,5)
rub=noise(60,2)+1.6*np.exp(-d/16)>2.75
scr=np.zeros((h,w),np.uint8)
for _ in range(18):
    x,y=R.integers(0,w),R.integers(0,h); t=R.normal(.35,.35); l=R.integers(30,260); cv2.line(scr,(int(x),int(y)),(int(x+l*np.cos(t)),int(y+l*np.sin(t))),255,int(R.integers(1,4)),cv2.LINE_AA)
scr=(scr/255.)*(noise(18,7)>-.1)*.75
k=np.maximum(cv2.GaussianBlur(rub.astype(np.float32),(3,3),0),scr)[...,None]
rgb=im[...,:3]*(1-k)+np.array((188,205,214))*k; rgb*=np.clip(1+.045*noise(140,9),.85,1.1)[...,None]
# wo der Sticker unter den Tonabnehmer laeuft: Dreck in der Fuge, gestauchtes weisses Vinyl, Risse nach aussen, ein ausgerissenes Stueck
CX,CY,LW,DEG=-1.80,1.09,2.35,19.5                      # wie sticker(...) in scene.py
yy,xx=np.mgrid[0:h,0:w].astype(np.float32); X=(xx/w-.5)*LW; Y=(.5-yy/h)*LW*h/w; t=np.radians(DEG)
wx=CX-X*np.cos(t)+Y*np.sin(t); wy=CY+X*np.sin(t)+Y*np.cos(t)
qx=np.abs(wx+.55)-.19; qy=np.abs(wy)-.49; e=np.hypot(np.maximum(qx,0),np.maximum(qy,0))+np.minimum(np.maximum(qx,qy),0)-.09   # Abstand zur Kante, Weltmass
paper=np.array((186,203,212),np.float32); n1,n2,n3=noise(22,31),noise(9,32),noise(70,33)
rub=np.clip((np.exp(-np.maximum(e,0)/.034)*1.25+.30*n1-.62+.16*n3)*7,0,1)                  # Farbe abgerieben, nach aussen weniger
crack=np.clip(1-np.abs(e-.022-.006*n1)/.0032,0,1)*(n2>-.75); crack=np.maximum(crack,.8*np.clip(1-np.abs(e-.052-.009*n1)/.0022,0,1)*(n1>.15))
lines=np.zeros((h,w),np.uint8); ys,xs=np.where(np.abs(e-.004)<.0012); G=np.random.default_rng(12)
for i in G.choice(len(ys),15,replace=False):
    x,y=float(xs[i]),float(ys[i]); gy,gx=e[min(h-1,int(y)+3),int(x)]-e[max(0,int(y)-3),int(x)],e[int(y),min(w-1,int(x)+3)]-e[int(y),max(0,int(x)-3)]; r=np.arctan2(gy,gx)+G.normal(0,.35)
    for _ in range(int(G.integers(4,13))):
        x2,y2=x+9*np.cos(r),y+9*np.sin(r); cv2.line(lines,(int(x),int(y)),(int(x2),int(y2)),255,int(G.integers(1,4)),cv2.LINE_AA); x,y=x2,y2; r+=G.normal(0,.28)
white=np.maximum.reduce([rub*.92,crack,lines/255.*.9])[...,None]; rgb=rgb*(1-white)+paper*white
grime=np.clip(np.exp(-np.maximum(e,0)/.012)*(.95+.25*n1)+.30*np.exp(-np.maximum(e,0)/.05)*(n2>.35),0,.88)[...,None]; rgb=rgb*(1-grime)+np.array((16,20,24))*grime
tear=np.hypot((wx+.86),(wy-.565)*1.25)-.060-.013*n1; edge=np.clip(1-np.abs(tear-.010)/.009,0,1)[...,None]; rgb=rgb*(1-edge)+np.array((205,218,226))*edge   # ausgerissen: Papierkante, darunter der Lack
a=(a*np.clip(tear/.002,0,1)).astype(np.uint8)
cv2.imwrite('sticker.png',np.dstack([rgb.clip(0,255),a]).astype(np.uint8))
