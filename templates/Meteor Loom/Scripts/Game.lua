-- Meteor Loom | DE ENGINE 0.3.0 | DS_DEX_DEV Studios
local C={
    title="Meteor Loom",
    description="Coast through a moving asteroid field to retrieve ten beacons.",
    controls="Arrows: thrust   Space: brake",
    accent="#a5c4dc",
    other="#dca095",
    cream="#f1e9d7",
    ink="#162129",
    panel="#273940",
    line="#45616a",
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

local x,y,vx,vy,rocks,fuel,collected,crystals,shield
initGame=function()
    x,y,vx,vy,fuel,collected,shield=480,270,0,0,100,0,0 rocks={} crystals={}
    for i=1,7 do rocks[i]={x=120+i*97,y=135+(i*57)%290,dx=i%2==0 and .85 or -.9,dy=(i%3-1)*.7,r=12+i%3*5} end
    for i=1,10 do crystals[i]={x=155+(i*137)%650,y=130+(i*83)%280} end
    hint="Collect ten beacons. Arrows thrust; Space brakes. Avoid the rocks."
end
updateGame=function()
    local a,b=direction()
    if fuel>0 then vx=vx+a*.1 vy=vy+b*.1 fuel=max(0,fuel-(abs(a)+abs(b))*.035) end
    vx,vy=clamp(vx*.992,-4,4),clamp(vy*.992,-4,4)
    if held("SPACE") then vx=vx*.9 vy=vy*.9 end
    x=110+(x+vx-110)%740 y=110+(y+vy-110)%345 shield=max(0,shield-1)
    for _,r in ipairs(rocks) do
        r.x=110+(r.x+r.dx-110)%740 r.y=110+(r.y+r.dy-110)%345
        if shield==0 and hit(x,y,r.x,r.y,r.r+9) then fuel=fuel-22 shield=65 sound("hit") end
    end
    for _,c in ipairs(crystals) do
        if not c.got and hit(x,y,c.x,c.y,20) then c.got=true collected=collected+1 score=score+100 fuel=min(100,fuel+7) sound("reward") end
    end
    if collected==10 then finish(true) elseif fuel<=0 then finish(false) end
    Flow.set("x",x) Flow.set("y",y)
end
renderGame=function()
    outline(105,105,750,355,C.line)
    for _,c in ipairs(crystals) do if not c.got then puck(c.x,c.y,10,C.accent) puck(c.x,c.y,4,C.ink) end end
    for _,r in ipairs(rocks) do puck(r.x,r.y,r.r,C.line) puck(r.x-3,r.y-4,r.r*.45,C.panel) end
    if shield%10<5 then puck(x,y,10,C.cream) box(C.other,x-3-vx*5,y+3-vy*5,6,6) end
    label("FUEL "..floor(fuel).."    BEACONS "..collected.."/10",480,94,17)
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
    label("SCORE  "..score,650,29,18,C.accent)
    label("BEST  "..Game.get("best"),846,29,15)
    box(C.ink,0,485,960,55)
    label(C.controls,480,503,14)
    label("Q Pause   /   R Restart   /   M Audio",480,527,11,C.accent)
    if hint~="" and page=="play" then label(hint,480,79,14,C.accent) end
    if page~="play" then
        box("#c9111820",0,0,960,540)
        card(185,126,590,289,C.ink)
        box(C.accent,214,151,52,4)
        label(page=="title" and C.title or page=="won" and "Well played." or page=="lost" and "Try another round." or "Paused",480,202,37)
        label(page=="title" and C.description or page=="pause" and "Your game will wait." or "Score "..score.."   /   Best "..Game.get("best"),480,257,18)
        card(294,300,372,53,C.accent)
        label(page=="pause" and "SPACE  Resume" or "SPACE  Play",480,326,20,C.ink)
        label(C.controls,480,387,13)
    end
    self.score=score
    Flow.set("stage",page=="title" and 0 or page=="play" and 1 or page=="won" and 2 or page=="lost" and 3 or 4)
    Flow.set("tick",tick)
end
