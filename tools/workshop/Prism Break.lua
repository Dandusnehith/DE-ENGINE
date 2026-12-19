local paddle,bx,by,vx,vy,lives,bricks,launched
initGame=function()
    paddle,bx,by,vx,vy,lives,launched=480,480,416,2.8,-4.8,3,false
    bricks={}
    for row=1,4 do for col=1,10 do
        bricks[#bricks+1]={x=104+(col-1)*76,y=108+(row-1)*31,hp=row==1 and 2 or 1}
    end end
    hint="Clear the glass. Space launches the ball."
end
updateGame=function()
    local dx=direction()
    paddle=clamp(paddle+dx*8,146,814)
    if not launched then bx,by=paddle,416 if tap("SPACE") then launched=true end return end
    local oldY=by
    bx,by=bx+vx,by+vy
    if bx<92 or bx>868 then vx=-vx bx=clamp(bx,92,868) end
    if by<92 then vy=abs(vy) end
    if vy>0 and by>425 and oldY<=425 and abs(bx-paddle)<65 then
        vy=-abs(vy) vx=(bx-paddle)/13 sound()
    end
    for _,b in ipairs(bricks) do
        if b.hp>0 and bx>b.x-8 and bx<b.x+69 and by>b.y-8 and by<b.y+25 then
            b.hp=b.hp-1 vy=-vy by=oldY score=score+10 sound() break
        end
    end
    if by>478 then lives=lives-1 launched=false vy=-4.8 if lives==0 then finish(false) end end
    local left=0 for _,b in ipairs(bricks) do if b.hp>0 then left=left+1 end end
    if left==0 then finish(true) end
    Flow.set("ballX",bx) Flow.set("paddle",paddle)
    Flow.set("ballY",by) Flow.set("launched",launched and 1 or 0)
end
renderGame=function()
    outline(82,85,796,392,C.line)
    for i,b in ipairs(bricks) do if b.hp>0 then card(b.x,b.y,61,19,b.hp==2 and C.cream or (i%2==0 and C.accent or C.other)) end end
    card(paddle-60,434,120,11,C.cream) puck(bx,by,8,C.accent)
    label("LIVES  "..lives,802,464,13)
end
