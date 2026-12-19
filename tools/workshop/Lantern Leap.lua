local y,vy,obstacles,nextAt,lives,blink
initGame=function() y,vy,nextAt,lives,blink=416,0,85,3,0 obstacles={} hint="Clear twenty hurdles. Space jumps; Down fast-falls." end
updateGame=function()
    if tap("SPACE") and y>=416 then vy=-9.5 sound() end
    vy=vy+.44+(held("DOWN") and .38 or 0) y=min(416,y+vy)
    if y==416 then vy=0 end
    blink=max(0,blink-1)
    if tick>=nextAt then obstacles[#obstacles+1]={x=865,h=32+random(27),scored=false} nextAt=tick+100+random(25) end
    for i=#obstacles,1,-1 do
        local o=obstacles[i] o.x=o.x-4.2-score*.025
        if blink==0 and abs(o.x-250)<26 and y+17>434-o.h then lives=lives-1 blink=65 sound("hit") end
        if o.x<210 and not o.scored then o.scored=true score=score+1 end
        if o.x<100 then table.remove(obstacles,i) end
    end
    if lives<=0 then finish(false) elseif score>=20 then finish(true) end
    Flow.set("next",obstacles[1] and obstacles[1].x or 960)
end
renderGame=function()
    box(C.line,100,435,760,5)
    for i=1,8 do card(100+(i*113-tick*.7)%760,200+(i%3)*45,48,230,C.panel) end
    for _,o in ipairs(obstacles) do card(o.x-13,434-o.h,26,o.h,C.other) end
    if blink%10<5 then card(236,y-16,28,33,C.accent) puck(255,y-7,3,C.ink) end
    label("LIVES "..lives,795,112,19)
end
