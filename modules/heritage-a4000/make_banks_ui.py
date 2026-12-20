from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import json
p=Path(__file__).parent;a=p/'assets';a.mkdir(exist_ok=True)
def font(n,b=False):return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans'+('-Bold' if b else '')+'.ttf',n)
im=Image.new('RGB',(1280,628),'#17232d');d=ImageDraw.Draw(im)
d.rounded_rectangle((14,3,1265,38),radius=6,fill='#b9cc78')
d.text((28,20),'MODUX HERITAGE  /  A4000',font=font(22,True),anchor='lm',fill='#24351d')
d.text((1250,20),'INSTRUMENT LIBRARY',font=font(19,True),anchor='rm',fill='#24351d')
d.rounded_rectangle((13,40,1267,162),radius=10,fill='#263747',outline='#59778e',width=2)
for x in [320,640,960]:d.line((x,49,x,154),fill='#42576c')
groups=[('KEYS',['Electric Keys','FM Keys','Drawbar Organ']),('BASS',['Analog Bass','Sub Bass']),('MALLETS',['Marimba','Glass Bells']),('TEXTURES',['Soft Pad','Slow Strings','String Pluck'])]
for i,(title,names) in enumerate(groups):
 x=19+i*315
 d.rounded_rectangle((x,185,x+295,487),radius=12,fill='#16251d',outline='#8cae65',width=2)
 d.text((x+19,217),title,font=font(25,True),fill='#b9cc78')
 d.line((x+18,251,x+277,251),fill='#4b6545',width=2)
 for j,name in enumerate(names):
  d.text((x+19,279+j*56),name,font=font(21),fill='#e8f0d7')
d.text((31,518),'Select Instrument above, or browse the MPC factory preset bank.',font=font(24,True),fill='#e8f0d7')
d.text((31,567),'Factory Waves: choose an oscillator on the WAVES page.',font=font(21),fill='#a8bdc9')
im.save(a/'banks.png',optimize=True)
ui=json.loads((p/'ui.json').read_text())
ui['pages']=[v for v in ui['pages'] if v['name']!='BANKS']
ui['pages'][0]['name']='WAVES'
ui['pages'].insert(0,{'name':'BANKS','background':'banks.png','controls':[{'param':'Instrument','widget':'knob','overlay':'menu'},{'param':'Master','widget':'knob'},{'param':'Panic','widget':'switch'},{'widget':'empty'}]+[{'widget':'empty'}]*12})
(p/'ui.json').write_text(json.dumps(ui,indent=2))
