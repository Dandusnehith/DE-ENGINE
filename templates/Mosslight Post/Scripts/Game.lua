-- Mosslight Post | one fixed tick = 1/60 second. A cell is row * 10 + column.
-- Start, parcels, stamps, hedges, optional shortest route (L=1,R=2,U=3,D=4).
local routes = {
-- ROUTES
    {32, {34}, {36}, {12,17,26,45,51,53,57,65}, {2,2,2}},
    {42, {44}, {25}, {11,15,22,34,37,52,56,64}, {2,2,4,2,3,3}},
    {43, {33,45}, {13,46}, {14,22,26,36,41,54,57,67}, {2,2,1,1,3,3}},
    {53, {34,52}, {62,56}, {13,14,17,22,26,41,44,45,47,63}, {2,2,2,3,3,1,1,3,1,4,4,1,4,2,2,2}},
    {45, {22,42}, {41,53}, {16,25,35,37,43,63,66}, {1,3,1,1,4,1,4,2,3,3,2,3,1,3,1,4,4}},
    {42, {46,26}, {36,52}, {11,15,23,34,41,53,64,65}, {2,2,2,3,2,2,3,3,1,4,2,4,4,1,1,1,1,3,1,4}},
    {66, {55,56}, {21,15}, {14,26,33,37,42,47}, {1,3,3,3,3,4,4,4,4,2,2,3,1,1,1,1,1,4,1,3,3,3}},
    {27, {46,35}, {23,22}, {26,34,42,52,61,65}, {4,4,1,1,1,4,1,3,3,1,3,3,2,2,4,1,2,2,4,2,4,1,1,4,1,3,3}},
    {22, {46,25}, {47,12}, {11,15,21,31,36,63}, {2,2,2,2,3,2,4,4,4,1,4,4,2,3,1,3,1,1,1,4,1,3,3,3}},
    {51, {24,55}, {37,22}, {15,21,23,45,46,53,61,62,65}, {2,3,3,3,3,2,2,4,2,4,1,1,4,1,3,2,2,4,4,2,2,4,2,3,3}},
    {65, {35,56,36}, {21,37,14}, {23,24,32,34,42,46,67}, {3,3,3,3,2,2,4,4,4,1,1,3,3,2,3,3,1,4,4,4,4,1,1,1,4,1,3,3,3}},
    {36, {22,43,32}, {12,56,54}, {13,14,23,25,42,61,62,63,66}, {1,1,4,4,1,1,1,3,3,2,2,4,3,1,3,1,4,4,4,2,2,3,3,2,2,4,2,2,3,3,1,4,4}},
    {47, {44,22,33}, {62,35,17}, {14,16,21,25,41,45,53,61,63}, {1,3,1,1,3,1,3,1,4,4,2,2,2,2,4,2,3,3,1,4,4,4,1,1,3,1,3,2,1,1,4,4}},
    {33, {56,34,36}, {44,57,41}, {12,25,26,32,45,53,64,67}, {4,2,3,4,4,2,2,3,2,3,1,1,1,4,1,1,1,3,3,2,2,4,2,4,1,1,2,3,3,3,2,4,4}},
    {34, {26,32,25}, {54,31,45}, {13,33,36,43,46,52,53,57,64}, {3,3,2,4,3,2,2,4,1,1,3,1,4,1,1,1,4,4,2,3,1,3,2,2,2,3,2,2,4,1,4,3,1,4,4,3,3,1,1,3,1,4}},
    {33, {35,43,24}, {17,15,55}, {12,27,34,36,41,46,52,62,64}, {1,4,2,4,2,2,3,3,3,4,4,4,1,1,3,2,1,3,3,2,3,2,2,4,1,4,4,1,1,3,3,2,1,4,4,2,2,3,3}},
    {14, {26,42,36}, {67,61,31}, {13,15,23,33,46,55,63,64}, {4,2,2,3,2,4,4,4,4,3,3,1,1,4,1,1,1,3,1,4,4,2,2,2,3,2,3,3,1,4,2,4,1,1,1,4,1,3}},
    {66, {25,53,24}, {27,57,44}, {13,21,23,31,45,51,55,56,63}, {1,1,3,3,1,1,4,2,3,2,3,2,2,2,4,4,4,1,1,1,3,3,1,3,2,2,2,3,2,4,4,1,3,3,3,1,1,4,4,3,2,2}},
-- ROUTES
}
local names = {"Meadow Gate","The Crooked Oak","Twin Pines","Clover Court","Orchard Lane","Rain Barrel",
    "Robin's Hill","Bracken Bend","Honey Hollow","The Glasshouse","Windfall","Little Orchard",
    "The Old Mill","Acorn Market","Lily Crossing","Lost Letters","Last Light","Home Again"}
