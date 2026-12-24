-- @nom Record de saut
-- @aide Mesure tes sauts en voiture et garde le meilleur.
local depart, duree = nil, 0
local record = load("record", 0)

on("tick", function(dt)
  if player.in_vehicle() and player.in_air() then
    if not depart then depart = { player.pos() } ; duree = 0 end
    duree = duree + dt
  elseif depart then
    local d = player.distance(depart[1], depart[2])
    if duree > 0.8 and d > 15 then
      if d > record then
        record = d ; save("record", record)
        world.sound(3)
        notify(string.format("Nouveau record : %.0f m en %.1f s", d, duree))
      else
        notify(string.format("%.0f m. Record : %.0f m", d, record))
      end
    end
    depart = nil
  end
end)
