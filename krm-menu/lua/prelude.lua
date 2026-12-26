-- prelude.lua : ce que voit un plugin. C = fonctions du chargeur, jamais donnees au plugin.
local C, NAME, SAVED = ...
local S, now = {}, 0
local create, resume, yield, running = coroutine.create, coroutine.resume, coroutine.yield, coroutine.running
local floor, ceil, max, min, unpack, fmt = math.floor, math.ceil, math.max, math.min, table.unpack, string.format
local ON = { tick = {}, press = {}, release = {}, stop = {} }
local tasks, timers, mine = {}, {}, setmetatable({}, { __mode = "k" })
local dead

local function need(v, t, what) if type(v) ~= t then error(what .. " : il faut " .. t .. ", pas " .. type(v), 3) end return v end
local function push(t, ...)
  mine[t.co] = true
  local ok, how, x, k = resume(t.co, ...)
  if not ok then dead = tostring(how); return true end
  if how == "w" then t.at, t.id = now + x, nil elseif how == "r" then t.id, t.kind, t.at = x, k, now + 3
  else if t.own then t.own.busy = false end return true end
end
local function spawn(own, fn, ...)
  if own and own.busy then return end
  if #tasks >= 64 then dead = "trop de taches en attente (64)"; return end
  local t = { co = create(fn), own = own }
  if own then own.busy = true end
  if not push(t, ...) then tasks[#tasks + 1] = t end
end
local function inside() if not mine[running()] then error("a appeler dans on(), every(), after() ou au debut du fichier, pas dans ta propre coroutine", 3) end end
local function ask(id, kind) inside(); return yield("r", id, kind) end

local env = {}
env._G = env; env._VERSION = _VERSION
for _, k in ipairs { "assert", "error", "ipairs", "next", "pairs", "pcall", "select", "tonumber", "tostring", "type", "xpcall", "setmetatable", "getmetatable", "rawget", "rawset", "rawequal", "rawlen", "math", "string", "table", "utf8", "coroutine" } do env[k] = _G[k] end
string.dump = nil
function env.setmetatable(t, m) if type(m) == "table" and rawget(m, "__gc") ~= nil then error("__gc n'est pas permis", 2) end return setmetatable(t, m) end   -- un __gc echappe a la limite de calcul

function env.on(ev, fn)
  need(fn, "function", "on(evenement, fonction)")
  local l = ON[ev]; if not l then error("on : evenement inconnu '" .. tostring(ev) .. "' (tick, press, release, stop)", 2) end
  l[#l + 1] = { fn = fn }
end
function env.every(s, fn) need(s, "number", "every"); need(fn, "function", "every"); local t = { fn = fn, step = max(s, .05), at = now + s }; timers[#timers + 1] = t; return t end
function env.after(s, fn) need(s, "number", "after"); need(fn, "function", "after"); local t = { fn = fn, at = now + s }; timers[#timers + 1] = t; return t end
function env.cancel(t) if type(t) == "table" then t.off = true end end
function env.wait(s) inside(); return yield("w", max(tonumber(s) or 0, 0)) end
function env.time() return now end
function env.print(...) local t = table.pack(...); for i = 1, t.n do t[i] = tostring(t[i]) end C.log(table.concat(t, "  ")) end
function env.notify(...) local t = table.pack(...); for i = 1, t.n do t[i] = tostring(t[i]) end C.notify(table.concat(t, " ")) end

-- joueur, vehicule, monde
local P, V, W = {}, {}, {}; env.player, env.vehicle, env.world = P, V, W
function P.pos() return S.px, S.py, S.pz end
function P.heading() return S.head end
function P.velocity() return S.vx, S.vy, S.vz end
function P.speed() return (S.vx * S.vx + S.vy * S.vy + S.vz * S.vz) ^ .5 end
function P.height() return S.hag end
function P.health() return S.hp end
function P.max_health() return S.hpmax end
function P.stars() return S.stars end
function P.food() return S.food end
function P.drink() return S.drink end
function P.weapon() return S.weap end
function P.aim() return S.r2n, S.ax, S.ay, S.az, S.ahit % 2 == 1, S.ahit // 256 end   -- nombre d'appuis sur R2, point visé au dernier appui, vrai si c'est du solide, nombre d'appuis sur L2
function P.dead() return S.dead end
function P.in_vehicle() return S.veh end
function P.in_air() return S.air end
function P.swimming() return S.swim end
function P.noclip() return S.noclip end
function P.teleport(x, y, z) C.f3(3, need(x, "number", "teleport"), need(y, "number", "teleport"), z or 0, z and 1 or 2) end
function P.push(x, y, z) C.f3(5, x or 0, y or 0, z or 0, 1) end
function P.set_velocity(x, y, z) C.f3(5, x or 0, y or 0, z or 0, 0) end
function P.distance(x, y, z) local a, b, c = S.px - x, S.py - y, z and S.pz - z or 0; return (a * a + b * b + c * c) ^ .5 end
function V.kmh() return S.veh and P.speed() * 3.6 or 0 end
function V.model() return S.model end
function V.spawn(name) C.car(name) end
function W.hour() return S.hour end
function W.minute() return S.min end
function W.explode(x, y, z, kind) C.f3(6, x, y, z, kind or 0) end
function W.rope(x, y, z) C.f3(8, x or 0, y or 0, z or 0, x and 1 or 0) end   -- toile : de la main du joueur à ce point ; sans rien : décrochée
function W.hooks() C.f3(8, 0, 0, 0, 2) end   -- crochets de toile sur les murs visés, pendant 1,5 s : à redemander
function W.sound(i) C.snd(floor(i or 3)) end

-- manette
local BT = { L3 = 1, R3 = 2, OPTIONS = 3, UP = 4, RIGHT = 5, DOWN = 6, LEFT = 7, L2 = 8, R2 = 9, L1 = 10, R1 = 11, TRIANGLE = 12, CIRCLE = 13, CROSS = 14, SQUARE = 15, TOUCHPAD = 20 }
local pad = {}; env.pad = pad
local function bit(n) local b = BT[string.upper(tostring(n))]; if not b then error("bouton inconnu '" .. tostring(n) .. "'", 3) end return b end
function pad.down(n) return S.btn >> bit(n) & 1 == 1 end
function pad.stick(n) if n == "right" then return (S.rx - 128) / 128, (S.ry - 128) / 128 end return (S.lx - 128) / 128, (S.ly - 128) / 128 end
function pad.trigger(n) return (string.upper(tostring(n)) == "R2" and S.r2 or S.l2) / 255 end

-- menu CHAMPION : toutes ses lignes, par leur nom
local M = {}; env.menu = M
local function row(l, p, mode, v) return C.row(need(l, "string", "menu : nom de la ligne"), p, mode, v or 0) end
function M.on(l, p) return row(l, p, 1, 1) end
function M.off(l, p) return row(l, p, 1, 0) end
function M.set(l, v, p) if type(v) == "boolean" then v = v and 1 or 0 end return row(l, p, 1, floor(need(v, "number", "menu.set"))) end
function M.run(l, p) return row(l, p, 0) end
function M.get(l, p) return ask(row(l, p, 2), "i") end
function M.is_open() return S.menu end

-- natifs du jeu (liste fermee)
local N = {}; env.native = N
N.ME, N.VEHICLE = C.who(1), C.who(2)
function N.call(n, ...) local id, k = C.nat(n, ...); return ask(id, k) end
function N.send(n, ...) C.nat(n, ...) end
function N.list() return C.natives() end

-- memoire du plugin
local store, dirty, flush = {}, false, 0
for k, t, v in string.gmatch(SAVED or "", "([^\t\n]+)\t(%a)\t([^\n]*)\n") do
  k = k:gsub("\\n", "\n"):gsub("\\t", "\t")
  if t == "n" then store[k] = tonumber(v) elseif t == "b" then store[k] = v == "1" else store[k] = v:gsub("\\(.)", { n = "\n", t = "\t", ["\\"] = "\\" }) end
end
function env.save(k, v) need(k, "string", "save"); if v ~= nil and type(v) ~= "number" and type(v) ~= "boolean" and type(v) ~= "string" then error("save : nombre, texte ou vrai/faux", 2) end if store[k] ~= v then store[k] = v; dirty = true end end
function env.load(k, d) local v = store[k]; if v == nil then return d end return v end
local function flushit()
  local o = {}; for k, v in pairs(store) do
    local t = type(v); k = k:gsub("\n", "\\n"):gsub("\t", "\\t")
    if t == "number" then v = fmt(math.type(v) == "integer" and "%d" or "%.17g", v) elseif t == "boolean" then v = v and "1" or "0" else v = v:gsub("[\\\n\t]", { ["\\"] = "\\\\", ["\n"] = "\\n", ["\t"] = "\\t" }) end
    o[#o + 1] = k .. "\t" .. t:sub(1, 1) .. "\t" .. v .. "\n"
  end
  C.store(table.concat(o)); dirty = false; flush = now + 2
end

-- affichage : grille 1920 x 1080, point (0,0) en haut a gauche. Couleur "#RRGGBB" ou "#RRGGBBAA"
local H = {}; env.hud = H
local items, order, hd = {}, {}, false
local function col(c)
  if type(c) == "number" then return floor(c) & 0xffffffff end
  local h = type(c) == "string" and c:match("^#(%x+)$"); if not h or (#h ~= 6 and #h ~= 8) then if c == nil then return 0xffffffff end error("couleur : \"#RRGGBB\" ou \"#RRGGBBAA\"", 4) end
  return tonumber(#h == 6 and h .. "ff" or h, 16)
end
local function item(id, t) id = tostring(id); if not items[id] then order[#order + 1] = id; if #order > 48 then error("hud : 48 elements au plus", 3) end end t.id = id; local o = items[id]; if o then local same = #o == #t; for i = 1, #t do if o[i] ~= t[i] then same = false end end if same then return end end items[id] = t; hd = true end
function H.rect(id, x, y, w, h, c) item(id, { "r", x, y, w, h, col(c) }) end
function H.icon(id, x, y, size, tex, c) item(id, { "i", x, y, size, floor(tex), col(c) }) end
function H.bar(id, x, y, w, h, v, c, back) v = max(0, min(1, tonumber(v) or 0)); item(id, { "b", x, y, w, h, floor(v * w + .5), col(c), col(back or "#05102899") }) end
function H.number(id, x, y, size, n, c, digits) n = floor(tonumber(n) or 0); item(id, { "n", x, y, size, n, col(c), digits or 0 }) end
function H.remove(id) id = tostring(id); if items[id] then items[id] = nil; for i = 1, #order do if order[i] == id then table.remove(order, i); break end end hd = true end end
function H.clear() items, order, hd = {}, {}, true end
local SEG = { [0] = 0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f }
local function draw()
  local k = 0
  local function box(x, y, w, h, c, tex) if w <= 0 or h <= 0 then return end k = k + 1; if k <= 48 then C.hud(k, (x + w / 2) / 1920, (y + h / 2) / 1080, w / 1920, h / 1080, c, tex or 0) end end
  for _, id in ipairs(order) do
    local t = items[id]; local y0 = t[1]
    if y0 == "r" then box(t[2], t[3], t[4], t[5], t[6])
    elseif y0 == "i" then box(t[2], t[3], t[4], t[4], t[6], t[5])
    elseif y0 == "b" then box(t[2], t[3], t[4], t[5], t[8]); box(t[2], t[3], t[6], t[5], t[7])
    else
      local x, y, s, c = t[2], t[3], t[4], t[6]; local w, e = s * .56, max(2, s * .12); local str = tostring(t[5]); if #str < t[7] then str = ("0"):rep(t[7] - #str) .. str end
      for ch in str:gmatch(".") do
        if ch == "-" then box(x, y + (s - e) / 2, w, e, c) else
          local m, hh = SEG[tonumber(ch)] or 0, (s - e) / 2
          if m & 1 ~= 0 then box(x, y, w, e, c) end
          if m & 64 ~= 0 then box(x, y + hh, w, e, c) end
          if m & 8 ~= 0 then box(x, y + s - e, w, e, c) end
          -- montants : un seul trait quand les deux moities sont allumees
          local function up(a, b, px) if m & a ~= 0 and m & b ~= 0 then box(px, y, e, s, c) elseif m & a ~= 0 then box(px, y, e, hh + e, c) elseif m & b ~= 0 then box(px, y + hh, e, hh + e, c) end end
          up(32, 16, x); up(2, 4, x + w - e)
        end
        x = x + w + s * .16
      end
    end
  end
  if k > 48 then error("hud : trop de traits (" .. k .. " sur 48)", 0) end
  C.hudn(k); hd = false
end

local prev, first = 0, true
local function step(dt, main)
  now = now + dt; C.snap(S)
  if first then first = false; prev = S.btn; spawn(nil, main); if dead then return dead end end
  for i = #tasks, 1, -1 do                               -- reprises
    local t = tasks[i]; local done
    if t.id then
      local r = table.pack(C.poll(t.id, t.kind)); if r[1] ~= nil then done = push(t, unpack(r, 2, r.n)) elseif now >= t.at then done = push(t) end
    elseif now >= t.at then done = push(t) end
    if done then table.remove(tasks, i) end
    if dead then return dead end
  end
  for i = #timers, 1, -1 do local t = timers[i]
    if t.off then table.remove(timers, i) elseif now >= t.at then if t.step then t.at = max(t.at + t.step, now); spawn(t, t.fn) else table.remove(timers, i); spawn(nil, t.fn) end if dead then return dead end end
  end
  local ch = S.btn ~ prev; prev = S.btn
  if ch ~= 0 and not S.menu then for k, b in pairs(BT) do if ch >> b & 1 == 1 then for _, h in ipairs(S.btn >> b & 1 == 1 and ON.press or ON.release) do spawn(nil, h.fn, k); if dead then return dead end end end end end
  for _, h in ipairs(ON.tick) do spawn(h, h.fn, dt); if dead then return dead end end
  if hd then local ok, e = pcall(draw); if not ok then return e end end
  if dirty and now >= flush then flushit() end
end
local function stop() for _, h in ipairs(ON.stop) do pcall(resume, create(h.fn)) end if dirty then flushit() end end
return env, step, stop
