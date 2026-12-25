# Generates the sample images: a gold disc on blue, so that the smoke test can check the pixel in the center.
# pip install pillow pillow-heif pillow-jxl-plugin py7zr qoi tifffile numpy; python generate.py <output dir>
import sys,zipfile,io,struct,numpy as np
from PIL import Image,ImageDraw
import pillow_heif; pillow_heif.register_heif_opener()
import pillow_jxl, py7zr, qoi, tifffile
o=sys.argv[1]+'/'
def pic(bg=(70,130,180)):
    i=Image.new('RGB',(160,120),bg); ImageDraw.Draw(i).ellipse((42,22,118,98),fill=(255,215,0)); return i
i=pic()
i.save(o+'test.png'); i.save(o+'test.jpg',quality=95); i.save(o+'test.webp',lossless=True)
i.save(o+'test.heic',quality=90); i.save(o+'test.avif',quality=90); i.save(o+'test.jxl',lossless=True)
i.save(o+'test.tif'); i.save(o+'test.gif'); i.save(o+'test.bmp'); i.save(o+'test.tga')
qoi.write(o+'test.qoi',np.array(i))
fr=[pic(),pic((180,70,70))]
fr[0].save(o+'anim.png',save_all=True,append_images=fr[1:],duration=200,loop=0)
fr[0].save(o+'anim.webp',save_all=True,append_images=fr[1:],duration=200,loop=0,lossless=True)
a=np.array(i)
row=lambda ch:a[:,:,ch].tobytes()
open(o+'test.psd','wb').write(b'8BPS'+struct.pack('>H6xHIIHH',1,3,120,160,8,3)+struct.pack('>IIIH',0,0,0,0)+row(0)+row(1)+row(2))
open(o+'test.svg','w').write('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 160 120"><rect width="160" height="120" fill="#4682b4"/><circle cx="80" cy="60" r="38" fill="gold"/></svg>\n')
# BC1 with the same two colors in each block
def bc1(m):
    b=b''
    for y in range(0,120,4):
        for x in range(0,160,4):
            bits=0
            for k in range(16): bits|=(0 if m[y+k//4,x+k%4] else 1)<<(2*k)
            b+=struct.pack('<HHI',0xfea0,0x4416,bits)
    return b
b=bc1(np.array(i)[:,:,0]>200)
open(o+'test.dds','wb').write(b'DDS '+struct.pack('<7I44x',124,0x81007,120,160,len(b),0,0)+struct.pack('<2I4s5I',32,4,b'DXT1',0,0,0,0,0)+struct.pack('<5I',0x1000,0,0,0,0)+b)
b=open(o+'test.png','rb').read()
with zipfile.ZipFile(o+'test.cbz','w') as z: z.writestr('page1.png',b)
with py7zr.SevenZipFile(o+'test.cb7','w') as z: z.writestr(b,'page1.png')
# linear-response Bayer DNG (RGGB), 16 bit; undo sRGB so that it develops to about the same colors
f=a/255.0; lin=np.where(f<=0.04045,f/12.92,((f+0.055)/1.055)**2.4)
b16=(np.kron(lin,np.ones((2,2,1)))*60000).astype(np.uint16)
cfa=np.empty(b16.shape[:2],np.uint16)
cfa[0::2,0::2]=b16[0::2,0::2,0];cfa[0::2,1::2]=b16[0::2,1::2,1];cfa[1::2,0::2]=b16[1::2,0::2,1];cfa[1::2,1::2]=b16[1::2,1::2,2]
m=[(3240454,1000000),(-1537138,1000000),(-498531,1000000),(-969266,1000000),(1876011,1000000),(41556,1000000),(55643,1000000),(-204026,1000000),(1057225,1000000)]
flat=[x for p in m for x in p]
tifffile.imwrite(o+'test.dng',cfa,photometric=32803,extratags=[
 (271,'s',0,'Test',True),(272,'s',0,'Test',True),(33421,'H',2,(2,2),True),(33422,'B',4,bytes([0,1,1,2]),True),
 (50706,'B',4,bytes([1,4,0,0]),True),(50707,'B',4,bytes([1,1,0,0]),True),(50708,'s',0,'Test',True),
 (50714,'H',1,0,True),(50717,'H',1,60000,True),(50721,'2i',9,flat,True),(50728,'2I',3,(1,1,1,1,1,1),True),(50778,'H',1,21,True)],metadata=None)
