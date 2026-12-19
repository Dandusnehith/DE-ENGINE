-- Vesper Run | 60 Hz time trials. Units are metres, seconds and km/h.
-- Route name, background, distance, deadline, bend intensity, traffic gap.
local tracks = {
    {"Sorbet Strip", "sky1", 2700, 60, 0.70, 135},
    {"Cobalt Coast", "sky2", 3800, 77, 1.02, 115},
    {"After Midnight", "sky3", 4900, 94, 1.24, 97}
}
local box, img, text, strip = Draw.box, Draw.image, Draw.text, Draw.strip
local tap, held = Input.tapped, Input.is_pressed
local sin, abs, floor = math.sin, math.abs, math.floor
local mint, white, pink, navy = "#69fff5","#fff8e7","#ff4668","#160f2b"
local page, track, frame, muted = "title",1,0,false
local car, traffic, charge, speed, distance, ticks, boost, corner, hit, flash, banner, dodges, cells, steer
local function clamp(v,a,b) return math.min(b,math.max(a,v)) end
local function timer(t)
    local value=floor(t*100/60)
    return floor(value/100).."."..(value%100<10 and "0" or "")..value%100
end
local function reset()
    car,charge,speed,distance,ticks,boost,corner,hit,flash,dodges,cells,steer=0,65,0,0,-150,false,0,0,0,0,0,0
    traffic={}
    -- A reproducible starting grid makes each course a learnable time trial.
    local seed=track*1297
    local function random(n)
        seed=(seed*48271)%2147483647
        return seed%n
    end
    for i=1,70 do
        local d=110+i*tracks[track][6]+random(30)
        local lane=(random(3)-1)*.62
        local cell=i%3==1
        traffic[#traffic+1]={z=d,x=lane,cell=cell,v=cell and 0 or 12+random(13),
            art=random(2)==1 and "rival" or "turbo"}
        if not cell and i%5==0 then
            traffic[#traffic+1]={z=d,x=lane==0 and -.62 or 0,v=16,art="turbo"}
        end
    end
    page="race"
    Game.sound("tap",.4)
end
local function notify(t)
    flash,banner=52,t
end
local function drive()
    if tap("Q") then page="pause" return end
    if tap("R") then reset() return end
    ticks=ticks+1
    if ticks<=0 then
        if ticks==-90 or ticks==-30 then Game.sound("tap",.36) end
        if ticks==0 then Game.sound("launch",.58) notify("GO") end
        return
    end
    local course=tracks[track]
    local turn=(held("RIGHT") and 1 or 0)-(held("LEFT") and 1 or 0)
    steer=steer*.79+turn*.21
    hit, flash=math.max(0,hit-1),math.max(0,flash-1)
    corner=(sin(distance/139)+.46*sin(distance/55+track))*course[5]
    boost=held("SPACE") and charge>0 and hit==0 and not held("DOWN")
    if boost then charge=math.max(0,charge-.52) end
    local max=held("DOWN") and 88 or boost and 325 or 213
    speed=clamp(speed+clamp(max-speed,-2.6,boost and 3.6 or 1.24),0,325)
    car=clamp(car+steer*.04-corner*.009*speed/213,-1.08,1.08)
    if abs(car)>.9 then speed=math.max(70,speed-3.3) end
    distance=distance+speed/216
    for _,o in ipairs(traffic) do
        o.z=o.z+o.v/60
        local rel=o.z-distance
        if not o.passed and rel<=2 then
            o.passed=true
            local gap=abs(o.x-car)
            if o.cell and gap<.28 then
                o.hidden=true
                charge=math.min(100,charge+40)
                cells=cells+1
                notify("ENERGY  +40")
                Game.sound("reward",.38)
            elseif not o.cell and hit==0 then
                if gap<.34 then
                    speed,hit,boost=65,50,false
                    notify("IMPACT")
                    Game.sound("hit",.64)
                elseif gap<.51 then
                    charge=math.min(100,charge+22)
                    dodges=dodges+1
                    notify("CLOSE PASS  +22")
                    Game.sound("tap",.46)
                end
            end
        end
    end
    if distance>=course[3] then
        page="finish"
        local best=Game.get("time"..track)
        if best==0 or ticks<best then Game.set("time"..track,ticks) end
        Game.set("tracks",math.max(track,Game.get("tracks")))
        Game.save(1)
        Game.sound("launch",.6)
    elseif ticks>=course[4]*60 then page="out" Game.sound("hit",.65) end
end

-- u grows towards the camera; every strip and every sprite use this projection.
local function project(u)
    return 480+corner*161*(1-u)^2-car*155*(1-u),270+u*270,18+u*518
end
local function road()
    local course=tracks[track]
    img(course[2],0,0,960,540)
    for j=0,53 do
        local u=j/54
        local x,y,w=project(u)
        local nx,ny,nw=project((j+1)/54)
        local stripe=floor((distance+24/(u+.035))/8)%2==0
        local function ribbon(c,a,b)
            strip(c,x+w*a,y,w*(b-a),ny-y+1,nx+nw*a,nw*(b-a))
        end
        ribbon(stripe and pink or white,-1.07,1.07)
        ribbon(stripe and "#352542" or "#392949",-1,1)
        if stripe then
            ribbon("#ffdfb5",-.345,-.325)
            ribbon("#ffdfb5",.325,.345)
        end
        ribbon(mint,-.965,-.957)
        ribbon(mint,.957,.965)
    end
    for j=13,0,-1 do
        local rel=j*27+27-distance%27
        local u=23/(rel+25)
        local x,y,w=project(u)
        for sign=-1,1,2 do
            local a=x+sign*w*1.22
            box(navy,a-5*u,y-112*u,10*u,120*u)
            box(mint,a-5*u,y-108*u,10*u,67*u)
        end
    end
    local visible={}
    for _,o in ipairs(traffic) do
        local rel=o.z-distance
        if rel<345 and rel>-12 and not o.hidden then visible[#visible+1]=o end
    end
    table.sort(visible,function(a,b) return a.z>b.z end)
    for _,o in ipairs(visible) do
        local u=22/(o.z-distance+30)
        local x,y,w=project(u)
        x=x+o.x*w
        if o.cell then
            local size=u*68
            box("#700ffffd",x-size*.76,y-size*1.4,size*1.52,size*1.52,10*u)
            box(mint,x-size/2,y-size*1.2,size,size,8*u)
            if size>12 then text("+",x,y-size*.77,size,navy) end
        else
            img(o.art,x-w*.19,y-w*.18,w*.38,w*.19)
        end
    end
    local x=480+car*353+sin(hit*2)*hit*.16
    if boost then
        for i=1,18 do
            local z=(ticks*17+i*71)%180
            local side=i%2==0 and 1 or -1
            local a=480+side*(193+z*1.6)
            local y=291+(i*79+ticks*9)%220
            strip("#b77effff",a,y,3,28,a+side*43,5)
        end
        for s=-1,1,2 do
            strip(mint,x+s*52-10,451,20,60+sin(frame)*12,x+s*65,2)
        end
    end
    img("gt",x-78,395+sin(ticks*.61)*.9,156,77)
    if hit>36 then box("#42ff1652",0,0,960,540) end
    box("#dc130e27",22,20,198,73,11)
    text(course[1],121,42,18,white)
    text(floor(distance).." / "..course[3].." m",121,69,16,mint,2)
    box("#dc130e27",740,20,198,73,11)
    text("TIME LEFT",839,42,14,white)
    local left=course[4]*60-math.max(0,ticks)
    text(timer(left),839,69,25,left<600 and pink or mint,2)
    box(navy,262,38,436,10,5)
    box(pink,262,38,436*math.min(1,distance/course[3]),10,5)
    box("#e819102d",22,453,185,67,12)
    text(floor(speed).." KM/H",114,485,27,white,2)
    box("#e819102d",739,453,199,67,12)
    text("BOOST    /    SPACE",838,474,15,white)
    box("#53355f",757,493,162,10,5)
    box(mint,757,493,charge*1.62,10,5)
    if ticks<=0 then
        box("#df170f2e",282,130,396,108,14)
        text(ticks==0 and "GO" or math.ceil(-ticks/60),480,166,40,white)
        text("Steer  ←  →       Brake  ↓       Boost  Space",480,211,17,mint)
    elseif flash>0 or abs(car)>.9 then
        box(navy,363,111,234,42,9)
        text(abs(car)>.9 and "OFF ROAD" or banner,480,131,18,white)
    end
end
function OnCreate()
    if Game.exists(1) then Game.load(1) end
end
function OnUpdate(self)
    frame=frame+1
    local limit=math.min(3,Game.get("tracks")+1)
    if frame==2 then
        muted=Game.get("mute")==1
        Game.mute(muted)
        Game.sound("music",.5,true)
        if page=="title" then track=limit end
    end
    if tap("M") then
        muted=not muted
        Game.mute(muted)
        Game.set("mute",muted and 1 or 0)
        Game.save(1)
    end
    if page=="title" then
        if tap("RIGHT") then track=track%3+1 end
        if tap("LEFT") then track=(track+1)%3+1 end
        if tap("SPACE") and track<=limit then reset() end
    elseif page=="race" then drive()
    elseif tap("B") then page="title"
    elseif tap("R") then reset()
    elseif page=="pause" and (tap("SPACE") or tap("Q")) then page="race"
    elseif tap("SPACE") then
        if page=="finish" and track==3 then page="title"
        else
            if page=="finish" then track=track+1 end
            reset()
        end
    end
    if page=="title" then
        text("T I M E   T R I A L    /    0"..track,249,61,16,mint,2)
        box(track<=limit and pink or navy,91,321,316,57,8)
        text(track<=limit and "SPACE    /    RACE" or "FINISH ROUTE  0"..(track-1),249,349,22,white)
        text("‹     "..tracks[track][1].."     ›",249,407,21,white)
        local record=Game.get("time"..track)
        text(record==0 and "Beat "..tracks[track][4].."s   ·   Collect cyan energy" or "Best  "..timer(record).."s",249,442,16,mint)
        text("← →  Route    Q  Pause    M  "..(muted and "Unmute" or "Mute"),249,494,15,white)
    else
        road()
        if page~="race" then
            box("#ae110c26",0,0,960,540)
            box(navy,213,124,534,292,18)
            box(pink,245,143,470,4)
            local won=page=="finish"
            text(page=="pause" and "PIT STOP" or won and (track==3 and "TRIPLE CROWN" or "FINISH") or "TIME OUT",480,198,40,white)
            text(won and timer(ticks).."s   /   Best "..timer(Game.get("time"..track)).."s" or
                "Collect cyan cells and skim cars for boost.",480,254,20,mint)
            text(dodges.." close passes    /    "..cells.." cells",480,287,17,white)
            text("SPACE  ·  "..(won and (track==3 and "Track select" or "Next track") or page=="pause" and "Resume" or "Retry"),480,340,22,pink)
            text("R   Restart      B   Track select      M   Audio",480,379,16,white)
        end
        self.score=floor(distance)
        Flow.set("lateral",car)
        Flow.set("curve",corner)
        Flow.set("speed",speed)
        Flow.set("charge",charge)
        local nearest=nil
        for _,o in ipairs(traffic) do
            if not o.passed and (not nearest or o.z<nearest.z) then nearest=o end
        end
        Flow.set("trafficX",nearest and nearest.x or 0)
        Flow.set("trafficDistance",nearest and nearest.z-distance or 1000)
        Flow.set("trafficCell",nearest and nearest.cell and 1 or 0)
    end
    Flow.set("stage",page=="title" and 0 or page=="race" and 1 or page=="finish" and 2 or page=="out" and 3 or 4)
    Flow.set("track",track)
end
