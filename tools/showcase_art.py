"""Original artwork, electronic scores and project data for the game gallery.

Run on Windows with Python and Pillow. Fonts are rasterized, never bundled.
Existing Lua files are deliberately left alone.
"""
import array
import json
import math
import random
import wave
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[1] / "templates"
S = 2
W, H = 960, 540
sin, cos, pi = math.sin, math.cos, math.pi
rng = random.Random(78114)
rand = rng.randint


def canvas(w=W, h=H):
    global im, d
    im = Image.new("RGBA", (w*S, h*S))
    d = ImageDraw.Draw(im)


def xy(points):
    return [round(n*S) for n in points]


def rect(x, y, w, h, color, radius=0):
    d.rounded_rectangle(xy((x, y, x+w, y+h)), radius*S, color)


def oval(x, y, w, h, color):
    d.ellipse(xy((x-w, y-h, x+w, y+h)), color)


def path(points, color):
    d.polygon(xy(points), color)


def line(points, color, width=1):
    d.line(xy(points), color, round(width*S), joint="curve")


def grad(colors):
    for i in range(H*S):
        n = i / (H*S)*(len(colors)-1)
        a = int(n)
        rgb = [tuple(bytes.fromhex(c[1:])) for c in colors[a:a+2]]
        d.line((0, i, W*S, i), tuple(round(u+(v-u)*(n-a)) for u, v in zip(*rgb)))


def glow(x, y, r, color, blur):
    layer = Image.new("RGBA", im.size)
    ImageDraw.Draw(layer).ellipse(xy((x-r, y-r, x+r, y+r)), color)
    im.alpha_composite(layer.filter(ImageFilter.GaussianBlur(blur*S)))


def save(name, scale=1):
    size = tuple(int(n*scale/S) for n in im.size)
    im.resize(size, Image.Resampling.LANCZOS).save(dest / (name+".png"), optimize=True)


def put(name, x, y, w, h, angle=0):
    art = Image.open(dest / (name+".png")).convert("RGBA").resize((w*S, h*S))
    im.alpha_composite(art.rotate(angle, Image.Resampling.BICUBIC, expand=True), (x*S, y*S))


def title(lines, font, sizes, colors, shadow, center, slope=0):
    shade = Image.new("RGBA", im.size, shadow)
    shade.putalpha(Image.linear_gradient("L").rotate(90).resize(im.size).point(
        lambda n: min(229, max(0, int((255-n-76)*2.3)))))
    im.alpha_composite(shade)
    for text, size, y, col in zip(lines, sizes, (157, 242), colors):
        layer = Image.new("RGBA", im.size)
        f = ImageFont.truetype("C:/Windows/Fonts/"+font+".ttf", size*S)
        for dy, color in [(6, shadow), (0, col)]:
            ImageDraw.Draw(layer).text(xy((center, y+dy)), text, font=f, anchor="mm",
                                       fill=color, stroke_width=S, stroke_fill=color)
        im.alpha_composite(layer.rotate(slope, Image.Resampling.BICUBIC, center=(center*S, y*S)))
    save("cover")


