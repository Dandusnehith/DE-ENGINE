local towns,current,path,visited,distance
initGame=function()
    towns={{160,280},{281,141},{410,188},{543,122},{718,167},{809,290},{682,401},{508,348},{366,420},{211,397}}
    current,path,visited,distance=1,{1},{[1]=true},0
    hint="Plan a circuit through every stop. Left/Right picks a stop; Space travels."
end
updateGame=function()
    if tap("RIGHT") then current=current%#towns+1 end
    if tap("LEFT") then current=(current+#towns-2)%#towns+1 end
    if tap("SPACE") then
        local last=towns[path[#path]] local next=towns[current]
        if current==path[#path] then return end
        if visited[current] and not (current==1 and #path==10) then return end
        distance=distance+math.sqrt((last[1]-next[1])^2+(last[2]-next[2])^2)
        path[#path+1]=current visited[current]=true score=#path-1 sound()
        if current==1 and #path==11 then score=max(1,floor(3000-distance)) finish(true) end
    end
    if tap("Z") and #path>1 then
        local last=table.remove(path) visited[last]=nil
        local a,b=towns[last],towns[path[#path]]
        distance=distance-math.sqrt((a[1]-b[1])^2+(a[2]-b[2])^2) score=#path-1
    end
end
renderGame=function()
    for i=2,#path do
        local a,b=towns[path[i-1]],towns[path[i]]
        for j=0,30 do puck(a[1]+(b[1]-a[1])*j/30,a[2]+(b[2]-a[2])*j/30,2,C.accent) end
    end
    for i,p in ipairs(towns) do
        if current==i then puck(p[1],p[2],30,C.cream) end
        puck(p[1],p[2],23,visited[i] and C.accent or C.panel)
        label(i,p[1],p[2],20,visited[i] and C.ink or C.cream)
    end
    label("DISTANCE "..floor(distance).."   /   Z Undo",480,466,18)
end
