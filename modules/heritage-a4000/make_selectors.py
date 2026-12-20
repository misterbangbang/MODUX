from pathlib import Path
import json
from PIL import Image,ImageDraw,ImageFont
p=Path(__file__).parent;a=p/'assets'
def font(n,b=False):return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans'+('-Bold' if b else '')+'.ttf',n)
im=Image.new('RGB',(1280,628),'#182732');d=ImageDraw.Draw(im)
d.rounded_rectangle((14,3,1265,38),radius=6,fill='#b9cc78')
d.text((28,20),'MODUX HERITAGE  /  A4000',font=font(22,True),anchor='lm',fill='#24351d')
d.text((1250,20),'BANK SELECTOR',font=font(19,True),anchor='rm',fill='#24351d')
for y in [40,191]:
 d.rounded_rectangle((13,y,1267,y+122),radius=10,fill='#263747',outline='#59778e',width=2)
 for x in [320,640,960]:d.line((x,y+9,x,y+114),fill='#42576c')
d.rounded_rectangle((18,347,1262,610),radius=14,fill='#15251d',outline='#8cae65',width=2)
d.text((45,378),'1. BANK',font=font(29,True),fill='#b9cc78')
d.text((45,419),'Choose Waves, Keys, Bass, Mallets or Textures.',font=font(24),fill='#e8f0d7')
d.text((45,475),'2. SOUND',font=font(29,True),fill='#b9cc78')
d.text((45,515),'Turn only the matching knob to select a sound in that bank.',font=font(24),fill='#e8f0d7')
d.text((45,570),'If the sample bank cannot load, instrument banks remain silent. Waves still work.',font=font(19),fill='#a8bdc9')
im.save(a/'selectors.png',optimize=True)
ui=json.loads((p/'ui.json').read_text())
ui['pages']=[v for v in ui['pages'] if v['name'] not in ['BANKS','WAVES']]
def knob(n):return {'param':n,'widget':'knob','overlay':'menu'} if n!='Master' else {'param':n,'widget':'knob'}
ui['pages'].insert(0,{'name':'BANKS','background':'selectors.png','controls':[knob(n) for n in ['Bank','Wave','Keys','Bass','Mallets','Textures','Master']]+[{'param':'Panic','widget':'switch'}]+[{'widget':'empty'}]*8})
(p/'ui.json').write_text(json.dumps(ui,indent=2))
