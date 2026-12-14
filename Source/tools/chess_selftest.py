#!/usr/bin/env python3
"""Builds throwaway chess test packages from the real game source.

Modes:
  perft          move-generation counts (1..3 plies) -> 20 / 400 / 8902
  bot [level]    N bot moves from the start position + node counts
  visual [pl]    a mid-game position rendered with drawGame()
  mate [level]   a forced mate-in-one position for the bot to find
"""
import os
import pathlib
import shutil
import subprocess
import sys
import time

import chess

ROOT = pathlib.Path(__file__).resolve().parent.parent
GAME = ROOT / "examples" / "simple_chess"
TMP = pathlib.Path(r"C:\Users\rafal\AppData\Local\Temp") / "chess_selftest"

PERFT = """
function perft(d, depth) {
    if depth == 0 { return 1 }
    let n = genMoves(d * 256)
    let total = 0
    let i = 0
    while i < n {
        makeMove(ml_from[d * 256 + i], ml_to[d * 256 + i], ml_flag[d * 256 + i])
        if inCheck(0 - side) == 0 {
            total += perft(d + 1, depth - 1)
        }
        unmakeMove()
        i += 1
    }
    return total
}
"""

BOOT = """
function init() {
    if language() == "pl" { ui_pl = 1 }
    wins = 0
    losses = 0
    draws = 0
    level = 2
    random_seed(5)
    setStart()
"""

SELF_INIT = BOOT + """
    level = LEVELVALUE
    mode = 2
    let g = 0
    while g < PLIESVALUE and result == 0 {
        snodes = 0
        rootStart()
        rootStep(999)
        chooseRoot()
        afterMove()
        log(hfrom[hcount - 1] * 100 + hto[hcount - 1])
        g += 1
    }
    log(hcount)
    log(result)
    log(reason)
}
function draw() { clear(0); text(2, 2, "SELF", 1) }
"""

TACTIC = BOOT + """
    level = LEVELVALUE
    mode = 1
    let i = 0
    while i < 64 { b[i] = 0; i += 1 }
BOARDVALUE
    side = SIDEV
    cwk = 0
    cwq = 0
    cbk = 0
    cbq = 0
    ep = -1
    halfm = 0
    wking = WK
    bking = BK
    hcount = 0
    rootStart()
    rootStep(999)
    let pick = rt_pick
    if pick < 0 { pick = 0 }
    log(rt_f[pick] * 100 + rt_t[pick])
    log(rt_best)
    log(snodes)
}
function draw() { clear(0); text(2, 2, "TAC", 1) }
"""

PERFT_INIT = BOOT + """
    log(perft(0, 1))
    log(perft(0, 2))
    log(perft(0, 3))
}
function draw() { clear(0); text(2, 2, "PERFT", 1) }
"""

BOT_INIT = BOOT + """
    level = LEVELVALUE
    let k = 0
    while k < MOVESVALUE {
        if result == 0 {
            snodes = 0
            rootStart()
            rootStep(999)
            log(snodes)
            chooseRoot()
            log(hfrom[hcount - 1] * 100 + hto[hcount - 1])
        }
        k += 1
    }
    log(hcount)
    log(result)
}
function draw() { clear(0); text(2, 2, "BOT", 1) }
"""

MATE_INIT = BOOT + """
    level = LEVELVALUE
    mode = 1
    # Black king h8, white king f6, white queen g1. Qg7 is mate: the queen is
    # defended by the king and covers g8/h7.
    let i = 0
    while i < 64 { b[i] = 0; i += 1 }
    b[63] = -6
    b[45] = 6
    b[6] = 5
    side = 1
    wking = 45
    bking = 63
    hcount = 0
    rootStart()
    rootStep(999)
    let pick = rt_pick
    if pick < 0 { pick = 0 }
    log(rt_f[pick] * 100 + rt_t[pick])
    let fl = rt_fl[pick]
    if fl >= 5 { fl = 5 }
    playMove(rt_f[pick], rt_t[pick], fl)
    log(result)
    log(reason)
}
function draw() { clear(0); text(2, 2, "MATE", 1) }
"""

VISUAL = BOOT + """
    mode = 0
    level = 1
    playMove(12, 28, 1)
    playMove(52, 36, 1)
    playMove(6, 26, 0)
    playMove(57, 42, 0)
    playMove(5, 26, 0)
    playMove(60, 52, 0)
    playMove(4, 6, 3)
    playMove(62, 45, 0)
    playMove(11, 27, 0)
    playMove(59, 31, 0)
    sel = 27
    vm_n = 0
    genSelMoves()
    screen = 1
    paused = 0
    sp = 0
}
function draw() {
    clear(0)
    drawGame()
}
"""


