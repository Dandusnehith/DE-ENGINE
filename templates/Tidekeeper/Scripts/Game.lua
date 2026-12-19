-- Tidekeeper | DE ENGINE 0.3.0 | DS_DEX_DEV Studios
local C={
    title="Tidekeeper",
    description="Hook five fish and manage line tension as you reel them in.",
    controls="Up / Down: depth   Space: hook   Hold Up: reel",
    accent="#8acaca",
    other="#eab87c",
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

local depth,tension,fish,phase,caught,haul
initGame=function()
    depth,tension,phase,caught,haul=45,0,"cast",0,0
    fish={} for i=1,8 do fish[i]={x=140+i*81,y=135+i*32,dx=(i%2==0 and 1 or -1)*(1+i*.15)} end
    hint="Lower the hook. Space hooks a fish; hold Up to reel. Rest when tension rises."
end
updateGame=function()
    for _,f in ipairs(fish) do f.x=f.x+f.dx if f.x<130 or f.x>830 then f.dx=-f.dx end end
    if phase=="cast" then
        local _,v=direction() depth=clamp(depth+v*3,45,355)
        if tap("SPACE") then for i,f in ipairs(fish) do
            if hit(480,95+depth,f.x,f.y,30) then phase="reel" haul=i tension=22 sound() break end
        end end
    else
        if held("UP") then depth=depth-1.5 tension=tension+.8+(sin(tick*.06)>.5 and 1.4 or 0)
        else tension=max(0,tension-1.4) depth=min(355,depth+.14) end
        if tension>=100 then phase="cast" tension=0 sound("hit") end
        if depth<=45 then
            caught=caught+1 score=score+100 phase="cast" fish[haul].y=130+random(280) sound("reward")
        end
    end
    if caught>=5 then finish(true) elseif tick>7200 then finish(false) end
    Flow.set("depth",depth) Flow.set("tension",tension) Flow.set("hooked",phase=="reel" and 1 or 0)
    local nearest=fish[1]
    for _,f in ipairs(fish) do if abs(f.x-480)<abs(nearest.x-480) then nearest=f end end
    Flow.set("fishX",nearest.x) Flow.set("fishY",nearest.y)
end
renderGame=function()
    card(110,113,740,352)
    for y=1,9 do box(C.line,120,120+y*35,720,1) end
    box(C.cream,479,94,2,depth) puck(480,95+depth,6,C.accent)
    for i,f in ipairs(fish) do
        local a,b=f.x,f.y if phase=="reel" and i==haul then a,b=480,depth+101 end
        oval(C.other,a-14,b-7,28,14) box(C.accent,a+14,b-5,7,10) puck(a-7,b-2,2,C.ink)
    end
    card(390,87,180,25,C.cream)
    label(caught.." / 5",782,99,18)
    box(C.line,110,470,740,7) box(tension>75 and C.other or C.accent,110,470,tension*7.4,7)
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
