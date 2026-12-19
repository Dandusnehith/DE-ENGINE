function OnCreate(self)
    self.speed = 170
    self.jump = 365
end

function OnUpdate(self, dt)
    local axis = 0
    if Input.is_pressed("RIGHT") then axis = axis + 1 end
    if Input.is_pressed("LEFT") then axis = axis - 1 end
    self.velocity.x = axis * self.speed
    local space = Input.is_pressed("SPACE")
    if self.grounded and space and not self.wasDown then
        self.velocity.y = -self.jump
    end
    self.wasDown = space
end