def build(name, extra):
    d = TMP / name
    if d.exists():
        shutil.rmtree(d)
    d.mkdir(parents=True)
    shutil.copytree(GAME / "assets", d / "assets")
    shutil.copy(GAME / "manifest.json", d / "manifest.json")
    src = (GAME / "src" / "main.es").read_text(encoding="utf-8")
    (d / "src").mkdir()
    (d / "src" / "main.es").write_text(src + "\n" + extra, encoding="utf-8")
    brv = TMP / (name + ".brv")
    subprocess.run([sys.executable, str(ROOT / "tools" / "pack_brv.py"), str(d), str(brv)],
                   check=True, stdout=subprocess.DEVNULL)
    return brv


def run(brv, steps, lang=None, tag="", limit="500000000"):
    ppm = TMP / (brv.stem + tag + ".ppm")
    env = dict(os.environ)
    env["BRAVO_INSTR_LIMIT"] = limit
    if lang:
        env["BRAVO_LANG"] = lang
    for attempt in range(3):
        t0 = time.time()
        p = subprocess.run([str(ROOT / "build" / "src" / "bravo_app" / "bravo.exe"),
                            "--shot", str(ppm), str(brv), "--steps", str(steps)],
                           capture_output=True, text=True, env=env)
        dt = time.time() - t0
        if "archiwum" not in p.stderr:
            break
        time.sleep(0.4)
    return {"code": p.returncode, "out": p.stdout.strip(), "err": p.stderr.strip(),
            "sec": round(dt, 2), "ppm": ppm}


def board_lines(fen):
    """EasyScript assignments for a FEN board (a1 = index 0)."""
    board = fen.split()[0]
    out = []
    for row, text in enumerate(board.split("/")):
        rank = 7 - row
        file = 0
        for ch in text:
            if ch.isdigit():
                file += int(ch)
                continue
            piece = {"P": 1, "N": 2, "B": 3, "R": 4, "Q": 5, "K": 6}.get(ch.upper(), 0)
            if ch.islower():
                piece = -piece
            out.append("    b[%d] = %d" % (rank * 8 + file, piece))
            file += 1
    return "\n".join(out)


def tactic_body(fen, level):
    b = chess.Board(fen)
    return (TACTIC.replace("BOARDVALUE", board_lines(fen))
            .replace("LEVELVALUE", str(level))
            .replace("SIDEV", "1" if b.turn else "-1")
            .replace("WK", str(b.king(chess.WHITE)))
            .replace("BK", str(b.king(chess.BLACK))).replace("__main__", "__main__"))


