-- Prism Break | DE ENGINE 0.3.0 | DS_DEX_DEV Studios
local C={
    title="Prism Break",
    description="Clear a wall of glass with a paddle and ball.",
    controls="Left / Right: paddle   Space: launch",
    accent="#7ad6d0",
    other="#ed9965",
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

local paddle,bx,by,vx,vy,lives,bricks,launched
initGame=function()
    paddle,bx,by,vx,vy,lives,launched=480,480,416,2.8,-4.8,3,false
    bricks={}
    for row=1,4 do for col=1,10 do
        bricks[#bricks+1]={x=104+(col-1)*76,y=108+(row-1)*31,hp=row==1 and 2 or 1}
    end end
    hint="Clear the glass. Space launches the ball."
end
updateGame=function()
    local dx=direction()
    paddle=clamp(paddle+dx*8,146,814)
    if not launched then bx,by=paddle,416 if tap("SPACE") then launched=true end return end
    local oldY=by
    bx,by=bx+vx,by+vy
    if bx<92 or bx>868 then vx=-vx bx=clamp(bx,92,868) end
    if by<92 then vy=abs(vy) end
    if vy>0 and by>425 and oldY<=425 and abs(bx-paddle)<65 then
        vy=-abs(vy) vx=(bx-paddle)/13 sound()
    end
    for _,b in ipairs(bricks) do
        if b.hp>0 and bx>b.x-8 and bx<b.x+69 and by>b.y-8 and by<b.y+25 then
            b.hp=b.hp-1 vy=-vy by=oldY score=score+10 sound() break
        end
    end
    if by>478 then lives=lives-1 launched=false vy=-4.8 if lives==0 then finish(false) end end
    local left=0 for _,b in ipairs(bricks) do if b.hp>0 then left=left+1 end end
    if left==0 then finish(true) end
    Flow.set("ballX",bx) Flow.set("paddle",paddle)
    Flow.set("ballY",by) Flow.set("launched",launched and 1 or 0)
end
renderGame=function()
    outline(82,85,796,392,C.line)
    for i,b in ipairs(bricks) do if b.hp>0 then card(b.x,b.y,61,19,b.hp==2 and C.cream or (i%2==0 and C.accent or C.other)) end end
    card(paddle-60,434,120,11,C.cream) puck(bx,by,8,C.accent)
    label("LIVES  "..lives,802,464,13)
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