def fox():
    canvas(112, 120)
    dark, ginger, milk = "#502d31", "#f58133", "#fff0c2"
    oval(54, 112, 42, 6, "#2d262568")
    path([65, 88, 91, 70, 102, 50, 110, 71, 105, 92, 95, 101, 66, 105], dark)
    path([65, 92, 94, 72, 102, 55, 107, 72, 101, 92, 86, 101, 68, 102], ginger)
    path([94, 72, 102, 55, 107, 72, 104, 82, 100, 76, 96, 79], milk)
    for x in (26, 54):
        rect(x, 94, 18, 19, dark, 6)
    rect(22, 60, 55, 45, dark, 17)
    rect(25, 61, 49, 39, "#34756b", 16)
    path([23, 69, 66, 93, 71, 86, 28, 64], "#ffd474")
    rect(49, 79, 30, 23, dark, 5)
    rect(51, 81, 26, 18, "#b65b2b", 4)
    rect(51, 81, 26, 10, "#f0a344", 4)
    oval(64, 90, 3, 3, "#ffde72")
    path([51, 64, 102, 41, 94, 54, 102, 57, 56, 76], "#b42938")
    rect(19, 59, 61, 16, "#8d2730", 8)
    rect(19, 58, 60, 12, "#f54432", 6)
    path([6, 47, 6, 5, 36, 22, 56, 22, 82, 6, 83, 47, 91, 54, 63, 67, 30, 67, 1, 54], dark)
    path([10, 47, 10, 11, 36, 26, 55, 26, 79, 12, 79, 46, 86, 53, 60, 64, 31, 64, 6, 53], ginger)
    path([14, 19, 29, 30, 14, 38], "#a64335")
    path([75, 19, 60, 30, 75, 38], "#a64335")
    path([6, 53, 15, 44, 42, 54, 72, 43, 86, 53, 60, 64, 31, 64], milk)
    for x in (28, 58):
        oval(x, 44, 3.5, 6, dark)
        oval(x+1, 42, 1.3, 1.5, "#ffffff")
    oval(42, 52, 4, 3, dark)
    path([42, 14, 49, 6, 66, 7, 75, 20, 63, 24, 31, 25, 16, 21], dark)
    path([34, 19, 48, 8, 64, 8, 72, 18, 59, 21], "#327369")
    rect(24, 19, 43, 5, "#234343", 2)
    oval(53, 15, 4, 4, "#ffdf73")
    save("fox", 2)
    canvas(80, 80)
    rect(6, 10, 68, 66, dark, 10)
    rect(10, 14, 60, 57, "#cc6930", 6)
    rect(10, 14, 60, 47, "#f6a449", 5)
    rect(11, 15, 58, 6, "#ffdd79", 3)
    rect(34, 13, 11, 58, milk)
    rect(9, 31, 62, 10, milk)
    oval(40, 36, 10, 10, "#942f30")
    oval(40, 34, 8, 8, "#e44b32")
    oval(38, 31, 3, 2, "#ff9574")
    save("parcel", 2)
    canvas(80, 88)
    rect(3, 30, 74, 53, "#563942", 14)
    rect(7, 29, 66, 48, "#854c37", 14)
    for i in range(14):
        oval(40+32*cos(i*.449), 34+21*sin(i*.449), 8, 14, "#215945")
    oval(40, 32, 36, 30, "#327151")
    oval(40, 26, 33, 24, "#65a43e")
    for i in range(32):
        x, y = rand(-27, 27), rand(-18, 18)
        if x*x+y*y < 620:
            oval(39+x, 25+y, 5, 4, rng.choice(["#9acf57", "#519042", "#b7db60"]))
    for x, y in ((18, 23), (26, 32), (56, 13)):
        oval(x, y, 4, 4, milk)
        oval(x, y, 2, 2, "#ff9232")
    save("hedge", 2)


def forest():
    fox()
    canvas()
    grad(["#39bca9", "#fff9b9", "#ffcf66", "#256551"])
    glow(681, 142, 88, "#fff7b6", 38)
    oval(681, 142, 69, 69, "#fffdd5")
    for i, c in enumerate(("#8ac085", "#529e77", "#2d7467", "#18574e")):
        for x in range(-40, 1000, 7):
            y = 254+i*35+31*sin(x/82+i*3)+24*sin(x/45+i)
            rect(x, y, 8, 540-y, c)
            if rand(0, 4) == 1:
                path([x-15, y+8, x, y-rand(12, 62), x+15, y+7], c)
    for x, y, size in [(592, 266, 1), (845, 238, 1.5), (548, 296, .68)]:
        rect(x-32*size, y, 64*size, 74*size, "#ffcf81", 5)
        rect(x-11*size, y+19*size, 22*size, 46*size, "#8d4937", 12)
        rect(x+12*size, y-42*size, 14*size, 33*size, "#784038")
        path([x-50*size, y, x, y-52*size, x+50*size, y, x+38*size, y+9, x, y-32*size, x-42*size, y+12], "#993730")
        path([x-50*size, y, x, y-60*size, x+50*size, y], "#db5430")
        oval(x, y-18, 9, 9, "#703d35")
        oval(x, y-18, 6, 6, "#ffeb83")
    for x in (-10, 68, 950, 1000, 125, 354):
        path([x-63, 513, x-21, 200, x-58, 0, x+33, 0, x+8, 240, x+54, 510], "#254339")
        line([x, 314, x+10, 180, x+93, 78], "#254339", 26)
    for i, c in enumerate(("#85b639", "#519436", "#297444", "#15573d", "#123a35")):
        for x in range(-20, 1040, 17):
            y = 51 + 55*sin(x*.013) + abs(x-640)*.21 - i*27
            oval(x, y-rand(10, 52), rand(33, 64), rand(48, 76), c)
            for _ in range(7):
                oval(x+rand(-16, 16), y+rand(0, 55), rand(2, 10), rand(3, 10), c)
    for i in range(450):
        x = rand(0, 960)
        y = rand(365, 565)+22*sin(x/100)
        oval(x, y, rand(12, 57), rand(7, 33), rng.choice(["#50802c","#689c30","#97c83d","#bdd54a"]))
    for _ in range(380):
        x, y = rand(0, 960), rand(377, 554)
        c = rng.choice(["#dadf55", "#438036", "#d2ec66"])
        line([x, y, x+rand(-8, 8), y-rand(4, 13)], c, 2)
        if rand(0, 4) == 1:
            oval(x, y-10, 4, 4, rng.choice(["#ffbe3c", "#ffeed2", "#ff733f"]))
    for _ in range(120):
        x,y=rand(0,960),rand(0,540)
        oval(x, y, rand(1, 3), 1.5, "#ffe599")
    save("wood")
    put("fox", 583, 141, 292, 313, -4)
    put("parcel", 488, 330, 120, 120, 9)
    put("parcel", 805, 363, 92, 92, -6)
    title(("Mosslight", "Post"), "georgiab", (89, 104), ("#fff5ce","#ffc256"), "#102f2c", 262, 4)


