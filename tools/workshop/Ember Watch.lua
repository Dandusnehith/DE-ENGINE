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
