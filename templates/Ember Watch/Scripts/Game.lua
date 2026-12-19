-- Ember Watch | DE ENGINE 0.3.0 | DS_DEX_DEV Studios
local C={
    title="Ember Watch",
    description="Build and upgrade towers across three threatened lanes.",
    controls="Up / Down: lane   Space: build or upgrade",
    accent="#e9a074",
    other="#add5a2",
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

local towers,enemies,lane,money,hp,spawned,wave
initGame=function() towers={0,0,0} enemies={} lane,money,hp,spawned,wave=2,6,10,0,1 hint="1 tower costs 3. Upgrade costs 4. Protect all three lanes." end
updateGame=function()
    if tap("UP") then lane=max(1,lane-1) elseif tap("DOWN") then lane=min(3,lane+1) end
    if tap("SPACE") then
        local cost=towers[lane]==0 and 3 or 4
        if money>=cost and towers[lane]<3 then money=money-cost towers[lane]=towers[lane]+1 sound() end
    end
    if tick%85==0 and spawned<36 then
        spawned=spawned+1 wave=1+floor(spawned/12)
        enemies[#enemies+1]={x=829,lane=(spawned-1)%3+1,hp=2+floor(spawned/12)}
    end
    if tick%70==0 then money=money+1 end
    for i=#enemies,1,-1 do
        local e=enemies[i] e.x=e.x-.7-wave*.07
        if tick%45==0 and towers[e.lane]>0 then e.hp=e.hp-towers[e.lane] end
        if e.hp<=0 then table.remove(enemies,i) score=score+10 money=money+1 sound()
        elseif e.x<218 then table.remove(enemies,i) hp=hp-1 sound("hit") end
    end
    if hp<=0 then finish(false) elseif spawned==36 and #enemies==0 then finish(true) end
    Flow.set("lane",lane) Flow.set("money",money) Flow.set("level",towers[lane]) Flow.set("health",hp)
end
renderGame=function()
    for i=1,3 do
        local y=139+i*84
        card(220,y-30,620,60)
        outline(116,y-32,87,64,i==lane and C.accent or C.line)
        label(towers[i]==0 and "+" or towers[i],160,y,27,C.accent)
        if tick%45<5 and towers[i]>0 then box(C.accent,205,y,630,2) end
    end
    for _,e in ipairs(enemies) do puck(e.x,139+e.lane*84,14,C.other) label(e.hp,e.x,139+e.lane*84,13,C.ink) end
    label("COINS "..money.."   /   BASE "..hp,480,114,21)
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