def vehicle(name, paint, rear):
    canvas(240, 118)
    oval(120, 107, 119, 10, "#180c28bf")
    for x in (15, 188):
        rect(x, 67, 37, 42, "#140e22", 6)
    path([8, 50, 48, 12, 72, 6, 168, 6, 192, 12, 232, 50, 237, 82, 215, 100, 24, 100, 3, 82], "#190f27")
    path([9, 52, 51, 13, 74, 9, 168, 9, 189, 13, 231, 52, 234, 76, 6, 76], paint)
    path([48, 43, 65, 15, 175, 15, 192, 43], "#261932")
    path([65, 15, 175, 15, 181, 25, 136, 27, 51, 41], "#82407a")
    line([57, 19, 67, 12, 172, 12, 183, 18], "#ffd99c", 3)
    for y in (26, 30, 34, 38):
        rect(60, y, 120, 2, "#160f2a")
    for x in (1, 216):
        rect(x, 33, 23, 9, paint, 3)
    rect(8, 54, 224, 24, "#2b1532", 3)
    rect(4, 49, 232, 4, "#ffe28a")
    for x in (13, 150):
        rect(x, 57, 77, 15, rear, 3)
        for j in range(4):
            rect(x+3+j*19, 59, 15, 8, "#ffe6be", 1)
    rect(101, 62, 38, 4, paint)
    rect(11, 78, 218, 7, paint, 2)
    rect(100, 80, 40, 13, "#f9dbbd", 2)
    line([105, 86, 135, 86], "#46173e", 2)
    for x in (35, 205):
        oval(x, 92, 12, 5, "#92729e")
        oval(x, 92, 9, 3, "#160e2b")
    save(name, 2)


