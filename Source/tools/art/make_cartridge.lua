-- Draws the pixel-art Bravo cartridge used in the website download section.
-- Run from the repository root with Aseprite:
--   aseprite -b --script Source/tools/art/make_cartridge.lua
-- (Aseprite resolves relative outputs against the current folder.)
local W, H = 96, 96
local spr = Sprite(W, H, ColorMode.RGB)
spr:newLayer()
spr:newCel(spr.layers[1], 1, Image(W, H, ColorMode.RGB), Point(0, 0))
local img = spr.cels[1].image

local function rgb(r, g, b) return Color(r, g, b, 255) end
local CREAM = rgb(241, 235, 221)
local LIGHT = rgb(255, 250, 240)
local SHADE = rgb(154, 163, 178)
local DARK  = rgb(16, 19, 25)
local PINK  = rgb(255, 92, 141)
local LIME  = rgb(183, 243, 76)
local CYAN  = rgb(84, 216, 255)
local LINE  = rgb(46, 53, 66)

local function rect(x0, y0, x1, y1, c)
  for y = y0, y1 do
    for x = x0, x1 do
      img:drawPixel(x, y, c)
    end
  end
end

local function frame(x0, y0, x1, y1, c)
  for x = x0, x1 do
    img:drawPixel(x, y0, c)
    img:drawPixel(x, y1, c)
  end
  for y = y0, y1 do
    img:drawPixel(x0, y, c)
    img:drawPixel(x1, y, c)
  end
end

-- Shell silhouette (stepped corners), dark rim then cream face.
local function shell(inset, c)
  rect(26 + inset, 8 + inset, 69 - inset, 87 - inset, c)
  rect(23 + inset, 11 + inset, 72 - inset, 84 - inset, c)
  rect(20 + inset, 14 + inset, 75 - inset, 82 - inset, c)
end
shell(0, LINE)
shell(1, CREAM)

-- Top-left highlight and bottom-right shade.
rect(24, 13, 24, 24, LIGHT)
rect(25, 12, 32, 12, LIGHT)
rect(73, 20, 74, 78, SHADE)
rect(24, 83, 72, 83, SHADE)

-- Grip ribs on the top of the shell.
for x = 29, 40, 4 do
  rect(x, 13, x + 1, 18, LINE)
  rect(x + 52 - 0, 13, x + 53 - 0, 18, LINE)
end

-- Label: pink frame, dark face, lime play triangle, cyan/pink bars.
frame(26, 22, 69, 59, PINK)
rect(27, 23, 68, 58, DARK)
for i = 0, 10 do
  rect(37 + i, 41 - (10 - i), 37 + i, 41 + (10 - i), LIME)
end
rect(56, 30, 65, 33, CYAN)
rect(56, 37, 62, 39, PINK)
rect(56, 43, 65, 46, CYAN)
rect(56, 50, 60, 52, SHADE)
rect(31, 53, 65, 54, LINE)

-- Connector slot with pins.
rect(28, 68, 67, 80, DARK)
frame(28, 68, 67, 80, LINE)
for x = 31, 62, 5 do
  rect(x, 71, x, 76, SHADE)
  rect(x + 2, 71, x + 2, 76, SHADE)
end

local ase = "Source/tools/art/bravo_cartridge.aseprite"
local png = "website/assets/cartridge.png"
spr:saveCopyAs(ase)
spr:saveCopyAs(png)
print("cartridge: " .. ase .. " + " .. png)
