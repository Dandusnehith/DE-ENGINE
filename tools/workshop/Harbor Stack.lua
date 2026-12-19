local blocks,x,width,directionX,y,falling
initGame=function() blocks={{x=325,w=310,y=435}} x,width,directionX,y,falling=120,310,1,384,false hint="Space drops a slab. Only the overlapping part stays." end
updateGame=function()
    x=x+directionX*(2.5+score*.24)
    if x<100 or x+width>860 then directionX=-directionX x=clamp(x,100,860-width) end
    if tap("SPACE") then
        local last=blocks[#blocks]
        local a,b=max(x,last.x),min(x+width,last.x+last.w)
        if b-a<5 then finish(false) return end
        width=b-a blocks[#blocks+1]={x=a,w=width,y=y} score=score+1 sound()
        if score>=12 then finish(true) return end
        y=435-score*25-28 x=directionX>0 and 102 or 858-width
    end
    Flow.set("movingX",x) Flow.set("targetX",blocks[#blocks].x)
end
renderGame=function()
    for i,b in ipairs(blocks) do card(b.x,b.y,b.w,23,i%2==0 and C.other or C.accent) end
    card(x,y,width,23,C.cream)
    box(C.line,90,460,780,6)
    label("FLOORS  "..score.." / 12",750,105,19)
end
