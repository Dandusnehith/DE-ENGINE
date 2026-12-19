local x,y,vx,vy,rocks,fuel,collected,crystals,shield
initGame=function()
    x,y,vx,vy,fuel,collected,shield=480,270,0,0,100,0,0 rocks={} crystals={}
    for i=1,7 do rocks[i]={x=120+i*97,y=135+(i*57)%290,dx=i%2==0 and .85 or -.9,dy=(i%3-1)*.7,r=12+i%3*5} end
    for i=1,10 do crystals[i]={x=155+(i*137)%650,y=130+(i*83)%280} end
    hint="Collect ten beacons. Arrows thrust; Space brakes. Avoid the rocks."
end
updateGame=function()
    local a,b=direction()
    if fuel>0 then vx=vx+a*.1 vy=vy+b*.1 fuel=max(0,fuel-(abs(a)+abs(b))*.035) end
    vx,vy=clamp(vx*.992,-4,4),clamp(vy*.992,-4,4)
    if held("SPACE") then vx=vx*.9 vy=vy*.9 end
    x=110+(x+vx-110)%740 y=110+(y+vy-110)%345 shield=max(0,shield-1)
    for _,r in ipairs(rocks) do
        r.x=110+(r.x+r.dx-110)%740 r.y=110+(r.y+r.dy-110)%345
        if shield==0 and hit(x,y,r.x,r.y,r.r+9) then fuel=fuel-22 shield=65 sound("hit") end
    end
    for _,c in ipairs(crystals) do
        if not c.got and hit(x,y,c.x,c.y,20) then c.got=true collected=collected+1 score=score+100 fuel=min(100,fuel+7) sound("reward") end
    end
    if collected==10 then finish(true) elseif fuel<=0 then finish(false) end
    Flow.set("x",x) Flow.set("y",y)
end
renderGame=function()
    outline(105,105,750,355,C.line)
    for _,c in ipairs(crystals) do if not c.got then puck(c.x,c.y,10,C.accent) puck(c.x,c.y,4,C.ink) end end
    for _,r in ipairs(rocks) do puck(r.x,r.y,r.r,C.line) puck(r.x-3,r.y-4,r.r*.45,C.panel) end
    if shield%10<5 then puck(x,y,10,C.cream) box(C.other,x-3-vx*5,y+3-vy*5,6,6) end
    label("FUEL "..floor(fuel).."    BEACONS "..collected.."/10",480,94,17)
end
