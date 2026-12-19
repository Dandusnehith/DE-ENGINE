-- Copper Rally | DE ENGINE 0.3.0 | DS_DEX_DEV Studios
local C={
    title="Copper Rally",
    description="Play a seven-point rally against a measured opponent.",
    controls="Up / Down: paddle",
    accent="#f3ac72",
    other="#b7ced4",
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

local x,y,dx,dy,player,opponent,them,serve
initGame=function() x,y,dx,dy,player,opponent,them,serve=480,270,4,2,270,270,0,60 hint="First to seven. Deflect with the paddle edge." end
updateGame=function()
    local _,v=direction() player=clamp(player+v*6,145,410)
    opponent=clamp(opponent+clamp(y-opponent,-2.4,2.4),140,411)
    if serve>0 then serve=serve-1 return end
    x,y=x+dx,y+dy
    if y<106 or y>446 then dy=-dy y=clamp(y,106,446) end
    if dx<0 and x<149 and x>132 and abs(y-player)<51 then dx=abs(dx)+.12 dy=(y-player)/13 sound() end
    if dx>0 and x>811 and x<828 and abs(y-opponent)<51 then dx=-abs(dx)-.12 dy=(y-opponent)/14 end
    if x<90 or x>870 then
        if x>870 then score=score+1 sound("reward") else them=them+1 sound("hit") end
        x,y,dx,dy,serve=480,270,score%2==0 and -4 or 4,2,50
    end
    if score>=7 then finish(true) elseif them>=7 then finish(false) end
    Flow.set("ballY",y) Flow.set("paddle",player)
end
renderGame=function()
    outline(100,96,760,360,C.line)
    for i=0,11 do box(C.line,479,102+i*30,2,15) end
    card(130,player-45,14,90,C.accent) card(816,opponent-45,14,90,C.other)
    puck(x,y,8,C.cream) label(score.." : "..them,480,128,28)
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
