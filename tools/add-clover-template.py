"""Rebuild only Clover Cottage. Original deterministic Pillow art; no downloads.
Run: python tools/add-clover-template.py
Shared workshop shell and bundled Harbor Stack sounds are reused unchanged.
"""
import json
import math
import shutil
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
NAME = 'Clover Cottage'
OUT = ROOT / 'templates' / NAME
SOURCE = ROOT / 'templates/Harbor Stack'
for directory in ('Assets', 'Scenes', 'Scripts', 'Settings'):
    (OUT / directory).mkdir(parents=True, exist_ok=True)
for file in (SOURCE / 'Assets').glob('*.wav'):
    shutil.copyfile(file, OUT / 'Assets' / file.name)
for relative in ('Scenes/Main.dotScene', 'TEMPLATE-LICENSE.txt'):
    shutil.copyfile(SOURCE / relative, OUT / relative)

def save_json(path, value):
    path.write_text(json.dumps(value, indent=2) + '\n', encoding='utf8')

save_json(OUT / (NAME + '.dotproj'), dict(format=1, name=NAME, engine='0.3', width=960, height=540))
assets = json.loads((SOURCE / 'Settings/assets.json').read_text())
for name in ('bed', 'seed', 'sprout', 'flower1', 'flower2', 'flower3'):
    assets['files'][name] = f'Assets/{name}.png'
save_json(OUT / 'Settings/assets.json', assets)
config = dict(title=NAME, description='Grow six flowers. Bring a bouquet home. Take your time.',
              controls='Arrows: select bed / cottage   SPACE: plant, water, harvest, deliver',
              accent='#e6d49b', other='#e9a18b', cream='#fff3d8', ink='#283e38',
              panel='#3e594a', line='#69806a')
workshop = ROOT / 'tools/workshop'
header = 'local C={\n' + ''.join(f'{k}={json.dumps(v)},\n' for k,v in config.items()) + '}\n'
footer = (workshop / 'footer.lua').read_text()
# Keep shared lifecycle semantics; tailor only the cottage's presentation copy.
footer = footer.replace('"SCORE  "..score', '"BLOOMS  "..score.." / 6"')
footer = footer.replace('"BEST  "..Game.get("best")', '"NO RUSH"')
footer = footer.replace('"Well played."', '"Welcome home."')
footer = footer.replace('"Score "..score.."   /   Best "..Game.get("best")', '"Six flowers, one lovely gift. The cottage is in bloom."')
footer = footer.replace('"SPACE  Play"', '(page=="won" and "SPACE  Grow again" or "SPACE  Enter garden")')
script = header + (workshop / 'common.lua').read_text() + '\n' + (workshop / (NAME+'.lua')).read_text() + '\n' + footer
(OUT / 'Scripts/Game.lua').write_text(script, encoding='utf8')

