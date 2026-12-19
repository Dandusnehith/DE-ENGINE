local depth,tension,fish,phase,caught,haul
initGame=function()
    depth,tension,phase,caught,haul=45,0,"cast",0,0
    fish={} for i=1,8 do fish[i]={x=140+i*81,y=135+i*32,dx=(i%2==0 and 1 or -1)*(1+i*.15)} end
    hint="Lower the hook. Space hooks a fish; hold Up to reel. Rest when tension rises."
end
updateGame=function()
    for _,f in ipairs(fish) do f.x=f.x+f.dx if f.x<130 or f.x>830 then f.dx=-f.dx end end
    if phase=="cast" then
        local _,v=direction() depth=clamp(depth+v*3,45,355)
        if tap("SPACE") then for i,f in ipairs(fish) do
            if hit(480,95+depth,f.x,f.y,30) then phase="reel" haul=i tension=22 sound() break end
        end end
    else
        if held("UP") then depth=depth-1.5 tension=tension+.8+(sin(tick*.06)>.5 and 1.4 or 0)
        else tension=max(0,tension-1.4) depth=min(355,depth+.14) end
        if tension>=100 then phase="cast" tension=0 sound("hit") end
        if depth<=45 then
            caught=caught+1 score=score+100 phase="cast" fish[haul].y=130+random(280) sound("reward")
        end
    end
    if caught>=5 then finish(true) elseif tick>7200 then finish(false) end
    Flow.set("depth",depth) Flow.set("tension",tension) Flow.set("hooked",phase=="reel" and 1 or 0)
    local nearest=fish[1]
    for _,f in ipairs(fish) do if abs(f.x-480)<abs(nearest.x-480) then nearest=f end end
    Flow.set("fishX",nearest.x) Flow.set("fishY",nearest.y)
end
renderGame=function()
    card(110,113,740,352)
    for y=1,9 do box(C.line,120,120+y*35,720,1) end
    box(C.cream,479,94,2,depth) puck(480,95+depth,6,C.accent)
    for i,f in ipairs(fish) do
        local a,b=f.x,f.y if phase=="reel" and i==haul then a,b=480,depth+101 end
        oval(C.other,a-14,b-7,28,14) box(C.accent,a+14,b-5,7,10) puck(a-7,b-2,2,C.ink)
    end
    card(390,87,180,25,C.cream)
    label(caught.." / 5",782,99,18)
    box(C.line,110,470,740,7) box(tension>75 and C.other or C.accent,110,470,tension*7.4,7)
end
