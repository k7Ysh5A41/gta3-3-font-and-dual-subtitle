# Rebuild the optional artwork with Python, cairosvg and Pillow. Run in source/.
import math,random,io,cairosvg
from PIL import Image
random.seed(639)
R=random.uniform
def rect(x,y,w,h,c,a=1):return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{c}" opacity="{a}"/>'
def path(d,c,a=1):return f'<path d="{d}" fill="{c}" opacity="{a}"/>'
def grad(id,stops,h=False):
 return f'<linearGradient id="{id}" x2="{int(h)}" y2="{int(not h)}">'+''.join(f'<stop offset="{v}" stop-color="{c}" stop-opacity="{a}"/>' for v,c,a in stops)+'</linearGradient>'
def svg(w,h,b,n):return Image.open(io.BytesIO(cairosvg.svg2png(bytestring=f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}">{b}</svg>'.encode(),scale=n)))
s=grad('sky',[(0,'#593580',1),(.27,'#bd518e',1),(.62,'#ff8b86',1),(.81,'#ffc07e',1),(1,'#ffeb96',1)])+grad('sea',[(0,'#fd7f8a',1),(.2,'#b25694',1),(.62,'#573d88',1),(1,'#2f2867',1)])+grad('sun',[(0,'#fffcd0',1),(.58,'#ffdf8c',1),(1,'#ff9f78',1)])
s+=rect(0,0,712,152,'url(#sky)')+'<circle cx="510" cy="99" r="66" fill="url(#sun)"/>'
for i in range(40):
 x=R(207,734);y=R(2,99);w=R(12,125);h=R(.5,4)
 s+=path(f'M{x} {y}l{w*.33} {-h}l{w*.67} {h}Z','#ffcb9a',R(.06,.31))
for x,y,q in [(415,40,1),(399,50,.6),(432,58,.72),(548,23,.48),(559,28,.32)]:
 s+=f'<g transform="translate({x} {y}) scale({q})">'+path('M-10 -4Q-2 -4 0 0 Q4 -6 11 -5 Q4 -3 0 2Q-5 -3 -10 -4','#4a2859')+'</g>'
for layer,(col,base) in enumerate([('#b0537e',108),('#703978',119),('#36245b',132)]):
 x=210
 while x<716:
  w=random.randint(6,21)
  y=int(base-R(0,25)+max(0,28-abs(x-510)*.39))
  if layer==1 and 322<x<432:y-=random.randint(4,38)
  if layer==2 and 547<x<600:y-=random.randint(10,49)
  s+=rect(x,y,w,153-y,col)
  if random.random()<.65:s+=rect(x+w*.25,y-4,w*.48,4,col)
  if y<96:s+=rect(x+2,y-12,.75,12,col)
  if layer>0:
   s+=rect(x+w-1.4 if x<500 else x,y,1.4,148-y,'#ff9a83',.55)
   for j in range(y+3,144,4):
    for k in range(x+2,x+w-2,4):
     if random.random()<.32:s+=rect(k,j,1.8,1.15,random.choice(['#ffbf87','#fb79a2','#8fe6d5']),R(.3,1))
  x+=w-1
s+=path('M242 130L345 137L445 145L539 147L630 137L712 143V154H242Z','#291e50')+rect(0,152,712,36,'url(#sea)')
for i in range(262):
 y=R(152,188);x=R(270,730) if i>75 else random.gauss(506,18)
 s+=rect(x,y,R(2,20),R(.3,1.2),'#ffdc97' if abs(x-509)<31 else random.choice(['#ff7eaa','#ffcf96','#231c58']),R(.17,.77))
def palm(x,y,q,lean,col):
 z=path(f'M-2 0 Q{lean*.8} 64 {lean-6} 161H{lean+7}Q{lean*.8+4} 75 2 0Z',col)
 for angle,w,ht in [(-147,49,15),(-116,54,15),(-75,42,18),(-36,62,21),(3,66,25),(30,48,18),(66,44,18),(116,48,23),(144,65,25),(175,67,17)]:
  angle+=R(-7,7)
  sign=1 if -90<angle<90 else -1
  def mid(t):return -ht*4*t*(1-t)
  a=path(f'M0 0Q{w/2} {-2*ht-2.5} {w} 0Q{w/2} {-2*ht+3} 0 0',col)
  for j in range(1,24):
   t=j/25;xx=t*w;hh=mid(t);l=math.sin(t*math.pi)**.64*R(9,18)
   a+=path(f'M{xx-1.5} {hh}q{l*.76} {l*.56} {l*.8} {l} Q{xx+6} {hh+4} {xx+2.5} {mid(t+.04)-.5}Z',col)
  z+=f'<g transform="rotate({angle}) scale(1,{sign})">{a}</g>'
 return f'<g transform="translate({x},{y}) scale({q})">{z}</g>'
for x,y,q,l in [(295,75,.47,-28),(333,93,.32,-40),(415,113,.25,-36),(599,102,.31,40),(686,75,.69,35),(614,67,.74,49),(656,20,1.17,43),(266,25,1.1,-56)]:
 s+=palm(x,y,q,l,'#1c173e')
s+=path('M566 188Q584 180 606 181L658 168L712 167V188Z','#1c173e')
for i in range(140):
 x=R(587,722);y=183-(x-589)*.13
 s+=path(f'M{x} {y+3}q{R(-6,3)} -5 {R(-12,10)} {-R(7,16)} L{x+5} {y+3}Z','#1c173e')
s+=grad('shade',[(0,'#281938',1),(.24,'#281938',1),(.4,'#281938',.85),(.55,'#281938',.25),(.68,'#281938',0),(1,'#281938',0)],True)+rect(0,0,712,188,'url(#shade)')
svg(712,188,s,3).convert('RGB').save('Coast.bmp')
