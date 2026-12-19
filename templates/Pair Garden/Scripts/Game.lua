-- Pair Garden | DE ENGINE 0.3.0 | DS_DEX_DEV Studios
local C={
    title="Pair Garden",
    description="Uncover eight matching pairs at your own pace.",
    controls="Arrows: select card   Space: reveal",
    accent="#c2d698",
    other="#dfaca1",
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

local cards,selected,first,second,wait,matched,moves
initGame=function()
    cards={} for i=1,16 do cards[i]={n=(i-1)%8+1,open=false,done=false} end
    for i=16,2,-1 do local j=random(i) cards[i],cards[j]=cards[j],cards[i] end
    selected,first,second,wait,matched,moves=1,0,0,0,0,0 hint="Uncover eight pairs. There is no timer."
end
updateGame=function()
    selected=cursor(selected,4,16)
    if wait>0 then wait=wait-1 if wait==0 then cards[first].open=false cards[second].open=false first,second=0,0 end return end
    if tap("SPACE") and not cards[selected].open and not cards[selected].done then
        cards[selected].open=true sound()
        if first==0 then first=selected else
            second=selected moves=moves+1
            if cards[first].n==cards[second].n then
                cards[first].done=true cards[second].done=true first,second=0,0 matched=matched+1 score=matched*100 sound("reward")
                if matched==8 then score=score+max(0,500-moves*10) finish(true) end
            else wait=42 end
        end
    end
    Flow.set("selected",selected)
    Flow.set("revealed",cards[selected].open and cards[selected].n or 0)
    Flow.set("waiting",wait)
end
renderGame=function()
    for i,c in ipairs(cards) do
        local x,y=285+(i-1)%4*99,103+floor((i-1)/4)*86
        card(x,y,89,76,c.done and C.line or c.open and C.accent or C.panel)
        if c.open or c.done then label(c.n,x+44,y+38,32,c.open and C.ink or C.cream)
        else puck(x+44,y+38,10,C.line) end
        if selected==i then outline(x-3,y-3,95,82,C.cream) end
    end
    label("PAIRS "..matched.."/8    TURNS "..moves,480,465,18)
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
