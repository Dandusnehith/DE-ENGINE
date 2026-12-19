local crates,lane,miss,spawned
initGame=function() crates={} lane,miss,spawned=2,0,0 hint="Match the bin to the cargo stripe. Up/Down selects a bin. Space routes cargo." end
updateGame=function()
    if tap("UP") then lane=max(1,lane-1) end if tap("DOWN") then lane=min(3,lane+1) end
    if tick%78==0 and spawned<30 then
        spawned=spawned+1 crates[#crates+1]={x=140,color=(spawned*7)%3+1}
    end
    if tap("SPACE") then
        for i,c in ipairs(crates) do if c.x>550 and c.x<715 then
            if c.color==lane then score=score+1 sound("reward") else miss=miss+1 sound("hit") end
            table.remove(crates,i) break
        end end
    end
    for i=#crates,1,-1 do
        crates[i].x=crates[i].x+2.7
        if crates[i].x>738 then table.remove(crates,i) miss=miss+1 end
    end
    if miss>=6 then finish(false) elseif spawned==30 and #crates==0 then finish(score>=25) end
    Flow.set("cargo",crates[1] and crates[1].color or 0) Flow.set("cargoX",crates[1] and crates[1].x or 0)
    Flow.set("lane",lane) Flow.set("miss",miss)
end
renderGame=function()
    card(115,240,640,81)
    for i=0,24 do box(C.line,125+(i*26+tick*2.7)%615,248,3,65) end
    outline(550,232,165,97,C.cream)
    local colors={C.accent,C.other,C.cream}
    for _,c in ipairs(crates) do card(c.x-21,251,42,58,C.line) box(colors[c.color],c.x-18,255,36,11) label(c.color,c.x,289,20) end
    for i=1,3 do card(779,113+i*88,70,70,colors[i]) label(i,814,148+i*88,22,C.ink)
        if i==lane then outline(773,107+i*88,82,82,C.cream) end end
    label("SORTED "..score.."    MISSED "..miss.."/6",399,392,23)
end
