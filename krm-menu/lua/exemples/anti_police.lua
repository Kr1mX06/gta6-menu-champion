-- @nom Seconde chance
-- @aide Tiens 20 secondes à 4 étoiles et la police t'oublie.
-- Montre comment un plugin se sert des fonctions du menu CHAMPION par leur nom.
local restant = 0

on("tick", function(dt)
  if player.stars() >= 4 and not player.dead() then
    restant = restant > 0 and restant - dt or 20
    hud.number("temps", 930, 60, 60, math.ceil(restant), "#FFFFFF")
    hud.bar("jauge", 860, 135, 200, 8, restant / 20, "#DA1A2C")
    if restant - dt <= 0 then
      menu.run("Effacer la recherche")
      notify("Bien joué, la police a perdu ta trace.")
      restant = 0
      hud.clear()
      wait(3)
    end
  else
    restant = 0
    hud.clear()
  end
end)
