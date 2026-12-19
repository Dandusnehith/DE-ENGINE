-- Signal Steps | DE ENGINE 0.3.0 | DS_DEX_DEV Studios
local C={
    title="Signal Steps",
    description="Follow a fixed chart and hit the beat in four lanes.",
    controls="Arrow keys: play the matching lane",
    accent="#ed99b2",
    other="#81d1cd",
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

local notes,index,combo,miss,judgment
initGame=function()
    notes={} for i=1,32 do notes[i]={t=100+i*29,lane=(i*7+floor(i/4))%4+1} end
    index,combo,miss,judgment=1,0,0,"Listen. Watch. Press on the line."
    hint="Land 20 notes to finish the chart."
end
updateGame=function()
    for lane,k in ipairs({"LEFT","DOWN","UP","RIGHT"}) do if tap(k) then
        local n=notes[index]
        if n and n.lane==lane and abs(n.t-tick)<12 then
            n.done=true index=index+1 combo=combo+1 score=score+1 judgment=abs(n.t-tick)<5 and "PERFECT" or "GOOD" sound()
        else combo=0 judgment="EARLY / WRONG LANE" end
    end end
    local n=notes[index]
    if n and tick>n.t+12 then n.done=true index=index+1 miss=miss+1 combo=0 judgment="MISS" end
    if index>#notes then finish(score>=20) end
    Flow.set("nextLane",notes[index] and notes[index].lane or 0)
    Flow.set("nextTick",notes[index] and notes[index].t or 0)
end
renderGame=function()
    for lane=1,4 do
        local x=246+(lane-1)*118
        card(x,96,105,367) card(x+5,391,95,42,held(({"LEFT","DOWN","UP","RIGHT"})[lane]) and C.accent or C.line)
        label(({"←","↓","↑","→"})[lane],x+52,413,26)
    end
    for _,n in ipairs(notes) do if not n.done then
        local y=410-(n.t-tick)*2
        if y>100 and y<455 then card(254+(n.lane-1)*118,y-9,88,18,C.accent) end
    end end
    label(judgment,480,85,14,C.accent) label("CHAIN "..combo,123,240,17)
    label("MISS "..miss,837,240,17)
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
