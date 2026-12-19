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