def highway():
    vehicle("gt", "#ff394e", "#fc2746")
    vehicle("turbo", "#24dfeb", "#fc2746")
    vehicle("rival", "#ff9a28", "#f9394c")
    for variant, colors in enumerate((["#261455","#bf3576","#ff9851","#ffd282"],
                                      ["#05153f","#176cb5","#55e1eb","#c4ffe8"],
                                      ["#210b4a","#52207f","#ee417a","#ff9054"])):
        canvas()
        grad(colors + ["#311747","#201532","#1a1037"])
        for i in range(190):
            x,y=rand(0,960),rand(0,146)
            oval(x, y, .8, .8, "#ffeacf")
        x = (616, 268, 460)[variant]
        glow(x, 159, 110, colors[3], 54)
        for i in range(-94, 94):
            a = math.sqrt(94**2-i*i)
            if i < 0 or i%11 >= i/13:
                rect(x-a, 154+i, 2*a, 1, "#fff1a5" if not variant else "#efffff")
        for j, color in enumerate(("#964080", "#572863", "#291c4c")):
            points=[0, 285]
            for i in range(-20, 1000, 26):
                points.extend([i, 216+j*21-abs(i-480)*.18+rand(-29, 25)])
            path(points+[960, 297], color if variant!=1 else ("#3792bd","#245d90","#232a5f")[j])
        for x in range(0, 970, 14):
            h = int(rand(8, 34)+rand(0, 95)*abs(x-480)/500)
            rect(x, 277-h, 17, h, "#24193d")
            if h > 70:
                rect(x, 276-h, 13, 2, colors[2])
                rect(x+8, 256-h, 1, 22, "#24193d")
            for j in range(h//6):
                if rand(0, 2):
                    rect(x+rand(1, 8), 281-h+6*j, 5, 1, colors[2])
        rect(0, 275, W, 270, "#211635")
        for i in range(200):
            rect(rand(0, 959), rand(278, 540), rand(2, 150), 1, "#532459")
        for x, y, height in [(94,335,263),(191,310,136),(280,290,82),(859,331,229),(798,307,112),(739,290,62)]:
            c="#140f2b"
            path([x-9,y,x+13,y-height,x+18,y-height,x+8,y],c)
            for dx, dy in [(-1,0),(-.8,.42),(-.6,-.32),(.6,-.3),(.88,.17),(.6,.61),(-.28,.67)]:
                a,b=x+16,y-height
                l=height*.37
                path([a,b,a+dx*l*.5,b+l*(dy*.5-.28),a+dx*l,b+dy*l,a+dx*l*.53,b+l*(dy*.5-.08)],c)
        save("sky"+str(variant+1))
        if variant==0:
            path([472,270,520,270,1120,540,-30,540],"#492351")
            for x in (108, 370, 655, 931):
                path([492,270,x,540,x+22,540],"#ffb088")
            for y in range(300,540,27):
                line([200,y,950,y], "#80406c", 1)
            glow(687, 401, 108, "#ec2870", 48)
            put("gt",471,267,442,217)
            for x in (510, 801):
                rect(x,384,104,3,"#fff19a")
            title(("VESPER", "RUN"), "arialbi", (104, 108), ("#fff9da","#ff5271"), "#130d2b", 248, 5)


def ship(name, color, deep, type_id):
    canvas(120, 120)
    edge = "#0c1026"
    for sign in (1, -1):
        def wing(coords, fill):
            path([n if i%2 else 60+sign*n for i,n in enumerate(coords)],fill)
        y = (56, 20, 79, 10)[type_id]
        wing([0, 14, 21, 56, 43, y, 54, y-20, 58, 99, 23, 87, 13, 104, 0, 80], edge)
        wing([0, 16, 20, 59, 45, y+4, 52, y-9, 54, 94, 21, 83, 12, 100, 0, 78], deep)
        wing([0, 33, 20, 64, 48, y+6, 54, 87, 24, 74, 7, 84], color)
        wing([37, 80, 50, y+10, 46, 83], "#fefcff")
        wing([12, 64, 23, 71, 43, 73, 26, 76, 16, 91], edge)
        wing([15, 91, 21, 90, 18, 114], color)
        wing([15, 92, 20, 91, 18, 106], "#ffffff")
    path([60,3,81,68,60,93,39,68],edge)
    path([60,10,76,65,60,85,44,65],color)
    path([60,10,76,65,60,85],deep)
    path([60,31,71,64,60,73,49,64],edge)
    path([60,43,67,62,60,68,53,62],"#fffbce")
    if type_id:
        im.paste(im.rotate(180))
    save(name,2)


def orbit():
    ship("lance","#65f9ff","#2484dd",0)
    ship("wasp","#ff6267","#981e66",1)
    ship("scout","#ffbc4b","#dd375b",2)
    ship("queen","#ce74ff","#6337ba",3)
    canvas()
    grad(["#090c23","#111836","#1a1640","#080f23"])
    for i in range(32):
        x = rand(-100, 1050)
        glow(x, x*.45+rand(-110,90), rand(30,120), rng.choice(["#3543b34a","#7d31d441","#035baa63"]),40)
    for i in range(1860):
        x,y=rand(0,960),rand(0,540)
        r=rng.choice([.4,.5,.7,.8,1,1.2])
        oval(x,y,r,r,rng.choice(["#fff5da","#b1daff","#6e70bc","#595293"]))
        if i%80==0:
            line([x-3,y,x+3,y],"#dbedff")
            line([x,y-4,x,y+4],"#dbedff")
    glow(810, 310, 230, "#258bcd", 36)
    oval(810, 310, 230, 230,"#93f8ff")
    for i in range(130):
        t=i/129
        col=tuple(int(a+(b-a)*t**.45) for a,b in zip((66,196,253),(12,15,48)))
        oval(813+i*.62, 312+i*.46, 227-i*.8, 227-i*.8, col)
    for i in range(38):
        x,y=rand(0,960),rand(0,540)
        line([x,y,x+rand(7,26),y-9],"#5c5bb0")
    save("nebula")
    put("queen",718,18,150,150,-32)
    put("wasp",525,61,84,84,-35)
    put("scout",824,282,68,68,29)
    for x, y in [(715,147),(746,172),(611,193)]:
        line([x,y,x+51,y-68],"#65ffff",5)
        line([x,y,x+51,y-68],"#ffffff",2)
    put("lance",472,139,286,286,-32)
    title(("ORBIT","WARDEN"),"arialbd",(98,90),("#ffffff","#63e5ff"),"#060c25",249)


def soundtrack(game):
    rate = 22050
    beat = (0.36, 0.235, 0.20)[game]
    roots = ([55, 50, 52, 48, 55, 50, 48, 50], [42, 45, 40, 38, 42, 45, 47, 38],
             [38, 38, 34, 36, 38, 41, 39, 36])[game]
    def write_audio(key, buf):
        with wave.open(str(dest/(key+".wav")), "wb") as out:
            out.setparams((1,2,rate,0,"NONE",""))
            out.writeframes(array.array("h", (round(26500*math.tanh(v)) for v in buf)).tobytes())

    def note(start, length, key, amp, kind=0):
        frequency = 440*2**((key-69)/12)
        for i in range(int(length*rate)):
            t=i/rate
            phase=2*pi*t*frequency
            env=min(1,t*150,(length-t)*32)*math.exp(-3*t/length)
            if kind==1:
                tone = sin(phase)+.35*sin(phase*2)+.18*sin(phase*3)
            elif kind==2:
                tone = sin(t*303+20*(1-math.exp(-41*t)))
            elif kind==3:
                tone = rng.random()*2-1
            else:
                tone = sin(phase+.65*sin(phase*2)*env)
            buf[(int(start*rate)+i)%len(buf)] += tone*amp*env

    buf=[0.]*round(64*beat*rate)
    for j,root in enumerate(roots):
        third=4 if not game or root in (45,41,36) else 3
        for k in range(8):
            at = (8*j+k)*beat
            if k%2==0:
                note(at,beat*2.5,root-12,.28,1)
                note(at,.23,60,.29 if game else .12,2)
            if k%4==2:
                note(at,.15,70,.13 if game else .04,3)
            if game:
                note(at+beat*.5,.07,70,.085,3)
            pitch = root+[12,19,12+third,24,19,12+third,24+(third if j%2 else 0),19][k]
            if (k+j)%5:
                note(at,beat*2.9,pitch,.19,0 if game!=1 else 1)
                note(at+beat*1.5,beat*1.9,pitch,.055)
    write_audio("music",buf)
    for key, notes in {"tap":[64,71], "reward":[64,71,76,83], "hit":[43,33],
                       "launch":[50,57,65,69,74]}.items():
        buf = [0]*int(rate*(.20+len(notes)*.065))
        for i, pitch in enumerate(notes):
            note(i*.065,.21,pitch+game,.65,1)
        write_audio(key,buf)


for index, (name, art) in enumerate([("Mosslight Post", forest),("Vesper Run",highway),("Orbit Warden",orbit)]):
    root = ROOT / name
    dest = root / "Assets"
    for sub in ("Scripts", "Assets", "Scenes", "Settings"):
        (root/sub).mkdir(parents=True,exist_ok=True)
    art()
    soundtrack(index)
    def dump(filename, **data):
        (root/filename).write_text(json.dumps(dict(format=1,**data),indent=2)+"\n", encoding="utf8")
    dump(name+".dotproj",name=name,engine="0.2",width=1280,height=720)
    files = {p.stem:"Assets/"+p.name for p in sorted(dest.iterdir()) if p.suffix in (".png",".wav")}
    dump("Settings/assets.json", files=dict(files, game="Scripts/Game.lua"))
    dump("Scenes/Main.dotScene",width=W,height=H,entities=[
        dict(uid="title", name="Key art",sprite="cover",x=480,y=270,w=960,h=540,locked=True),
        dict(uid="director", name=name+"  /  Game.lua",lua="game",screen=True,x=480,y=270,w=960,h=540,opacity=0)
    ])
