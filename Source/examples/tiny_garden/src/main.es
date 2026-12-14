# Tiny Garden v2 — duzy swiat 320x240, kamera jedzie za graczem.
# Sterowanie: strzalki/WASD ruch, Z/A = podlanie, X/B = reset, Enter=start pauzy
let W = 320
let H = 240
let px = 40
let py = 40
let camx = 0
let camy = 0
let water = 0
let score = 0
let best = 0
let paused = 0
# positions of 12 flowers in the world (x,y), indexed pairs in arrays
let fx = [24, 80, 150, 210, 290, 40, 120, 180, 250, 300, 60, 200]
let fy = [30, 90, 40, 120, 60, 180, 200, 90, 170, 210, 120, 150]
let wet = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]
let ui_pl = 0

function T(en, pl) {
    if ui_pl == 1 { return pl }
    return en
}

function init() {
    if language() == "pl" { ui_pl = 1 }
    best = save_get("best_flowers", 0)
    random_seed(7)
}

function update(dt) {
    if button_pressed("start") {
        if paused == 1 { paused = 0 } else { paused = 1 }
    }
    if paused == 1 { return }

    if button("left") { px -= 80 * dt }
    if button("right") { px += 80 * dt }
    if button("up") { py -= 80 * dt }
    if button("down") { py += 80 * dt }
    if px < 6 { px = 6 }
    if px > W - 14 { px = W - 14 }
    if py < 6 { py = 6 }
    if py > H - 14 { py = H - 14 }

    camx = px - 80
    camy = py - 60
    if camx < 0 { camx = 0 }
    if camy < 0 { camy = 0 }
    if camx > W - 160 { camx = W - 160 }
    if camy > H - 120 { camy = H - 120 }

    if button_pressed("a") {
        water += 1
        if water > 3 { water = 0 }
        play("assets/audio/water")
        # podlej najblizszy kwiat w promieniu 20 px
        let i = 0
        while i < 12 {
            if wet[i] == 0 {
                let dx = fx[i] - px
                let dy = fy[i] - py
                if dx * dx + dy * dy < 400 {
                    wet[i] = 1
                    score += 1
                    play("assets/audio/bloom")
                    if score > best {
                        best = score
                        save_set("best_flowers", best)
                    }
                }
            }
            i += 1
        }
    }
    if button_pressed("b") {
        score = 0
        water = 0
        let j = 0
        while j < 12 { wet[j] = 0
            j += 1 }
    }
}

function draw() {
    clear(4)
    camera(camx, camy)
    map_draw("garden", 0, 0)
    let i = 0
    while i < 12 {
        if wet[i] == 1 {
            sprite("flower", fx[i], fy[i])
            rect(fx[i] + 2, fy[i] - 4, 4, 2, 10)
        } else {
            sprite("grass", fx[i], fy[i])
            pixel(fx[i] + 4, fy[i] + 3, 8)
        }
        i += 1
    }
    sprite("gardener", px, py)
    # ogrodzenie na granicy swiata
    outline(0, 0, W, H, 12)
    camera(0, 0)
    # HUD (bez kamery)
    rect(0, 0, 160, 18, 0)
    text(4, 2, T("FLOWERS:", "KWIATY:"), 1)
    rect(38, 6, score * 3, 4, 3)
    text(112, 2, T("BEST", "REKORD"), 12)
    rect(4, 112, water * 6, 3, 9)
    if paused == 1 {
        rect(40, 50, 80, 20, 0)
        text(68, 58, T("PAUSED", "PAUZA"), 1)
    }
}
