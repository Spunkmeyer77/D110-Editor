from reportlab.pdfgen import canvas
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.pagesizes import A4
from reportlab.lib.utils import simpleSplit
import os
os.chdir(os.path.dirname(os.path.abspath(__file__)))
for n,f in (('W','Michroma-Regular'),('S','LiberationSans-Regular'),('B','LiberationSans-Bold')): pdfmetrics.registerFont(TTFont(n,f'../Assets/{f}.ttf'))
H=[('0.3.1',['The logo is no longer a link. The store link is in the About window.']),('0.3.0',['The Transistor Labs logo opens the Gumroad store.']),('0.2.0',['Drop-down list of all 258 waves, with number and name, for each of the four partials. On the TONE page click a partial\'s name or the wave display.','Drop-down list of all 256 tones for the selected part: click the display at the top of the TONE page, or a tone on the PARTS page.','Drop-down list of the 64 patches on the PARTS page.']),('0.1.0',['First version.','TONE page: all 58 settings of each partial, structures, envelopes, copy and paste.','RANDOM and UNDO, the same as in UNIT D110.','PARTS page: the whole patch on one screen, with reverb and master tune.','RHYTHM page: sound, level, pan and output for each of the 85 keys.','MEMORY page: read, save, open and send the 64 patches, 128 timbres and 64 tones.','Opens and saves .syx files. Single sounds load on the selected part.','WRITE stores a tone, timbre or patch in the D-110, and always asks first.','Settings are saved with your project.','AU, VST3 and standalone app for Mac.'])]
w,h=A4; c=canvas.Canvas('D110-Editor-Update-History.pdf',pagesize=A4); c.setTitle('D110 EDITOR Update History')
def head():
    c.setFillColorRGB(.09,.1,.1); c.rect(0,h-110,w,110,0,1); c.setFillColorRGB(.3,.71,.94); c.setFont('W',26); c.drawString(50,h-62,'D110 EDITOR'); c.setFillColorRGB(1,1,1); c.setFont('S',13); c.drawString(50,h-86,'Update history   |   Transistor Labs'); return h-150
y=head()
for v,items in H:
    L=[simpleSplit(f'{i}. {t}','S',11.5,w-120) for i,t in enumerate(items,1)]; need=34+sum(16*len(x)+5 for x in L)
    if y-need<50: c.showPage(); y=head()
    c.setFillColorRGB(.05,.4,.65); c.setFont('B',16); c.drawString(50,y,f'Version {v}'); y-=26; c.setFillColorRGB(.1,.1,.1); c.setFont('S',11.5)
    for x in L:
        for q in x: c.drawString(60,y,q); y-=16
        y-=5
    y-=14
c.save()
