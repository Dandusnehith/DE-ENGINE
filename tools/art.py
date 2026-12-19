"""Rebuild the original Sunfall Relay template art and DE monogram."""
from PIL import Image, ImageDraw
from pathlib import Path
import random, math, wave, struct

root=Path(__file__).resolve().parents[1]
out=root/"templates"/"Platformer"/"Assets"
out.mkdir(parents=True,exist_ok=True)
r=random.Random(344)
logo=Image.new("RGBA",(256,256))
d=ImageDraw.Draw(logo)
d.rounded_rectangle((0,0,255,255),54,"#16191f")
d.polygon([(48,40),(154,40),(214,100),(214,156),(154,216),(48,216),(48,174),(136,174),(171,139),(171,117),(136,82),(48,82)],fill="#66dfbe")
d.ellipse((48,105,94,151),"#fff6df")
logo.save(root/"tools"/"dot.ico",sizes=[(16,16),(24,24),(32,32),(48,48),(64,64),(128,128),(256,256)])
logo.save(root/"tools"/"dot.png")

im=Image.new("RGB",(320,180))
d=ImageDraw.Draw(im)
def box(x,y,w,h,c):
    d.rectangle((x,y,x+w-1,y+h-1),fill=c)
def sky(y):
    a=(64,64,136); b=(252,133,114);c=(255,211,143)
    t=min(2,y/62)
    if t>1:a,b,t=b,c,t-1
    return tuple(round(i*(1-t)+j*t) for i,j in zip(a,b))
for y in range(180):box(0,y,320,1,sky(y))
for _ in range(75):
    x,y=r.randrange(320),r.randrange(52)
    box(x,y,1,1,"#ffdfbe")
for rad,col in [(33,"#fa9780"),(27,"#ffb47e"),(22,"#ffe6a0"),(20,"#fff3bf")]:
    d.ellipse((213-rad,69-rad,213+rad,69+rad),col)
for y in (76,80,85,86):box(182,y,67,1,sky(y))
for _ in range(20):
    x,y=r.randrange(320),r.randrange(21,96)
    for j in range(r.randrange(3,8)):
        box(x+r.randrange(-12,12),y-j,r.randrange(8,35),1,("#f99c98" if y<58 else "#ffbf93"))
for level,color,edge in [(85,"#cc717d","#ee8a79"),(101,"#98547a","#c96a76"),(120,"#654471","#925273"),(148,"#35345b","#554168")]:
    for x in range(-20,330,16):
        y=level+r.randrange(-22,12)
        for i in range(22):
            h=y+abs(i-10)*r.randrange(1,4)//2
            box(x+i,h,1,180,color)
            if i>10:box(x+i,h,1,r.randint(2,8),edge)
    for i in range(24):
        x=r.randrange(320);y=level+r.randrange(-14,20)
        box(x,y,r.randrange(5,15),65,color)
        box(x+3,y-5,2,6,color)
        for j in range(5):box(x+2,y+j*4,2,1,"#ffac7a" if r.random()<.3 else edge)
def mast(x,y,h):
    c="#393256"
    for a in range(0,h,9):
        w=2+a//15
        d.line((x-w,y+a,x+w,y+a+9),c)
        d.line((x+w,y+a,x-w,y+a+9),c)
        box(x-w,y+a,w*2,1,c)
    for sign in (-1,1):d.line((x+sign*2,y,x+sign*(2+h//15),y+h),c,2)
    box(x-12,y+6,25,2,c);box(x-9,y,19,2,c);box(x,y-10,1,12,c);box(x,y-11,1,2,"#ffeb8e")
for x,y,h in [(48,48,96),(155,81,60),(294,41,96)]:mast(x,y,h)
for x,y,a,b in [(-30,22,48,48),(48,48,155,81),(155,81,294,41),(294,41,364,38)]:
    for k in [0,6]:
        for i in range(a-x):
            t=i/(a-x);box(x+i,int(y+(b-y)*t+math.sin(t*math.pi)*(16+k*.8))+k,1,1,"#41365d")
for x,y in [(123,50),(134,45),(143,54),(246,34),(255,32)]:
    d.line((x-3,y-1,x,y+1,x+3,y-1),"#42375e")
im.resize((640,360),Image.Resampling.NEAREST).save(out/"Relay Valley.png")
for w,h,name in [(320,28,"Causeway"),(48,10,"Ledge")]:
    im=Image.new("RGBA",(w,h),"#1b1c36");d=ImageDraw.Draw(im)
    for x in range(0,w,8):
        box(x,1,7,3,"#b35553");box(x,1,7,1,"#ffb764");box(x,0,7,1,"#ffde88")
        box(x,5,7,2,"#49405d");box(x+1,5,1,1,"#f48061")
        for y in range(8,h,8):
            box(x,y,7,7,r.choice(["#26213f","#2d2947","#221f3a"]))
            box(x+1,y+1,5,1,"#393050")
            if r.random()<.2:box(x+2,y+3,3,1,"#c05552")
    im.save(out/(name+".png"))
palette={"a":"#171931","b":"#fc7654","c":"#ffca69","d":"#fff6d3","e":"#66ebd6","f":"#43517a","g":"#256778"}
def sprite(rows):
    img=Image.new("RGBA",(len(rows[0]),len(rows)))
    for y,row in enumerate(rows):
        for x,k in enumerate(row):
            if k!=".":img.putpixel((x,y),tuple(bytes.fromhex(palette[k][1:]))+(255,))
    return img
sprite(["....aaaaaa....","...adddddca...","..addddddcca..","..addaaaaaaa..","..adaeeeeeea..","..acaeggegea..","...acaaaaaa...","aaaabbbbbba...","abbbaaccca....","aa.aecddcaa...","...aecccbada..","...aaabbbaaa..","....affafa....","...affaaafa...","...aaaa.aaa..."]).save(out/"Courier.png")
gem=sprite(["....aa....","...adca...","..adccba..",".adcccbba.","adcccbbcca","acccbbbcba",".acbbbcca.","..abbbba..","...abba...","....aa...."])
sheet=Image.new("RGBA",(40,10))
for i,w in enumerate([10,7,4,7]):sheet.paste(gem.resize((w,10),Image.Resampling.NEAREST),(10*i+(10-w)//2,0))
sheet.save(out/"Flux.png")
with wave.open(str(out/"Flux.wav"),"wb") as f:
    f.setparams((1,2,44100,0,"NONE",""))
    for i in range(11025):
        t=i/44100
        sample=math.sin(2*math.pi*t*(880 if t<.075 else 1320))*math.exp(-t*12)*min(1,t*200)
        f.writeframesraw(struct.pack("<h",int(19000*sample)))
