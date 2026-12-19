-- Switchyard | DE ENGINE 0.3.0 | DS_DEX_DEV Studios
local C={
    title="Switchyard",
    description="Rotate elbow and straight tiles to connect the terminals.",
    controls="Arrows: select tile   Space: rotate",
    accent="#a9cfb5",
    other="#dda98c",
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

local cells,selected,solved,turns
local answer={2,2,2,3,0, 0,0,0,1,0, 0,6,2,4,0, 0,1,0,0,0, 0,1,0,0,0}
-- Tile 1 vertical, 2 horizontal, 3 left/down, 4 left/up, 5 right/up, 6 right/down.
local ports={{0,1,0,1},{1,0,1,0},{1,1,0,0},{1,0,0,1},{0,0,1,1},{0,1,1,0}}
local rotation={2,1,4,5,6,3}
initGame=function()
    cells={} for i,a in ipairs(answer) do cells[i]=a==0 and 0 or rotation[a] end
    selected,turns,solved=1,0,false hint="Connect the left inlet to the bottom outlet. Rotate with Space."
end
local function connected()
    local seen={} local c,entry=1,1
    for _=1,26 do
        if c==22 and ports[cells[c]] and ports[cells[c]][entry]==1 and ports[cells[c]][2]==1 then return true end
        local p=ports[cells[c]]
        if not p or p[entry]~=1 or seen[c] then return false end
        seen[c]=true
        local exit=1 for i=1,4 do if i~=entry and p[i]==1 then exit=i end end
        local col=(c-1)%5
        if (exit==1 and col==0) or (exit==3 and col==4) then return false end
        c=c+({-1,5,1,-5})[exit] entry=({3,4,1,2})[exit]
    end
    return false
end
updateGame=function()
    selected=cursor(selected,5,25)
    if tap("SPACE") and cells[selected]>0 then cells[selected]=rotation[cells[selected]] turns=turns+1 sound()
        if connected() then score=max(100,1000-turns*10) solved=true finish(true) end end
end
renderGame=function()
    for i=1,25 do
        local x=319+(i-1)%5*66 local y=110+floor((i-1)/5)*66
        card(x,y,60,60)
        local p=ports[cells[i]]
        if p then
            puck(x+30,y+30,7,C.accent)
            if p[1]==1 then box(C.accent,x,y+26,30,8) end
            if p[2]==1 then box(C.accent,x+26,y+30,8,30) end
            if p[3]==1 then box(C.accent,x+30,y+26,30,8) end
            if p[4]==1 then box(C.accent,x+26,y,8,30) end
        end
        if selected==i then outline(x-2,y-2,64,64,C.cream) end
    end
    label("IN →",268,139,21,C.other) label("↓ OUT",416,465,17,C.other)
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
