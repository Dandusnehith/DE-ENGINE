-- Foundry Shift | DE ENGINE 0.3.0 | DS_DEX_DEV Studios
local C={
    title="Foundry Shift",
    description="Route thirty cargo crates into their matching bins.",
    controls="Up / Down: bin   Space: route cargo",
    accent="#e7ac86",
    other="#a7cabd",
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

local crates,lane,miss,spawned
initGame=function() crates={} lane,miss,spawned=2,0,0 hint="Match the bin to the cargo stripe. Up/Down selects a bin. Space routes cargo." end
updateGame=function()
    if tap("UP") then lane=max(1,lane-1) end if tap("DOWN") then lane=min(3,lane+1) end
    if tick%78==0 and spawned<30 then
        spawned=spawned+1 crates[#crates+1]={x=140,color=(spawned*7)%3+1}
    end
    if tap("SPACE") then
        for i,c in ipairs(crates) do if c.x>550 and c.x<715 then
            if c.color==lane then score=score+1 sound("reward") else miss=miss+1 sound("hit") end
            table.remove(crates,i) break
        end end
    end
    for i=#crates,1,-1 do
        crates[i].x=crates[i].x+2.7
        if crates[i].x>738 then table.remove(crates,i) miss=miss+1 end
    end
    if miss>=6 then finish(false) elseif spawned==30 and #crates==0 then finish(score>=25) end
    Flow.set("cargo",crates[1] and crates[1].color or 0) Flow.set("cargoX",crates[1] and crates[1].x or 0)
    Flow.set("lane",lane) Flow.set("miss",miss)
end
renderGame=function()
    card(115,240,640,81)
    for i=0,24 do box(C.line,125+(i*26+tick*2.7)%615,248,3,65) end
    outline(550,232,165,97,C.cream)
    local colors={C.accent,C.other,C.cream}
    for _,c in ipairs(crates) do card(c.x-21,251,42,58,C.line) box(colors[c.color],c.x-18,255,36,11) label(c.color,c.x,289,20) end
    for i=1,3 do card(779,113+i*88,70,70,colors[i]) label(i,814,148+i*88,22,C.ink)
        if i==lane then outline(773,107+i*88,82,82,C.cream) end end
    label("SORTED "..score.."    MISSED "..miss.."/6",399,392,23)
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
