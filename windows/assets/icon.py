from PIL import Image,ImageDraw
from pathlib import Path
im=Image.new('RGBA',(1024,1024),(0,0,0,0));d=ImageDraw.Draw(im)
d.rounded_rectangle((22,22,1001,1001),277,'#8CD24E')
for i,h in enumerate([172,382,612,396,218]):
 x=512+(i-2)*143
 d.rounded_rectangle((x-46,512-h//2,x+46,512+h//2),46,'#191919')
im.save(Path(__file__).with_name('mark.ico'),sizes=[(i,i)for i in [16,20,24,32,40,48,64,96,128,256]])
