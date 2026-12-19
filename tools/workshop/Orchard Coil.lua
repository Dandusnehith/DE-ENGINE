local snake,dx,dy,food,moveAt
local function fruit()
    local free={}
    for y=1,14 do for x=1,26 do
        local blocked=false for _,s in ipairs(snake) do if s.x==x and s.y==y then blocked=true end end
        if not blocked then free[#free+1]={x=x,y=y} end
    end end
    food=free[random(#free)]
end
initGame=function()
    snake={{x=10,y=7},{x=9,y=7},{x=8,y=7}} dx,dy,moveAt=1,0,0 fruit()
    hint="Eat twelve fruit. The tail grows after every bite."
end
updateGame=function()
    if tap("LEFT") and dx==0 then dx,dy=-1,0 elseif tap("RIGHT") and dx==0 then dx,dy=1,0
    elseif tap("UP") and dy==0 then dx,dy=0,-1 elseif tap("DOWN") and dy==0 then dx,dy=0,1 end
    if tick%9~=0 then return end
    local h={x=snake[1].x+dx,y=snake[1].y+dy}
    if h.x<1 or h.x>26 or h.y<1 or h.y>14 then finish(false) return end
    local eat=h.x==food.x and h.y==food.y
    for i=1,#snake-(eat and 0 or 1) do
        if snake[i].x==h.x and snake[i].y==h.y then finish(false) return end
    end
    table.insert(snake,1,h)
    if eat then score=score+1 sound("reward") if score>=12 then finish(true) else fruit() end
    else table.remove(snake) end
    Flow.set("headX",h.x) Flow.set("headY",h.y)
end
renderGame=function()
    card(138,88,684,372)
    for y=1,14 do for x=1,26 do box("#344147",139+x*25,89+y*25,2,2) end end
    for i,s in ipairs(snake) do card(138+s.x*25,88+s.y*25,23,23,i==1 and C.cream or C.accent) end
    puck(150+food.x*25,100+food.y*25,9,C.other)
end
