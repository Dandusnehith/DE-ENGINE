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
