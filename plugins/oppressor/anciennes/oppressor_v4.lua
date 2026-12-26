-- @nom Oppressor MK2
-- @aide Sur une moto, Croix : décoller. R2 avance, L2 freine, stick : tourner et monter. Croix : turbo. R1 : missile. L2 près du sol : atterrir.
--
-- OPPRESSOR MK2, un plugin du menu CHAMPION, écrit pour Krimo. Une moto du jeu devient une moto volante.
-- Version 4 : la rotation ne compte plus comme une téléportation (la caméra zoomait et dézoomait en boucle).
-- Version 3 : vitesse envoyée après la rotation, qui la remettait à zéro (moto figée à 0 km/h).
-- Version 2 : angles envoyés en radians ; la v1 les envoyait en degrés, la moto partait en vrille au premier virage.
-- Version 1 : vol, sur place, turbo, missiles. La forme reste celle de la moto du jeu.

------------------------------------------------------------ réglages
local V_CROISIERE = 55     -- vitesse maximum, m/s (55 : 200 km/h)
local V_TURBO     = 90     -- avec le turbo (90 : 325 km/h)
local ACCEL       = 26
local FREIN       = 40
local VIRE        = 95     -- degrés par seconde
local CABRE       = 50     -- nez en haut ou en bas, degrés au plus
local PENCHE      = 38     -- inclinaison dans les virages
local MONTE       = 9      -- montée et descente sur place, m/s
local TURBO_S     = 3      -- secondes de turbo
local RECHARGE    = 4      -- secondes pour refaire le plein de turbo
local CADENCE     = .45    -- secondes entre deux missiles
local PORTEE      = 180    -- missile, mètres
local ROQUETTE    = 0x5ddf8e20   -- lance-roquettes à tête chercheuse du jeu
local MOTO        = "0x303fce14bf767611"   -- celle qui apparaît si tu es à pied

local MOTOS = {}
for _, k in ipairs { 0x303fce14bf767611, 0x94a0ad092c470c9d, 0x736d06980a834213, 0x0664e3ecef2012c2, 0xbbe573f0b7da49a8, 0xc63881012176a9d4,
  0x87b6c9b709dd0b2f, 0x8ea8fc103c513f9a, 0xc7f646cd87f9a2f4, 0x3e6c5cf47eb6609d, 0x502184dcceadec47, 0xa31effe428b7274c, 0xa4e829b7e368ef47,
  0x036fe6fd0a3959a0, 0x5cc62112f58b4e42, 0x10d323d555ac74db, 0x074c429dde950bc5, 0x9e726dffc8d22dec, 0xabc6a0af403d7b74 } do MOTOS[k] = true end

------------------------------------------------------------ état
local sin, cos, rad, max, min, abs = math.sin, math.cos, math.rad, math.max, math.min, math.abs
local vole, occupe, moto = false, false, nil
local cap, nez, roulis, vit, montee = 0, 0, 0, 0, 0
local turbo, tir, grav, bute, depart = 1, -9, -9, 0, 0
local voulu = {}                    -- derniers ordres de vitesse : la vitesse lue a un ou deux pas de retard
local vraie = false                 -- vraie roquette du jeu, si le menu l'ouvre aux plugins
for _, n in ipairs(native.list()) do if n == "SHOOT_SINGLE_BULLET_BETWEEN_COORDS" then vraie = true end end
local missiles = {}
local trace, traces = 0, 0

local function borne(v, a, b) return max(a, min(b, v)) end
local function vers(v, but, pas) return v < but and min(but, v + pas) or max(but, v - pas) end
local function mort(v) return abs(v) < .14 and 0 or (v - (v > 0 and .14 or -.14)) / .86 end
local function sur_moto() return player.in_vehicle() and MOTOS[vehicle.model()] end
local function avant() local a, b = rad(cap), rad(nez); return -sin(a) * cos(b), cos(a) * cos(b), sin(b) end

local function pose()                -- rend la moto à la physique du jeu
  if moto then native.send("SET_ENTITY_HAS_GRAVITY", moto, true) end
  vole, moto = false, nil; hud.clear()
end
local function decolle()
  if vole or occupe then return end
  occupe = true
  local m = native.call("GET_LAST_DRIVEN_VEHICLE")
  occupe = false
  if not m or not sur_moto() then return end
  moto, vole, depart, grav, bute, voulu = m, true, time(), -9, 0, {}
  cap, nez, roulis, vit, montee = player.heading(), 0, 0, min(player.speed(), V_CROISIERE), 7
  world.sound(3); print("decollage")
end

