# Brick Buster — Bravo Virtual Console demo
# Lewo/prawo: paletka. A lub Start: wypusc pilke / restart.
# Zbij wszystkie 32 cegly, nie zgub pilki (3 zycia).
let px = 68
let bx = 80
let by = 100
let vx = 40
let vy = -45
let serve = 1
let score = 0
let lives = 3
let best = 0
let over = 0
let cleared = 0
let bricks = [1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1]
let ui_pl = 0

# Bilingual text: the launcher's language choice decides what the game shows.
function T(en, pl) {
    if ui_pl == 1 { return pl }
    return en
}

function reset() {
    px = 68
    bx = 80
    by = 100
    vx = 40
    vy = -45
    serve = 1
    score = 0
    lives = 3
    over = 0
    cleared = 0
    let r = 0
    while r < 4 {
        let c = 0
        while c < 8 {
            bricks[r * 8 + c] = 1
            c += 1
        }
        r += 1
    }
}

function init() {
    if language() == "pl" { ui_pl = 1 }
    best = save_get("brick_best", 0)
    random_seed(23)
    reset()
}

function update(dt) {
    if over > 0 {
        if button_pressed("a") or button_pressed("start") { reset() }
        return
    }
    if button("left") { px -= 100 * dt }
    if button("right") { px += 100 * dt }
    if px < 2 { px = 2 }
    if px > 134 { px = 134 }

    if serve == 1 {
        bx = px + 10
        by = 101
        if button_pressed("a") or button_pressed("start") {
            serve = 0
            vx = random(30, 55)
            if random(0, 1) > 0.5 { vx = -vx }
            vy = -55
        }
        return
    }

    bx += vx * dt
    by += vy * dt
    if bx < 3 {
        bx = 3
        vx = -vx
    }
    if bx > 156 {
        bx = 156
        vx = -vx
    }
    if by < 15 {
        by = 15
        vy = -vy
    }

    # odbicie od paletki
    if by > 102 and by < 111 and vy > 0 {
        if bx > px - 2 and bx < px + 26 {
            by = 102
            vy = -vy
            vx += (bx - (px + 10)) * 2.0
            if vx > 80 { vx = 80 }
            if vx < -80 { vx = -80 }
        }
    }

    # kolizja z ceglami
    let r = 0
    let hit = 0
    while r < 4 and hit == 0 {
        let c = 0
        while c < 8 and hit == 0 {
            let i = r * 8 + c
            if bricks[i] == 1 {
                let bxp = 6 + c * 18
                let byp = 16 + r * 8
                if bx > bxp - 3 and bx < bxp + 19 and by > byp - 3 and by < byp + 9 {
                    bricks[i] = 0
                    cleared += 1
                    score += 10
                    vy = -vy
                    hit = 1
                }
            }
            c += 1
        }
        r += 1
    }

    if cleared >= 32 {
        over = 2
        if score > best {
            best = score
            save_set("brick_best", best)
        }
    }

    # pilka spadla
    if by > 118 {
        lives -= 1
        if lives <= 0 {
            lives = 0
            over = 1
            if score > best {
                best = score
                save_set("brick_best", best)
            }
        } else {
            serve = 1
            vx = 40
            vy = -45
        }
    }
}

function draw() {
    clear(0)
    # cegly
    let r = 0
    while r < 4 {
        let c = 0
        while c < 8 {
            let i = r * 8 + c
            if bricks[i] == 1 {
                let col = 8
                if r == 1 { col = 3 }
                if r == 2 { col = 5 }
                if r == 3 { col = 4 }
                let x = 6 + c * 18
                let y = 16 + r * 8
                rect(x, y, 17, 6, col)
                pixel(x + 1, y + 1, 1)
            }
            c += 1
        }
        r += 1
    }

    # paletka i pilka
    rect(px, 108, 24, 4, 2)
    rect(px + 2, 107, 20, 1, 6)
    rect(bx, by, 3, 3, 1)

    # HUD
    text(4, 3, T("SCORE", "PUNKTY"), 12)
    text(36, 3, score, 2)
    text(110, 3, T("LIVES", "ZYCIE"), 12)
    let l = 0
    while l < lives {
        rect(140 + l * 6, 3, 4, 4, 3)
        l += 1
    }
    text(4, 112, T("BEST", "REKORD"), 12)
    text(36, 112, best, 10)

    if serve == 1 and over == 0 {
        text(48, 88, T("A = START", "A = START"), 12)
    }
    if over == 1 {
        rect(22, 42, 116, 38, 0)
        outline(22, 42, 116, 38, 8)
        text(62, 48, T("GAME OVER", "KONIEC GRY"), 1)
        text(52, 60, T("A = PLAY AGAIN", "A = JESZCZE RAZ"), 2)
    }
    if over == 2 {
        rect(22, 42, 116, 38, 0)
        outline(22, 42, 116, 38, 2)
        text(64, 48, T("YOU WIN!", "WYGRALES!"), 2)
        text(52, 62, T("A = PLAY AGAIN", "A = JESZCZE RAZ"), 12)
    }
}
