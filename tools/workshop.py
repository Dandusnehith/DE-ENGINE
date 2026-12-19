"""Build the Workshop project catalog from editable Lua fragments and original art.
Python 3.11+ / Pillow. No network calls or generated third-party assets.
"""
import json
import math
import shutil
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "tools/workshop"
catalog = [
    ("Prism Break", "Arcade", "Clear a wall of glass with a paddle and ball.", "Left / Right: paddle   Space: launch", "#7ad6d0", "#ed9965"),
    ("Copper Rally", "Arcade", "Play a seven-point rally against a measured opponent.", "Up / Down: paddle", "#f3ac72", "#b7ced4"),
    ("Orchard Coil", "Grid", "Grow a snake through twelve fruit without crossing its tail.", "Arrow keys: turn", "#acd17f", "#edac79"),
    ("Driftwell", "Grid", "Rotate falling shapes and clear six rows.", "Left / Right: move   Up: rotate   Down: fall   Space: drop", "#c1acf1", "#f2b775"),
    ("Moon Lander", "Physics", "Manage fuel and inertia to land softly on the pad.", "Left / Right: thrust   Space / Up: lift", "#a6c9e2", "#dfad72"),
    ("Signal Steps", "Rhythm", "Follow a fixed chart and hit the beat in four lanes.", "Arrow keys: play the matching lane", "#ed99b2", "#81d1cd"),
    ("Tidekeeper", "Simulation", "Hook five fish and manage line tension as you reel them in.", "Up / Down: depth   Space: hook   Hold Up: reel", "#8acaca", "#eab87c"),
    ("Ember Watch", "Strategy", "Build and upgrade towers across three threatened lanes.", "Up / Down: lane   Space: build or upgrade", "#e9a074", "#add5a2"),
    ("Switchyard", "Puzzle", "Rotate elbow and straight tiles to connect the terminals.", "Arrows: select tile   Space: rotate", "#a9cfb5", "#dda98c"),
    ("Paper Trail", "Maze", "Find three keys and follow the corridors to the exit.", "Arrows: walk", "#e7c480", "#a9c8ba"),
    ("Constellation", "Memory", "Watch a light pattern and repeat ten growing rounds.", "Arrows: repeat the sequence", "#b3bde9", "#e1ba8d"),
    ("Pair Garden", "Memory", "Uncover eight matching pairs at your own pace.", "Arrows: select card   Space: reveal", "#c2d698", "#dfaca1"),
    ("Lantern Leap", "Runner", "Clear twenty hurdles with timed jumps and quick landings.", "Space: jump   Down: fast-fall", "#e8bd73", "#b9c9db"),
    ("Meteor Loom", "Physics", "Coast through a moving asteroid field to retrieve ten beacons.", "Arrows: thrust   Space: brake", "#a5c4dc", "#dca095"),
    ("Pocket Billiards", "Physics", "Set the angle, charge a shot and pocket five balls.", "Left / Right: aim   Hold and release Space: power", "#93c7ad", "#e8ba8c"),
    ("Clockwork Pinball", "Physics", "Launch, flip and ricochet off bumpers to reach 1200.", "Space: launch   Left / Right: flippers", "#e1bc79", "#a2cdd5"),
    ("Harbor Stack", "Timing", "Drop twelve slabs and keep the overlap as your tower narrows.", "Space: drop slab", "#c5b4db", "#e3bc8a"),
    ("Chalk Courier", "Strategy", "Plan a circuit through ten stops and minimize the distance.", "Left / Right: choose stop   Space: travel   Z: undo", "#a7cbbf", "#edba80"),
    ("Glassworks", "Puzzle", "Slide fifteen numbered tiles into reading order.", "Arrows: move the empty square", "#a1cddd", "#e1b28b"),
    ("Foundry Shift", "Timing", "Route thirty cargo crates into their matching bins.", "Up / Down: bin   Space: route cargo", "#e7ac86", "#a7cabd"),
]

