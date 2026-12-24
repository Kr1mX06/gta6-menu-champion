-- @nom Compteur de vitesse
-- @aide Vitesse en chiffres et en barre, dès que tu conduis.
-- Exemple CHAMPION : change les nombres ci-dessous, puis « Relire le dossier » dans le menu.
local X, Y = 1560, 900        -- position (écran de 1920 x 1080)
local MAX  = 260              -- vitesse pour une barre pleine

on("tick", function()
  if not player.in_vehicle() then hud.clear() return end
  local v = vehicle.kmh()
  local couleur = v > MAX * .8 and "#DA1A2C" or "#FFFFFF"
  hud.number("vitesse", X, Y, 72, v, couleur, 3)
  hud.bar("barre", X, Y + 88, 150, 10, v / MAX, "#DA1A2C", "#0A2A66CC")
end)
