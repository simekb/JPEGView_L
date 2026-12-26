# Generates large images (24 megapixels, like photos of a camera) for measure-speed.ps1. All have a gold disc in the center.
# pip install pillow pillow-heif pillow-jxl-plugin tifffile numpy; python speed-images.py <output dir>
import os, sys, zipfile
import numpy as np
from PIL import Image, ImageDraw
import pillow_heif, pillow_jxl
import tifffile
pillow_heif.register_heif_opener()

out = sys.argv[1] + '/'
W, H = 6000, 4000
rnd = np.random.default_rng(1)

# Soft shapes of all sizes and some grain
photo = np.zeros((H, W, 3), np.float32)
for cells, weight in (4, 60), (16, 35), (64, 20), (256, 10), (1024, 6):
	small = rnd.uniform(-1, 1, (cells * H // W + 1, cells, 3)).astype(np.float32)
	for c in range(3):
		photo[:, :, c] += weight * np.asarray(Image.fromarray(small[:, :, c]).resize((W, H), Image.BICUBIC))
photo += (90, 110, 130)
photo += rnd.normal(0, 3, (H, W, 1)).astype(np.float32)
photo = Image.fromarray(np.clip(photo, 0, 255).astype(np.uint8))

def disc(color):
	i = photo.copy()
	ImageDraw.Draw(i).ellipse((W // 2 - 600, H // 2 - 600, W // 2 + 600, H // 2 + 600), fill=color)
	return i

i = disc((255, 215, 0))
Image.new('RGB', (160, 120), (255, 215, 0)).save(out + 'small.jpg')
i.save(out + 'photo.jpg', quality=92)
i.save(out + 'photo-progressive.jpg', quality=92, progressive=True)
i.save(out + 'photo.png', compress_level=3)
i.save(out + 'photo.webp', quality=85, method=1)
i.save(out + 'photo.heic', quality=80)
i.save(out + 'photo.avif', quality=75, speed=9)
i.save(out + 'photo.jxl', quality=90, effort=3)
i.save(out + 'photo.tif')
i.save(out + 'photo.bmp')
with zipfile.ZipFile(out + 'photo.cbz', 'w') as z:
	z.write(out + 'photo.jpg', 'page1.jpg')

svg = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 160 120"><circle cx="80" cy="60" r="38" fill="gold"/>%s</svg>'
open(out + 'plain.svg', 'w').write(svg % '')
open(out + 'text.svg', 'w', encoding='utf-8').write(svg % '<text x="5" y="15" font-family="Arial" font-size="12">Text \u4e2d\u6587</text>')

# Raw file of a camera, 14 bit
a = np.asarray(i).astype(np.float32) / 255
cfa = np.empty((H, W), np.uint16)
for y, x, c in (0, 0, 0), (0, 1, 1), (1, 0, 1), (1, 1, 2):
	cfa[y::2, x::2] = a[y::2, x::2, c] ** 2.2 * 60000
matrix = [3240454, -1537138, -498531, -969266, 1876011, 41556, 55643, -204026, 1057225]
tifffile.imwrite(out + 'photo.dng', cfa, photometric=32803, metadata=None, extratags=[
	(271, 's', 0, 'Test', True), (272, 's', 0, 'Test', True), (33421, 'H', 2, (2, 2), True), (33422, 'B', 4, bytes([0, 1, 1, 2]), True),
	(50706, 'B', 4, bytes([1, 4, 0, 0]), True), (50707, 'B', 4, bytes([1, 1, 0, 0]), True), (50708, 's', 0, 'Test', True),
	(50714, 'H', 1, 0, True), (50717, 'H', 1, 60000, True), (50721, '2i', 9, [v for m in matrix for v in (m, 1000000)], True),
	(50728, '2I', 3, (1, 1, 1, 1, 1, 1), True), (50778, 'H', 1, 21, True)])

# For paging: the last one is the only one with a gold disc
os.makedirs(out + 'pages', exist_ok=True)
blue = disc((0, 0, 255))
for n in range(10):
	(i if n == 9 else blue).save(out + 'pages/%02d.jpg' % n, quality=92)
for name in sorted(os.listdir(out)):
	print(name, os.path.getsize(out + name) // 1024, 'KB')
