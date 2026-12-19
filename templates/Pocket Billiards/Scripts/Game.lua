-- Pocket Billiards | DE ENGINE 0.3.0 | DS_DEX_DEV Studios
local C={
    title="Pocket Billiards",
    description="Set the angle, charge a shot and pocket five balls.",
    controls="Left / Right: aim   Hold and release Space: power",
    accent="#93c7ad",
    other="#e8ba8c",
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

local balls,angle,power,charging,shots
local pockets={{150,135},{480,135},{810,135},{150,422},{480,422},{810,422}}
initGame=function()
    balls={{x=300,y=279,vx=0,vy=0,c=C.cream}}
    for i=1,5 do balls[#balls+1]={x=530+floor(i/3)*25,y=246+i%3*25,vx=0,vy=0,c=i%2==0 and C.accent or C.other} end
    angle,power,charging,shots=0,0,false,0 hint="Aim with Left/Right. Hold Space for power, release to shoot."
end
updateGame=function()
    local moving=false for _,b in ipairs(balls) do if abs(b.vx)+abs(b.vy)>.09 then moving=true end end
    if not moving then
        local dx=direction() angle=angle+dx*.028
        if held("SPACE") then charging=true power=min(10,power+.16)
        elseif charging then
            balls[1].vx=cos(angle)*power balls[1].vy=sin(angle)*power power=0 charging=false shots=shots+1 sound()
        end
    end
    for i,b in ipairs(balls) do
        if not b.sunk then
            b.x,b.y=b.x+b.vx,b.y+b.vy b.vx,b.vy=b.vx*.984,b.vy*.984
            for j=i+1,#balls do local c=balls[j]
                if not c.sunk and hit(b.x,b.y,c.x,c.y,19) then
                    local a=math.atan(c.y-b.y,c.x-b.x) local nx,ny=cos(a),sin(a)
                    local v=(b.vx-c.vx)*nx+(b.vy-c.vy)*ny
                    if v>0 then b.vx=b.vx-v*nx b.vy=b.vy-v*ny c.vx=c.vx+v*nx c.vy=c.vy+v*ny end
                end
            end
            local pocket=false for _,p in ipairs(pockets) do if hit(b.x,b.y,p[1],p[2],18) then pocket=true end end
            if pocket then
                if i==1 then b.x,b.y,b.vx,b.vy=300,279,0,0 shots=shots+1 sound("hit")
                else b.sunk=true score=score+100 sound("reward") end
            else
                if b.x<160 or b.x>800 then b.vx=-b.vx b.x=clamp(b.x,160,800) end
                if b.y<145 or b.y>412 then b.vy=-b.vy b.y=clamp(b.y,145,412) end
            end
        end
    end
    if score==500 then finish(true) elseif shots>=18 and not moving then finish(false) end
    Flow.set("shots",shots) Flow.set("cueX",balls[1].x) Flow.set("cueY",balls[1].y)
    Flow.set("moving",moving and 1 or 0)
end
renderGame=function()
    card(129,114,702,330,C.line) card(146,131,668,296,C.panel)
    for _,p in ipairs(pockets) do puck(p[1],p[2],16,C.ink) end
    for _,b in ipairs(balls) do if not b.sunk then puck(b.x,b.y,10,b.c) puck(b.x-3,b.y-3,2,"#ffffff") end end
    for i=1,12 do puck(balls[1].x+cos(angle)*i*5,balls[1].y+sin(angle)*i*5,1.5,C.cream) end
    box(C.accent,300,459,power*36,7) label("SHOTS "..shots.." / 18",776,465,17)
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
