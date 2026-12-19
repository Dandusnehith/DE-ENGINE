-- Orchard Coil | DE ENGINE 0.3.0 | DS_DEX_DEV Studios
local C={
    title="Orchard Coil",
    description="Grow a snake through twelve fruit without crossing its tail.",
    controls="Arrow keys: turn",
    accent="#acd17f",
    other="#edac79",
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

local snake,dx,dy,food,moveAt
local function fruit()
    local free={}
    for y=1,14 do for x=1,26 do
        local blocked=false for _,s in ipairs(snake) do if s.x==x and s.y==y then blocked=true end end
        if not blocked then free[#free+1]={x=x,y=y} end
    end end
    food=free[random(#free)]
end
initGame=function()
    snake={{x=10,y=7},{x=9,y=7},{x=8,y=7}} dx,dy,moveAt=1,0,0 fruit()
    hint="Eat twelve fruit. The tail grows after every bite."
end
updateGame=function()
    if tap("LEFT") and dx==0 then dx,dy=-1,0 elseif tap("RIGHT") and dx==0 then dx,dy=1,0
    elseif tap("UP") and dy==0 then dx,dy=0,-1 elseif tap("DOWN") and dy==0 then dx,dy=0,1 end
    if tick%9~=0 then return end
    local h={x=snake[1].x+dx,y=snake[1].y+dy}
    if h.x<1 or h.x>26 or h.y<1 or h.y>14 then finish(false) return end
    local eat=h.x==food.x and h.y==food.y
    for i=1,#snake-(eat and 0 or 1) do
        if snake[i].x==h.x and snake[i].y==h.y then finish(false) return end
    end
    table.insert(snake,1,h)
    if eat then score=score+1 sound("reward") if score>=12 then finish(true) else fruit() end
    else table.remove(snake) end
    Flow.set("headX",h.x) Flow.set("headY",h.y)
end
renderGame=function()
    card(138,88,684,372)
    for y=1,14 do for x=1,26 do box("#344147",139+x*25,89+y*25,2,2) end end
    for i,s in ipairs(snake) do card(138+s.x*25,88+s.y*25,23,23,i==1 and C.cream or C.accent) end
    puck(150+food.x*25,100+food.y*25,9,C.other)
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
