# Star Dodger — Bravo Virtual Console demo
# Strzalki / lewo-prawo: ruch statku. A lub Start: start po koncu gry.
# Statek strzela sam. Zestrzel wrogow, zanim dolecą do dolu.
let px = 74
let score = 0
let lives = 3
let best = 0
let over = 0
let spawn = 0.6
let fire = 0
let ex = [0, 0, 0, 0, 0, 0]
let ey = [0, 0, 0, 0, 0, 0]
let alive = [0, 0, 0, 0, 0, 0]
let bx = [0, 0, 0]
let by = [0, 0, 0]
let bact = [0, 0, 0]
let starx = [8, 28, 47, 61, 16, 38, 55, 4, 22, 44, 58, 12, 33, 51, 6, 40]
let stary = [20, 18, 26, 14, 34, 36, 40, 52, 62, 48, 58, 74, 68, 30, 88, 22]
let ui_pl = 0

function T(en, pl) {
    if ui_pl == 1 { return pl }
    return en
}

function reset() {
    px = 74
    score = 0
    lives = 3
    over = 0
    spawn = 0.6
    fire = 0
    let i = 0
    while i < 6 { alive[i] = 0
        i += 1 }
    i = 0
    while i < 3 { bact[i] = 0
        i += 1 }
}

function init() {
    if language() == "pl" { ui_pl = 1 }
    best = save_get("star_best", 0)
    random_seed(11)
    reset()
}

function update(dt) {
    if over == 1 {
        if button_pressed("a") or button_pressed("start") { reset() }
        return
    }
    if button("left") { px -= 95 * dt }
    if button("right") { px += 95 * dt }
    if px < 3 { px = 3 }
    if px > 145 { px = 145 }

    fire -= dt
    if fire <= 0 {
        fire = 0.24
        let b = 0
        while b < 3 {
            if bact[b] == 0 {
                bact[b] = 1
                bx[b] = px + 5
                by[b] = 96
                b = 3
            } else { b += 1 }
        }
    }

    let i = 0
    while i < 3 {
        if bact[i] == 1 {
            by[i] -= 170 * dt
            if by[i] < 4 { bact[i] = 0 }
        }
        i += 1
    }

    spawn -= dt
    if spawn <= 0 {
        spawn = 1.15 - score * 0.03
        if spawn < 0.35 { spawn = 0.35 }
        let e = 0
        while e < 6 {
            if alive[e] == 0 {
                alive[e] = 1
                ex[e] = random(4, 146)
                ey[e] = -8
                e = 6
            } else { e += 1 }
        }
    }

    i = 0
    while i < 6 {
        if alive[i] == 1 {
            ey[i] += (22 + score * 0.9) * dt
            if ey[i] > 124 {
                alive[i] = 0
                lives -= 1
                if lives <= 0 {
                    lives = 0
                    over = 1
                    if score > best {
                        best = score
                        save_set("star_best", best)
                    }
                }
            }
        }
        i += 1
    }

    i = 0
    while i < 3 {
        if bact[i] == 1 {
            let e = 0
            while e < 6 {
                if alive[e] == 1 {
                    let dx = bx[i] - (ex[e] + 5)
                    let dy = by[i] - (ey[e] + 3)
                    if dx < 0 { dx = -dx }
                    if dy < 0 { dy = -dy }
                    if dx < 8 and dy < 7 {
                        bact[i] = 0
                        alive[e] = 0
                        score += 10
                        e = 6
                    } else { e += 1 }
                } else { e += 1 }
            }
        }
        i += 1
    }
}

function draw() {
    clear(13)
    rect(0, 0, 160, 14, 0)
    let i = 0
    while i < 16 {
        pixel(starx[i], stary[i], 12)
        if stary[i] > 60 { pixel(starx[i], stary[i] - 50, 1) }
        i += 1
    }
    # planeta
    rect(118, 20, 28, 28, 7)
    rect(122, 24, 10, 6, 12)
    rect(126, 36, 14, 4, 7)
    # wrogowie
    i = 0
    while i < 6 {
        if alive[i] == 1 {
            rect(ex[i], ey[i], 11, 7, 3)
            pixel(ex[i] + 2, ey[i] + 2, 1)
            pixel(ex[i] + 8, ey[i] + 2, 1)
            rect(ex[i] + 3, ey[i] + 7, 5, 1, 8)
        }
        i += 1
    }
    # pociski
    i = 0
    while i < 3 {
        if bact[i] == 1 { rect(bx[i], by[i], 2, 4, 1) }
        i += 1
    }
    # statek
    rect(px, 100, 12, 6, 2)
    rect(px + 4, 96, 5, 4, 2)
    pixel(px + 4, 106, 5)
    pixel(px + 7, 106, 5)

    # HUD
    text(4, 3, T("SCORE", "PUNKTY"), 1)
    text(34, 3, score, 2)
    text(104, 3, T("LIVES", "ZYCIE"), 1)
    let l = 0
    while l < lives {
        rect(132 + l * 7, 3, 4, 5, 3)
        l += 1
    }
    text(4, 108, T("BEST", "REKORD"), 12)
    text(36, 108, best, 10)

    if over == 1 {
        rect(22, 38, 116, 44, 0)
        outline(22, 38, 116, 44, 3)
        text(62, 44, T("GAME OVER", "KONIEC GRY"), 1)
        text(52, 54, T("A = PLAY AGAIN", "A = JESZCZE RAZ"), 2)
        text(58, 66, T("SCORE", "WYNIK"), 12)
        text(94, 66, score, 1)
    }
}
