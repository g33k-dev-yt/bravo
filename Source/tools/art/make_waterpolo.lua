-- Draws the isometric pixel art for the "Water Polo" Bravo game.
-- Run from the repository root with Aseprite:
--   aseprite -b --script Source/tools/art/make_waterpolo.lua
-- Outputs:
--   Source/tools/art/waterpolo_sprites.aseprite  (+ waterpolo_sprites.png preview)
--   Source/tools/art/waterpolo_cover.aseprite    (+ waterpolo_cover.png preview)
--   Source/examples/waterpolo/assets/sprites.png  (8-bit indexed sheet)
--   Source/examples/waterpolo/assets/sprites.json
--   Source/examples/waterpolo/assets/palette.json
--   Source/examples/waterpolo/assets/cover.png    (64x80 indexed cover)
--
-- Screen is 160x120 (R36S shows it at 640x480, 4x nearest). The pool is drawn
-- in a 2:1 isometric projection: +X runs down-right (length 72), +Y runs
-- down-left (width 30).

-- ---------------------------------------------------------------- palette (60)
local PAL = {
  [0]  = "#171A21", -- key / transparent
  [1]  = "#F1EBDD", -- cream
  [2]  = "#FFFFFF", -- white
  [3]  = "#B8C4D6", -- steel
  [4]  = "#0E1626", -- navy (UI panel)
  [5]  = "#1E2A44", -- panel
  [6]  = "#E5484D", -- home red
  [7]  = "#A82A32", -- home red dark
  [8]  = "#FF8A8F", -- home red light
  [9]  = "#3E7BFA", -- away blue
  [10] = "#22489E", -- away blue dark
  [11] = "#8CB4FF", -- away blue light
  [12] = "#FFD23F", -- gold (ball)
  [13] = "#C8901A", -- gold dark
  [14] = "#FFE98A", -- gold light
  [15] = "#4ADE80", -- green
  [16] = "#1F9D55", -- green dark
  [17] = "#F2C9A0", -- skin
  [18] = "#B88662", -- skin shade
  [19] = "#2B2333", -- hair / eye
  [20] = "#1B6E8C", -- water tile A
  [21] = "#237E9E", -- water tile B
  [22] = "#2E97B8", -- water
  [23] = "#4FBADA", -- water light
  [24] = "#86DDF0", -- water highlight
  [25] = "#D2F6FF", -- water sparkle / foam
  [26] = "#154F66", -- water shadow
  [27] = "#103C4F", -- water dark
  [28] = "#2A6F86", -- pool wall A
  [29] = "#1A5568", -- pool wall B
  [30] = "#F0E3A0", -- line pale
  [31] = "#C9B678", -- line shade
  [32] = "#C9A27A", -- deck light
  [33] = "#B08963", -- deck mid
  [34] = "#8E6C4D", -- deck dark
  [35] = "#6B4F38", -- deck edge
  [36] = "#E3BE93", -- deck highlight
  [37] = "#241E38", -- stand bg
  [38] = "#332A4D", -- stand A
  [39] = "#443766", -- stand B
  [40] = "#5B4A85", -- stand highlight
  [41] = "#F472B6", -- pink (crowd)
  [42] = "#2DD4BF", -- teal (crowd)
  [43] = "#FB923C", -- orange (crowd)
  [44] = "#A78BFA", -- violet (crowd)
  [45] = "#D9E2EC", -- net light
  [46] = "#9AA7B8", -- net mid
  [47] = "#6B7689", -- net dark
  [48] = "#FF4D4D", -- alert red
  [49] = "#FFE45C", -- alert yellow
  [50] = "#7C8AA5", -- muted UI text
  [51] = "#26324F", -- UI panel 2
  [52] = "#0B111C", -- near black
  [53] = "#3AA6C6", -- water mid light
  [54] = "#FFE0C2", -- skin light
  [55] = "#7A2A30", -- home red deep
  [56] = "#193A73", -- away blue deep
  [57] = "#F9A8D4", -- pink light (crowd)
  [58] = "#93C5FD", -- sky (crowd)
  [59] = "#FFB86B", -- orange light (crowd)
}
local PAL_N = 60

-- single-character map used by the ASCII sprite art
local M = {
  ['.'] = nil,
  R = 6, r = 7, q = 8, e = 48, E = 55,
  B = 9, b = 10, c = 11, f = 56,
  W = 2, w = 3, S = 17, s = 18, L = 54, n = 19,
  G = 12, g = 13, Y = 14, y = 49,
  ['~'] = 25, ['-'] = 24, ['+'] = 23, [':'] = 26, ['x'] = 27,
  o = 45, p = 46, k = 47, m = 50, d = 52, D = 4, P = 5,
}

local OUT_ASSETS = "Source/examples/waterpolo/assets/"
local OUT_ART = "Source/tools/art/"

-- ---------------------------------------------------------------- helpers
local function newIndexedSprite(w, h)
  local spr = Sprite(w, h, ColorMode.INDEXED)
  local pal = spr.palettes[1]
  pal:resize(256)
  for i = 0, 255 do
    if PAL[i] then
      local hx = PAL[i]
      pal:setColor(i, Color(tonumber(string.sub(hx, 2, 3), 16), tonumber(string.sub(hx, 4, 5), 16), tonumber(string.sub(hx, 6, 7), 16), 255))
    else
      pal:setColor(i, Color(0, 0, 0, 255))
    end
  end
  local layer = spr:newLayer()
  layer.name = "art"
  local cel = spr:newCel(layer, 1, Image(w, h, ColorMode.INDEXED), Point(0, 0))
  return spr, cel.image
