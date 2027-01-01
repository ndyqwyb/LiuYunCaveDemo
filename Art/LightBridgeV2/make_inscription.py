"""Build a seamless packed engraving mask for the 2.4 m wide ribbon. Pillow + numpy."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter
import numpy as np
import math, random
out=Path(__file__).resolve().parent
W,H=1024,4096
rng=random.Random(8321)
gold,cloud,ink=[Image.new('L',(W,H)) for _ in range(3)]
g,c,t=[ImageDraw.Draw(q) for q in (gold,cloud,ink)]
def path(d,p,col,w):
    for dy in (-H,0,H):
        d.line([(round(x),round(y+dy)) for x,y in p],col,width=w,joint='curve')
def bez(p):
    return [tuple(np.dot([(1-u)**3,3*u*(1-u)**2,3*u*u*(1-u),u**3],p)) for u in np.linspace(0,1,70)]
def brush(p,thick,col):
    p=np.asarray(p)
    q=np.gradient(p,axis=0)
    v=np.stack([-q[:,1],q[:,0]],1)/np.maximum(np.linalg.norm(q,axis=1)[:,None],.001)
    v*=np.power(np.sin(np.linspace(0,np.pi,len(p))),.82)[:,None]*thick/2
    for dy in (-H,0,H):
        c.polygon([tuple(a) for a in np.concatenate([p+v,(p-v)[::-1]])+[0,dy]],col)
# Fine warp threads framing paired curling waves.
for x,w,b in [(13,3,126),(24,4,198),(39,3,110),(126,4,150),(143,12,255),(385,8,241)]:
    for px in (x,W-x):path(g,[(px,0),(px,H)],b,w)
for side in [0,1]:
    for j in range(16):
        def ornate(P,w,b):
            path(g,[(W-x if side else x,y+256*j) for x,y in P],b,w)
        for y in [0,128]:
            p=bez([(112,y-80),(111,y-31),(32,y-20),(38,y+9)])+bez([(38,y+9),(48,y+53),(98,y+41),(112,y+48)])
            ornate(p,7,212)
            ornate(bez([(99,y-33),(78,y-10),(36,y+7),(84,y+14)]),5,183)
        ornate([(110,90),(101,81),(110,72),(119,81),(110,90)],4,202)
# Three staggered seal columns. Eight-stroke grids interspersed with negative space.
shapes=[
    ['061606000660','03436365','222442','260666'],
    ['006066063626','02525414','161436','3032'],
    ['060040424664','1214222000','26565262','0444'],
    ['001016360606','03636366','606242','204042'],
    ['001016062606','305050625232','34364666','0333'],
    ['060000604042','220242626646','04343616'],
    ['000620222404','606646443440','163636','123212'],
    ['060014041440','206064242646','121436','5262'],
    ['002026066660','022262','044442'],
    ['002060624246','0636321202','041416','6466'],
    ['060060644442','161212324042','262466'],
    ['100006464462','3050521202','262442','6064']
]
# Orthogonal stylised pseudo-seal script, with an occasional solid inset diamond.
for lane,x in enumerate([264,512,760]):
    for j in range(4):
        y=1024*j+lane*310+rng.randrange(-100,90)
        for k in range(rng.choice([2,3,3,4])):
            if lane==1 and j==1:break
            opacity=rng.randint(120,242)
            width=rng.choice([16,18,20,22])
            flip=rng.choice([-1,1])
            glyph=rng.choice(shapes)
            for code in glyph:
                a=[(x+(int(i)-3)*24*flip,y+(int(jj)-3)*24) for i,jj in zip(code[::2],code[1::2])]
                p=[a[0]]
                for px,py in a[1:]:
                    if p[-1][0]!=px and p[-1][1]!=py:p.append((px,p[-1][1]))
                    p.append((px,py))
                path(t,p,opacity,width)
                for px,py in p:
                    v=width//2
                    for dy in [-H,0,H]:t.rectangle((px-v,py+dy-v,px+v,py+dy+v),opacity)
            y+=rng.randint(206,239)
        path(t,[(x,y-64),(x+12,y-52),(x,y-40),(x-12,y-52),(x,y-64)],151,5)
# Broad tapered cloud scrolls, with a hairline echo on the trailing edge.
for j in range(4):
    s=1 if j%2==0 else -1
    h=1024*j+rng.randint(-155,155)
    def sweeping(p,w,b):
        brush([(512+s*x,h+y) for x,y in p],w,b)
    p=bez([(-380,-420),(-120,-315),(-329,-44),(71,97)])+bez([(71,97),(280,170),(182,490),(391,572)])
    sweeping(p,47,141)
    sweeping([(x+30,y-31) for x,y in p],10,204)
    sweeping([(x-18,y+25) for x,y in p],6,163)
    q=bez([(-346,432),(-54,370),(129,-75),(276,-117)])+bez([(276,-117),(376,-148),(346,15),(249,-16)])+bez([(249,-16),(184,-42),(258,-115),(291,-62)])
    sweeping(q,38,191)
    sweeping([(x+12,y-24) for x,y in q],7,197)
    sweeping(bez([(-324,389),(-291,366),(-158,248),(-190,143)]),18,96)
    sweeping(bez([(-161,-184),(-56,-16),(110,-51),(245,-443)]),21,150)
for i in range(225):
    x,y=rng.randrange(158,864),rng.randrange(0,H)
    r=rng.randint(1,5)
    c.polygon([(x-r,y),(x,y-r*2),(x+r,y),(x,y+r*2)],rng.randrange(110,242))
randomness=np.random.default_rng(194)
def noise(w):
    a=randomness.random((w*4,w),dtype='f')
    a[-1]=a[0]
    return np.asarray(Image.fromarray(a).resize((W,H),Image.Resampling.BICUBIC))
def wear(layer,n):
    a=np.asarray(layer,dtype='f')
    grain=noise(14)*.3+noise(65)*.4+noise(310)*.3
    return Image.fromarray(np.clip(a*(1-n*np.clip((.68-grain)*2,0,.95)),0,255).astype('uint8')).filter(ImageFilter.GaussianBlur(.82))
gold,cloud,ink=wear(gold,.18),wear(cloud,.65),wear(ink,.88)
Image.merge('RGB',(gold,cloud,ink)).save(out/'T_LY_LightBridge_V2.png')
