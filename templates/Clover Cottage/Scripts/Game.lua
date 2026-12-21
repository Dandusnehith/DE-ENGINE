local C={
title="Clover Cottage",
description="Grow six flowers. Bring a bouquet home. Take your time.",
controls="Arrows: select bed / cottage   SPACE: plant, water, harvest, deliver",
accent="#e6d49b",
other="#e9a18b",
cream="#fff3d8",
ink="#283e38",
panel="#3e594a",
line="#69806a",
}
-- Shared shell. Gameplay below is ordinary editable Lua, not an engine plugin.
local box, oval, text, image = Draw.box, Draw.oval, Draw.text, Draw.image
local tap, held = Input.tapped, Input.is_pressed
local min, max, abs, floor, sin, cos, pi = math.min, math.max, math.abs, math.floor, math.sin, math.cos, math.pi
local function clamp(v,a,b) return max(a,min(b,v)) end
local seed=701
local function random(n) seed=(seed*48271)%2147483647 return seed%n+1 end
local function hit(ax,ay,bx,by,r) return (ax-bx)^2+(ay-by)^2<r*r end
local function label(s,x,y,size,col) text(s,x,y,size or 18,col or C.cream) end
local function key(x,y) return x..":"..y end
local function sound(name) Game.sound(name or "tap",.35) end
local page, tick, total, score, muted="title",0,0,0,false
local hint=""
local function finish(win)
    page=win and "won" or "lost"
    sound(win and "reward" or "hit")
    Game.set("best",max(Game.get("best"),score))
    if win then Game.set("wins",Game.get("wins")+1) end
    Game.save(1)
end
local function card(x,y,w,h,col) box(col or C.panel,x,y,w,h,9) end
local function outline(x,y,w,h,col)
    box(col,x,y,w,2) box(col,x,y+h-2,w,2) box(col,x,y,2,h) box(col,x+w-2,y,2,h)
end
local function puck(x,y,r,col) oval(col or C.accent,x-r,y-r,r*2,r*2) end
local function direction()
    return (held("RIGHT") and 1 or 0)-(held("LEFT") and 1 or 0),
           (held("DOWN") and 1 or 0)-(held("UP") and 1 or 0)
end
local function cursor(c,cols,count)
    if tap("LEFT") then c=max(1,c-1) end
    if tap("RIGHT") then c=min(count,c+1) end
    if tap("UP") then c=max(1,c-cols) end
    if tap("DOWN") then c=min(count,c+cols) end
    return c
end
local initGame,updateGame,renderGame
-- GAME LOGIC

-- Six everlasting flowers. Growth uses play ticks, never a deadline.
local beds,selected,harvested,delivered
local names={"Daisy","Poppy","Aster","Daisy","Poppy","Aster"}
local colors={"#fff0c7","#ee967f","#bca8df"}
initGame=function()
    beds={} for i=1,6 do beds[i]={state=0,growth=0} end
    selected,harvested,delivered=1,0,0
    hint="A bouquet for home. Plant, water and gather all six flowers."
end
updateGame=function()
    selected=cursor(selected,3,7)
    for _,b in ipairs(beds) do
        if b.state==2 then
            b.growth=min(90,b.growth+1)
            if b.growth==90 then b.state=3 sound("reward") end
        end
    end
    if tap("SPACE") then
        if selected==7 then
            if harvested==6 then delivered=1 finish(true)
            else hint="The cottage vase needs six flowers. Your garden can wait." sound() end
        else
            local b=beds[selected]
            if b.state==0 then b.state=1 sound()
            elseif b.state==1 then b.state=2 sound()
            elseif b.state==3 then
                b.state=4 harvested=harvested+1 score=harvested sound("reward")
            end
        end
    end
