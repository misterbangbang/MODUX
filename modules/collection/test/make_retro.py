#!/usr/bin/env python3
"""Generate original MODUX artwork, never copies a third-party GUI.
Usage: python make_retro.py --sdk /path/to/modux_sdk --inputs /path/to/input --out /path/to/output
inputs/{claw,mfm}/{ui.json,params.json}; outputs/{claw,mfm}/Plugin Skins.
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
import json, math, random, argparse, subprocess, sys
ap=argparse.ArgumentParser()
ap.add_argument('--sdk',type=Path,required=True);ap.add_argument('--inputs',type=Path,required=True);ap.add_argument('--out',type=Path,required=True)
a=ap.parse_args()
fonts=a.sdk/'tools/fonts'
W,H=1280,628
SS=2
P={
'flanger':dict(accent=(111,210,194),bright=(215,250,242),bg=(23,34,36),panel=(31,45,46),edge=(77,101,103),plate=(35,56,59),fg=(229,239,238),muted=(191,209,209),title='TAL FLANGER',subtitle='STEREO MODULATION  /  VST2 x86',kit='cyan'),
'tube':dict(accent=(240,170,86),bright=(255,225,164),bg=(28,25,24),panel=(44,36,32),edge=(105,78,59),plate=(61,43,33),fg=(245,235,219),muted=(222,195,162),title='TAL TUBE',subtitle='TUBE SATURATION  /  VST2 x86',kit='amber'),
'use':dict(accent=(158,220,124),bright=(220,247,205),bg=(23,34,32),panel=(31,45,41),edge=(77,101,83),plate=(35,56,46),fg=(229,239,222),muted=(191,209,187),title='TAL USE',subtitle='SHELF EQ  /  VST2 x86',kit='lime'),
'ambience':dict(accent=(161,171,242),bright=(226,228,255),bg=(27,29,43),panel=(38,40,59),edge=(85,89,121),plate=(45,50,73),fg=(232,235,249),muted=(190,195,222),title='AMBIENCE',subtitle='REVERBERATION  /  VST2 x86',kit='cyan')
}

def font(sz,weight='Regular'):return ImageFont.truetype(str(fonts/f'TitilliumWeb-{weight}.ttf'),int(sz*SS))
def txt(d,xy,s,sz,fill,weight='Regular',anchor=None):d.text(tuple(int(x*SS) for x in xy),s,font=font(sz,weight),fill=fill,anchor=anchor)
def box(x,y,w,h):return tuple(int(v*SS) for v in (x,y,x+w,y+h))
def line(d,coords,fill,width=1):d.line([(int(x*SS),int(y*SS)) for x,y in coords],fill=fill,width=max(1,int(width*SS)),joint='curve')
def ellipse(d,x,y,w,h,fill=None,outline=None,width=1):d.ellipse(box(x,y,w,h),fill=fill,outline=outline,width=int(width*SS))
def rr(d,x,y,w,h,rad,fill,outline=None,width=1):d.rounded_rectangle(box(x,y,w,h),int(rad*SS),fill=fill,outline=outline,width=int(width*SS))
def rgb(c,k):return tuple(max(0,min(255,round(v*k))) for v in c)
def grad(im,rect,a,b):
 d=ImageDraw.Draw(im);x,y,w,h=rect
 for j in range(h*SS+1):
  t=j/(h*SS);c=tuple(round(a[i]*(1-t)+b[i]*t) for i in range(3));d.line((x*SS,y*SS+j,(x+w)*SS,y*SS+j),fill=c)
def screw(d,x,y,p):
 ellipse(d,x-6,y-6,12,12,fill=(16,18,17),outline=rgb(p['edge'],1.15))
 line(d,[(x-3,y+3),(x+3,y-3)],rgb(p['edge'],1.5),1)
def title_mark(d,x,y,p,k,scale=1):
 if k=='claw':
  # three abstract claw-cut slashes, original decorative mark
  for i in range(3):
   q=x+i*19*scale
   d.polygon([(int(u*SS),int(v*SS)) for u,v in [(q,y+48*scale),(q+7*scale,y+7*scale),(q+17*scale,y),(q+13*scale,y+30*scale)]],fill=p['accent'])
 else:
  # graphic of four interacting feedback paths, not a meter
  for i in range(4):
   ellipse(d,x+i*11*scale,y+i*7*scale,(49-i*4)*scale,(36-i*3)*scale,outline=rgb(p['accent'],1-i*.11),width=max(1,2*scale))
def motif(d,k,p,x,y,w,h):
 c=p['accent']; muted=rgb(c,.45)
 line(d,[(x,y+h/2),(x+w,y+h/2)],p['edge'],1)
 if k=='ambience':
  for j in range(25):
   q=j/24
   line(d,[(x+q*w,y+h/2),(x+q*w,y+h/2-h*.44*math.exp(-4*q))],c,2)
 elif k=='use':
  pts=[(x+i*w/200,y+h*.63-h*.25/(1+math.exp(-(i/200-.47)*18))) for i in range(201)]
  line(d,pts,muted,5);line(d,pts,c,2)
 elif k=='tube':
  pts=[(x+i*w/200,y+h/2-h*.37*math.tanh(2.4*math.sin(4*math.pi*i/200))) for i in range(201)]
  line(d,pts,muted,5);line(d,pts,c,2)
 else:
  for j in range(2):
   pts=[(x+i*w/200,y+h/2-h*.25*math.sin(4*math.pi*i/200+j*1.1)) for i in range(201)]
   line(d,pts,muted if j else c,2)
def background(k,hero,out):
 p=P[k];im=Image.new('RGB',(W*SS,H*SS),p['bg'])
 grad(im,(0,0,W,H),rgb(p['bg'],1.28),rgb(p['bg'],.74))
 d=ImageDraw.Draw(im);rng=random.Random(137 if k=='claw' else 241)
 # subtle brushed rack metal, deterministic
 for yy in range(0,H*SS,2):
  v=rng.randint(-6,5);base=rgb(p['bg'],.95 if yy>80 else 1.15)
  d.line((0,yy,W*SS,yy),fill=tuple(max(0,min(255,n+v)) for n in base))
 rr(d,8,6,1264,616,8,rgb(p['bg'],1.02),p['edge'],1)
 # Header short enough not to intersect controls.
 rr(d,15,12,1250,23,4,rgb(p['plate'],.86),rgb(p['edge'],.8))
 txt(d,(28,24),'MODUX',16,p['accent'],'Bold',anchor='lm')
 txt(d,(106,24),p['title'],16,p['fg'],'SemiBold',anchor='lm')
 txt(d,(1244,24),'32-BIT VST',13,p['muted'],'SemiBold',anchor='rm')
 # Controls: frame each existing row. Q-Link locations are unchanged.
 for r,y in enumerate((45,196,346,497)):
  if hero and r>=2:break
  rr(d,15,y-11,1250,126,8,rgb(p['panel'],.91),rgb(p['edge'],.78),1)
  line(d,[(28,y-7),(1250,y-7)],rgb(p['edge'],.72))
  for col in range(1,4):line(d,[(col*320,y-1),(col*320,y+101)],rgb(p['edge'],.56))
 if hero:
  rr(d,15,335,1250,278,10,rgb(p['plate'],.91),p['edge'],1.5)
  grad(im,(30,349,1220,250),rgb(p['plate'],1.11),rgb(p['plate'],.65))
  d=ImageDraw.Draw(im)
  for x,y in [(28,348),(1251,348),(28,600),(1251,600)]:screw(d,x,y,p)
  # logo and actual product name; no fake editor or live controls
  pass
  if k=='claw':
   txt(d,(183,404),p['title'],98,p['fg'],'Black')
   txt(d,(192,518),p['subtitle'],23,p['accent'],'SemiBold')
  else:
   txt(d,(65,393),p['title'],64,p['fg'],'Black')
   txt(d,(70,485),p['subtitle'],25,p['accent'],'SemiBold')
  line(d,[(715,372),(715,574)],rgb(p['edge'],1.05),1.4)
  motif(d,k,p,755,380,445,190)
 im.resize((W,H),Image.Resampling.LANCZOS).save(out,optimize=True)
def knob_strip(k,out,frames=127,size=96):
 p=P[k];N=size*SS;native=77;strip=Image.new('RGBA',(native,native*frames))
 base=Image.new('RGBA',(N,N));d=ImageDraw.Draw(base)
 cx=cy=size/2
 # Scalloped rubber collar, beveled metal face, engraved ticks.
 for i in range(31):
  theta=math.radians(135+i*9)
  x1=cx+41*math.cos(theta);y1=cy+41*math.sin(theta)
  x2=cx+45*math.cos(theta);y2=cy+45*math.sin(theta)
  line(d,[(x1,y1),(x2,y2)],rgb(p['muted'],.65),1.1 if i%5 else 1.8)
 ellipse(d,10,10,76,76,fill=(12,15,14,255),outline=rgb(p['edge'],1.3),width=1)
 for i in range(22):
  t=i/22;ellipse(d,12+i*.45,12+i*.45,72-i*.9,72-i*.9,fill=tuple(int(40+(1-t)*35+x) for x in (4,6,4))+(255,))
 # metallic disk with vertical shading
 mask=Image.new('L',(N,N),0);ImageDraw.Draw(mask).ellipse(box(22,22,52,52),fill=255)
 face=Image.new('RGBA',(N,N));fd=ImageDraw.Draw(face)
 for y in range(N):
  t=(y/SS-22)/52;t=max(0,min(1,t));v=round(89-37*t)
  tint=(v,v+10,v+3,255) if k=='claw' else (v+12,v+3,v-6,255)
  fd.line((0,y,N,y),fill=tint)
 face.putalpha(mask);base.alpha_composite(face)
 d=ImageDraw.Draw(base);ellipse(d,22,22,52,52,outline=(123,130,122,255) if k=='claw' else (141,120,99,255),width=1)
 for i in range(frames):
  t=i/(frames-1);ang=135+270*t
  im=base.copy();d=ImageDraw.Draw(im)
  if t>.001:d.arc(box(4,4,88,88),135,ang,fill=p['accent'],width=3*SS)
  rad=math.radians(ang);pts=[(cx+r*math.cos(rad),cy+r*math.sin(rad)) for r in (16,26)]
  line(d,pts,(250,246,218,255),3.2)
  strip.paste(im.resize((native,native),Image.Resampling.LANCZOS),(0,i*native))
 strip.save(out,optimize=True)
def argb(c):return 'ff'+''.join(f'{v:02x}' for v in c)
def browser_tiles(k,root):
 p=P[k];root.mkdir(parents=True,exist_ok=True)
 s=Image.new('RGB',(540,220),p['bg']);d=ImageDraw.Draw(s)
 rr(d,3,3,264,104,4,p['plate'],p['edge'])
 title_mark(d,13,26,p,k,.8)
 txt(d,(78,12),'MODUX',13,p['accent'],'SemiBold')
 txt(d,(76,31),p['title'],28,p['fg'],'Black')
 txt(d,(78,79),'LEGACY EFFECT',13,p['muted'],'Bold')
 s.resize((270,110),Image.Resampling.LANCZOS).save(root/'soundsmode.png',optimize=True)
 sys.path.insert(0,str(a.sdk/'tools'))
 import skin_art
 s=Image.new('RGB',(128,128),(44,96,55));d=ImageDraw.Draw(s)
 title_mark(d,12,8,p,k,.68)
 skin_art.track_edit_icon(s,str(root/'trackedit.png'))


for k,p in P.items():
 folder=a.out/k;assets=folder/'assets';assets.mkdir(parents=True,exist_ok=True)
 background(k,True,assets/'retro_identity.png')
 knob_strip(k,assets/'retro_knob.png')
 u=json.loads((a.inputs/k/'ui.json').read_text())
 u['kit']={'theme':p['kit'],'accent':argb(p['accent'])}
 u['style']=dict(background=argb(p['bg']),accent=argb(p['accent']),text=argb(p['fg']),muted=argb(p['muted']))
 u['knobImage']='retro_knob.png';u['knobFrames']=127
 for page in u['pages']:
  page['background']='retro_identity.png'
  for control in page['controls']:
   if control['param']=='Quality':control['widget']='switch'
 (folder/'ui.json').write_text(json.dumps(u,indent=2)+'\n')
 skin=folder/'Plugin Skins';skin.mkdir(exist_ok=True)
 subprocess.run([sys.executable,str(a.sdk/'tools/gen_ui.py'),'--params',str(a.inputs/k/'params.json'),'--ui',str(folder/'ui.json'),'--out',str(skin),'--assets-dir',str(assets),'--kit-cache',str(folder/'cache')],check=True)
 import shutil
 for f in assets.glob('*.png'):shutil.copy2(f,skin/f.name)
