local notes,index,combo,miss,judgment
initGame=function()
    notes={} for i=1,32 do notes[i]={t=100+i*29,lane=(i*7+floor(i/4))%4+1} end
    index,combo,miss,judgment=1,0,0,"Listen. Watch. Press on the line."
    hint="Land 20 notes to finish the chart."
end
updateGame=function()
    for lane,k in ipairs({"LEFT","DOWN","UP","RIGHT"}) do if tap(k) then
        local n=notes[index]
        if n and n.lane==lane and abs(n.t-tick)<12 then
            n.done=true index=index+1 combo=combo+1 score=score+1 judgment=abs(n.t-tick)<5 and "PERFECT" or "GOOD" sound()
        else combo=0 judgment="EARLY / WRONG LANE" end
    end end
    local n=notes[index]
    if n and tick>n.t+12 then n.done=true index=index+1 miss=miss+1 combo=0 judgment="MISS" end
    if index>#notes then finish(score>=20) end
    Flow.set("nextLane",notes[index] and notes[index].lane or 0)
    Flow.set("nextTick",notes[index] and notes[index].t or 0)
end
renderGame=function()
    for lane=1,4 do
        local x=246+(lane-1)*118
        card(x,96,105,367) card(x+5,391,95,42,held(({"LEFT","DOWN","UP","RIGHT"})[lane]) and C.accent or C.line)
        label(({"←","↓","↑","→"})[lane],x+52,413,26)
    end
    for _,n in ipairs(notes) do if not n.done then
        local y=410-(n.t-tick)*2
        if y>100 and y<455 then card(254+(n.lane-1)*118,y-9,88,18,C.accent) end
    end end
    label(judgment,480,85,14,C.accent) label("CHAIN "..combo,123,240,17)
    label("MISS "..miss,837,240,17)
end
