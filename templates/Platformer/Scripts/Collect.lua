function OnTriggerEnter(self)
    if self.otherTag == "Player" then
        self.score = self.score + 1
        self.playSound = true
        self.burst = true
        self.destroy = true
    end
end