def decode(mv):
    return "%s%s" % (chess.square_name(mv // 100), chess.square_name(mv % 100))


if __name__ == "__main__":
    what = sys.argv[1] if len(sys.argv) > 1 else "perft"
    if what == "perft":
        print(run(build("perft", PERFT + PERFT_INIT), 1))
    elif what == "bot":
        lvl = int(sys.argv[2]) if len(sys.argv) > 2 else 2
        moves = int(sys.argv[3]) if len(sys.argv) > 3 else 6
        code = BOT_INIT.replace("LEVELVALUE", str(lvl)).replace("MOVESVALUE", str(moves))
        print(run(build("bot", code), 1))
    elif what == "mate":
        lvl = int(sys.argv[2]) if len(sys.argv) > 2 else 2
        code = MATE_INIT.replace("LEVELVALUE", str(lvl))
        print(run(build("mate", code), 1))
    elif what == "tactic":
        lvl = int(sys.argv[2]) if len(sys.argv) > 2 else 2
        cases = [
            ("back-rank mate", "6k1/5ppp/8/8/8/8/5PPP/R5K1 w - - 0 1", "a1a8", "#"),
            ("mate with rook", "7k/6pp/8/8/8/8/6PP/R6K w - - 0 1", "a1a8", "#"),
            ("take free queen", "rnb1kbnr/pppp1ppp/8/4p3/4P2q/5N2/PPPP1PPP/RNBQKB1R w KQkq - 0 1",
             "f3h4", "Nxh4"),
            ("take free rook", "4k3/8/8/3r4/8/8/6BK/8 w - - 0 1", "g2d5", "Bxd5"),
            ("promote", "8/P6k/8/8/8/8/7K/8 w - - 0 1", "a7a8", "a8=Q (any win ok)"),
            ("queen mate", "6k1/5ppp/8/8/8/8/5PPP/3Q2K1 w - - 0 1", "d1d8", "#"),
        ]
        for i, (name, fen, best, note) in enumerate(cases):
            code = tactic_body(fen, lvl)
            r = run(build("tac%d" % i, code), 1)
            out = r["out"].split("\n")
            mv = decode(int(out[0])) if r["code"] == 0 and out and out[0].isdigit() else "?"
            score = out[1] if len(out) > 1 else "?"
            nodes = out[2] if len(out) > 2 else "?"
            b = chess.Board(fen)
            legal = False
            try:
                legal = chess.Move.from_uci(mv) in b.legal_moves
            except ValueError:
                pass
            print("%-20s bot %-6s score %-8s nodes %-6s %s  (want %s %s)"
                  % (name, mv, score, nodes, "LEGAL" if legal else "ILLEGAL", best, note))
    elif what == "selfplay":
        lvl = int(sys.argv[2]) if len(sys.argv) > 2 else 2
        plies = int(sys.argv[3]) if len(sys.argv) > 3 else 40
        code = SELF_INIT.replace("LEVELVALUE", str(lvl)).replace("PLIESVALUE", str(plies))
        r = run(build("self", code), 1, limit="4000000000")
        print(r["code"], r["err"])
        nums = []
        for line in r["out"].split("\n"):
            line = line.strip()
            if not line.lstrip("-").isdigit():
                break
            nums.append(int(line))
        # The harness logs one move per ply, then hcount/result/reason.
        moves = nums[:plies]
        b = chess.Board()
        bad = 0
        for i, mv in enumerate(moves):
            frm, to = chess.square_name(mv // 100), chess.square_name(mv % 100)
            move = None
            for cand in b.legal_moves:
                if cand.from_square == mv // 100 and cand.to_square == mv % 100:
                    move = cand
                    break
            if move is None:
                print("ILLEGAL at ply", i + 1, frm + to, b.fen())
                bad += 1
                break
            b.push(move)
        print("plies", b.ply(), "legal", bad == 0, "hcount/result/reason", nums[plies:plies + 3], "fen", b.fen())
        print("material", sum(len(b.pieces(p, chess.WHITE)) * v for p, v in
                              [(1, 1), (2, 3), (3, 3), (4, 5), (5, 9)]),
              "vs", sum(len(b.pieces(p, chess.BLACK)) * v for p, v in
                        [(1, 1), (2, 3), (3, 3), (4, 5), (5, 9)]))
    elif what == "visual":
        lang = sys.argv[2] if len(sys.argv) > 2 else "en"
        print(run(build("visual_" + lang, VISUAL), 2, lang, "_" + lang))
    elif what == "screens":
        lang = sys.argv[2] if len(sys.argv) > 2 else "en"
        states = {
            "menu": '    screen = 0\n    menu_i = 0\n',
            "menu_level": '    screen = 0\n    menu_i = 3\n',
            "help1": '    screen = 2\n    helpPage = 0\n',
            "help2": '    screen = 2\n    helpPage = 1\n',
            "pause": '    screen = 1\n    paused = 1\n    pause_i = 1\n',
            "promo": '    screen = 1\n    promoActive = 1\n    promoPick = 0\n    pf = 48\n    pt = 56\n    sel = 48\n',
            "result_win": (
                '    let i = 0\n    while i < 64 { b[i] = 0; i += 1 }\n'
                '    b[63] = -6\n    b[45] = 6\n    b[6] = 5\n    side = 1\n'
                '    wking = 45\n    bking = 63\n    hcount = 0\n'
                '    playMove(6, 54, 0)\n    screen = 1\n'),
            "check": (
                '    let i = 0\n    while i < 64 { b[i] = 0; i += 1 }\n'
                '    b[63] = -6\n    b[45] = 6\n    b[6] = 5\n    side = 1\n'
                '    wking = 45\n    bking = 63\n    hcount = 0\n'
                '    playMove(6, 62, 0)\n    screen = 1\n'),
        }
        for name, body in states.items():
            snippet = BOOT + body + '}\nfunction draw() { clear(0)\n    if screen == 0 { drawMenu() }\n    if screen == 1 { drawGame() }\n    if screen == 2 { drawHelp() }\n}\n'
            r = run(build("sc_" + name, snippet), 2, lang, "_" + name)
            print(name, r["code"], r["err"])