local function missile()
  if time() - tir < CADENCE then return end
  tir = time()
  local x, y, z = player.pos()
  local dx, dy, dz = avant()
  local ax, ay, az = x + dx * 3.5, y + dy * 3.5, z + dz * 3.5 - .3
  if vraie then
    native.send("SHOOT_SINGLE_BULLET_BETWEEN_COORDS", { ax, ay, az }, { x + dx * PORTEE, y + dy * PORTEE, z + dz * PORTEE }, 200, true, ROQUETTE, native.ME, true, -1, true)
  else                               -- sans elle : explosion au point où le nez rencontre le sol
    local d = dz < -.04 and borne(player.height() / -dz, 14, PORTEE) or 120
    missiles[#missiles + 1] = { x + dx * d, y + dy * d, z + dz * d, time() + d / 130 }
  end
  world.sound(3)
end

on("press", function(b)
  if menu.is_open() or player.dead() then return end
  if b == "CROSS" and not vole and sur_moto() then decolle()
  elseif b == "R1" and vole then missile() end
end)

on("tick", function(dt)
  for i = #missiles, 1, -1 do local m = missiles[i]
    if time() >= m[4] then world.explode(m[1], m[2], m[3], 17); table.remove(missiles, i) end
  end
  if not vole then return end
  if not sur_moto() or player.dead() or player.noclip() then pose(); return end
  dt = borne(dt, .01, .12)
  local libre = not menu.is_open()
  local sx, sy = pad.stick("left"); sx, sy = mort(sx), mort(sy)
  local gaz, frein, veut = pad.trigger("R2"), pad.trigger("L2"), pad.down("CROSS") and time() - depart > .6
  if not libre then sx, sy, gaz, frein, veut = 0, 0, 0, 0, false end
  local h = player.height()

  -- turbo
  local pousse = veut and turbo > 0
  turbo = borne(turbo + (pousse and -dt / TURBO_S or not veut and dt / RECHARGE or 0), 0, 1)

  -- choc : il avance bien moins vite que demandé depuis plusieurs pas
  local rx, ry, rz = player.velocity()
  local r = (rx * rx + ry * ry + rz * rz) ^ .5
  if #voulu >= 3 and voulu[1] > 8 and r < voulu[1] * .5 then bute = bute + 1 else bute = 0 end
  if bute >= 3 then vit, bute, voulu = r * .5, 0, {} end

  -- vitesse
  local but = pousse and V_TURBO or gaz * V_CROISIERE
  if frein > .1 then vit = vers(vit, 0, FREIN * frein * dt)
  elseif vit < but then vit = vers(vit, but, (pousse and ACCEL * 2.2 or ACCEL) * dt)
  else vit = vers(vit, but, (vit > V_CROISIERE and 22 or 12) * dt) end

  -- direction : stick en arrière = nez en haut
  local cap0, nez0, rou0 = cap, nez, roulis
  local k = 1 - math.exp(-6 * dt)
  local rapide = borne(vit / 14, 0, 1)
  cap = cap - sx * VIRE * (1 - .4 * borne(vit / V_TURBO, 0, 1)) * dt
  roulis = roulis + (sx * PENCHE * (.3 + .7 * rapide) - roulis) * k
  local bn = sy * CABRE * rapide
  local chute = max(0, -sin(rad(nez)) * vit)                 -- il redresse le nez avant le sol
  if bn < 0 then bn = bn * borne((h - 1.6 - chute * .35) / 12, 0, 1) end
  nez = nez + (bn - nez) * k
  montee = montee + (sy * MONTE * (1 - rapide) - montee) * (time() - depart < .7 and .02 or k)

  local dx, dy, dz = avant()
  local vx, vy, vz = dx * vit, dy * vit, dz * vit + montee
  -- sol : la hauteur lue a jusqu'à 0,1 s de retard
  local marge = 1.3 + max(0, -vz) * .22
  if vz < 0 and h < marge and frein < .5 then vz = max(vz, (h - 1.3) * 2) end
  if frein > .5 and vit < 6 and time() - depart > 1.5 then
    if h < 1.6 then pose(); print("pose"); return end
    vz = min(vz, -min(16, h * .5 + .8))                      -- L2 tenu sur place : il descend
  end

  if time() - grav > 1 then grav = time(); native.send("SET_ENTITY_HAS_GRAVITY", moto, false) end
  native.send("SET_ENTITY_ROTATION", moto, { rad(nez), rad(roulis), rad(cap) }, 2, false)   -- radians ; false : pas une téléportation, sinon la caméra se recale à chaque pas
  -- toujours APRÈS la rotation : ce natif remet la vitesse à zéro
  player.set_velocity(vx, vy, vz)
  voulu[#voulu + 1] = (vx * vx + vy * vy + vz * vz) ^ .5; if #voulu > 3 then table.remove(voulu, 1) end
  -- entre deux pas (1/20 s), la rotation continue toute seule
  local wz, wn, wr = rad(cap - cap0) / dt, rad(nez - nez0) / dt, rad(roulis - rou0) / dt
  local a = rad(cap)
  native.send("SET_ENTITY_ANGULAR_VELOCITY", moto, { cos(a) * wn - sin(a) * wr, sin(a) * wn + cos(a) * wr, wz })

  if traces < 15 and time() - trace > 3 then           -- pour vérifier un essai dans plugins.log
    traces, trace = traces + 1, time()
    print(string.format("vol : demande %.0f km/h, vraie %.0f, hauteur %.1f, R2 %.1f", voulu[#voulu] * 3.6, r * 3.6, h, gaz))
  end
  hud.number("v", 1690, 880, 54, r * 3.6, "#FFFFFF", 3)
  hud.bar("t", 1690, 948, 150, 10, turbo, "#FF7A1A")
  hud.bar("m", 1690, 966, 150, 6, (time() - tir) / CADENCE, "#4FC3FF")
end)

on("stop", pose)

if not player.in_vehicle() then vehicle.spawn(MOTO); notify("Monte sur la moto, puis Croix pour décoller")
elseif sur_moto() then notify("Croix : décoller")
else notify("Il te faut une moto : descends, puis relance le plugin") end
