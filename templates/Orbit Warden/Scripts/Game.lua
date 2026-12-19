-- Orbit Warden | change wave composition and bosses here.
-- name, ship count, spawn interval (ticks), boss hull, enemy projectile speed
local waves={
    {"Wake signal",12,66,0,2.2}, {"Ion drift",16,52,0,2.45}, {"The Receiver",8,49,45,2.6},
    {"Dark matter",20,46,0,2.7}, {"Red shift",22,42,0,2.9}, {"The Architect",9,42,70,3},
    {"Crossfire",25,38,0,3.1}, {"Event horizon",30,34,0,3.25}, {"The Last Crown",12,33,104,3.45}
}
local upgrades={"Twin lance","Afterburner","Hull plating"}
local effects={"Extra wing shots","Faster pulse + fire","Repair & add 2 hull"}
local page,time,mode,muted="title",0,1,false
local names={"Cadet","Pilot","Ace"}
local box,oval,img,text=Draw.box,Draw.oval,Draw.image,Draw.text
local held,tap=Input.is_pressed,Input.tapped
local sin,cos,pi,abs=math.sin,math.cos,math.pi,math.abs
local cyan,pink,gold,white,ink="#63eeff","#ff6189","#ffcc63","#edfbff","#0c122b"
local x,y,hull,cap,shield,charge,pulse,rank,rate,points,kills,combo,streak,fire,choice
local enemies,shots,bolts,sparks,drops,wave,tick,spawned,bossIn,cleared
local function begin()
    tick,spawned,bossIn,cleared=0,0,false,false
    enemies,shots,bolts,sparks,drops={},{},{},{},{}
    x,y,shield,fire,pulse=480,432,80,0,0
    page="battle"
    Game.sound("launch",.38)
end
local function newGame()
    wave,points,kills,combo,streak,charge,rank,rate=1,0,0,0,0,100,0,0
    cap=({9,6,4})[mode]
    hull=cap
    begin()
