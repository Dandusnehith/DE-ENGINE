"""Build one new, editable template without regenerating existing projects."""
import json
import shutil
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

root = Path(__file__).resolve().parents[1]
name = 'Beacon Dash'
folder = root / 'templates' / name
source = root / 'templates' / 'Harbor Stack'
for directory in ('Assets', 'Scenes', 'Scripts', 'Settings'):
    (folder / directory).mkdir(parents=True, exist_ok=True)
for file in (source / 'Assets').glob('*.wav'):
    shutil.copyfile(file, folder / 'Assets' / file.name)
shutil.copyfile(source / 'Assets/background.png', folder / 'Assets/background.png')
for relative in ('Settings/assets.json', 'Scenes/Main.dotScene', 'TEMPLATE-LICENSE.txt'):
    shutil.copyfile(source / relative, folder / relative)
project = json.loads((source / 'Harbor Stack.dotproj').read_text())
project['name'] = name
(folder / (name + '.dotproj')).write_text(json.dumps(project, indent=2) + '\n')
config = dict(title=name, description='Collect ten beacons while avoiding moving bars.',
              controls='Arrows: move   R: restart   Q: pause', accent='#80d9c0', other='#e5a570',
              cream='#f1e9d7', ink='#162129', panel='#273940', line='#45616a')
header = 'local C={\n' + ''.join(f'{key}={json.dumps(value)},\n' for key,value in config.items()) + '}\n'
workshop = root / 'tools/workshop'
script = header + (workshop/'common.lua').read_text() + '\n' + (workshop/(name+'.lua')).read_text() + '\n' + (workshop/'footer.lua').read_text()
(folder/'Scripts/Game.lua').write_text(script, encoding='utf8')
image = Image.new('RGB', (960,540), '#182329')
draw = ImageDraw.Draw(image)
font = ImageFont.truetype('C:/Windows/Fonts/segoeuib.ttf', 52)
draw.text((48,90), name, font=font, fill='#f1e9d7')
draw.text((50,170), '2D / DODGE AND COLLECT', fill='#80d9c0', font=ImageFont.truetype('C:/Windows/Fonts/segoeui.ttf',22))
for x,y in ((560,160),(750,260),(610,390)):
    draw.ellipse((x-15,y-15,x+15,y+15), fill='#80d9c0')
for x,y in ((600,220),(720,340),(530,440)):
    draw.rectangle((x,y,x+90,y+16),fill='#e5a570')
draw.ellipse((790,420,812,442),fill='#f1e9d7')
image.save(folder/'Assets/cover.png')
(folder/'README.md').write_text('# Beacon Dash\n\nCollect ten lights in 45 seconds. Arrow keys move; avoid the moving bars.\nSpace starts, R restarts, Q pauses, M mutes.\n\nEdit Scripts/Game.lua to adjust speed, obstacle count and the timer.\n',encoding='utf8')
catalog_path = root/'templates/catalog.json'
catalog = json.loads(catalog_path.read_text())
catalog['projects'] = [p for p in catalog['projects'] if p['name'] != name]
catalog['projects'].append(dict(name=name,genre='Arcade',description=config['description'],controls=config['controls'],added='0.3.0'))
catalog_path.write_text(json.dumps(catalog,indent=2)+'\n')
print('Built Beacon Dash')