# All coordinates and decoration are fixed: no random state or external artwork.
bg = Image.new('RGB', (960,540), '#adc59b')
d = ImageDraw.Draw(bg)
for y in range(540):
    d.line((0,y,960,y), fill=(173-y//20,197-y//24,155-y//28))
for i in range(115):
    x,y = (i*137+19)%960, (i*83+97)%540
    d.line((x,y,x-3,y-5), fill='#8da77e', width=2)
    d.line((x,y,x+4,y-6), fill='#8da77e', width=2)
d.polygon([(740,220),(802,220),(905,540),(623,540)], fill='#d7c4a1')
for x in range(18,960,34):
    d.rounded_rectangle((x,92,x+12,122),radius=4,fill='#eee0b9')
d.rectangle((0,103,960,110),fill='#e3d3aa')
d.ellipse((621,282,923,320),fill='#81976e')
d.rounded_rectangle((655,168,891,298),radius=9,fill='#f1d5a5')
d.polygon([(626,179),(772,95),(917,179)],fill='#755449')
d.polygon([(641,173),(772,109),(903,173)],fill='#ac7160')
for y in (139,155,171):
    d.line((702-(y-139)*2,y,840+(y-139)*2,y),fill='#c48b72',width=2)
d.rectangle((853,105,872,143),fill='#755449')
d.rounded_rectangle((746,213,799,298),radius=23,fill='#57765d')
d.ellipse((784,254,790,260),fill='#f0d49a')
for x in (682,825):
    d.rounded_rectangle((x,202,x+36,240),radius=5,fill='#68898a')
    d.line((x+18,203,x+18,239),fill='#fff0c7',width=3)
    d.line((x,221,x+36,221),fill='#fff0c7',width=3)
    d.rectangle((x-5,243,x+42,253),fill='#a87257')
    for j in range(5):
        d.ellipse((x+j*8,236-j%2*5,x+j*8+7,243-j%2*5),fill='#df9c8e')
for x,y in ((639,277),(886,279)):
    d.ellipse((x-24,y-23,x+24,y+18),fill='#5d805c')
    for j in range(6):
        px,py=x+(j*17)%35-17,y+(j*11)%23-12
        d.ellipse((px,py,px+6,py+6),fill='#f5dba0')
bg.save(OUT / 'Assets/background.png')

def sprite(name, size, paint):
    im = Image.new('RGBA', size)
    paint(ImageDraw.Draw(im))
    im.save(OUT / 'Assets' / (name+'.png'))

def bed(draw):
    draw.rounded_rectangle((0,0,143,78),radius=18,fill='#644c3e',outline='#ba926b',width=4)
    for y in (20,39,58):
        draw.line((15,y,128,y),fill='#8e6b4d',width=3)
sprite('bed',(144,79),bed)
sprite('seed',(48,48),lambda p: [p.ellipse(r,fill='#e6d49b') for r in ((10,22,18,28),(28,16,36,22),(25,34,33,40))])
def flower(draw, color=None):
    draw.line((32,71,32,30),fill='#7ea16b',width=5)
    draw.ellipse((13,40,31,50),fill='#a6bf79')
    draw.ellipse((33,48,52,58),fill='#a6bf79')
    if color:
        for n in range(6):
            a=n*math.pi/3
            x,y=32+12*math.cos(a),25+12*math.sin(a)
            draw.ellipse((x-9,y-9,x+9,y+9),fill=color)
        draw.ellipse((25,18,39,32),fill='#efd080')
    else:
        draw.ellipse((25,22,39,38),fill='#b5cf87')
sprite('sprout',(64,80),flower)
for i,c in enumerate(('#fff0c7','#ee967f','#bca8df'),1):
    sprite(f'flower{i}',(64,80),lambda p,c=c: flower(p,c))


cover = bg.copy()
d = ImageDraw.Draw(cover)
d.rounded_rectangle((35,145,600,415),radius=24,fill='#283e38')
# Pillow's bundled font avoids machine-specific font files.
font = ImageFont.load_default(size=48)
small = ImageFont.load_default(size=21)
d.text((65,178),NAME,font=font,fill='#fff3d8')
d.text((68,244),'A LITTLE GARDEN. A LOVELY GIFT.',font=small,fill='#e6d49b')
for i in range(6):
    im=Image.open(OUT / f'Assets/flower{i%3+1}.png')
    cover.paste(im,(78+i*77,288),im)
d.text((68,378),'Plant / Water / Gather / Come home',font=small,fill='#fff3d8')
cover.save(OUT / 'Assets/cover.png')
(ROOT / 'docs/library').mkdir(parents=True,exist_ok=True)
cover.save(ROOT / 'docs/library/clover-cottage.webp',lossless=True,method=6)

catalog_path = ROOT / 'templates/catalog.json'
catalog = json.loads(catalog_path.read_text())
entry = dict(name=NAME,genre='Cozy',description=config['description'],controls=config['controls'],added='0.4.0')
existing = next((p for p in catalog['projects'] if p['name']==NAME),None)
if existing is None:
    catalog['projects'].append(entry)
else:
    existing.update(entry)
save_json(catalog_path,catalog)
print('Built Clover Cottage and docs/library/clover-cottage.webp')