local shifts, keys = {-1,1,-10,10}, {"LEFT","RIGHT","UP","DOWN"}
local box, text, img, oval = Draw.box, Draw.text, Draw.image, Draw.oval
local tap, held = Input.tapped, Input.is_pressed
local cream, gold, pine = "#fff3cc","#ffcb61","#15372f"
local page, level, time, muted = "title", 1, 0, false
local fox, parcels, stamps, solid, history, repeatIn, hint, slide, old, bumped
local function set(list)
    local result = {}
    for _,v in ipairs(list) do result[v]=true end
    return result
end
local function start()
    local r=routes[level]
    fox, parcels, stamps, solid = r[1], set(r[2]), set(r[3]), set(r[4])
    history, repeatIn, hint, slide, old, bumped = {}, 0, "", 0, fox, 0
    page="play"
end
local function free(p)
    return p>10 and p<68 and p%10>=1 and p%10<=7 and not solid[p]
end
local function move(k)
    local d=shifts[k]
    local next=fox+d
    local push=parcels[next]
    if not free(next) or (push and (not free(next+d) or parcels[next+d])) then
        bumped=5
        return
    end
    if push then
        parcels[next],parcels[next+d]=nil,true
        Game.sound(stamps[next+d] and "reward" or "tap",.40)
    end
    history[#history+1]={key=k, pushed=push}
    old, fox, slide, hint=fox, next, 6, ""
    for cell in pairs(stamps) do if not parcels[cell] then return end end
    page="won"
    Game.sound("launch",.52)
    local best=Game.get("best"..level)
    if best==0 or best>#history then Game.set("best"..level,#history) end
    Game.set("cleared",math.max(level,Game.get("cleared")))
    Game.save(1)
end
local function play()
    if tap("Q") then page="pause" return end
    if tap("R") then start() return end
    if tap("Z") and #history>0 then
        local step=table.remove(history)
        local d=shifts[step.key]
        if step.pushed then parcels[fox+d],parcels[fox]=nil,true end
        old,fox,slide,hint=fox,fox-d,5,""
        Game.sound("tap",.24)
        return
    end
    if tap("H") then
        local answer=routes[level][5]
        for i,v in ipairs(history) do
            if answer[i]~=v.key then hint="Undo to rejoin the guide" return end
        end
        hint="Next step: "..keys[answer[#history+1]]
    end
    repeatIn=repeatIn-1
    for i,key in ipairs(keys) do
        if tap(key) or (held(key) and repeatIn<=0) then
            move(i)
            repeatIn=tap(key) and 15 or 9
            break
        end
    end
end
local function point(p)
    return 67+(p%10)*68,32+math.floor(p/10)*68
end
local function board()
    img("wood",0,0,960,540)
    box("#67102420",0,0,960,540)
    box("#352529",82,48,514,454,26)
    box("#b55930",82,41,514,454,26)
    box("#fcbd68",88,44,502,443,23)
    box("#643731",97,55,484,419,14)
    for y=1,6 do
        for x=1,7 do
            local p=y*10+x
            local a,b=point(p)
            box((x+y)%2==0 and "#fae7ac" or "#f1d295",a-33,b-33,66,66,6)
            if stamps[p] then
                oval("#267d60",a-28,b-28,56,56)
                oval("#90dc89",a-23,b-23,46,46)
                text("+",a,b-3,38,pine)
            end
        end
    end
    for p in pairs(solid) do
        local x,y=point(p)
        img("hedge",x-35,y-43,70,78)
    end
    local delivered=0
    for p in pairs(parcels) do
        local x,y=point(p)
        img("parcel",x-32,y-36,64,64)
        if stamps[p] then
            delivered=delivered+1
            oval("#267d60",x+6,y+5,26,26)
            text("✓",x+19,y+17,17,cream)
        end
    end
    local x,y=point(fox)
    local a,b=point(old)
    x=x+(a-x)*slide/6+math.sin(bumped*2)*3
    y=y+(b-y)*slide/6-5*math.sin(slide*math.pi/6)
    img("fox",x-35,y-43+math.sin(time/19)*2,70,75)
    slide,bumped=math.max(0,slide-1),math.max(0,bumped-1)
    box("#f214372f",622,54,298,430,24)
    text("R O U T E    "..level.."  /  "..#routes,771,92,15,gold)
    text(names[level],771,131,25,cream,1)
    box("#467161",649,162,244,2)
    text("Delivered   "..delivered.." / "..#routes[level][2],771,195,21,cream)
    text(#history.." steps    /    par "..#routes[level][5],771,229,17,gold)
    local best=Game.get("best"..level)
    text(best==0 and "No delivery yet" or "Best: "..best.." steps",771,258,15,"#a4d9ba")
    box("#244f42",639,284,264,74,13)
    text(hint=="" and "Push parcels onto" or hint,771,307,17,cream)
    text(hint=="" and "the green stamps." or "H   /   Show next hint",771,332,17,cream)
    text("Arrows   Move      Z   Undo",771,391,16,cream)
    text("R   Reset     H   Hint     Q   Pause",771,425,15,cream)
    for i=1,18 do
        oval(i<=Game.get("cleared") and gold or "#427866",658+i*12,454,6,6)
    end
end
function OnCreate()
    if Game.exists(1) then Game.load(1) end
end
function OnUpdate(self)
    time=time+1
    local unlocked=math.min(#routes,1+Game.get("cleared"))
    if time==2 then
        muted=Game.get("mute")==1
        Game.mute(muted)
        Game.sound("music",.38,true)
        if page=="title" then level=unlocked end
    end
    if tap("M") then
        muted=not muted
        Game.mute(muted)
        Game.set("mute",muted and 1 or 0)
        Game.save(1)
    end
    if page=="title" then
        if tap("LEFT") then level=math.max(1,level-1) end
        if tap("RIGHT") then level=math.min(unlocked,level+1) end
        if tap("SPACE") then start() Game.sound("tap",.5) end
    elseif page=="play" then play()
    elseif page=="pause" then
        if tap("SPACE") or tap("Q") then page="play" end
        if tap("B") then page="title" end
    elseif page=="won" then
        if tap("SPACE") then
            if level==#routes then page="title" else level=level+1 start() end
        elseif tap("R") then start()
        elseif tap("B") then page="title" end
    end
    if page=="title" then
        text("T H E   W O O D L A N D   M A I L",262,61,15,cream)
        box(gold,104,327,316,57,28)
        text("SPACE    ·    Start delivery",262,355,21,pine)
        text("‹    "..level.."   "..names[level].."    ›",262,415,21,cream,1)
        text("Left / right to choose an unlocked route",262,448,15,cream)
        text(muted and "M   Sound off" or "M   Sound on",262,499,15,gold)
        for i=1,22 do
            local x=492+(i*109+time*.22)%470
            local y=70+(i*191+22*math.sin(time/40+i))%382
            oval("#ffee9e",x,y,4,4)
        end
    else
        board()
        if page~="play" then
            box("#ac0c211e",0,0,960,540)
            box(cream,203,142,554,256,31)
            local final=level==#routes
            text(page=="pause" and "Taking a break" or final and "The last letter" or "Delivered!",480,204,39,pine,1)
            text(page=="pause" and "M   Sound    /    B   Route select" or
                (final and "The village is home. Your rounds are done." or
                (#history==#routes[level][5] and "Perfect route!   " or "")..#history.." steps   /   R to retry"),480,266,18,pine)
            box(pine,303,310,354,54,27)
            text("SPACE   ·   "..(page=="pause" and "Resume" or final and "Return home" or "Next route"),480,336,19,cream)
        end
    end
    self.score=Game.get("cleared")
    Flow.set("stage",page=="title" and 0 or page=="play" and 1 or page=="won" and 2 or 4)
    Flow.set("level",level)
    Flow.set("steps",history and #history or 0)
end
