local x,y,dx,dy,player,opponent,them,serve
initGame=function() x,y,dx,dy,player,opponent,them,serve=480,270,4,2,270,270,0,60 hint="First to seven. Deflect with the paddle edge." end
updateGame=function()
    local _,v=direction() player=clamp(player+v*6,145,410)
    opponent=clamp(opponent+clamp(y-opponent,-2.4,2.4),140,411)
    if serve>0 then serve=serve-1 return end
    x,y=x+dx,y+dy
    if y<106 or y>446 then dy=-dy y=clamp(y,106,446) end
    if dx<0 and x<149 and x>132 and abs(y-player)<51 then dx=abs(dx)+.12 dy=(y-player)/13 sound() end
    if dx>0 and x>811 and x<828 and abs(y-opponent)<51 then dx=-abs(dx)-.12 dy=(y-opponent)/14 end
    if x<90 or x>870 then
        if x>870 then score=score+1 sound("reward") else them=them+1 sound("hit") end
        x,y,dx,dy,serve=480,270,score%2==0 and -4 or 4,2,50
    end
    if score>=7 then finish(true) elseif them>=7 then finish(false) end
    Flow.set("ballY",y) Flow.set("paddle",player)
end
renderGame=function()
    outline(100,96,760,360,C.line)
    for i=0,11 do box(C.line,479,102+i*30,2,15) end
    card(130,player-45,14,90,C.accent) card(816,opponent-45,14,90,C.other)
    puck(x,y,8,C.cream) label(score.." : "..them,480,128,28)
end
