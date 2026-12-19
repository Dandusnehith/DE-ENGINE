local x,y,vx,vy,fuel,landed
initGame=function() x,y,vx,vy,fuel,landed=240,150,.8,0,100,false hint="Touch down on the pad below 1.8 vertical speed." end
updateGame=function()
    local d=direction()
    if fuel>0 then vx=vx+d*.025 if held("SPACE") or held("UP") then vy=vy-.058 fuel=max(0,fuel-.12) end end
    vy=vy+.025 vx=vx*.999 x=x+vx y=y+vy
    if x<100 or x>860 or y<95 then finish(false) end
    if y>=429 then
        if x>612 and x<718 and abs(vy)<1.8 and abs(vx)<1 then score=floor(fuel*10)+500 landed=true finish(true)
        else finish(false) end
    end
    Flow.set("x",x) Flow.set("y",y) Flow.set("vx",vx) Flow.set("vy",vy)
end
renderGame=function()
    for i=1,38 do puck(100+i*37%750,100+i*61%275,1,C.cream) end
    box(C.panel,90,445,780,28) card(603,438,124,8,C.accent)
    for i=1,7 do puck(130+i*97,470,18,C.line) end
    card(x-12,y-12,24,22,C.cream)
    box(C.other,x-20,y+9,9,6) box(C.other,x+11,y+9,9,6)
    if held("SPACE") then box(C.accent,x-4,y+14,8,12+tick%9) end
    label("FUEL "..floor(fuel).."%",210,104,17)
    label("DESCENT "..floor(vy*100)/100,735,104,17)
end
