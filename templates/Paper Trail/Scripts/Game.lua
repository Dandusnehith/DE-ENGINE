-- Paper Trail | DE ENGINE 0.3.0 | DS_DEX_DEV Studios
local C={
    title="Paper Trail",
    description="Find three keys and follow the corridors to the exit.",
    controls="Arrows: walk",
    accent="#e7c480",
    other="#a9c8ba",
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

local maze,x,y,keys,steps
-- 1 wall, 0 floor, 2 key, 3 exit. Explicit layout is easy to edit in Code Studio.
local rows={
{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
{1,0,0,0,1,0,0,0,0,0,1,0,0,2,1},
{1,0,1,0,1,0,1,1,1,0,1,0,1,0,1},
{1,0,1,0,0,0,1,2,1,0,0,0,1,0,1},
{1,0,1,1,1,0,1,0,1,1,1,0,1,0,1},
{1,0,0,0,1,0,0,0,0,0,1,0,0,0,1},
{1,1,1,0,1,1,1,1,1,0,1,1,1,0,1},
{1,2,0,0,0,0,0,0,1,0,0,0,0,3,1},
{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}}
initGame=function()
    maze={} for r=1,9 do maze[r]={} for c=1,15 do maze[r][c]=rows[r][c] end end
    x,y,keys,steps=2,2,0,0 hint="Find three brass keys. Escape through the green door."
end
updateGame=function()
    local dx=tap("RIGHT") and 1 or tap("LEFT") and -1 or 0
    local dy=tap("DOWN") and 1 or tap("UP") and -1 or 0
    if dx~=0 or dy~=0 then
        if maze[y+dy][x+dx]~=1 then x,y=x+dx,y+dy steps=steps+1 sound() end
        if maze[y][x]==2 then maze[y][x]=0 keys=keys+1 score=score+100 sound("reward") end
        if maze[y][x]==3 and keys==3 then score=score+max(10,500-steps) finish(true) end
    end
    Flow.set("x",x) Flow.set("y",y) Flow.set("keys",keys)
end
renderGame=function()
    for r=1,9 do for c=1,15 do
        local a,b=191+(c-1)*38,105+(r-1)*38
        card(a,b,35,35,maze[r][c]==1 and C.line or C.panel)
        if maze[r][c]==2 then puck(a+18,b+18,7,C.other) end
        if maze[r][c]==3 then card(a+5,b+5,25,25,C.accent) end
    end end
    puck(209+(x-1)*38,123+(y-1)*38,11,C.cream)
    label("KEYS  "..keys.." / 3    STEPS  "..steps,480,465,18)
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
