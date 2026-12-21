-- Six everlasting flowers. Growth uses play ticks, never a deadline.
local beds,selected,harvested,delivered
local names={"Daisy","Poppy","Aster","Daisy","Poppy","Aster"}
local colors={"#fff0c7","#ee967f","#bca8df"}
initGame=function()
    beds={} for i=1,6 do beds[i]={state=0,growth=0} end
    selected,harvested,delivered=1,0,0
    hint="A bouquet for home. Plant, water and gather all six flowers."
end
updateGame=function()
    selected=cursor(selected,3,7)
    for _,b in ipairs(beds) do
        if b.state==2 then
            b.growth=min(90,b.growth+1)
            if b.growth==90 then b.state=3 sound("reward") end
        end
    end
    if tap("SPACE") then
        if selected==7 then
            if harvested==6 then delivered=1 finish(true)
            else hint="The cottage vase needs six flowers. Your garden can wait." sound() end
        else
            local b=beds[selected]
            if b.state==0 then b.state=1 sound()
            elseif b.state==1 then b.state=2 sound()
            elseif b.state==3 then
                b.state=4 harvested=harvested+1 score=harvested sound("reward")
            end
        end
    end
end
renderGame=function()
    card(36,104,552,350,C.panel)
    label("THE LITTLE FLOWER PATCH",312,124,16,C.accent)
    for i,b in ipairs(beds) do
        local x,y=58+(i-1)%3*174,148+floor((i-1)/3)*145
        card(x,y,160,133,"#805d49")
        image("bed",x+8,y+10,144,79)
        if b.state==1 then image("seed",x+55,y+20,48,48)
        elseif b.state==2 then
            image("sprout",x+48,y+10,64,64)
            box(C.ink,x+30,y+85,100,4) box("#96d4cc",x+30,y+85,b.growth/90*100,4)
        elseif b.state==3 then image("flower"..((i-1)%3+1),x+48,y+2,64,80)
        elseif b.state==4 then label("Gathered",x+80,y+45,17,C.cream) end
        local action=({"Plant","Water","Growing","Harvest","Thank you"})[b.state+1]
        label(names[i].." / "..action,x+80,y+109,14)
        if selected==i then outline(x-3,y-3,166,139,C.accent) end
    end
    card(615,316,308,138,C.panel)
    label("BOUQUET  "..harvested.." / 6",769,338,22,C.accent)
    for i=1,6 do puck(674+(i-1)*38,369,10,i<=harvested and colors[(i-1)%3+1] or C.line) end
    label(selected==7 and (harvested==6 and "SPACE / Deliver bouquet" or "Gather six flowers first") or "Down from bed 4: cottage",769,410,15)
    if selected==7 then outline(610,311,318,148,C.accent) end
    label("No clock. No weeds. Just a little care.",480,470,14,C.ink)
    if page=="play" then
        if selected<=6 then
            local state=beds[selected].state
            hint=({"SPACE: plant a seed. Seeds are free.","SPACE: water once. Flowers never wilt.","A little growing time. Tend another bed or simply rest.","SPACE: gather this bloom for your bouquet.","A lovely bloom, safely in your basket."})[state+1]
        else hint=harvested==6 and "Your bouquet is ready. SPACE to bring it home." or "Bring all six blooms to the cottage. There is no rush." end
    end
    Flow.set("selected",selected) Flow.set("harvested",harvested) Flow.set("delivered",delivered)
    for i,b in ipairs(beds) do Flow.set("bed"..i,b.state) Flow.set("growth"..i,b.growth) end
end
