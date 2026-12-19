-- Clockwork Pinball | DE ENGINE 0.3.0 | DS_DEX_DEV Studios
local C={
    title="Clockwork Pinball",
    description="Launch, flip and ricochet off bumpers to reach 1200.",
    controls="Space: launch   Left / Right: flippers",
    accent="#e1bc79",
    other="#a2cdd5",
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

local x,y,vx,vy,lives,launched,bumper
initGame=function() x,y,vx,vy,lives,launched=670,426,0,0,3,false bumper={{400,190},{555,210},{473,295}} hint="Space launches. Left/Right flippers kick near the bottom. Reach 1200." end
updateGame=function()
    if not launched then if tap("SPACE") then x,y,vx,vy,launched=670,426,-2.4,-10,true end return end
    vy=vy+.14 x=x+vx y=y+vy
    if x<278 or x>682 then vx=-vx x=clamp(x,278,682) end
    if y<109 then vy=abs(vy) end
    for _,b in ipairs(bumper) do
        if hit(x,y,b[1],b[2],34) then
            local a=math.atan(y-b[2],x-b[1])
            x,y=b[1]+cos(a)*36,b[2]+sin(a)*36 vx,vy=cos(a)*5.4,sin(a)*5.4 score=score+50 sound()
        end
    end
    if y>385 and y<437 then
        if held("LEFT") and x>290 and x<480 then vy=-7.4 vx=2.1 sound() end
        if held("RIGHT") and x>=480 and x<670 then vy=-7.4 vx=-2.1 sound() end
    end
    if y>476 then lives=lives-1 launched=false if lives==0 then finish(false) end end
    if score>=1200 then finish(true) end
    Flow.set("ballY",y) Flow.set("launched",launched and 1 or 0)
end
renderGame=function()
    card(260,92,440,385,C.line) card(272,104,416,360,C.panel)
    for i,b in ipairs(bumper) do puck(b[1],b[2],26,C.accent) puck(b[1],b[2],17,C.ink) label(i,b[1],b[2],18) end
    Draw.strip(held("LEFT") and C.cream or C.other,296,420,139,13,310,140)
    Draw.strip(held("RIGHT") and C.cream or C.other,525,420,139,13,510,140)
    puck(x,y,8,C.cream) label("BALLS  "..lives,788,230,20)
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
