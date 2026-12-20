from pathlib import Path
import json
from PIL import Image,ImageDraw,ImageFont
p=Path(__file__).parent
a=p/'assets';a.mkdir(exist_ok=True)
def font(n,b=False):return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans'+('-Bold' if b else '')+'.ttf',n)
def paint(name,sub,rows):
 im=Image.new('RGB',(1280,628),'#19232f');d=ImageDraw.Draw(im)
 # Original design, a satin blue rack chassis and acid-green legend-strip.
 for y in range(628):
  k=3 if y%5==0 else 0
  d.line((0,y,1280,y),fill=(28+k,42+k,58+k))
 d.rounded_rectangle((12,2,1267,37),radius=6,fill='#b9cc78',outline='#e3f0b0')
 d.text((25,19),'MODUX HERITAGE  /  A4000',font=font(22,True),anchor='lm',fill='#24351d')
 d.text((1250,19),sub,font=font(19,True),anchor='rm',fill='#24351d')
 for i,y in enumerate([45,196,346,497]):
  d.rounded_rectangle((13,y-5,1267,y+116),radius=10,fill='#263747',outline='#59778e',width=2)
  for x in [320,640,960]:d.line((x,y+8,x,y+104),fill='#42576c')
 # small mechanical highlights, no false LEDs or LCD content.
 out=a/f'{name.lower()}.png';im.save(out,optimize=True)
 return out.name
def cell(n):
 if n is None:return {'widget':'empty'}
 return {'param':n,'widget':'knob' if n=='Master' or n.startswith('Encoder') else 'switch'}
pages=[]
for name,sub,controls in [
 ('PLAY','PERFORMANCE / ENCODERS',['Master','Encoder 1','Encoder 2','Encoder 3','Encoder 4','Encoder 5','Audition','Panic','Play','Edit','Disk','Utility','F1','F2','F3','F4']),
 ('PANEL','FRONT PANEL / SECONDARY KEYS',['Encoder 1','Encoder 2','Encoder 3','Encoder 4','Encoder 5','Push 1','Push 2','Push 3','Push 4','Push 5','F5','F6','Command','Assignable','Rec','Audition'])
]:
 pages.append({'name':name,'background':paint(name,sub,[]),'controls':[cell(n) for n in controls]})
ui={'kit':{'theme':'cyan','accent':'ffb9cc78'},'style':{'background':'ff19232f','accent':'ffb9cc78','text':'fff5f8ee','muted':'ffcadbd6'},'qlinkGroups':'rows','pages':pages}
(p/'ui.json').write_text(json.dumps(ui,indent=2))