license_text = """Workshop template license
Copyright (c) 2026 Dandusnehith / DS_DEX_DEV Studios

You may use, modify and distribute this template's source, art and audio in
free or commercial games made with DE ENGINE. Keep this notice and credit
Dandusnehith / DS_DEX_DEV Studios in your game documentation or credits.
The original studio and engine names do not imply endorsement of your game.
Assets may not be sold or redistributed as an unrelated asset pack.
The template is provided as-is, without warranties.
"""

def font(size, bold=False):
    return ImageFont.truetype("C:/Windows/Fonts/" + ("segoeuib.ttf" if bold else "segoeui.ttf"), size)

def cover(name, idx, accent, other):
    im = Image.new("RGB", (960,540), "#151d24")
    d = ImageDraw.Draw(im)
    for y in range(540):
        d.line((0,y,960,y), fill=(20+y//65,29+y//60,36+y//55))
    for x in range(24,960,32):
        for y in range(24,540,32):
            d.point((x,y),fill="#415056")
    def box(rect,col,r=7): d.rounded_rectangle(rect,r,fill=col)
    def dot(x,y,r,col): d.ellipse((x-r,y-r,x+r,y+r),fill=col)
    # Mechanic diagrams: each title has a different illustration, not a recolor.
    if idx==0:
        for row in range(4):
            for col in range(5): box((550+col*65,155+row*36,607+col*65,181+row*36),accent if row%2 else other)
        box((643,406,781,418),accent); dot(700,340,12,"#f4ecde")
        d.line((700,340,758,310,683,290),fill="#d9dfdf",width=2)
    elif idx==1:
        box((568,172,583,290),accent); box((840,259,855,377),other); dot(712,238,10,"#f4ecde")
        for y in range(142,425,28): box((712,y,715,y+12),"#526069",0)
    elif idx==2:
        for x,y in [(590,340),(620,340),(650,340),(680,340),(680,310),(680,280),(710,280),(740,280),(740,250)]:
            box((x,y,x+27,y+27),accent)
        dot(805,185,15,other)
    elif idx==3:
        for x,y in [(0,4),(1,4),(2,4),(3,4),(3,3),(3,2),(2,2),(0,3),(0,2),(0,1),(1,1)]:
            box((594+x*50,182+y*42,640+x*50,220+y*42),accent if x%2 else other)
        for x,y in [(2,0),(3,0),(2,1)]: box((594+x*50,110+y*42,640+x*50,148+y*42),"#eff3e3")
    elif idx==4:
        d.polygon([(543,425),(590,361),(640,427),(690,445),(860,414),(910,449)],fill="#4e606a")
        box((677,412,779,422),accent); box((690,224,744,267),"#eff3e3")
        d.polygon([(700,272),(715,339),(735,272)],fill=other)
        d.line((689,260,680,282),fill=accent,width=5); d.line((744,260,755,282),fill=accent,width=5)
    elif idx==5:
        for c in range(4):
            box((550+c*79,150,614+c*79,410),"#2e3d46")
            box((555+c*79,375,609+c*79,395),accent)
            box((555+c*79,178+(c*79)%170,609+c*79,198+(c*79)%170),other)
    elif idx==6:
        for y in range(173,414,42): d.line((548,y,874,y),fill="#405660",width=1)
        d.line((706,152,706,332,719,332,719,317),fill="#e8e9d7",width=3)
        for x,y in [(618,201),(781,273),(655,371)]:
            d.ellipse((x-24,y-10,x+24,y+10),fill=accent)
            d.polygon([(x+20,y),(x+39,y-14),(x+39,y+14)],fill=other)
    elif idx==7:
        for y in (188,280,372):
            box((551,y-20,866,y+21),"#3a4750")
            box((542,y-26,584,y+27),accent)
            for x in range(709,864,53): dot(x,y,13,other)
    elif idx==8:
        for x in range(4):
            for y in range(4): box((568+x*72,149+y*72,634+x*72,215+y*72),"#2c3b43")
        d.line((568,181,748,181,748,325,676,325,676,434),fill=accent,width=13,joint="curve")
    elif idx==9:
        for y in range(6):
            for x in range(8):
                if x==0 or y==0 or y==5 or x==7 or (x*7+y*11)%5<2:
                    box((551+x*39,156+y*44,584+x*39,194+y*44),accent)
        dot(604,222,10,other)
    elif idx==10:
        points=[(572,310),(699,159),(831,296),(714,407)]
        d.line(points+[points[0]],fill="#687a83",width=2)
        for x,y in points: dot(x,y,29,accent); dot(x,y,16,"#17232b")
        dot(699,159,38,"#f4ecde")
    elif idx==11:
        for i in range(12):
            x,y=568+i%4*72,160+i//4*94
            box((x,y,x+63,y+82),accent if i in (3,9) else "#40515b")
            if i in (3,9): dot(x+31,y+41,14,"#1d2e35")
    elif idx==12:
        d.line((548,411,880,411),fill=accent,width=3)
        box((602,254,634,302),"#f4ecde")
        for x,h in [(708,58),(825,95)]: box((x,411-h,x+31,410),other)
        d.arc((578,206,786,434),210,330,accent,2)
    elif idx==13:
        for i in range(10):
            dot(560+(i*71)%310,140+(i*113)%290,12+i%3*5,other if i%3 else "#657381")
        d.polygon([(718,234),(695,290),(720,279),(741,291)],fill=accent)
    elif idx==14:
        box((544,171,884,411),"#465e58",18); box((556,183,872,399),"#263f3a",10)
        for x in (559,714,870):
            for y in (184,398): dot(x,y,9,"#121e22")
        for i in range(5): dot(721+i%2*22,261+i//2*22,9,accent if i%2 else other)
        dot(624,310,10,"#f4ecde")
    elif idx==15:
        box((589,135,841,438),"#33414b",35)
        for x,y in [(665,219),(768,233),(715,315)]: dot(x,y,26,accent); dot(x,y,16,"#1a282f")
        d.line((610,388,691,413),fill=other,width=12); d.line((819,388,740,413),fill=other,width=12)
        dot(782,183,9,"#f4ecde")
    elif idx==16:
        for i in range(8): box((566+i*12,407-i*29,864-i*13,430-i*29),accent if i%2 else other,3)
        box((589,132,704,155),"#f4ecde",3)
    elif idx==17:
        points=[(573,320),(632,188),(749,153),(858,245),(794,394),(676,399)]
        d.line(points+[points[0]],fill=accent,width=3,joint="curve")
        for i,(x,y) in enumerate(points):
            dot(x,y,22,other if i==0 else accent)
            d.text((x,y),str(i+1),fill="#17252b",font=font(20,True),anchor="mm")
    elif idx==18:
        for i in range(15):
            x,y=571+i%4*71,145+i//4*71
            box((x,y,x+65,y+65),accent if i%3 else "#4f616d")
            d.text((x+32,y+32),str(i+1),fill="#1b2b33" if i%3 else "#f4ecde",font=font(23,True),anchor="mm")
    else:
        box((547,277,787,336),"#3b4951")
        for i in range(3):
            box((564+i*78,271,613+i*78,327),other)
            box((798,155+i*95,865,232+i*95),accent if i%2 else other)
    d.text((49,50),"DE / WORKSHOP      0.3",font=font(15,True),fill=accent)
    # Intentional left-aligned editorial hierarchy, readable title at thumbnail size.
    words=name.split()
    for i,word in enumerate(words):
        d.text((47,172+i*67),word,font=font(56,True),fill="#f3ead8")
    d.line((49,352,105,352),fill=accent,width=4)
    d.text((49,379),catalog[idx][1].upper()+"  /  LUA",font=font(16),fill=accent)
    d.text((49,470),"PLAY  /  STUDY  /  MAKE IT YOURS",font=font(13),fill="#c2ccd0")
    return im

entries = []
common = (SOURCE/"common.lua").read_text(encoding="utf8")
footer = (SOURCE/"footer.lua").read_text(encoding="utf8")
for index,(name,genre,description,controls,accent,other) in enumerate(catalog):
    folder=ROOT/"templates"/name
    for sub in ("Assets","Scripts","Scenes","Settings"): (folder/sub).mkdir(parents=True,exist_ok=True)
    settings=dict(title=name,description=description,controls=controls,accent=accent,other=other,
                  cream="#f1e9d7",ink="#162129",panel="#273940",line="#45616a")
    header="-- "+name+" | DE ENGINE 0.3.0 | DS_DEX_DEV Studios\nlocal C={\n"
    header+="\n".join(f"    {k}={json.dumps(v)}," for k,v in settings.items())+"\n}\n"
    logic=(SOURCE/(name+".lua")).read_text(encoding="utf8")
    (folder/"Scripts/Game.lua").write_text(header+common+"\n"+logic+"\n"+footer,encoding="utf8")
    art=cover(name,index,accent,other)
    art.save(folder/"Assets/cover.png",optimize=True)
    background=Image.new("RGB",(960,540),"#1c2a32")
    bd=ImageDraw.Draw(background)
    for x in range(0,960,30):
        for y in range(0,540,30): bd.point((x,y),fill="#3f555e")
    background.save(folder/"Assets/background.png",optimize=True)
    for cue in ("music","tap","hit","reward"):
        shutil.copyfile(ROOT/"templates/Vesper Run/Assets"/(cue+".wav"),folder/"Assets"/(cue+".wav"))
    def store(path,**data):
        (folder/path).write_text(json.dumps(dict(format=1,**data),indent=2)+"\n",encoding="utf8")
    store(name+".dotproj",name=name,engine="0.3",width=1280,height=720)
    store("Settings/assets.json",files={**{p.stem:"Assets/"+p.name for p in sorted((folder/"Assets").iterdir())},"game":"Scripts/Game.lua"})
    store("Scenes/Main.dotScene",width=960,height=540,entities=[
        dict(uid="cover",name="Project cover",sprite="cover",x=480,y=270,w=960,h=540,locked=True),
        dict(uid="game",name="Game director / edit Game.lua",lua="game",x=480,y=270,w=960,h=540,opacity=0,screen=True)
    ])
    (folder/"TEMPLATE-LICENSE.txt").write_text(license_text,encoding="utf8")
    (folder/"README.md").write_text(
        f"# {name}\n\n{description}\n\n## Play\n\n{controls}. Q pauses, R restarts, M toggles audio.\n"
        "\nOpen the `.dotproj` in DE ENGINE 0.3.0 or choose it in Hub → Game templates. "
        "Press F5 to play and Ctrl+B to export.\n\n## Make it yours\n\n"
        "`Scripts/Game.lua` contains the settings, initial state, tick update, rendering and menus. "
        "The game is script-rendered; its individual pieces are editable in Lua, not separate scene objects. "
        "Change the rules in `initGame` and `updateGame`, colors in `C`, or visuals in `renderGame`.\n\n"
        "Slot 1 saves best score, wins and audio preference in the user's local profile. "
        "Art is original geometric illustration; "
        "audio shares the studio's Vesper score and cues. No font binaries are distributed.\n\n"
        "This is a learning-sized template, not a Steam-certified product. "
        "See TEMPLATE-LICENSE.txt for commercial game usage.\n",encoding="utf8")
    entries.append(dict(name=name,genre=genre,description=description,controls=controls,added="0.3.0"))
    web=ROOT/"docs/library"
    web.mkdir(exist_ok=True)
    art.resize((640,360),Image.Resampling.LANCZOS).save(web/(name.lower().replace(" ","-")+".webp"),quality=90)
(ROOT/"templates/catalog.json").write_text(json.dumps(dict(format=1,projects=entries),indent=2)+"\n",encoding="utf8")
(ROOT/"docs/library/catalog.json").write_text(json.dumps(entries,indent=2)+"\n",encoding="utf8")
print(f"Built {len(entries)} distinct Workshop projects.")
