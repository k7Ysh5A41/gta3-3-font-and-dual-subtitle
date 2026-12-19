# Local font writer. Only the supplied build's three DefineFont3 libraries.
from pathlib import Path
import struct,sys,subprocess,time,os,math
ROOT=Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT/'tools/fonttools.zip'))
from fontTools.ttLib import TTFont
from fontTools.pens.basePen import BasePen
LIBS={'EN':b'gfxfontlib_efigs','ZH-CN':b'gfxfontlib_chinese_simplified','ZH-TW':b'gfxfontlib_chinese_traditional'}
def need(ok,msg):
 if not ok:raise ValueError(msg)
def u16(b,i):return struct.unpack_from('<H',b,i)[0]
def u32(b,i):return struct.unpack_from('<I',b,i)[0]
def width(*v):return max(2,max((i if i>=0 else ~i).bit_length()+1 for i in v))
class Bits:
 def __init__(self):self.val=0;self.n=0;self.buf=bytearray()
 def put(self,i,n):
  self.val=(self.val<<n)|(i&((1<<n)-1));self.n+=n
  while self.n>=8:
   self.n-=8;self.buf.append(self.val>>self.n);self.val&=(1<<self.n)-1
 def finish(self):self.put(0,(-self.n)%8);return bytes(self.buf)
def bounds(x0,x1,y0,y1):
 n=width(x0,x1,y0,y1);need(n<=31,'Rectangle overflow')
 b=Bits();b.put(n,5)
 for i in [x0,x1,y0,y1]:b.put(i,n)
 return b.finish()