end
renderGame=function()
    card(36,104,552,350,C.panel)
    label("THE LITTLE FLOWER PATCH",312,124,16,C.accent)
    for i,b in ipairs(beds) do
        local x,y=58+(i-1)%3*174,148+floor((i-1)/3)*145
        card(x,y,160,133,"#805d49")
        image("bed",x+8,y+10,144,79)
        if b.state==1 then image("seed",x+55,y+20,48,48)
        elseif b.state==2 then
            image("sprout",x+48,y+10,64,64)
            box(C.ink,x+30,y+85,100,4) box("#96d4cc",x+30,y+85,b.growth/90*100,4)
        elseif b.state==3 then image("flower"..((i-1)%3+1),x+48,y+2,64,80)
        elseif b.state==4 then label("Gathered",x+80,y+45,17,C.cream) end
        local action=({"Plant","Water","Growing","Harvest","Thank you"})[b.state+1]
        label(names[i].." / "..action,x+80,y+109,14)
        if selected==i then outline(x-3,y-3,166,139,C.accent) end
    end
    card(615,316,308,138,C.panel)
    label("BOUQUET  "..harvested.." / 6",769,338,22,C.accent)
    for i=1,6 do puck(674+(i-1)*38,369,10,i<=harvested and colors[(i-1)%3+1] or C.line) end
    label(selected==7 and (harvested==6 and "SPACE / Deliver bouquet" or "Gather six flowers first") or "Down from bed 4: cottage",769,410,15)
    if selected==7 then outline(610,311,318,148,C.accent) end
    label("No clock. No weeds. Just a little care.",480,470,14,C.ink)
    if page=="play" then
        if selected<=6 then
            local state=beds[selected].state
            hint=({"SPACE: plant a seed. Seeds are free.","SPACE: water once. Flowers never wilt.","A little growing time. Tend another bed or simply rest.","SPACE: gather this bloom for your bouquet.","A lovely bloom, safely in your basket."})[state+1]
        else hint=harvested==6 and "Your bouquet is ready. SPACE to bring it home." or "Bring all six blooms to the cottage. There is no rush." end
    end
    Flow.set("selected",selected) Flow.set("harvested",harvested) Flow.set("delivered",delivered)
    for i,b in ipairs(beds) do Flow.set("bed"..i,b.state) Flow.set("growth"..i,b.growth) end
end

-- UI shell / local save / restart / pause. Q never advances gameplay.
function OnCreate()
    initGame()
    if Game.exists(1) then Game.load(1) end
end
function OnUpdate(self)
    total=total+1
    if total==2 then
        muted=Game.get("muted")==1
        Game.mute(muted)
        Game.sound("music",.22,true)
    end
    if tap("M") then
        muted=not muted Game.mute(muted)
        Game.set("muted",muted and 1 or 0) Game.save(1)
    end
    if page=="title" or page=="won" or page=="lost" then
        if tap("SPACE") then
            score,tick,seed=0,0,701
            initGame() page="play" sound()
        end
    elseif page=="pause" then
        if tap("Q") or tap("SPACE") then page="play" end
        if tap("B") then page="title" end
    elseif tap("Q") then page="pause"
    elseif tap("R") then score,tick,seed=0,0,701 initGame()
    else tick=tick+1 updateGame() end
    image("background",0,0,960,540)
    renderGame()
    box(C.ink,0,0,960,65)
    label(C.title,210,30,26)
    label("BLOOMS  "..score.." / 6",650,29,18,C.accent)
    label("NO RUSH",846,29,15)
    box(C.ink,0,485,960,55)
    label(C.controls,480,503,14)
    label("Q Pause   /   R Restart   /   M Audio",480,527,11,C.accent)
    if hint~="" and page=="play" then label(hint,480,79,14,C.accent) end
    if page~="play" then
        box("#c9111820",0,0,960,540)
        card(185,126,590,289,C.ink)
        box(C.accent,214,151,52,4)
        label(page=="title" and C.title or page=="won" and "Welcome home." or page=="lost" and "Try another round." or "Paused",480,202,37)
        label(page=="title" and C.description or page=="pause" and "Your game will wait." or "Six flowers, one lovely gift. The cottage is in bloom.",480,257,18)
        card(294,300,372,53,C.accent)
        label(page=="pause" and "SPACE  Resume" or (page=="won" and "SPACE  Grow again" or "SPACE  Enter garden"),480,326,20,C.ink)
        label(C.controls,480,387,13)
    end
    self.score=score
    Flow.set("stage",page=="title" and 0 or page=="play" and 1 or page=="won" and 2 or page=="lost" and 3 or 4)
    Flow.set("tick",tick)
end
