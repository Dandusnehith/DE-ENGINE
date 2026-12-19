-- Chalk Courier | DE ENGINE 0.3.0 | DS_DEX_DEV Studios
local C={
    title="Chalk Courier",
    description="Plan a circuit through ten stops and minimize the distance.",
    controls="Left / Right: choose stop   Space: travel   Z: undo",
    accent="#a7cbbf",
    other="#edba80",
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

local towns,current,path,visited,distance
initGame=function()
    towns={{160,280},{281,141},{410,188},{543,122},{718,167},{809,290},{682,401},{508,348},{366,420},{211,397}}
    current,path,visited,distance=1,{1},{[1]=true},0
    hint="Plan a circuit through every stop. Left/Right picks a stop; Space travels."
end
updateGame=function()
    if tap("RIGHT") then current=current%#towns+1 end
    if tap("LEFT") then current=(current+#towns-2)%#towns+1 end
    if tap("SPACE") then
        local last=towns[path[#path]] local next=towns[current]
        if current==path[#path] then return end
        if visited[current] and not (current==1 and #path==10) then return end
        distance=distance+math.sqrt((last[1]-next[1])^2+(last[2]-next[2])^2)
        path[#path+1]=current visited[current]=true score=#path-1 sound()
        if current==1 and #path==11 then score=max(1,floor(3000-distance)) finish(true) end
    end
    if tap("Z") and #path>1 then
        local last=table.remove(path) visited[last]=nil
        local a,b=towns[last],towns[path[#path]]
        distance=distance-math.sqrt((a[1]-b[1])^2+(a[2]-b[2])^2) score=#path-1
    end
end
renderGame=function()
    for i=2,#path do
        local a,b=towns[path[i-1]],towns[path[i]]
        for j=0,30 do puck(a[1]+(b[1]-a[1])*j/30,a[2]+(b[2]-a[2])*j/30,2,C.accent) end
    end
    for i,p in ipairs(towns) do
        if current==i then puck(p[1],p[2],30,C.cream) end
        puck(p[1],p[2],23,visited[i] and C.accent or C.panel)
        label(i,p[1],p[2],20,visited[i] and C.ink or C.cream)
    end
    label("DISTANCE "..floor(distance).."   /   Z Undo",480,466,18)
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
