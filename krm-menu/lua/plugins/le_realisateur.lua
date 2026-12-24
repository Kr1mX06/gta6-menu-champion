-- @nom Le Réalisateur
-- @aide Il observe ta façon de jouer et tourne un film autour de toi. L1 + Bas tenus : pause.
--
-- LE RÉALISATEUR, un plugin du menu CHAMPION. Idée et portage PS5 : Krimo (rimka_06510).
-- Il apprend cinq choses sur toi : vitesse, sauts, tirs, calme, exploration. Il s'en souvient d'une partie à l'autre.
-- Avec ça il choisit la scène suivante, sa difficulté, et le titre du film. 5 scènes = 1 film. Pas en mission.

local ATTENTE = 45        -- secondes de calme entre deux scènes (plus 0 à 25 au hasard)
local MORTEL  = false     -- true : dans « La bombe », ta voiture explose vraiment si tu rates
local ROUGE, BLEU, BLANC, NOIR = "#DA1A2C", "#1E5AFF", "#FFFFFF", "#000000"

local rnd, floor, ceil, max, min, abs = math.random, math.floor, math.ceil, math.max, math.min, math.abs
math.randomseed(floor(world.hour() * 60 + world.minute() + player.pos() * 10) & 0xffffff)

----------------------------------------------------------------- ce qu'il sait de toi (gardé d'une partie à l'autre)
local TRAITS = { "vitesse", "sauts", "tirs", "calme", "explore" }
local moi = {}
for _, t in ipairs(TRAITS) do moi[t] = load("moi_" .. t, 0.3) end
local niveau = load("niveau", 1)                        -- 1 à 10, monte si tu réussis, baisse si tu rates
local film, record = load("film", 1), load("record", 0)
local en_pause, tenu, en_scene = false, 0, false
local trace, cases, neuves = {}, {}, 0                  -- ton chemin : la preuve qu'on peut y retourner

local function vers(t, cible, vite) moi[t] = moi[t] + (cible - moi[t]) * vite end
local function a_l_aise() return not player.dead() and not player.noclip() and not menu.is_open() end