end

local function makeCanvas(w, h)
  return { w = w, h = h, img = Image(w, h, ColorMode.INDEXED) }
end

local function px(c, x, y, col)
  x = math.floor(x + 0.5); y = math.floor(y + 0.5)
  if col and x >= 0 and y >= 0 and x < c.w and y < c.h then c.img:drawPixel(x, y, col) end
end

local function rect(c, x0, y0, x1, y1, col)
  for y = y0, y1 do for x = x0, x1 do px(c, x, y, col) end end
end

local function frame(c, x0, y0, x1, y1, col)
  for x = x0, x1 do px(c, x, y0, col); px(c, x, y1, col) end
  for y = y0, y1 do px(c, x0, y, col); px(c, x1, y, col) end
end

local function drawAscii(c, ox, oy, rows, w, h, map)
  assert(#rows == h, "sprite height mismatch: " .. #rows .. " vs " .. h)
  for j, row in ipairs(rows) do
    assert(#row == w, "row " .. j .. " width " .. #row .. " vs " .. w .. ": " .. row)
    for i = 1, #row do
      local ch = string.sub(row, i, i)
      local col = map[ch]
      if col then px(c, ox + i - 1, oy + j - 1, col) end
    end
  end
end

-- copy a canvas into the sheet at (dx, dy); index 0 is transparent
local function blit(sheet, src, dx, dy)
  for y = 0, src.h - 1 do
    for x = 0, src.w - 1 do
      local v = src.img:getPixel(x, y)
      if v ~= 0 then sheet.img:drawPixel(dx + x, dy + y, v) end
    end
  end
end

local function hash(x, y, s)
  local h = (x * 374761393 + y * 668265263 + (s or 0) * 1442695041) % 2147483647
  h = (h * 48271) % 2147483647
  return h
end

-- ---------------------------------------------------------------- sheet
local SHEET_W, SHEET_H = 160, 184
local sheet = makeCanvas(SHEET_W, SHEET_H)

-- ---------------------------------------------------------------- background
local BG_W, BG_H = 160, 120
local bg = makeCanvas(BG_W, BG_H)

-- pool in world units + isometric projection (2:1)
local PL, PW = 72, 30
local OX, OY = 47, 20
local AX, AY = 1.45, 0.725

local function iso(X, Y) return OX + AX * (X - Y), OY + AY * (X + Y) end
local function isoFloor(X, Y)
  local sx, sy = iso(X, Y)
  return math.floor(sx + 0.5), math.floor(sy + 0.5)
end
local function invIso(sx, sy)
  local S = (sy - OY) / AY
  local D = (sx - OX) / AX
  return (S + D) / 2, (S - D) / 2
end

local function isoLine(c, X0, Y0, X1, Y1, col, thick)
  local x0, y0 = isoFloor(X0, Y0)
  local x1, y1 = isoFloor(X1, Y1)
  local dx, sx = math.abs(x1 - x0), (x0 < x1) and 1 or -1
  local dy, sy = -math.abs(y1 - y0), (y0 < y1) and 1 or -1
  local err = dx + dy
  while true do
    px(c, x0, y0, col)
    if thick then px(c, x0 + 1, y0, col); px(c, x0, y0 + 1, col); px(c, x0 + 1, y0 + 1, col) end
    if x0 == x1 and y0 == y1 then break end
    local e2 = 2 * err
    if e2 >= dy then err = err + dy; x0 = x0 + sx end
    if e2 <= dx then err = err + dx; y0 = y0 + sy end
  end
end

local function screenLine(c, x0, y0, x1, y1, col)
  x0 = math.floor(x0 + 0.5); y0 = math.floor(y0 + 0.5)
  x1 = math.floor(x1 + 0.5); y1 = math.floor(y1 + 0.5)
  local dx, sx = math.abs(x1 - x0), (x0 < x1) and 1 or -1
  local dy, sy = -math.abs(y1 - y0), (y0 < y1) and 1 or -1
  local err = dx + dy
  while true do
    px(c, x0, y0, col)
    if x0 == x1 and y0 == y1 then break end
    local e2 = 2 * err
    if e2 >= dy then err = err + dy; x0 = x0 + sx end
    if e2 <= dx then err = err + dx; y0 = y0 + sy end
  end
end

local function screenThick(c, x0, y0, x1, y1, col)
  screenLine(c, x0, y0, x1, y1, col)
  screenLine(c, x0 + 1, y0, x1 + 1, y1, col)
end

local function polyFill(c, pts, col)
  local minY, maxY = 1e9, -1e9
  for _, p in ipairs(pts) do
    if p[2] < minY then minY = p[2] end
    if p[2] > maxY then maxY = p[2] end
  end
  for y = math.floor(minY), math.ceil(maxY) do
    local xs = {}
    for i = 1, #pts do
      local a, b = pts[i], pts[(i % #pts) + 1]
      if (a[2] <= y and b[2] > y) or (b[2] <= y and a[2] > y) then
        xs[#xs + 1] = a[1] + (y - a[2]) * (b[1] - a[1]) / (b[2] - a[2])
      end
    end
    table.sort(xs)
    for i = 1, #xs - 1, 2 do
      for x = math.ceil(xs[i]), math.floor(xs[i + 1]) do px(c, x, y, col) end
    end
  end
end

-- checkerboard fill: reads like a translucent net over the water/deck
local function polyDither(c, pts, col, phase)
  local minY, maxY = 1e9, -1e9
  for _, p in ipairs(pts) do
    if p[2] < minY then minY = p[2] end
    if p[2] > maxY then maxY = p[2] end
  end
  for y = math.floor(minY), math.ceil(maxY) do
    local xs = {}
    for i = 1, #pts do
      local a, b = pts[i], pts[(i % #pts) + 1]
      if (a[2] <= y and b[2] > y) or (b[2] <= y and a[2] > y) then
        xs[#xs + 1] = a[1] + (y - a[2]) * (b[1] - a[1]) / (b[2] - a[2])
      end
    end
    table.sort(xs)
    for i = 1, #xs - 1, 2 do
      for x = math.ceil(xs[i]), math.floor(xs[i + 1]) do
        if ((x + y + (phase or 0)) % 2) == 0 then px(c, x, y, col) end
      end
    end
  end
end

local CROWD = { 6, 7, 9, 10, 2, 3, 12, 15, 45, 46, 55, 56, 17, 18, 57, 58 }

local function paintBackground(c)
  local DECK = 3.0
  local BOARD1 = 4.6
  local TIER = 3.4
  for sy = 0, BG_H - 1 do
    for sx = 0, BG_W - 1 do
      local X, Y = invIso(sx, sy)
      local inPool = X >= 0 and X <= PL and Y >= 0 and Y <= PW
      if inPool then
        if X < 1.3 or Y < 1.3 then
          -- far inner wall (seen above the waterline)
          local wallX = X < 1.3
          local along = wallX and Y or X
          local col = ((math.floor((along + 100) / 2.2)) % 2 == 0) and 28 or 29
          local grout = ((along + 100) % 2.2) < 0.22
          if grout then col = 26 end
          local depth = wallX and X or Y
          if depth < 0.30 then col = 23 elseif depth > 1.02 then col = 26 end
          px(c, sx, sy, col)
        else
          local lane = math.floor(Y / 3.0)
          local col = (lane % 2 == 0) and 20 or 21
          local h = hash(math.floor(X * 1.3), math.floor(Y * 1.3), 3)
          if h % 23 == 0 then col = 22 end
          if h % 67 == 0 then col = 53 end
          -- wall shadow just inside the far walls, dark rim at the near rim
          if X < 1.9 or Y < 1.9 then col = 26
          elseif X > PL - 1.35 or Y > PW - 1.35 then col = 27
          elseif X > PL - 2.2 or Y > PW - 2.2 then col = 26 end
          px(c, sx, sy, col)
        end
      else
        local dxl, dxr, dyt, dyb = -X, X - PL, -Y, Y - PW
        local d = math.max(dxl, dxr, dyt, dyb)
        local side, t
        if d == dxl then side, t = 0, Y
        elseif d == dxr then side, t = 1, Y
        elseif d == dyt then side, t = 2, X
        else side, t = 3, X end
        local col
        if d <= DECK then
          local tx = (X + 1000) % 2.4
          local ty = (Y + 1000) % 2.4
          local cx = math.floor((X + 1000) / 2.4)
          local cy = math.floor((Y + 1000) / 2.4)
          col = ((cx + cy) % 2 == 0) and 32 or 33
          if tx < 0.15 or ty < 0.15 then col = 34 end
          if d <= 0.34 then col = 36 elseif d > DECK - 0.42 then col = 35 end
        elseif d <= BOARD1 then
          local blk = math.floor((t + 1000) / 4.5)
          local mod = blk % 3
          col = (mod == 0) and 6 or ((mod == 1) and 10 or 2)
          if ((t + 1000) % 4.5) < 0.14 then col = 4 end
          if d - DECK < 0.30 then col = (mod == 0) and 8 or ((mod == 1) and 11 or 3)
          elseif d > BOARD1 - 0.26 then col = 4 end
        else
          -- The tribunes run all the way to the edge of the frame, so the
          -- camera never sees an empty background: every pixel is stands,
          -- deck or pool. Aisles and seat rows keep the crowd calm.
          local dd = d - BOARD1
          local tier = math.floor(dd / TIER)
          local frac = (dd - tier * TIER) / TIER
          local along = t + 1000
          local aisle = (along % 8.0) < 0.75
          local edge = ((along + 4.0) % 8.0) < 0.75
          if frac < 0.30 then
            col = (tier % 2 == 0) and 37 or 38
            if aisle or edge then col = 4 end
          else
            col = (tier % 2 == 0) and 38 or 39
            if tier > 3 then col = 37 + (tier % 2) end
            if aisle or edge then
              col = 37
            elseif frac >= 0.52 and frac < 0.90 then
              local cell = math.floor(along / 1.25 + (tier % 2) * 0.5)
              local h = hash(cell, tier * 7 + side * 131, 11)
              if h % 10 < 3 then
                local idx = (math.floor((h % 1000) / 10) % #CROWD) + 1
                col = CROWD[idx]
              end
            end
          end
        end
        px(c, sx, sy, col)
      end
    end
  end

  -- water polo field markings
  local function vline(X, col) isoLine(c, X, 0.9, X, PW - 0.9, col, false) end
  vline(0.45, 2); vline(PL - 0.45, 2)
  vline(5.2, 14); vline(PL - 5.2, 14)
  vline(13.5, 30); vline(PL - 13.5, 30)
  -- dashed half line
  local half = PL / 2
  for Y = 1.2, PW - 2.6, 3.4 do isoLine(c, half, Y, half, math.min(PW - 1, Y + 1.9), 31, false) end
  -- centre diamond
  isoLine(c, half - 2.6, PW / 2, half, PW / 2 - 2.6, 30, false)
  isoLine(c, half, PW / 2 - 2.6, half + 2.6, PW / 2, 30, false)
  isoLine(c, half + 2.6, PW / 2, half, PW / 2 + 2.6, 30, false)
  isoLine(c, half, PW / 2 + 2.6, half - 2.6, PW / 2, 30, false)

  -- water sparkles (static glints)
  local glints = {
    { 6, 5 }, { 12, 25 }, { 19, 12 }, { 27, 4 }, { 33, 26 }, { 40, 9 }, { 47, 21 }, { 55, 3 },
    { 60, 27 }, { 66, 13 }, { 70, 23 }, { 9, 17 }, { 24, 20 }, { 37, 16 }, { 51, 15 }, { 63, 6 },
    { 44, 27 }, { 30, 10 },
  }
  for _, g in ipairs(glints) do
    local sx, sy = isoFloor(g[1], g[2])
    px(c, sx, sy, 25); px(c, sx + 1, sy, 24); px(c, sx - 1, sy, 24); px(c, sx, sy + 1, 24)
  end

  -- goals -------------------------------------------------------------------
  local function drawGoal(Xg, sgn, capCol)
    -- Xg = goal line, sgn = -1 left goal (home defends), +1 right goal
    local back = Xg + sgn * 5.0
    local g0, g1 = PW / 2 - 6.8, PW / 2 + 6.8
    local H = 11
    local function P(X, Y, dz) local sx, sy = iso(X, Y); return { sx, sy - dz } end
    local f0, f1 = P(Xg, g0, 0), P(Xg, g1, 0)
    local t0, t1 = P(Xg, g0, H), P(Xg, g1, H)
    local b0, b1 = P(back, g0, H - 2.6), P(back, g1, H - 2.6)
    local w0, w1 = P(back, g0, 0), P(back, g1, 0)
    -- stippled net faces so water/deck stay visible through the mesh
    polyDither(c, { t0, t1, b1, b0 }, 47, 0)
    polyDither(c, { b0, b1, w1, w0 }, 47, 0)
    polyDither(c, { t0, b0, w0, f0 }, 47, 1)
    polyDither(c, { t1, b1, w1, f1 }, 47, 1)
    -- mesh lines on the roof
    for i = 1, 5 do
      local k = i / 6
      screenLine(c, t0[1] + (t1[1] - t0[1]) * k, t0[2] + (t1[2] - t0[2]) * k,
        b0[1] + (b1[1] - b0[1]) * k, b0[2] + (b1[2] - b0[2]) * k, 46)
    end
    for i = 1, 2 do
      local k = i / 3
      screenLine(c, t0[1] + (b0[1] - t0[1]) * k, t0[2] + (b0[2] - t0[2]) * k,
        t1[1] + (b1[1] - t1[1]) * k, t1[2] + (b1[2] - t1[2]) * k, 47)
    end
    -- mesh lines on the back face
    for i = 1, 5 do
      local k = i / 6
      screenLine(c, b0[1] + (b1[1] - b0[1]) * k, b0[2] + (b1[2] - b0[2]) * k,
        w0[1] + (w1[1] - w0[1]) * k, w0[2] + (w1[2] - w0[2]) * k, 46)
    end
    for i = 1, 2 do
      local k = i / 3
      screenLine(c, b0[1] + (w0[1] - b0[1]) * k, b0[2] + (w0[2] - b0[2]) * k,
        b1[1] + (w1[1] - b1[1]) * k, b1[2] + (w1[2] - b1[2]) * k, 47)
    end
    -- outer edges
    screenLine(c, t0[1], t0[2], b0[1], b0[2], 45)
    screenLine(c, t1[1], t1[2], b1[1], b1[2], 45)
    screenLine(c, b0[1], b0[2], b1[1], b1[2], 46)
    screenLine(c, b0[1], b0[2], w0[1], w0[2], 46)
    screenLine(c, b1[1], b1[2], w1[1], w1[2], 46)
    screenLine(c, w0[1], w0[2], w1[1], w1[2], 46)
    screenLine(c, w0[1], w0[2], f0[1], f0[2], 46)
    screenLine(c, w1[1], w1[2], f1[1], f1[2], 46)
    -- frame: posts + crossbar (white, 2px) with team coloured caps
    screenThick(c, f0[1], f0[2] - 1, t0[1], t0[2], 2)
    screenThick(c, f1[1], f1[2] - 1, t1[1], t1[2], 2)
    screenThick(c, t0[1], t0[2], t1[1], t1[2], 2)
    screenLine(c, f0[1] + 1, f0[2] - 1, f0[1] + 1, f0[2] - 2, capCol)
    screenLine(c, f1[1] + 1, f1[2] - 1, f1[1] + 1, f1[2] - 2, capCol)
    -- coloured post caps (top of each post + ends of the crossbar)
    for i = 0, 2 do
      px(c, t0[1] + 2 - i, t0[2] - 1, capCol); px(c, t0[1] + 2 - i, t0[2], capCol)
      px(c, t1[1] + 2 - i, t1[2] - 1, capCol); px(c, t1[1] + 2 - i, t1[2], capCol)
    end
    px(c, t0[1], t0[2], capCol); px(c, t0[1] + 1, t0[2], capCol)
    px(c, t1[1] + 1, t1[2], capCol); px(c, t1[1] + 2, t1[2], capCol)
    -- shadow of the frame on the water just inside the mouth
    local sh0, sh1 = P(Xg - sgn * 0.4, g0, 0), P(Xg - sgn * 0.4, g1, 0)
    screenLine(c, sh0[1], sh0[2] + 1, sh1[1], sh1[2] + 1, 26)
  end
  drawGoal(0, -1, 6)      -- left goal, defended by home (red)
  drawGoal(PL, 1, 9)      -- right goal, defended by away (blue)
end

paintBackground(bg)
blit(sheet, bg, 0, 0)

-- ---------------------------------------------------------------- sprites
local defs = {}
local function def(name, canvas, x, y)
  blit(sheet, canvas, x, y)
  defs[name] = { x = x, y = y, w = canvas.w, h = canvas.h }
end

def("bg", bg, 0, 0)

local function make(rows, w, h, map)
  local c = makeCanvas(w, h)
  drawAscii(c, 0, 0, rows, w, h, map or M)
  return c
end

-- 9x9 players (compact so a full 7-a-side squad stays readable on 160x120)
-- '.' transparent, q/R/r cap, S/L/s/n face, torso and shoulders in team colour,
-- foam '~' and ripples at the waterline.
local h0 = make({
  "..qRRRr..",
  ".qRRRRRr.",
  "..SLnSSs.",
  "..sSSSss.",
  ".qRRRRRq.",
  "qRRqRRRr.",
  "rRR.RRr..",
  ".~+::~+~.",
  "~-:~~~:-~",
}, 9, 9)
local h1 = make({
  "..qRRRr..",
  ".qRRRRRr.",
  "..SLnSSs.",
  "..sSSSss.",
  "qRRRRRRRq",
  "rRRqRRRr.",
  ".rR.RRr..",
  ".~+::~+~.",
  "~-:~~~:-~",
}, 9, 9)
local h2 = make({   -- stroke: arm up
  "......YY.",
  ".....YGGg",
  "..qRRgGGg",
  ".qRRRRrRr",
  "..SLnSSs.",
  "..sSSSss.",
  ".qRRRRRq.",
  "qRRqRRRr.",
  ".~+::~+~.",
}, 9, 9)

local a0 = make({
  "..cBBBb..",
  ".cBBBBBb.",
  "..SLnSSs.",
  "..sSSSss.",
  ".cBBBBBc.",
  "cBBcBBBb.",
  "bBB.BBb..",
  ".~+::~+~.",
  "~-:~~~:-~",
}, 9, 9)
local a1 = make({
  "..cBBBb..",
  ".cBBBBBb.",
  "..SLnSSs.",
  "..sSSSss.",
  "cBBBBBBBc",
  "bBBcBBBb.",
  ".bB.BBb..",
  ".~+::~+~.",
  "~-:~~~:-~",
}, 9, 9)
local a2 = make({
  "......YY.",
  ".....YGGg",
  "..cBBgGGg",
  ".cBBBBbBb",
  "..SLnSSs.",
  "..sSSSss.",
  ".cBBBBBc.",
  "cBBcBBBb.",
  ".~+::~+~.",
}, 9, 9)

-- 9x9 goalkeepers (white cap with team trim) --------------------------------
local hk0 = make({
  "..qRRRr..",
  ".qRRRRRr.",
  "..SLnSSs.",
  "..sSSSss.",
  ".qRRRRRq.",
  "qRRqRRRq.",
  "rRR.RRr..",
  ".~+::~+~.",
  "~-:~~~:-~",
}, 9, 9)
local hk1 = make({   -- save: both arms up
  "q.......q",
  "rRq...qRr",
  ".qRRRRRq.",
  "..SLnSSs.",
  "..sSSSss.",
  ".qRRRRRq.",
  "qRRqRRRq.",
  "rRR.RRr..",
  ".~+::~+~.",
}, 9, 9)
local ak0 = make({
  "..qRRRr..",
  ".qRRRRRr.",
  "..SLnSSs.",
  "..sSSSss.",
  ".cBBBBBc.",
  "cBBcBBBc.",
  "bBB.BBb..",
  ".~+::~+~.",
  "~-:~~~:-~",
}, 9, 9)
local ak1 = make({
  "c.......c",
  "bBc...cBb",
  ".qRRRRRq.",
  "..SLnSSs.",
  "..sSSSss.",
  ".cBBBBBc.",
  "cBBcBBBc.",
  "bBB.BBb..",
  ".~+::~+~.",
}, 9, 9)

def("h0", h0, 0, 120)
def("h1", h1, 16, 120)
def("h2", h2, 32, 120)
def("a0", a0, 48, 120)
def("a1", a1, 64, 120)
def("a2", a2, 80, 120)
def("hk0", hk0, 96, 120)
def("hk1", hk1, 112, 120)
def("ak0", ak0, 128, 120)
def("ak1", ak1, 144, 120)

-- small sprites -----------------------------------------------------------------
local ball = make({
  "..YYY.",
  ".YEGYg",
  "YGGGGg",
  "YGGGgg",
  ".Gggg.",
  "..gg..",
}, 6, 6)
local marker = make({
  "....yyyyyy....",
  "..yy......yy..",
  ".y..........y.",
  "y............y",
  ".y..........y.",
  "..yy......yy..",
  "....yyyyyy....",
}, 14, 7)
local shadow = make({
  "..::::::..",
  ".::::::::.",
  ".::::::::.",
  "..::::::..",
}, 10, 4)
local ripple = make({
  "....------....",
  "..--++++++--..",
  ".-++......++-.",
  "-+~........~+-",
  ".-++......++-.",
  "..--++++++--..",
  "....------....",
}, 14, 7)
local splash = make({
  ".....~..~.....",
  "..~..~-~..~...",
  "..~-~.~~.-~...",
  ".~:+~~~--~+:..",
  "..-~~+::-~~...",
  "...::~:-::~...",
  "..~:--::~:~~..",
}, 14, 7)
local star = make({
  ".....y.....",
  ".....Y.....",
  "..y..Y..y..",
  "...YYGYY...",
  ".yyYGGGYYy.",
  "yYYGGWGGYYy",
  ".yyYGGGYYy.",
  "...YYGYY...",
  "..y..Y..y..",
  ".....Y.....",
  ".....y.....",
}, 11, 11)
local trail = make({
  "..~..",
  ".~-~.",
  "~-+~-",
  ".~-~.",
  "..~..",
}, 5, 5)
local cursor = make({
  "Y....",
  "YY...",
  "YYY..",
  "YYYY.",
  "YYY..",
  "YY...",
  "Y....",
}, 5, 7)
local arrow = make({   -- small down arrow above the ball carrier
  "YYYYYYY",
  ".YYYYY.",
  "..YYY..",
  "...Y...",
}, 7, 4)

def("ball", ball, 0, 136)
def("marker", marker, 16, 136)
def("shadow", shadow, 32, 136)
def("ripple", ripple, 48, 136)
def("splash", splash, 64, 136)
def("star", star, 80, 136)
def("trail", trail, 96, 136)
def("cursor", cursor, 112, 136)
def("arrow", arrow, 128, 136)

-- tiny 3x5 pixel font for the title on the cover
local FONT = {
  W = { "101", "101", "111", "111", "101" },
  A = { "010", "101", "111", "101", "101" },
  T = { "111", "010", "010", "010", "010" },
  E = { "111", "100", "110", "100", "111" },
  R = { "110", "101", "110", "101", "101" },
  P = { "110", "101", "110", "100", "100" },
  O = { "010", "101", "101", "101", "010" },
  L = { "100", "100", "100", "100", "111" },
  B = { "110", "101", "110", "101", "110" },
  Y = { "101", "101", "010", "010", "010" },
  S = { "111", "100", "111", "001", "111" },
  M = { "101", "111", "111", "101", "101" },
  N = { "101", "111", "111", "111", "101" },
  I = { "111", "010", "010", "010", "111" },
  C = { "111", "100", "100", "100", "111" },
  D = { "110", "101", "101", "101", "110" },
  G = { "111", "100", "101", "101", "111" },
}

local function fontText(c, text, x0, y0, col, scale)
  local cx = x0
  for i = 1, #text do
    local ch = string.sub(text, i, i)
    local g = FONT[ch]
    if g then
      for row = 1, 5 do
        for c2 = 1, 3 do
          if string.sub(g[row], c2, c2) == "1" then
            for dy = 0, scale - 1 do
              for dx = 0, scale - 1 do
                px(c, cx + (c2 - 1) * scale + dx, y0 + (row - 1) * scale + dy, col)
              end
            end
          end
        end
      end
    end
    cx = cx + (3 * scale + 2)
  end
  return cx
end

local function coverText(text, x0, y0, col, scale)
  return fontText(cover, text, x0, y0, col, scale)
end

-- logo for the title screen (104x24) --------------------------------------------
local logo = makeCanvas(104, 24)
local function outlinedText(c, text, x0, y0, col, outline, scale)
  for oy = -1, 1 do
    for ox = -1, 1 do
      if ox ~= 0 or oy ~= 0 then fontText(c, text, x0 + ox, y0 + oy, outline, scale) end
    end
  end
  fontText(c, text, x0, y0, col, scale)
end
outlinedText(logo, "WATER POLO", 13, 2, 2, 52, 2)
outlinedText(logo, "ROAD TO GOLD", 28, 16, 12, 52, 1)
-- little gold ball on each side of the title
for _, bx in ipairs({ 5, 99 }) do
  rect(logo, bx, 7, bx + 2, 9, 12)
  px(logo, bx + 1, 6, 14); px(logo, bx + 1, 10, 14)
  px(logo, bx, 7, 14); px(logo, bx + 2, 7, 14)
  px(logo, bx, 9, 13); px(logo, bx + 2, 9, 13)
end
def("logo", logo, 0, 148)

-- trophy for story / results (14x16) ------------------------------------------------
local trophy = make({
  "....yYYYYy....",
  "...yYYYYYYy...",
  ".yyYYYYYYYYyy.",
  "yYYyYYYYYYyYYy",
  "yYy.YYYYYY.yYy",
  "yYy.YYYYYY.yYy",
  ".yy.YYYYYY.yy.",
  "....YYYYYY....",
  ".....YYYY.....",
  "......YY......",
  "......YY......",
  ".....YYYY.....",
  "...gGGGGGGg...",
  "...gGGGGGGg...",
  "..gGGGGGGGGg..",
  "..gggggggggg..",
}, 14, 16)
def("trophy", trophy, 108, 148)

-- ---------------------------------------------------------------- save outputs
local sprSheet, imgSheet = newIndexedSprite(SHEET_W, SHEET_H)
for y = 0, SHEET_H - 1 do
  for x = 0, SHEET_W - 1 do imgSheet:drawPixel(x, y, sheet.img:getPixel(x, y)) end
end
sprSheet:saveAs(OUT_ART .. "waterpolo_sprites.aseprite")
sprSheet:saveCopyAs(OUT_ART .. "waterpolo_sprites.png")

local sprAsset, imgAsset = newIndexedSprite(SHEET_W, SHEET_H)
for y = 0, SHEET_H - 1 do
  for x = 0, SHEET_W - 1 do imgAsset:drawPixel(x, y, sheet.img:getPixel(x, y)) end
end
sprAsset:saveCopyAs(OUT_ASSETS .. "sprites.png")

-- palette.json
do
  local f = assert(io.open(OUT_ASSETS .. "palette.json", "w"))
  f:write("[\n")
  for i = 0, PAL_N - 1 do
    f:write(string.format('  "%s"%s\n', PAL[i], (i < PAL_N - 1) and "," or ""))
  end
  f:write("]\n")
  f:close()
end

-- sprites.json
do
  local names = {}
  for n in pairs(defs) do names[#names + 1] = n end
  table.sort(names)
  local f = assert(io.open(OUT_ASSETS .. "sprites.json", "w"))
  f:write("{\n  \"sheet\": \"assets/sprites.png\",\n  \"transparent_index\": 0,\n  \"sprites\": {\n")
  for i, n in ipairs(names) do
    local d = defs[n]
    f:write(string.format('    "%s": { "x": %d, "y": %d, "w": %d, "h": %d }%s\n',
      n, d.x, d.y, d.w, d.h, (i < #names) and "," or ""))
  end
  f:write("  }\n}\n")
  f:close()
end

-- ---------------------------------------------------------------- cover (64x80)
CW, CH = 64, 80
cover = makeCanvas(CW, CH) -- global: coverText above closes over it

-- title with a 1px dark outline
local function coverTitle(text, x0, y0, col, outlineCol)
  for oy = -1, 1 do
    for ox = -1, 1 do
      if ox ~= 0 or oy ~= 0 then coverText(text, x0 + ox, y0 + oy, outlineCol, 2) end
    end
  end
  coverText(text, x0, y0, col, 2)
end

-- cover background: navy + concentric stadium rings around a diamond pool
local C_CX, C_CY = 32, 55
for y = 0, CH - 1 do
  for x = 0, CW - 1 do
    local col = 52
    if y < 40 then
      -- upper stands behind the title
      local band = math.floor((y - 28) / 3)
      if y >= 28 then
        col = (band % 2 == 0) and 38 or 37
        local h = hash(x + band * 13, y, 5)
        if y > 30 and h % 10 < 4 then col = CROWD[(math.floor((h % 1000) / 10) % #CROWD) + 1] end
        if ((y - 28) % 3) == 0 then col = 37 end
      end
      px(cover, x, y, col)
    else
      local m = math.abs(x - C_CX) / 30.5 + math.abs(y - C_CY) / 15.5
      if m <= 1.0 then
        col = 33
        if ((x + y) % 4 == 0) then col = 32 end
        if m > 0.90 then col = 35 end
      elseif m <= 1.22 then
        local blk = math.floor((x + 100) / 6) % 3
        col = (blk == 0) and 6 or ((blk == 1) and 10 or 2)
        if m > 1.14 then col = 4 end
      else
        local tier = math.floor((m - 1.22) / 0.28)
        if (m - 1.22) - tier * 0.28 < 0.10 then
          col = 37
        else
          col = (tier % 2 == 0) and 38 or 39
          if tier >= 3 then col = 37 end
          local h = hash(x, y + tier * 17, 9 + tier)
          if h % 10 < 4 then col = CROWD[(math.floor((h % 1000) / 10) % #CROWD) + 1] end
        end
      end
      px(cover, x, y, col)
    end
  end
end

-- pool diamond (water) on the deck
local ptT, ptR, ptB, ptL = { 32, 42 }, { 58, 55 }, { 32, 68 }, { 6, 55 }
polyFill(cover, { ptT, ptR, ptB, ptL }, 21)
-- lane stripes along the length (lines parallel to the short edges)
for k = 1, 4 do
  local f = k / 5
  local ax = ptL[1] + (ptT[1] - ptL[1]) * f
  local ay = ptL[2] + (ptT[2] - ptL[2]) * f
  local bx = ptB[1] + (ptR[1] - ptB[1]) * f
  local by = ptB[2] + (ptR[2] - ptB[2]) * f
  if k % 2 == 1 then screenLine(cover, ax + 1, ay, bx + 1, by, 20) end
end
-- inside waterline shadow on the near edges
screenLine(cover, ptL[1] + 1, ptL[2] + 1, ptB[1] - 1, ptB[2] - 1, 27)
screenLine(cover, ptB[1] - 1, ptB[2] - 1, ptR[1], ptR[2], 27)
-- half line and centre mark
screenLine(cover, 45, 48, 19, 62, 30)
local function mid(a, b) return (a[1] + b[1]) / 2, (a[2] + b[2]) / 2 end
-- 2m / 5m lines parallel to the short edges
for _, k in ipairs({ 0.10, 0.24 }) do
  screenLine(cover, ptT[1] + (ptL[1] - ptT[1]) * k + 3, ptT[2] + (ptL[2] - ptT[2]) * k - 1.5,
    ptR[1] + (ptB[1] - ptR[1]) * k - 3, ptR[2] + (ptB[2] - ptR[2]) * k + 0.5, 14)
  screenLine(cover, ptT[1] + (ptR[1] - ptT[1]) * k, ptT[2] + (ptR[2] - ptT[2]) * k + 1,
    ptL[1] + (ptB[1] - ptL[1]) * k, ptL[2] + (ptB[2] - ptL[2]) * k + 1, 14)
end
-- pool edge highlight on the far edges
screenLine(cover, ptL[1], ptL[2], ptT[1], ptT[2], 36)
screenLine(cover, ptT[1], ptT[2], ptR[1], ptR[2], 36)
-- goals: little white frames on the short edges
local function miniGoal(gx, gy, dir)
  screenLine(cover, gx - 4, gy - 1, gx - 4, gy - 5, 2)
  screenLine(cover, gx + 4, gy + 2, gx + 4, gy - 2, 2)
  screenLine(cover, gx - 4, gy - 5, gx + 4, gy - 2, 2)
  for i = 0, 3 do
    screenLine(cover, gx - 4, gy - 5 + i, gx + 4, gy - 2 + i, 47)
  end
  px(cover, gx - 4, gy - 5, (dir < 0) and 6 or 9)
  px(cover, gx + 4, gy - 2, (dir < 0) and 6 or 9)
end
miniGoal(17, 49, -1)
miniGoal(47, 61, 1)

-- water sparkles
for _, g in ipairs({ { 12, 54 }, { 22, 47 }, { 40, 50 }, { 50, 60 }, { 28, 64 }, { 36, 44 } }) do
  px(cover, g[1], g[2], 25); px(cover, g[1] + 1, g[2], 24); px(cover, g[1], g[2] + 1, 24)
end

-- two players facing off with the ball between them
local P1 = {
  "....qRRr....", "....RRRRr...", "....RRRRRr..", "....SLnSSs..", "....sSSSss..",
  "...qRRRRRq..", "..qRRqRRRq..", ".rRRR.RRRr..", "..rr..Rrr...", "..~+::~+~...",
}
local P2 = {
  "....cBBb....", "....BBBBb...", "....BBBBBb..", "....SLnSSs..", "....sSSSss..",
  "...cBBBBBc..", "..cBBcBBBc..", ".bBBB.BBBb..", "..bb..Bbb...", "..~+::~+~...",
}
drawAscii(cover, 20, 44, P1, 12, 10, M)
drawAscii(cover, 33, 49, P2, 12, 10, M)

-- bubble / splash arc from the ball to the right goal
for i = 0, 14 do
  local a = i / 14
  local x = 32 + math.cos(math.pi * (0.15 + 0.7 * a)) * 9
  local y = 43 - math.sin(math.pi * a) * 8
  px(cover, x, y, (i % 3 == 0) and 2 or 25)
end
-- big ball at the centre
local ballRows = { "..YYYY..", ".YYEGYg.", "YYGGGGgg", "YGGGGGgg", "YGGGGGgg", ".GGGGgg.", "..gggg.." }
for j, row in ipairs(ballRows) do
  for i = 1, #row do
    local col = M[string.sub(row, i, i)]
    if col then px(cover, 29 + i - 1, 52 + j - 1, col) end
  end
end
-- droplet splashes around the players
for _, d in ipairs({ { 18, 52 }, { 16, 50 }, { 23, 55 }, { 44, 49 }, { 45, 57 }, { 41, 59 }, { 48, 62 } }) do
  px(cover, d[1], d[2], 25); px(cover, d[1], d[2] - 1, 24)
end

-- title on top
coverTitle("WATER", 12, 5, 2, 52)
coverTitle("POLO", 16, 17, 12, 52)
-- thin gold divider
px(cover, 20, 29, 12); rect(cover, 21, 29, 42, 29, 12); px(cover, 43, 29, 12)

-- frame + bottom bar
frame(cover, 0, 0, CW - 1, CH - 1, 40)
frame(cover, 1, 1, CW - 2, CH - 2, 37)
rect(cover, 2, 71, CW - 3, CH - 3, 4)
rect(cover, 2, 71, CW - 3, 71, 12)
coverText("MORON", 8, 73, 3, 1)
coverText("BYTES", 36, 73, 3, 1)
for x = 28, 33 do px(cover, x, 75, 12) end

local sprCover, imgCover = newIndexedSprite(CW, CH)
for y = 0, CH - 1 do
  for x = 0, CW - 1 do imgCover:drawPixel(x, y, cover.img:getPixel(x, y)) end
end
sprCover:saveAs(OUT_ART .. "waterpolo_cover.aseprite")
sprCover:saveCopyAs(OUT_ART .. "waterpolo_cover.png")
sprCover:saveCopyAs(OUT_ASSETS .. "cover.png")

print("waterpolo art: sprites " .. SHEET_W .. "x" .. SHEET_H .. ", cover " .. CW .. "x" .. CH)
