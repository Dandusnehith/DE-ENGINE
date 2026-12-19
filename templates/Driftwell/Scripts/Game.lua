-- Driftwell | DE ENGINE 0.3.0 | DS_DEX_DEV Studios
local C={
    title="Driftwell",
    description="Rotate falling shapes and clear six rows.",
    controls="Left / Right: move   Up: rotate   Down: fall   Space: drop",
    accent="#c1acf1",
    other="#f2b775",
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

local grid,piece,px,py,lines,serial
local shapes={{{0,0},{1,0},{0,1},{1,1}},{{-1,0},{0,0},{1,0},{2,0}},{{0,-1},{0,0},{0,1},{1,1}},{{-1,0},{0,0},{1,0},{0,1}},{{-1,0},{0,0},{0,1},{1,1}}}
local function valid(x,y,p)
    for _,b in ipairs(p) do local a,c=x+b[1],y+b[2]
        if a<1 or a>10 or c>14 or (c>0 and grid[key(a,c)]) then return false end end
    return true
end
local function spawn()
    serial=serial+1 piece=shapes[(serial-1)%#shapes+1] px,py=5,1
    if not valid(px,py,piece) then finish(false) end
end
local function drop()
    if valid(px,py+1,piece) then py=py+1 return true end
    for _,b in ipairs(piece) do
        if py+b[2]<1 then finish(false) return false end
        grid[key(px+b[1],py+b[2])]=serial%3+1
    end
    local y=14
    while y>=1 do
        local full=true for x=1,10 do if not grid[key(x,y)] then full=false end end
        if full then
            for row=y,2,-1 do for x=1,10 do grid[key(x,row)]=grid[key(x,row-1)] end end
            for x=1,10 do grid[key(x,1)]=nil end
            lines=lines+1 score=score+100 sound("reward")
        else y=y-1 end
    end
    if lines>=6 then finish(true) else spawn() end
    return false
end
initGame=function() grid={} serial,lines=0,0 spawn() hint="Clear six rows. Up rotates; Space drops." end
updateGame=function()
    local d=tap("LEFT") and -1 or tap("RIGHT") and 1 or 0
    if d~=0 and valid(px+d,py,piece) then px=px+d end
    if tap("UP") then local rotated={} for _,b in ipairs(piece) do rotated[#rotated+1]={-b[2],b[1]} end
        if valid(px,py,rotated) then piece=rotated end end
    if tap("SPACE") then for i=1,16 do if not drop() then break end end
    elseif tick%(held("DOWN") and 3 or 28)==0 then drop() end
    Flow.set("lines",lines) Flow.set("pieces",serial) Flow.set("x",px) Flow.set("y",py)
    Flow.set("shape",(serial-1)%#shapes+1)
    for row=1,14 do
        local mask=0 for col=1,10 do if grid[key(col,row)] then mask=mask+2^(col-1) end end
        Flow.set("row"..row,mask)
    end
end
renderGame=function()
    card(337,94,286,370)
    local function tile(x,y,c) if y>0 then card(342+(x-1)*27,99+(y-1)*25,25,23,c) end end
    for y=1,14 do for x=1,10 do local v=grid[key(x,y)] if v then tile(x,y,v==1 and C.accent or v==2 and C.cream or C.other) end end end
    for _,b in ipairs(piece) do tile(px+b[1],py+b[2],C.accent) end
    label("LINES "..lines.." / 6",755,206,24)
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