every(1, function()                                     -- il observe
  if not a_l_aise() or en_scene then return end
  local v = player.speed()
  vers("vitesse", vehicle.kmh() > 90 and 1 or 0, .012)
  vers("sauts", player.in_air() and 1 or 0, .03)
  vers("calme", v < 2 and 1 or 0, .012)
  vers("explore", neuves > 0 and 1 or 0, .012)
  neuves = max(0, neuves - .1)
  local tire = native.call("IS_PED_SHOOTING", native.ME)
  vers("tirs", (tire or player.stars() > 0) and 1 or 0, .03)
end)
every(4, function()                                     -- il retient ton chemin
  if not a_l_aise() or player.in_air() or player.swimming() then return end
  local x, y, z = player.pos()
  local d = trace[#trace]
  if d and player.distance(d[1], d[2]) < 40 then return end
  trace[#trace + 1] = { x, y, z }
  if #trace > 200 then table.remove(trace, 1) end
  local c = floor(x / 150) .. ":" .. floor(y / 150)
  if not cases[c] then cases[c] = true; neuves = 3 end
end)
every(30, function()
  for _, t in ipairs(TRAITS) do save("moi_" .. t, floor(moi[t] * 1000) / 1000) end
end)

----------------------------------------------------------------- les décors : tout ce qu'il touche est remis comme avant
local avant, ciel, police, gang = {}, false, false, 0
local function regle(ligne, valeur, page)
  local k = ligne .. "|" .. (page or "")
  if avant[k] == nil then
    local v = menu.get(ligne, page)
    if v == nil then return end                         -- ligne absente de cette version : on s'en passe
    avant[k] = { ligne, page, v }
  end
  menu.set(ligne, valeur, page)
end
local function meteo(nom) ciel = true; menu.run(nom, "Météo") end
local function coupez()
  for _, r in pairs(avant) do menu.set(r[1], r[3], r[2]) end
  avant = {}
  if ciel then menu.run("Météo du jeu", "Météo"); ciel = false end
  if police then menu.run("Effacer la recherche"); police = false end
  for _ = 1, gang do menu.run("Renvoyer le dernier arrivé") end
  gang = 0
  hud.clear()
end
on("stop", coupez)

----------------------------------------------------------------- l'écran
local function bandes(h)                                -- bandes noires de cinéma
  if h <= 0 then hud.remove("haut"); hud.remove("bas") return end
  hud.rect("haut", 0, 0, 1920, h, NOIR); hud.rect("bas", 0, 1080 - h, 1920, h, NOIR)
end
local function clap(texte, son)
  for i = 1, 6 do bandes(i * 18); wait(.05) end
  world.sound(son or 3)
  notify(texte)
  wait(3)
  for i = 5, 0, -1 do bandes(i * 18); wait(.05) end
end
local function chrono(reste, total, jauge)
  hud.number("temps", 925, 44, 52, ceil(max(0, reste)), reste < 10 and ROUGE or BLANC, 2)
  hud.bar("fil", 760, 112, 400, 6, reste / total, BLANC)
  if jauge then hud.bar("jauge", 760, 126, 400, 12, jauge, jauge < .35 and ROUGE or BLEU) end
end
-- fait durer une scène ; pas(dt, temps) rend "gagne", "perdu", "annule" ou rien
local function tourne(duree, a_la_fin, pas)
  local t0, tp = time(), time()
  while true do
    wait(.05)
    local t = time()
    if player.dead() then return "perdu" end
    if en_pause or player.noclip() then return "annule" end
    local r, jauge = pas(t - tp, t - t0)
    if r then return r end
    if t - t0 >= duree then return a_la_fin end
    chrono(duree - (t - t0), duree, jauge)
    tp = t
  end
end

----------------------------------------------------------------- les scènes
-- quand : jouable maintenant ? ; gout : le trait qui l'appelle ; joue : rend "gagne", "perdu" ou "annule"
local SCENES = {}

SCENES.bombe = { titre = "La bombe", gout = "vitesse", quand = function() return player.in_vehicle() and vehicle.kmh() > 30 end,
  joue = function()
    local seuil, duree = floor(55 + niveau * 6), floor(28 + niveau * 3)
    clap("LA BOMBE. Atteins " .. seuil .. " km/h et ne redescends plus.")
    local meche, arme, t_dehors = 1, false, 0
    local r = tourne(duree + 12, "gagne", function(dt, t)
      if not player.in_vehicle() then t_dehors = t_dehors + dt; if t_dehors > 2 then return "perdu" end return nil, meche end
      t_dehors = 0
      local v = vehicle.kmh()
      if not arme and (v >= seuil or t > 12) then arme = true; world.sound(5) end
      if arme then meche = v < seuil and meche - dt / 5 or min(1, meche + dt / 15) end
      hud.number("kmh", 1200, 92, 44, v, v < seuil and ROUGE or BLANC, 3)
      if meche <= 0 then return "perdu" end
      return nil, meche
    end)
    if r == "perdu" and not player.dead() then
      if MORTEL and player.in_vehicle() then native.send("EXPLODE_VEHICLE", native.VEHICLE, true, false, native.ME)
      else
        local x, y, z = player.pos(); local vx, vy = player.velocity(); local n = max(1, (vx * vx + vy * vy) ^ .5)
        world.explode(x - vx / n * 22, y - vy / n * 22, z, 3)
      end
    end
    return r
  end }

SCENES.saut = { titre = "Le grand saut", gout = "sauts", quand = function() return player.in_vehicle() end,
  joue = function()
    local but = floor(18 + niveau * 5)
    clap("LE GRAND SAUT. Un saut de " .. but .. " m en voiture, une seule prise.")
    local dep
    return tourne(75, "perdu", function()
      if player.in_vehicle() and player.in_air() then
        if not dep then dep = { player.pos() } end
        hud.number("metres", 1200, 92, 44, player.distance(dep[1], dep[2]), BLANC, 2)
      elseif dep then
        local d = player.distance(dep[1], dep[2]); dep = nil
        if d >= but and player.in_vehicle() then
          if d > record then record = d; save("record", floor(d)) end
          return "gagne"
        end
      end
    end)
  end }

SCENES.gang = { titre = "Règlement de comptes", gout = "tirs", quand = function() return not player.swimming() and not player.in_air() end,
  joue = function()
    local n, duree = floor(min(8, 1.4 + niveau * .7)), 60
    clap("RÈGLEMENT DE COMPTES. Ils sont " .. n .. ". Tiens une minute.")
    regle("Combien d'ennemis", n)
    menu.run("Ennemis armés"); gang = n
    return tourne(duree, "gagne", function() return nil, player.health() / max(1, player.max_health()) end)
  end }

SCENES.traque = { titre = "L'ennemi public", gout = "tirs", quand = function() return player.stars() == 0 end,
  joue = function()
    local n = floor(min(5, 2 + niveau / 3))
    clap("L'ENNEMI PUBLIC. " .. n .. " étoiles. Sème-les avant la fin.")
    police = true
    native.send("SET_WANTED_LEVEL_FOR_PED", native.ME, n)
    local vues = false
    return tourne(floor(130 + niveau * 8), "perdu", function(_, t)
      if player.stars() > 0 then vues = true
      elseif vues then return "gagne"
      elseif t > 8 then return "annule" end             -- « Jamais recherché » est allumé dans le menu
    end)
  end }

SCENES.feu = { titre = "Le ciel tombe", gout = "calme", quand = function() return not player.swimming() and not player.in_air() end,
  joue = function()
    local pause = max(1.1, 3 - niveau * .19)
    clap("LE CIEL TOMBE. Ne t'arrête jamais, change de direction.")
    meteo("Tonnerre")
    local tirs, prochain = {}, 1
    return tourne(floor(30 + niveau * 2), "gagne", function(_, t)
      local x, y, z = player.pos()
      if t >= prochain then                             -- il vise l'endroit où tu seras dans 2 secondes
        prochain = t + pause
        local vx, vy = player.velocity()
        tirs[#tirs + 1] = { x + vx * 2, y + vy * 2, z - min(30, max(0, player.height())), t + 2 }
      end
      for i = #tirs, 1, -1 do
        local m = tirs[i]
        if t >= m[4] then world.explode(m[1], m[2], m[3], 17); table.remove(tirs, i)
        else native.send("DRAW_LIGHT_WITH_RANGE", { m[1], m[2], m[3] + 1.5 }, 255, 20, 30, 9, 30) end
      end
      return nil, player.health() / max(1, player.max_health())
    end)
  end }

SCENES.zombies = { titre = "Les morts marchent", gout = "calme", quand = function() return not player.in_vehicle() and not player.swimming() end,
  joue = function()
    clap("LES MORTS MARCHENT. Survis une minute.")
    regle("Combien", floor(6 + niveau * 2), "Zombies"); regle("Difficulté", niveau > 7 and 2 or niveau > 3 and 1 or 0, "Zombies")
    regle("Invasion de zombies", 1); meteo("Brouillard")
    return tourne(60, "gagne", function() return nil, player.health() / max(1, player.max_health()) end)
  end }

local function loin()                                   -- un endroit où tu es vraiment passé, assez loin
  local l, de, a = {}, 250, 1200
  if not player.in_vehicle() then de, a = 120, 350 end      -- à pied : plus près
  for _, p in ipairs(trace) do local d = player.distance(p[1], p[2]); if d > de and d < a then l[#l + 1] = p end end
  return l[1] and l[rnd(#l)]
end
SCENES.retour = { titre = "Flash-back", gout = "explore", quand = function() return loin() ~= nil end,
  joue = function()
    local p = loin(); if not p then return "annule" end
    local d0 = player.distance(p[1], p[2])
    local allure = player.in_vehicle() and 11 + niveau or 3.5 + niveau * .15   -- m/s
    local duree = min(99, floor(20 + d0 / allure))
    clap("FLASH-BACK. Retourne là où tu étais, à " .. floor(d0) .. " m.")
    return tourne(duree, "perdu", function()
      local x, y = player.pos(); local d = player.distance(p[1], p[2])
      if d < 18 then return "gagne" end
      -- boussole : le repère est au milieu quand tu regardes dans la bonne direction
      local cap = math.deg(math.atan(-(p[1] - x), p[2] - y))
      local e = (cap - player.heading() + 180) % 360 - 180
      hud.rect("bous", 660, 150, 600, 3, "#FFFFFF88"); hud.rect("mil", 959, 144, 2, 15, BLANC)
      hud.rect("rep", 952 - max(-90, min(90, e)) / 90 * 300, 142, 16, 19, abs(e) < 12 and BLEU or ROUGE)
      hud.number("dist", 1200, 92, 44, d, BLANC, 3)
      if d < 150 then native.send("DRAW_LIGHT_WITH_RANGE", { p[1], p[2], p[3] + 2 }, 30, 90, 255, 14, 40) end
    end)
  end }

local FINALE = { titre = "La fin du monde", joue = function()
    clap("SCÈNE FINALE. La fin du monde. Reste en vie.")
    meteo("Ouragan"); regle("Orage électrique", 1); regle("Tremblement de terre", 1); regle("Pluie de météores", 1)
    if niveau >= 4 then regle("Sans gravité", 1) end
    return tourne(floor(40 + niveau * 3), "gagne", function() return nil, player.health() / max(1, player.max_health()) end)
  end }

----------------------------------------------------------------- le choix
local derniere, avant_derniere
local function choisis()
  local contre = rnd() < .25                            -- une fois sur quatre, il te fait jouer l'inverse de ton style
  local l, total = {}, 0
  for nom, s in pairs(SCENES) do
    if nom ~= derniere and nom ~= avant_derniere and s.quand() then
      local g = moi[s.gout]; if contre then g = 1 - g end
      local p = .12 + g * g; total = total + p; l[#l + 1] = { nom, p }
    end
  end
  local r = rnd() * total
  for _, c in ipairs(l) do r = r - c[2]; if r <= 0 then return c[1] end end
  return l[1] and l[1][1]
end

local TITRES = {
  vitesse = { "Plein gaz à Leonida", "Sans freins", "Le dernier virage" }, sauts = { "Plus haut que Vice City", "L'homme volant", "Gravité zéro" },
  tirs = { "Vice City brûle", "Pas de témoins", "Dernière balle" }, calme = { "Le calme avant", "Sang-froid", "Un jour tranquille" },
  explore = { "Loin de tout", "Les routes de Leonida", "Sans carte" } }
local function generique(ok, n)
  local haut = "vitesse"; for _, t in ipairs(TRAITS) do if moi[t] > moi[haut] then haut = t end end
  local titre = TITRES[haut][rnd(3)]
  local note = floor(ok / max(1, n) * 5 + .5)
  local avis = ({ [0] = "Un désastre. On adore.", "Le héros a fui le plateau.", "De bons moments.", "Solide.", "Haletant.", "Chef-d'œuvre." })[note]
  regle("Lumières de boîte", 1)
  for i = 1, 8 do bandes(i * 18); wait(.05) end
  world.sound(3); notify("Film n° " .. film .. " : « " .. titre .. " »"); wait(4)
  notify("La critique : " .. note .. " sur 5. " .. avis); wait(4)
  notify("Niveau du prochain film : " .. floor(niveau) .. " sur 10"); wait(4)
  film = film + 1; save("film", film)
  coupez()
end

----------------------------------------------------------------- pause : L1 + Bas tenus 1 seconde
on("tick", function(dt)
  if pad.down("L1") and pad.down("DOWN") then
    tenu = tenu + dt
    if tenu >= 1 and tenu - dt < 1 then
      en_pause = not en_pause; world.sound(5)
      notify(en_pause and "Tournage en pause" or "On reprend le tournage")
    end
  else tenu = 0 end
end)

----------------------------------------------------------------- le tournage
notify("Joue comme d'habitude. Je t'observe.")
local ok, faites = 0, 0
while true do
  local reste = ATTENTE + rnd(0, 25)
  while reste > 0 do wait(.5); if a_l_aise() and not en_pause then reste = reste - .5 end end
  local nom = faites < 4 and choisis()
  local s = faites >= 4 and FINALE or SCENES[nom]
  if s then
    en_scene = true
    local bien, r = pcall(s.joue)
    coupez()
    if not bien then error(r, 0) end
    if r == "annule" and nom == "traque" then SCENES.traque = nil end   -- étoiles bloquées dans le menu : plus la peine
    if r ~= "annule" then
      avant_derniere, derniere = derniere, nom or derniere
      faites = faites + 1
      if r == "gagne" then
        ok = ok + 1; niveau = min(10, niveau + .6)
        regle("Ralenti", 2); world.sound(3); notify("Coupez ! Elle est dans la boîte. (" .. faites .. "/5)"); wait(1.2); coupez()
      else
        niveau = max(1, niveau - .8)
        notify("Coupez ! Scène ratée. (" .. faites .. "/5)")
      end
      save("niveau", floor(niveau * 10) / 10)
      while player.dead() do wait(1) end
      wait(4)
      if faites >= 5 then generique(ok, faites); ok, faites = 0, 0 end
    end
    en_scene = false
  end
end
