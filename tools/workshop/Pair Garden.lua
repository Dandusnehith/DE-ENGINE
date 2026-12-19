local cards,selected,first,second,wait,matched,moves
initGame=function()
    cards={} for i=1,16 do cards[i]={n=(i-1)%8+1,open=false,done=false} end
    for i=16,2,-1 do local j=random(i) cards[i],cards[j]=cards[j],cards[i] end
    selected,first,second,wait,matched,moves=1,0,0,0,0,0 hint="Uncover eight pairs. There is no timer."
end
updateGame=function()
    selected=cursor(selected,4,16)
    if wait>0 then wait=wait-1 if wait==0 then cards[first].open=false cards[second].open=false first,second=0,0 end return end
    if tap("SPACE") and not cards[selected].open and not cards[selected].done then
        cards[selected].open=true sound()
        if first==0 then first=selected else
            second=selected moves=moves+1
            if cards[first].n==cards[second].n then
                cards[first].done=true cards[second].done=true first,second=0,0 matched=matched+1 score=matched*100 sound("reward")
                if matched==8 then score=score+max(0,500-moves*10) finish(true) end
            else wait=42 end
        end
    end
    Flow.set("selected",selected)
    Flow.set("revealed",cards[selected].open and cards[selected].n or 0)
    Flow.set("waiting",wait)
end
renderGame=function()
    for i,c in ipairs(cards) do
        local x,y=285+(i-1)%4*99,103+floor((i-1)/4)*86
        card(x,y,89,76,c.done and C.line or c.open and C.accent or C.panel)
        if c.open or c.done then label(c.n,x+44,y+38,32,c.open and C.ink or C.cream)
        else puck(x+44,y+38,10,C.line) end
        if selected==i then outline(x-3,y-3,95,82,C.cream) end
    end
    label("PAIRS "..matched.."/8    TURNS "..moves,480,465,18)
end