class Pen(BasePen):
 def __init__(self,gs,scale):
  super().__init__(gs);self.s=scale;self.b=Bits();self.b.put(0x10,8);self.points=[];self.first=True
 def xy(self,p):
  x,y=round(p[0]*self.s),round(-p[1]*self.s);self.points.append((x,y));return x,y
 def _moveTo(self,p):
  x,y=self.xy(p);n=width(x,y);need(n<=31,'Move overflow')
  self.b.put(3 if self.first else 1,6);self.b.put(n,5);self.b.put(x,n);self.b.put(y,n)
  if self.first:self.b.put(1,1)
  self.first=False;self.x=x;self.y=y;self.start=(x,y)
 def line(self,x,y):
  dx,dy=x-self.x,y-self.y
  if dx==dy==0:return
  n=width(dx,dy)
  if n>17:self.line(self.x+dx//2,self.y+dy//2);self.line(x,y);return
  self.b.put(3,2);self.b.put(n-2,4);self.b.put(1,1);self.b.put(dx,n);self.b.put(dy,n);self.x=x;self.y=y
 def _lineTo(self,p):self.line(*self.xy(p))
 def _qCurveToOne(self,p,q):
  a,b=self.xy(p);x,y=self.xy(q);v=(a-self.x,b-self.y,x-a,y-b);n=width(*v);need(n<=17,'Curve overflow')
  self.b.put(2,2);self.b.put(n-2,4)
  for i in v:self.b.put(i,n)
  self.x=x;self.y=y
 def _closePath(self):self.line(*self.start)
 def _endPath(self):self._closePath()
 def finish(self):
  self.b.put(0,6);x,y=zip(*(self.points or [(0,0)]))
  return self.b.finish(),bounds(min(x),max(x),min(y),max(y))
def tags(d):
 need(d[:4]==b'GFX*' and u32(d,4)==len(d),'Unsupported GFX')
 p=12+(5+4*(d[8]>>3)+7)//8
 while p<len(d):
  a=p;h=u16(d,p);p+=2;n=h&63
  if n==63:n=u32(d,p);p+=4
  need(p+n<=len(d),'Truncated tag')
  yield a,h>>6,d[p:p+n],p+n
  p+=n
  if h>>6==0:break
def unpack(b):
 need(b[2]&132==132,'Expected DefineFont3 with layout and wide codes')
 q=7+b[4];n=u16(b,q-2);w=4 if b[2]&8 else 2
 off=[q+(u32 if w==4 else u16)(b,q+i*w) for i in range(n+1)]
 need(off==sorted(off) and off[0]>=q+(n+1)*w,'Invalid font offsets')
 glyphs=[b[i:j] for i,j in zip(off,off[1:])]
 i=off[-1];codes=struct.unpack_from('<%dH'%n,b,i);j=i+2*n+6
 adv=list(struct.unpack_from('<%dh'%n,b,j));p=j+2*n;rects=[]
 for _ in codes:
  a=p;p+=(5+4*(b[p]>>3)+7)//8;rects.append(b[a:p])
 need(p+2+6*u16(b,p)==len(b),'Unexpected kerning table')
 return b[:q],glyphs,codes,b[i:j],adv,rects,b[p:]
def replace(b,file):
 hdr,glyphs,codes,layout,adv,rects,kern=unpack(b)
 f=TTFont(file);need('glyf' in f and 'fvar' not in f,'Use a static TrueType glyf font')
 cmap=f.getBestCmap();gs=f.getGlyphSet();scale=20480/f['head'].unitsPerEm
 changed=0
 for i,c in enumerate(codes):
  if c not in cmap or c<32 or c==65535:continue
  g=gs[cmap[c]];pen=Pen(gs,scale);g.draw(pen)
  if not pen.points and not chr(c).isspace():continue
  advance=round(g.width*scale)
  if not 0<=advance<=32767:continue
  glyphs[i],rects[i]=pen.finish();adv[i]=advance;changed+=1
 need(changed>0,'No matching characters')
 n=len(codes);w=4 if hdr[2]&8 or sum(map(len,glyphs))+2*(n+1)>65535 else 2
 off=[w*(n+1)]
 for g in glyphs:off.append(off[-1]+len(g))
 hdr=bytearray(hdr)
 if w==4:hdr[2]|=8
 out=bytes(hdr)+struct.pack('<%d%s'%(n+1,'I' if w==4 else 'H'),*off)+b''.join(glyphs)+layout+struct.pack('<%dh'%n,*adv)+b''.join(rects)+kern
 need(unpack(out)[2]==codes,'Code map changed')
 print(file.name,changed,'of',n,'replaced,',n-changed,'original');return out
def rebuild(d,slots):
 out=bytearray();last=0;done=set()
 for a,h,b,end in tags(d):
  if h!=75 or u16(b,0) not in slots:continue
  sid=u16(b,0);need(sid not in done,'Duplicate ID');done.add(sid)
  payload=replace(b,slots[sid]);out+=d[last:a]+struct.pack('<HI',75*64+63,len(payload))+payload;last=end
 need(done==set(slots),'Unknown slot '+str(set(slots)-done))
 out+=d[last:];struct.pack_into('<I',out,4,len(out))
 need([(h,b[:2] if h==75 else b) for _,h,b,_ in tags(out)]==[(h,b[:2] if h==75 else b) for _,h,b,_ in tags(d)],'GFX verification failed')
 return out
def main():
 jobs={}
 for lang in LIBS:
  slots={}
  for f in (ROOT/'Replace'/lang).glob('*.ttf'):
   k=int(f.stem.split('_')[0]);need(k not in slots,'Duplicate font slot');slots[k]=f
  if slots:jobs[lang]=slots
 need(jobs,'Place numbered TTFs under Replace first')
 game=Path(input('Game directory [C:\\PA]: ').strip().strip('"') or r'C:\PA').resolve()
 exe=game/'game_scarlett_master.exe';arc=game/'data.rpf';need(exe.is_file() and arc.is_file(),'Game path invalid')
 work=ROOT/('Build-'+str(time.time_ns()));work.mkdir();names=work/'names.txt';names.touch()
 def cli(*args):
  subprocess.run([str(ROOT/'tools/vicerpf.exe'),'--names',str(names),'--exe',str(exe),*map(str,args)],check=True,cwd=work,env=dict(os.environ,VICERPF_PLUGINS=str(work/'NoPlugins')))
 raw=work/'Raw';edit=work/'Edited'
 cli('extract',arc,'-r','-p','*.gfx','-o',raw)
 for lang,slots in jobs.items():
  files=[p for p in raw.rglob('*.gfx') if LIBS[lang]+b'\0' in p.read_bytes()[:160]]
  need(len(files)==1,'Expected one matching font library for '+lang)
  p=files[0];dest=edit/p.relative_to(raw);dest.parent.mkdir(parents=True,exist_ok=True)
  dest.write_bytes(rebuild(p.read_bytes(),slots))
 print('Edited GFX:',edit)
 cli('mod','check',game,edit)
 if input('Build separate RPF? [Y/N] ').lower()=='y':
  dst=work/'Override';cli('mod','pack',game,edit,'-o',dst)
  need((dst/'data.rpf').is_file(),'Output data.rpf not found')
  verify=work/'Verify';cli('extract',dst/'data.rpf','-r','-p','*.gfx','-o',verify)
  for p in edit.rglob('*.gfx'):need((verify/p.relative_to(edit)).read_bytes()==p.read_bytes(),'Readback failed')
  print('Verified archive:',dst/'data.rpf')
if __name__=='__main__':main()
