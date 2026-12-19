from WriteFonts import *
from hashlib import sha256
from multiprocessing import get_context
import json,unicodedata as ud
def checksum(d):return sha256(d).hexdigest()
def readfonts(path):
 d=path.read_bytes()
 return {buf[5:4+buf[4]].decode():buf for _,t,buf,_ in tags(d)if t==75}
class Outline(Pen):
 def __init__(self,gs,scale):
  BasePen.__init__(self,gs);self.s=scale;self.b=Bits();self.b.put(0x20,8);self.first=True
 def xy(self,p):return round(p[0]*self.s),round(-p[1]*self.s)
 def _moveTo(self,p):
  x,y=self.xy(p);n=width(x,y);need(n<=31,'Move overflow')
  self.b.put(13 if self.first else 1,6);self.b.put(n,5);self.b.put(x,n);self.b.put(y,n)
  if self.first:self.b.put(1,2)
  self.first=False;self.x=x;self.y=y;self.start=(x,y)
 def line(self,x,y):
  dx,dy=x-self.x,y-self.y
  if dx==dy==0:return
  n=width(dx,dy)
  if n>17:self.line(self.x+dx//2,self.y+dy//2);self.line(x,y);return
  self.b.put(3,2);self.b.put(n-2,4)
  if dx and dy:
   self.b.put(1,1);self.b.put(dx,n);self.b.put(dy,n)
  else:
   self.b.put(int(bool(dy)),2);self.b.put(dx or dy,n)
  self.x=x;self.y=y
 def finish(self):
  self.b.put(0,6)
  return self.b.finish()
def makefont(file):
 name=file.stem[3:]
 s=sc[name];e=en[name]
 assert s[2:]==e[2:] and u16(e,0)==int(file.stem[:2])
 hdr,glyphs,codes0,layout,adv0,rects,kern=unpack(e)
 f=TTFont(file);cmap=f.getBestCmap();gs=f.getGlyphSet();scale=20480/f['head'].unitsPerEm
 assert 'glyf' in f and 'fvar' not in f
 orig=dict(zip(codes0,zip(glyphs,adv0,rects)))
 codes=sorted(set(orig)|{i for i in cmap if 32<=i<65535 and not 0xd800<=i<=0xdfff})
 assert len(codes)<65536 and len(kern)==2
 output=[];adv=[];boundsList=[];clamps=[]
 for c in codes:
  if c in orig:
   shape,a,box=orig[c]
  else:
   g=gs[cmap[c]];pen=Outline(gs,scale);g.draw(pen)
   shape=pen.finish();box=b'\x08\x00'
   if pen.first and 0xf900<=c<=0xfaff:
    canon=ud.normalize('NFKC',chr(c))
    if len(canon)==1 and ord(canon) in cmap and ord(canon)!=c:
     g=gs[cmap[ord(canon)]];pen=Outline(gs,scale);g.draw(pen);shape=pen.finish()
   a=round(g.width*scale)
   if a>32767:clamps.append((hex(c),a));a=32767
   assert a>=0
  output.append(shape);adv.append(a);boundsList.append(box)
 n=len(codes);off=[4*(n+1)]
 for g in output:off.append(off[-1]+len(g))
 head=bytearray(s[:len(hdr)]);head[2]|=8;struct.pack_into('<H',head,len(head)-2,n)
 result=(head+struct.pack('<%dI'%(n+1),*off)+b''.join(output)+struct.pack('<%dH'%n,*codes)+layout[-6:]+struct.pack('<%dh'%n,*adv)+b''.join(boundsList)+kern)
 h,shapes,rc,_,widths,_,_=unpack(result)
 assert list(rc)==codes and shapes==output and widths==adv
 (out/file.stem).write_bytes(result)
 print(name,n,len(result),clamps,checksum(result)[:10],flush=True)
 return dict(name=file.name,glyphs=n,ttf=checksum(file.read_bytes()),tag=checksum(result),clampedWidths=clamps)
def build():
 source=rawSC.read_bytes()
 rebuilt=bytearray(source[:22]);newNames=set()
 for start,t,b,end in tags(source):
  name=b[5:4+b[4]].decode() if t==75 else ''
  if name in files:
   assert name not in newNames
   newNames.add(name);tag=(out/files[name].stem).read_bytes()
   rebuilt+=struct.pack('<HI',75*64+63,len(tag))+tag
  elif name in en:
   # Preserve SC linkage IDs even for the second currency binding.
   tag=b[:2]+en[name][2:]
   rebuilt+=struct.pack('<HI',75*64+63,len(tag))+tag
  else:rebuilt+=source[start:end]
 assert newNames==set(files)
 struct.pack_into('<I',rebuilt,4,len(rebuilt))
 assert len([t for _,t,_,_ in tags(rebuilt) if t==75])==21
 (out/'gfxfontlib_chinese_simplified.gfx').write_bytes(rebuilt)
 print('Built',len(rebuilt),checksum(rebuilt))
if __name__=='__main__':
 root=Path(sys.argv[1]);out=Path(sys.argv[2]);out.mkdir(exist_ok=True)
 rawSC=Path('base/gfxfontlib_chinese_simplified.gfx');rawEN=Path('base/gfxfontlib_efigs.gfx')
 for line in Path('base.sha256').read_text().splitlines():
  hashcode,name=line.split()
  assert checksum(Path(name).read_bytes())==hashcode
 sc=readfonts(rawSC);en=readfonts(rawEN)
 files={p.stem[3:]:p for p in sorted(root.glob('*.ttf'))}
 assert len(files)==11
 with get_context("fork").Pool(6) as pool:report=pool.map(makefont,files.values())
 (out/'report.json').write_text(json.dumps(report,indent=2))
 build()
