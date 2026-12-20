from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import json,math
p=Path(__file__).parent
a=p/'assets'
def font(n,b=False):return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans'+('-Bold' if b else '')+'.ttf',n)
im=Image.new('RGB',(1280,628),'#17232d');d=ImageDraw.Draw(im)
d.rounded_rectangle((14,3,1265,38),radius=6,fill='#b9cc78')
d.text((28,20),'MODUX HERITAGE  /  A4000',font=font(22,True),anchor='lm',fill='#24351d')
d.text((1250,20),'FACTORY WAVE BANK',font=font(19,True),anchor='rm',fill='#24351d')
d.rounded_rectangle((13,40,1267,162),radius=10,fill='#263747',outline='#59778e',width=2)
for x in [320,640,960]:d.line((x,49,x,154),fill='#42576c')
# A readable native-instrument front panel, with a large schematic display.
d.rounded_rectangle((18,184,1262,610),radius=16,fill='#263747',outline='#59778e',width=2)
d.rounded_rectangle((45,210,1235,487),radius=12,fill='#15251d',outline='#8cae65',width=2)
d.text((65,230),'A4000  /  INTERNAL WAVEFORMS',font=font(24,True),fill='#b9cc78')
names=['SINE','SAW UP','SQUARE','TRIANGLE','PULSE 3']
for i,name in enumerate(names):
 x=68+i*233
 d.rounded_rectangle((x,285,x+207,451),radius=8,outline='#4b6545',width=2)
 d.text((x+103,425),name,font=font(21,True),anchor='mm',fill='#dae8ae')
 pts=[]
 for j in range(160):
  phase=j/79.5%1
  v=[math.sin(phase*2*math.pi),2*phase-1,1 if phase<.5 else -1,1-4*abs(phase-.5),1 if phase<.22 else -1][i]
  pts.append((x+24+j,354-v*44))
 d.line((x+20,354,x+187,354),fill='#30452c')
 d.line(pts,fill='#b9cc78',width=3)
d.text((66,516),'SELECT A PRESET ABOVE  •  PLAY FROM MIDI PADS OR KEYS',font=font(24,True),fill='#e8f0d7')
d.text((66,567),'PLAY and PANEL tabs: original sampler controls',font=font(21),fill='#a8bdc9')
im.save(a/'home.png',optimize=True)
ui=json.loads((p/'ui.json').read_text())
ui['pages'].insert(0,{'name':'PRESETS','background':'home.png','controls':[{'param':'Preset','widget':'knob','overlay':'menu'},{'param':'Master','widget':'knob'},{'param':'Panic','widget':'switch'},{'widget':'empty'}]+[{'widget':'empty'}]*12})
(p/'ui.json').write_text(json.dumps(ui,indent=2))
