local sequence,round,position,phase,clock,active
initGame=function() sequence={1,4,2,3,4,1,3,2,4,2} round,position,phase,clock,active=1,1,"show",0,0 hint="Watch the lights. Repeat with the four arrows." end
updateGame=function()
    clock=clock+1 active=0
    if phase=="show" then
        local index=floor(clock/38)+1
        if index>round then phase="input" clock=0 position=1
        elseif clock%38<24 then active=sequence[index] if clock%38==1 then sound() end end
    else
        for i,k in ipairs({"LEFT","UP","RIGHT","DOWN"}) do if tap(k) then
            active=i
            if i~=sequence[position] then finish(false) return end
            sound() position=position+1
            if position>round then
                score=round*100 round=round+1
                if round>10 then finish(true) else phase="show" clock=-28 end
            end
        end end
    end
    Flow.set("phase",phase=="input" and 1 or 0) Flow.set("answer",sequence[position] or 0)
end
renderGame=function()
    local positions={{355,280},{480,155},{605,280},{480,405}}
    for i,p in ipairs(positions) do
        puck(p[1],p[2],53,active==i and C.cream or C.panel)
        outline(p[1]-39,p[2]-39,78,78,active==i and C.cream or C.accent)
        label(({"←","↑","→","↓"})[i],p[1],p[2],31,active==i and C.ink or C.accent)
    end
    label(phase=="show" and "WATCH" or "REPEAT",480,280,18)
    label("ROUND "..min(10,round).."/10",799,280,17)
end