end
local function burst(a,b,col,n)
    for i=1,n do
        local angle=i*2*pi/n
        local v=1+(i*7)%5
        sparks[#sparks+1]={x=a,y=b,dx=cos(angle)*v,dy=sin(angle)*v,t=24,c=col}
    end
end
local function finish(win)
    page=win and "victory" or "lost"
    Game.sound(win and "reward" or "hit",.55)
    Game.set("best"..mode,math.max(Game.get("best"..mode),points))
    Game.set("sector"..mode,math.max(Game.get("sector"..mode),wave))
    if win then Game.set("win"..mode,1) end
    Game.save(1)
end
local function damage()
    if shield>0 then return end
    shield,hull,streak,combo=90,hull-1,0,0
    Game.sound("hit",.55)
    burst(x,y,pink,14)
    if hull<=0 then finish(false) end
end
local function spawn(boss)
    local tough=spawned%3==0
    local hp=boss and waves[wave][4] or (tough and 3 or 1)
    local base=235+(spawned*167+wave*91)%495
    enemies[#enemies+1]={boss=boss,x=boss and 480 or base,y=-38,base=base,
        hp=hp,max=hp,t=0,size=boss and 125 or tough and 54 or 43,
        art=boss and "queen" or tough and "wasp" or "scout",
        speed=(tough and .78 or 1.23)+wave*.052,seed=spawned}
end
local function fireAt(e,angle,speed)
    if #bolts<105 then
        bolts[#bolts+1]={x=e.x,y=e.y+12,dx=cos(angle)*speed,dy=sin(angle)*speed}
    end
end
local function updateEnemy(e)
    e.t=e.t+1
    local speed=waves[wave][5]*(.75+.14*mode)
    if e.boss then
        e.y=math.min(115,e.y+1.6)
        e.x=480+201*sin(e.t*.023)
        if e.t%80==0 then
            local count=7+wave
            for i=1,count do fireAt(e,i*2*pi/count+e.t*.014,speed*.76) end
        end
        if e.t%53==0 then
            local aim=math.atan(y-e.y,x-e.x)
            for i=-1,1 do fireAt(e,aim+i*.24,speed) end
        end
    else
        e.y=e.y+e.speed
        e.x=e.base+sin(e.t*.034+e.seed)*51
        if e.t%(162-wave*5)==73 and e.y<y-40 then fireAt(e,math.atan(y-e.y,x-e.x),speed) end
    end
end
local function collide(a,b,r)
    return (a-x)^2+(b-y)^2 < r*r
end
local function kill(e)
    kills=kills+1
    streak=math.min(streak+1,12)
    combo=155
    points=points+(e.boss and 1800 or 100)+streak*10
    charge=math.min(100,charge+5)
    burst(e.x,e.y,e.boss and cyan or gold,e.boss and 32 or 10)
    if kills%7==0 or e.boss then drops[#drops+1]={x=e.x,y=e.y} end
    Game.sound(e.boss and "reward" or "tap",e.boss and .55 or .13)
end
local function combat()
    if tap("Q") then page="pause" return end
    tick=tick+1
    local w=waves[wave]
    shield=math.max(0,shield-1)
    charge=math.min(100,charge+.088+rate*.015)
    pulse=math.max(0,pulse-1)
    combo=math.max(0,combo-1)
    if combo==0 then streak=0 end
    local h=(held("RIGHT") and 1 or 0)-(held("LEFT") and 1 or 0)
    local v=(held("DOWN") and 1 or 0)-(held("UP") and 1 or 0)
    local speed=h*v~=0 and 3.65 or 5.15
    x=math.min(770,math.max(190,x+h*speed))
    y=math.min(500,math.max(165,y+v*speed))
    if tick>=70 and spawned<w[2] and (tick-70)%w[3]==0 then
        spawned=spawned+1
        spawn(false)
    end
    if spawned==w[2] and w[4]>0 and not bossIn and #enemies==0 then
        bossIn=true
        spawn(true)
        Game.sound("hit",.35)
    end
    if tap("SPACE") and charge>=100 then
        pulse,charge,shield=25,0,math.max(45,shield)
        bolts={}
        for _,e in ipairs(enemies) do e.hp=e.hp-(e.boss and 9 or 4) end
        Game.sound("launch",.52)
    end
    fire=fire-1
    if fire<=0 then
        fire=math.max(5,12-rate*2)
        local nearest,best=nil,1e9
        for _,e in ipairs(enemies) do
            local dist=(e.x-x)^2+(e.y-y)^2
            if dist<best and e.y<y then nearest,best=e,dist end
        end
        -- Assisted aim still rewards lining up the wings and following a boss.
        local dx=nearest and math.max(-8,math.min(8,(nearest.x-x)*12/math.max(1,y-nearest.y))) or 0
        shots[#shots+1]={x=x,y=y-18,dx=dx}
        if rank>0 then
            for side=-1,1,2 do
                shots[#shots+1]={x=x+side*17,y=y,dx=dx+side*(rank>=2 and .15 or 1.2)}
            end
        end
    end
    for i=#shots,1,-1 do
        local s=shots[i]
        s.y,s.x=s.y-12,s.x+s.dx
        if s.y<0 or s.x<160 or s.x>800 then table.remove(shots,i) end
    end
    for i=#enemies,1,-1 do
        local e=enemies[i]
        updateEnemy(e)
        for j=#shots,1,-1 do
            local s=shots[j]
            if (e.x-s.x)^2+(e.y-s.y)^2<(e.size*.46)^2 then
                e.hp=e.hp-1
                e.flash=4
                table.remove(shots,j)
                if e.hp<=0 then break end
            end
        end
        if e.hp<=0 then
            kill(e)
            table.remove(enemies,i)
        elseif e.y>562 then
            table.remove(enemies,i)
            damage()
        elseif collide(e.x,e.y,e.size*.39+11) then
            damage()
            if not e.boss then table.remove(enemies,i) end
        end
        if page=="lost" then return end
    end
    for i=#bolts,1,-1 do
        local b=bolts[i]
        b.x,b.y=b.x+b.dx,b.y+b.dy
        if b.x<163 or b.x>797 or b.y>545 or b.y<0 then table.remove(bolts,i)
        elseif collide(b.x,b.y,16) then
            table.remove(bolts,i)
            damage()
            if page=="lost" then return end
        end
    end
    for i=#drops,1,-1 do
        local d=drops[i]
        d.y=d.y+1.85
        if collide(d.x,d.y,38) then
            hull=math.min(cap,hull+1)
            points=points+125
            Game.sound("reward",.36)
            table.remove(drops,i)
        elseif d.y>550 then table.remove(drops,i) end
    end
    for i=#sparks,1,-1 do
        local s=sparks[i]
        s.x,s.y,s.t=s.x+s.dx,s.y+s.dy,s.t-1
        if s.t==0 then table.remove(sparks,i) end
    end
    if spawned==w[2] and #enemies==0 and (w[4]==0 or bossIn) then
        if not cleared then cleared=tick bolts={} end
        if tick-cleared>48 then
            if wave==#waves then finish(true)
            else
                choice=rank>=2 and 2 or 1
                page="upgrade"
                Game.sound("reward",.47)
            end
        end
    end
end
local function hud()
    img("nebula",0,0,960,540)
    for i=1,70 do
        local z=i%4+1
        box("#98dcfaff",160+i*113%640,(i*71+tick*z*.85)%540,1,z*1.4)
    end
    for _,d in ipairs(drops) do
        oval("#48f8ad",d.x-13,d.y-13,26,26)
        text("+",d.x,d.y-2,26,ink)
    end
    for _,s in ipairs(shots) do box(cyan,s.x-2,s.y-10,5,19,2) end
    for _,e in ipairs(enemies) do
        local n=e.size
        img(e.art,e.x-n/2,e.y-n/2,n,n)
        if e.flash and e.flash>0 then
            oval("#9cffffff",e.x-n*.31,e.y-n*.31,n*.62,n*.62)
            e.flash=e.flash-1
        end
        if e.boss then
            box(ink,290,21,380,13,6)
            box(pink,293,24,374*math.max(0,e.hp)/e.max,7,4)
        end
    end
    for _,b in ipairs(bolts) do
        oval("#91ff275b",b.x-9,b.y-9,18,18)
        oval("#fff2a6",b.x-5,b.y-5,10,10)
    end
    for _,s in ipairs(sparks) do box(s.c,s.x,s.y,s.t/4,s.t/4) end
    if shield>0 then oval("#665afff0",x-35,y-35,70,70) end
    img("lance",x-28,y-28,56,56)
    oval(white,x-3,y-3,6,6)
    if pulse>0 then
        local r=(26-pulse)*31
        oval("#3965eeff",x-r,y-r,r*2,r*2)
    end
    for i=0,1 do
        box("#ed080e24",i*800,0,160,540)
        box("#41589d",159+i*641,0,1,540)
    end
    text("SECTOR",80,54,16,cyan,2)
    text("0"..wave,80,105,55,white,2)
    text("HULL",80,202,16,cyan,2)
    text(hull.." / "..cap,80,243,27,white,2)
    for i=1,cap do box(i<=hull and cyan or "#34375b",24+(i-1)*112/cap,273,112/cap-2,10) end
    text("PULSE",80,354,16,cyan,2)
    text(charge>=100 and "READY" or math.floor(charge).."%",80,392,23,white,2)
    box("#333353",24,419,112,8)
    box(cyan,24,419,112*charge/100,8)
    text("SPACE",80,459,16,white,2)
    text("SCORE",880,54,16,cyan,2)
    text(points,880,97,29,white,2)
    text("CHAIN",880,202,16,cyan,2)
    text("+"..streak*10,880,243,27,gold,2)
    box(gold,824,273,112*combo/155,8)
    text("KILLS",880,354,16,cyan,2)
    text(kills,880,395,28,white,2)
    text("Q  PAUSE",880,478,17,white,2)
    if tick<96 then
        box("#de0c122b",272,202,416,94,18)
        text(waves[wave][1],480,232,27,white)
        text("Shoot automatically   /   Don't let ships pass",480,269,16,cyan)
    end
end
function OnCreate()
    if Game.exists(1) then Game.load(1) end
end
function OnUpdate(self)
    time=time+1
    if time==2 then
        muted=Game.get("mute")==1
        Game.mute(muted)
        Game.sound("music",.46,true)
    end
    if tap("M") then
        muted=not muted
        Game.mute(muted)
        Game.set("mute",muted and 1 or 0)
        Game.save(1)
    end
    if page=="title" then
        if tap("LEFT") then mode=(mode+1)%3+1 end
        if tap("RIGHT") then mode=mode%3+1 end
        if tap("SPACE") then newGame() end
    elseif page=="battle" then combat()
    elseif page=="upgrade" then
        if tap("RIGHT") then choice=choice%3+1 end
        if tap("LEFT") then choice=(choice+1)%3+1 end
        if tap("SPACE") then
            if choice==1 and rank<2 then rank=rank+1
            elseif choice==2 and rate<4 then rate=rate+1
            elseif choice==3 then cap,hull=cap+2,math.min(cap+2,hull+4)
            else return end
            wave=wave+1
            begin()
        end
    elseif tap("B") then page="title"
    elseif tap("R") then newGame()
    elseif tap("SPACE") or (tap("Q") and page=="pause") then
        if page=="pause" then page="battle" else newGame() end
    end
    if page=="title" then
        text("D E E P    S P A C E    /    0 9",250,60,16,cyan,2)
        box(cyan,92,319,316,56,8)
        text("SPACE    /    LAUNCH",250,346,22,ink,2)
        text("‹    "..names[mode].."    ›     Best  "..Game.get("best"..mode),250,407,21,white)
        text("Arrows to fly   /   Space clears bullets",250,445,16,cyan)
        text("← →   Difficulty     Q   Pause     M   "..(muted and "Unmute" or "Mute"),250,494,15,white)
        for j=1,20 do
            box(cyan,492+j*71%462,(time*2+j*131)%540,2,3)
        end
    else
        hud()
        self.score=points
        Flow.set("sector",wave)
        Flow.set("hull",hull)
        Flow.set("x",x) Flow.set("y",y) Flow.set("charge",charge) Flow.set("choice",choice or 1)
        local target=nil
        for _,e in ipairs(enemies) do if not target or e.y>target.y then target=e end end
        Flow.set("targetX",target and target.x or 480)
        Flow.set("targetY",target and target.y or 0)
        if page~="battle" then
            box("#bd090a21",0,0,960,540)
            box(ink,176,128,608,286,20)
            if page=="upgrade" then
                text("Sector secure",480,177,33,white)
                for i=1,3 do
                    local active=choice==i
                    local full=(i==1 and rank>=2) or (i==2 and rate>=4)
                    local a=199+(i-1)*190
                    box(active and cyan or "#262649",a,223,182,98,11)
                    text(upgrades[i],a+91,252,18,active and ink or white)
                    text(full and "MAX" or effects[i],a+91,289,14,active and ink or cyan)
                end
                text("← →   Choose upgrade      SPACE   Equip",480,367,19,white)
            else
                text(page=="victory" and "Orbit restored" or page=="lost" and "Signal lost" or "On standby",480,192,40,white)
                text("Sector "..wave.."   /   "..kills.." kills   /   "..points.." points",480,255,21,cyan)
                text(page=="pause" and "SPACE   Resume" or "SPACE   New run",480,323,22,white)
                text("B   Hangar      R   Restart      M   Audio",480,371,16,cyan)
            end
        end
    end
    Flow.set("stage",page=="title" and 0 or page=="battle" and 1 or page=="victory" and 2 or page=="lost" and 3 or page=="upgrade" and 5 or 4)
end
