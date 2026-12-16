# Water Polo: Road to Gold - a FIFA-style water polo game for Bravo.
# Isometric 160x120, cards and team building, career story, pause/quit menus
# with saves. Controls: arrows/WASD move, A pass/tackle, B shoot (hold)/switch,
# Start or Esc pause menu.
#
# Screens: 0 menu, 1 career hub, 2 squad/cards/packs, 3 help, 4 match,
# 6 result, 7 card reveal, 8 quick match, 9 quit menu.

# ---------------------------------------------------------------- constants
let SCR_MENU = 0
let SCR_STORY = 1
let SCR_SQUAD = 2
let SCR_HELP = 3
let SCR_MATCH = 4
let SCR_RESULT = 6
let SCR_REVEAL = 7
let SCR_QUICK = 8
let SCR_QUIT = 9

let N_CARDS = 17
let N_P = 7
let N_B = 5
let PACK_COST = 150
let QUARTER_FRAMES = 3600
let ATTACK_FRAMES = 1800
let ATTACK_RESET = 1200
let EXCL_FRAMES = 1200
let GRAV = 55.0
let PL = 72.0
let PW = 30.0
let ISO_OX = 47.0
let ISO_OY = 20.0
let ISO_AX = 1.45
let ISO_AY = 0.725

let DIG = ["0", "1", "2", "3", "4", "5", "6", "7", "8", "9"]

# ---------------------------------------------------------------- cards
let c_name = ["JAN KOWAL", "PETER LUND", "LUIS MORA", "BRUNO SILVA", "TOMEK NOWAK", "ADAM WOLNY", "DIEGO RIOS", "KAROL ZIEBA", "NIKO PETROV", "OMAR HADDAD", "ERIK HOLM", "MATEO VEGA", "SAMIR KING", "IVAN STORM", "LEO KANE", "KRZYSZTOF WILK", "MARCO AUREL"]
let c_short = ["KOWAL", "LUND", "MORA", "SILVA", "NOWAK", "WOLNY", "RIOS", "ZIEBA", "PETROV", "HADDAD", "HOLM", "VEGA", "KING", "STORM", "KANE", "WILK", "AUREL"]
let c_pos = [0, 0, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 1]
let c_spd = [52, 54, 50, 48, 44, 40, 66, 62, 60, 50, 64, 78, 76, 74, 58, 90, 62]
let c_sht = [50, 52, 54, 48, 0, 0, 64, 60, 68, 0, 62, 82, 78, 80, 0, 92, 0]
let c_pas = [50, 48, 52, 46, 46, 44, 62, 66, 60, 52, 58, 76, 84, 72, 62, 88, 66]
let c_def = [48, 46, 44, 56, 40, 46, 58, 64, 60, 50, 62, 70, 74, 82, 56, 84, 60]
let c_sav = [0, 0, 0, 0, 52, 48, 0, 0, 0, 68, 0, 0, 0, 0, 84, 0, 94]
let c_rar = [0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3]

# ---------------------------------------------------------------- story
let CH_TITLE_EN = ["ROOKIE SEASON", "CITY LEAGUE", "NATIONAL CUP", "THE GRAND FINAL"]
let CH_TITLE_PL = ["DEBIUT", "LIGA MIEJSKA", "PUCHAR KRAJU", "WIELKI FINAL"]
let CH_OPP = ["HARBOR SHARKS", "CORAL CITY", "IRON TIDES", "GOLD COAST KINGS"]
let CH_OPP_SHORT = ["SHARKS", "CORAL", "TIDES", "KINGS"]
let CH_STORY_EN = ["COACH VEGA GIVES YOU THE ARM BAND.\nTHE MARLINS ARE THE NEWEST TEAM.\nNOBODY BELIEVES IN YOU.\nBEAT THE HARBOR SHARKS TONIGHT.", "ONE WIN AND THE DISTRICT TALKS.\nCORAL CITY PLAY ROUGH: HARD TACKLES\nAND FAST COUNTERS.\nSIGN A CARD AND SET YOUR LINEUP.", "THE NATIONAL CUP HAS THE HARDEST\nDEFENCE OF THE SEASON. IRON TIDES\nNEVER LEAVE A SHOOTER ALONE.\nPASS FAST AND AIM FOR THE CORNERS.", "THE GRAND FINAL. GOLD COAST KINGS\nHAVE HELD THE TROPHY THREE YEARS.\nTHE STANDS ARE FULL AND THE BAY\nIS WATCHING. ONE MATCH. ONE MEDAL."]
let CH_STORY_PL = ["TRENER VEGA DAJE CI OPASKE.\nMARLINS TO NAJMLODSZY ZESPOL LIGI.\nNIKT W WAS NIE WIERZY.\nPOKONAJ HARBOR SHARKS DZISIAJ.", "PO JEDNEJ WYGRANEJ DZIELNICA MOWI\nO MARLINS. CORAL CITY GRAJA OSTRO:\nMOCNE ODBIORY I KONTRY.\nKUP KARTE I USTAW SKLAD.", "PUCHAR KRAJU MA NAJTWARDSZA OBRONE\nW SEZONIE. IRON TIDES NIGDY NIE\nZOSTAWIAJA STRZELCA SAMEGO.\nPODAWAJ SZYBKO I CELUJ W ROZKI.", "WIELKI FINAL. GOLD COAST KINGS MAJA\nPUCHAR OD TRZECH LAT. TRYBUNY SA\nPELNE, A CALA ZATOKA PATRZY NA WAS.\nJEDEN MECZ. JEDEN ZLOTY MEDAL."]
let END_STORY_EN = "CHAMPIONS! THE GOLD TROPHY TRAVELS\nTO MORON BAY. COACH VEGA SMILES FOR\nTHE FIRST TIME IN YEARS AND THE TEAM\nDIVES INTO THE POOL."
let END_STORY_PL = "MISTRZOWIE! ZLOTY PUCHAR JEDZIE DO\nMORON BAY. TRENER VEGA USMIECHA SIE\nPO RAZ PIERWSZY OD LAT, A DRUZYNA\nSKACZE DO BASENU."

# ---------------------------------------------------------------- globals: state
let ui_pl = 0
let screen = 0
let prev_screen = 0
let quitFlag = 0
let anim = 0
let toast_s = ""
let toast_t = 0

# saves
let sv_best_margin = 0
let sv_best_gf = 0
let sv_best_ga = 0
let sv_wins = 0
let sv_goals = 0
let sv_ch = 0
let sv_coins = 200
let sv_owned = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]
let STARTER = [4, 0, 1, 2, 3, 6, 7]
let sv_line = [4, 0, 1, 2, 3, 6, 7]
let sv_seen = [0, 0, 0, 0]

# saved match (resume)
let ms_on = 0
let ms_mode = 0
let ms_diff = 0
let ms_opp = 0
let ms_ch = 0
let ms_hs = 0
let ms_as = 0
let ms_qtr = 1
let ms_time = QUARTER_FRAMES
let ms_clock = ATTACK_FRAMES
let ms_golden = 0

# menu
let menu_i = 0
let menu_n = 0
let menu_ids = [0, 0, 0, 0, 0, 0, 0]
let menu_lbl = ["", "", "", "", "", "", ""]

# squad / collection / packs
let sq_tab = 0
let sq_slot = 0
let pk_open = 0
let pk_list = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]
let pk_n = 0
let pk_i = 0
let col_i = 0
let col_top = 0

# reveal / quick / quit / result
let rv_cards = [0, 0, 0]
let rv_dup = [0, 0, 0]
let rv_i = 0
let qk_i = 0
let quit_i = 0
let res_outcome = 0
let res_coins = 0
let res_mode = 0
let res_promoted = 0
let res_hs = 0
let res_as = 0
let res_opp = "HARBOR SHARKS"
let res_opp_s = "SHARKS"
let res_opp_x = 54
let res_t = 0

# ---------------------------------------------------------------- globals: match
let m_mode = 0
let m_diff = 0
let m_opp_i = 0
let m_opp = "HARBOR SHARKS"
let m_opp_s = "SHARKS"
let m_hs = 0
let m_as = 0
let m_qtr = 1
let m_time = QUARTER_FRAMES
let m_clock = ATTACK_FRAMES
let m_state = 0
let m_state_t = 0
let m_golden = 0
let kick_team = 0
let paused = 0
let pause_i = 0
let goal_team = 0
let goal_by = ""
let comm_s = ""
let comm_t = 0
let h_yc = 0
let h_rc = 0
let a_yc = 0
let a_rc = 0

# home: 0 GK, 1..6 field players. x/y arrays hold current positions.
let hx = [4.6, 32.0, 32.0, 32.0, 42.0, 42.0, 42.0]
let hy = [15.0, 6.0, 15.0, 24.0, 6.0, 15.0, 24.0]
let axp = [67.4, 40.0, 40.0, 40.0, 30.0, 30.0, 30.0]
let ayp = [15.0, 6.0, 15.0, 24.0, 6.0, 15.0, 24.0]
let h_move = [0, 0, 0, 0, 0, 0, 0]
let a_move = [0, 0, 0, 0, 0, 0, 0]
let h_card = [0, 0, 0, 0, 0, 0, 0]
let a_card = [0, 0, 0, 0, 0, 0, 0]
let h_excl = [0, 0, 0, 0, 0, 0, 0]
let a_excl = [0, 0, 0, 0, 0, 0, 0]
let h_exc = [0, 0, 0, 0, 0, 0, 0]
let a_exc = [0, 0, 0, 0, 0, 0, 0]
let m_pen = 0
let pen_ready = 0
let pen_t = 0
let pen_shot = 0
let pen_idx = 1
let h_cid = [4, 0, 1, 2, 3, 6, 7]
let h_spd = [50, 50, 50, 50, 50, 50, 50]
let h_sht = [50, 50, 50, 50, 50, 50, 50]
let h_pas = [50, 50, 50, 50, 50, 50, 50]
let h_def = [50, 50, 50, 50, 50, 50, 50]
let h_sav = 50
let a_spd = [58, 58, 58, 58, 58, 58, 58]
let a_sht = [0, 56, 56, 56, 56, 56, 56]
let a_pas = [55, 55, 55, 55, 55, 55, 55]
let a_def = [55, 55, 55, 55, 55, 55, 55]
let a_sav = 55
let h_bench = [0, 0, 0, 0, 0]
let h_bench_n = 0
let A_SPD_OFF = [3, 1, 0, 4, 2, -1]
let A_SHT_OFF = [0, -2, 2, -4, 1, -1]
let A_PAS_OFF = [1, 0, 2, -2, 0, 1]
let A_DEF_OFF = [0, 1, -1, 1, 3, -2]
# Formation slots for the 6 field players (index i-1), spaced so the 7-a-side
# shape reads clearly in the isometric view.
# FB: build-up 2x3 block in own half. FA: 6-8 m arc around the opponent goal.
# FD: defensive block in front of own goal. DEF_Y: zone fallback.
let FB_X = [32.0, 32.0, 32.0, 42.0, 42.0, 42.0]
let FB_Y = [6.0, 15.0, 24.0, 6.0, 15.0, 24.0]
let FA_X = [62.0, 57.0, 59.0, 51.5, 51.5, 45.0]
let FA_Y = [15.0, 7.5, 24.0, 10.5, 19.5, 15.0]
let FD_X = [24.0, 24.0, 24.0, 34.0, 34.0, 34.0]
let FD_Y = [6.0, 15.0, 24.0, 6.0, 15.0, 24.0]
let DEF_Y = [-1.0, -8.0, 8.0, -4.5, 4.5, 2.0]

let tack_cd_h = 0
let tack_cd_a = 0
let steal_prot = 0
let gk_hold_t = 0
let ai_shoot_cd = 0
let ai_pass_cd = 0
let active = 1
let charging = 0
let charge = 0.0
let aim_y = 15.0
let charge_prev_b = 0

let b_mode = 0
let b_team = 0
let b_idx = 0
let bx = 36.0
let by = 15.0
let bz = 0.0
let bvx = 0.0
let bvy = 0.0
let b_cool = 0
let b_evt = 0
let b_recv = 0
let b_int = 0
let b_sh_res = 0
let b_sh_team = 0
let b_sh_t = 0
let b_sh_dur = 20
let b_sh_x0 = 0.0
let b_sh_y0 = 0.0
let b_sh_ty = 15.0
let b_sh_gx = 68.6
let b_sh_pow = 0.0
let splash_t = 0
let splash_x = 0.0
let splash_y = 0.0
let dp_id = [0, 0, 0, 0, 0, 0, 0]
let dp_d = [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0]


# ---------------------------------------------------------------- helpers
function T(en, pl) {
  if ui_pl == 1 { return pl }
  return en
}

function iabs(x) { if x < 0 { return -x } return x }
function imin(a, b) { if a < b { return a } return b }
function imax(a, b) { if a > b { return a } return b }
function clamp(v, lo, hi) {
  if v < lo { return lo }
  if v > hi { return hi }
  return v
}

function fsqrt(n) {
  if n <= 0 { return 0 }
  let g = n
  if g > 1 { g = g * 0.5 }
  let k = 0
  while k < 16 {
    g = (g + n / g) * 0.5
    k += 1
  }
  return g
}

function snum(n) {
  let neg = 0
  if n < 0 { neg = 1; n = -n }
  let n2 = n - (n % 1)
  if n2 == 0 { return "0" }
  let s = ""
  while n2 > 0 {
    let d = n2 % 10
    s = DIG[d] + s
    n2 = (n2 - d) / 10
  }
  if neg == 1 { return "-" + s }
  return s
}

function two(n) {
  if n < 10 { return "0" + snum(n) }
  return snum(n)
}

function clockText(frames) {
  if frames < 0 { frames = 0 }
  let s = (frames - (frames % 60)) / 60
  let m = (s - (s % 60)) / 60
  let ss = s - m * 60
  return snum(m) + ":" + two(ss)
}

function sfx(name) { play("assets/audio/" + name) }

function toast(s, t) {
  toast_s = s
  toast_t = t
}

function posShort(id) {
  if c_pos[id] == 1 { return T("GK", "BR") }
  return T("FW", "PO")
}

function rarName(r) {
  if r == 0 { return T("BRONZE", "BRAZ") }
  if r == 1 { return T("SILVER", "SREBRO") }
  if r == 2 { return T("GOLD", "ZLOTO") }
  return T("LEGEND", "LEGENDA")
}

function rarColor(r) {
  if r == 0 { return 36 }
  if r == 1 { return 3 }
  if r == 2 { return 12 }
  return 25
}

function dupCoins(r) {
  if r == 0 { return 40 }
  if r == 1 { return 80 }
  if r == 2 { return 160 }
  return 320
}

function ovrOf(id) {
  let s = c_spd[id] + c_pas[id] + c_def[id]
  if c_pos[id] == 1 { s = s + c_sav[id] } else { s = s + c_sht[id] }
  return (s - (s % 4)) / 4
}

function teamOvr() {
  let s = 0
  let i = 0
  while i < N_P {
    s += ovrOf(sv_line[i])
    i += 1
  }
  return (s - (s % N_P)) / N_P
}

function inLineup(id) {
  let i = 0
  while i < N_P {
    if sv_line[i] == id { return 1 }
    i += 1
  }
  return 0
}

function benchCount() {
  let n = 0
  let i = 0
  while i < N_CARDS {
    if sv_owned[i] == 1 and inLineup(i) == 0 { n += 1 }
    i += 1
  }
  return n
}

function slotLbl(i) {
  if i == 0 { return T("GK", "BR") }
  if ui_pl == 1 { return "P" + snum(i) }
  return "F" + snum(i)
}

function sanitizeLineup() {
  let i = 0
  while i < N_P {
    let id = sv_line[i]
    let ok = 1
    if id < 0 or id >= N_CARDS { ok = 0 }
    if ok == 1 {
      if sv_owned[id] != 1 { ok = 0 }
      if i == 0 and c_pos[id] != 1 { ok = 0 }
      if i > 0 and c_pos[id] != 0 { ok = 0 }
      let j = 0
      while j < i {
        if sv_line[j] == id { ok = 0 }
        j += 1
      }
    }
    if ok == 0 { sv_line[i] = STARTER[i] }
    sv_owned[sv_line[i]] = 1
    i += 1
  }
}

function rndInt(lo, hi) {
  let r = random(lo, hi)
  return r - (r % 1)
}

# ---------------------------------------------------------------- iso projection
function isoX(X, Y) { return ISO_OX + ISO_AX * (X - Y) }
function isoY(X, Y) { return ISO_OY + ISO_AY * (X + Y) }

# ---------------------------------------------------------------- saves
function saveAll() {
  save_set("best_margin", sv_best_margin)
  save_set("best_gf", sv_best_gf)
  save_set("best_ga", sv_best_ga)
  save_set("wins", sv_wins)
  save_set("goals", sv_goals)
  save_set("ch", sv_ch)
  save_set("coins", sv_coins)
  let i = 0
  while i < N_CARDS {
    save_set("card" + snum(i), sv_owned[i])
    i += 1
  }
  let ln = 0
  while ln < N_P {
    save_set("line" + snum(ln), sv_line[ln])
    ln += 1
  }
  save_set("seen0", sv_seen[0])
  save_set("seen1", sv_seen[1])
  save_set("seen2", sv_seen[2])
  save_set("seen3", sv_seen[3])
  save_set("ms_on", ms_on)
  save_set("ms_mode", ms_mode)
  save_set("ms_diff", ms_diff)
  save_set("ms_opp", ms_opp)
  save_set("ms_hs", ms_hs)
  save_set("ms_as", ms_as)
  save_set("ms_qtr", ms_qtr)
  save_set("ms_time", ms_time)
  save_set("ms_clock", ms_clock)
  save_set("ms_golden", ms_golden)
}

function loadGame() {
  sv_best_margin = save_get("best_margin", 0)
  sv_best_gf = save_get("best_gf", 0)
  sv_best_ga = save_get("best_ga", 0)
  sv_wins = save_get("wins", 0)
  sv_goals = save_get("goals", 0)
  sv_ch = save_get("ch", 0)
  sv_coins = save_get("coins", 200)
  let i = 0
  while i < N_CARDS {
    sv_owned[i] = save_get("card" + snum(i), 0)
    i += 1
  }
  let ls = 0
  while ls < N_P {
    sv_line[ls] = save_get("line" + snum(ls), STARTER[ls])
    ls += 1
  }
  sv_seen[0] = save_get("seen0", 0)
  sv_seen[1] = save_get("seen1", 0)
  sv_seen[2] = save_get("seen2", 0)
  sv_seen[3] = save_get("seen3", 0)
  ms_on = save_get("ms_on", 0)
  ms_mode = save_get("ms_mode", 0)
  ms_diff = save_get("ms_diff", 0)
  ms_opp = save_get("ms_opp", 0)
  ms_hs = save_get("ms_hs", 0)
  ms_as = save_get("ms_as", 0)
  ms_qtr = save_get("ms_qtr", 1)
  ms_time = save_get("ms_time", QUARTER_FRAMES)
  ms_clock = save_get("ms_clock", ATTACK_FRAMES)
  ms_golden = save_get("ms_golden", 0)
  if ms_qtr < 1 { ms_qtr = 1 }
  if ms_qtr > 4 { ms_qtr = 4 }
  if ms_time < 0 { ms_time = QUARTER_FRAMES }
  if ms_clock < 0 { ms_clock = ATTACK_FRAMES }

  # Every team starts with a full 7: one keeper and six field players.
  let owned = 0
  i = 0
  while i < N_CARDS {
    if sv_owned[i] == 1 { owned += 1 }
    i += 1
  }
  if owned == 0 {
    i = 0
    while i < N_P {
      sv_owned[STARTER[i]] = 1
      sv_line[i] = STARTER[i]
      i += 1
    }
  }
  sanitizeLineup()
}

# ---------------------------------------------------------------- UI helpers
function cardStat(x, y, w, label, val, col) {
  text(x + 3, y, label, 3)
  text(x + w - 13, y, snum(val), 2)
  rect(x + 3, y + 6, w - 28, 2, 5)
  rect(x + 3, y + 6, val * (w - 28) / 100, 2, col)
}

function drawCardFull(x, y, id, w) {
  let rc = rarColor(c_rar[id])
  rect(x, y, w, 80, 4)
  outline(x, y, w, 80, 5)
  rect(x, y, w, 3, rc)
  text(x + 3, y + 7, c_name[id], 2)
  text(x + w - 15, y + 7, posShort(id), 3)
  text(x + 3, y + 16, rarName(c_rar[id]), rc)
  text(x + w - 27, y + 16, "OVR", 3)
  text(x + w - 12, y + 16, snum(ovrOf(id)), rc)
  if c_pos[id] == 1 {
    cardStat(x, y + 27, w, T("SPEED", "SZYBKOSC"), c_spd[id], rc)
    cardStat(x, y + 38, w, T("PASS", "PODANIE"), c_pas[id], rc)
    cardStat(x, y + 49, w, T("DEFENCE", "OBRONA"), c_def[id], rc)
    cardStat(x, y + 60, w, T("SAVE", "BRAMKA"), c_sav[id], rc)
  } else {
    cardStat(x, y + 27, w, T("SPEED", "SZYBKOSC"), c_spd[id], rc)
    cardStat(x, y + 38, w, T("SHOT", "STRZAL"), c_sht[id], rc)
    cardStat(x, y + 49, w, T("PASS", "PODANIE"), c_pas[id], rc)
    cardStat(x, y + 60, w, T("DEFENCE", "OBRONA"), c_def[id], rc)
  }
  text(x + 3, y + 72, T("CARD ", "KARTA ") + two(id + 1), 50)
}

function drawMiniRow(x, y, w, id, selected) {
  let rc = rarColor(c_rar[id])
  if selected == 1 {
    rect(x, y, w, 8, 5)
    outline(x, y, w, 8, 12)
  } else {
    rect(x, y, w, 8, 4)
  }
  rect(x, y, 2, 8, rc)
  text(x + 4, y + 2, c_short[id], 2)
  text(x + w - 18, y + 2, posShort(id), 3)
  text(x + w - 9, y + 2, snum(ovrOf(id)), rc)
}

# ---------------------------------------------------------------- main menu
function openMenu() {
  screen = SCR_MENU
  buildMenu()
}

function buildMenu() {
  menu_n = 0
  if ms_on == 1 {
    menu_ids[menu_n] = 10
    menu_lbl[menu_n] = T("CONTINUE MATCH", "KONTYNUUJ MECZ")
    menu_n += 1
  }
  menu_ids[menu_n] = 0
  if sv_ch >= 4 {
    menu_lbl[menu_n] = T("CAREER - CHAMPION", "KARIERA - MISTRZ")
  } else {
    menu_lbl[menu_n] = T("CAREER", "KARIERA")
  }
  menu_n += 1
  menu_ids[menu_n] = 1
  menu_lbl[menu_n] = T("QUICK MATCH", "SZYBKI MECZ")
  menu_n += 1
  menu_ids[menu_n] = 2
  menu_lbl[menu_n] = T("SQUAD AND CARDS", "DRUZYNA I KARTY")
  menu_n += 1
  menu_ids[menu_n] = 3
  menu_lbl[menu_n] = T("HOW TO PLAY", "JAK GRAC")
  menu_n += 1
  menu_ids[menu_n] = 4
  menu_lbl[menu_n] = T("SAVE AND QUIT", "ZAPISZ I WYJDZ")
  menu_n += 1
  if menu_i >= menu_n { menu_i = 0 }
}

function enterQuit() {
  prev_screen = screen
  screen = SCR_QUIT
  quit_i = 0
  sfx("select")
}

function enterMenu() {
  openMenu()
  menu_i = 0
  sfx("back")
}

function lightUpMenu(isTop) {
  # small animated ball bouncing next to the logo
  sprite("ball", 12, 13 + (anim / 12) % 3)
}

function drawMenu() {
  sprite("bg", 0, 0)
  sprite("logo", 28, 5)
  sprite("ball", 14, 12 + ((anim / 10) % 3))
  sprite("ball", 141, 12 + ((anim / 10) % 3))

  rect(18, 31, 124, 69, 4)
  outline(18, 31, 124, 69, 5)
  text(24, 36, T("COINS ", "MONETY ") + snum(sv_coins), 12)
  text(94, 36, T("TEAM ", "DRUZYNA ") + snum(teamOvr()), 2)
  rect(24, 43, 112, 1, 5)
  let i = 0
  while i < menu_n {
    let y = 48 + i * 9
    if i == menu_i {
      rect(21, y - 1, 118, 8, 5)
      text(26, y, ">", 12)
      text(32, y, menu_lbl[i], 12)
    } else {
      text(32, y, menu_lbl[i], 2)
    }
    i += 1
  }

  rect(0, 102, 160, 18, 4)
  rect(0, 102, 160, 1, 5)
  text(4, 105, T("A SELECT   START SAVE AND QUIT", "A WYBIERZ   START ZAPISZ I WYJDZ"), 3)
  if sv_best_margin > 0 {
    text(4, 112, T("BEST WIN ", "REKORD ") + snum(sv_best_gf) + "-" + snum(sv_best_ga) + T("   WINS ", "   WYGRANE ") + snum(sv_wins), 50)
  } else {
    text(4, 112, T("NO WINS YET - PLAY A QUICK MATCH", "BRAK WYGRANYCH - ZAGRAJ SZYBKI MECZ"), 50)
  }
}

function updateMenu() {
  if button_pressed("up") {
    menu_i -= 1
    if menu_i < 0 { menu_i = menu_n - 1 }
    sfx("tick")
  }
  if button_pressed("down") {
    menu_i += 1
    if menu_i >= menu_n { menu_i = 0 }
    sfx("tick")
  }
  if button_pressed("start") or button_pressed("select") {
    enterQuit()
    return
  }
  if button_pressed("a") {
    let id = menu_ids[menu_i]
    if id == 10 {
      resumeMatch()
    }
    if id == 0 {
      screen = SCR_STORY
      sfx("select")
    }
    if id == 1 {
      screen = SCR_QUICK
      qk_i = 0
      sfx("select")
    }
    if id == 2 {
      screen = SCR_SQUAD
      sq_tab = 0
      sq_slot = 0
      pk_open = 0
      sfx("select")
    }
    if id == 3 {
      screen = SCR_HELP
      sfx("select")
    }
    if id == 4 {
      enterQuit()
    }
  }
}

# ---------------------------------------------------------------- quit menu
function drawQuit() {
  if prev_screen == SCR_MENU {
    drawMenu()
  } else if prev_screen == SCR_MATCH {
    drawMatchFrame()
  } else {
    drawMenu()
  }
  rect(28, 24, 104, 74, 4)
  outline(28, 24, 104, 74, 12)
  text(54, 29, T("SAVE AND QUIT", "ZAPISZ I WYJDZ"), 12)
  rect(34, 38, 92, 1, 5)

  text(36, 45, T("YOUR PROGRESS IS SAVED", "POSTEP ZOSTANIE ZAPISANY"), 1)
  text(36, 54, T("COINS ", "MONETY ") + snum(sv_coins), 2)
  text(36, 61, T("WINS ", "WYGRANE ") + snum(sv_wins), 2)

  let labels = [T("SAVE AND CLOSE GAME", "ZAPISZ I ZAMKNIJ GRE"), T("CANCEL", "ANULUJ")]
  let i = 0
  while i < 2 {
    let y = 70 + i * 11
    if i == quit_i {
      rect(33, y - 2, 94, 9, 5)
      text(37, y, ">", 12)
      text(43, y, labels[i], 12)
    } else {
      text(43, y, labels[i], 2)
    }
    i += 1
  }
}

function updateQuit() {
  if button_pressed("up") {
    quit_i -= 1
    if quit_i < 0 { quit_i = 1 }
    sfx("tick")
  }
  if button_pressed("down") {
    quit_i += 1
    if quit_i > 1 { quit_i = 0 }
    sfx("tick")
  }
  if button_pressed("start") {
    quit_i = 0
  }
  if button_pressed("b") or button_pressed("select") {
    screen = prev_screen
    sfx("back")
    return
  }
  if button_pressed("a") {
    if quit_i == 0 {
      saveAll()
      quitFlag = 1
    } else {
      screen = prev_screen
      sfx("back")
    }
  }
}

# ---------------------------------------------------------------- career hub
function chTitle(i) {
  if ui_pl == 1 { return CH_TITLE_PL[i] }
  return CH_TITLE_EN[i]
}

function chStory(i) {
  if ui_pl == 1 { return CH_STORY_PL[i] }
  return CH_STORY_EN[i]
}

function drawStory() {
  sprite("bg", 0, 0)
  rect(3, 3, 154, 112, 4)
  outline(3, 3, 154, 112, 5)

  text(8, 7, T("CAREER", "KARIERA"), 12)
  if sv_ch >= 4 {
    text(104, 7, T("CHAMPION", "MISTRZ"), 12)
  } else {
    text(100, 7, T("CHAPTER ", "ROZDZIAL ") + snum(sv_ch + 1) + "/4", 3)
  }
  rect(8, 15, 144, 1, 5)

  if sv_ch >= 4 {
    sprite("trophy", 73, 20)
    if ui_pl == 1 {
      text(8, 38, END_STORY_PL, 1)
    } else {
      text(8, 38, END_STORY_EN, 1)
    }
    text(8, 72, T("CONGRATULATIONS, COACH!", "GRATULACJE, TRENERZE!"), 12)
    text(8, 82, T("ALL CARDS AND PACKS ARE STILL OPEN", "KARTY I PAKIETY NADAL DOSTEPNE"), 3)
    text(8, 90, T("REPLAY THE FINAL FOR COINS", "ZAGRAJ FINAL PONOWNIE PO MONETY"), 3)
  } else {
    text(8, 20, chTitle(sv_ch), 2)
    let st = chStory(sv_ch)
    text(8, 30, st, 1)
    rect(8, 60, 144, 1, 5)
    text(8, 66, T("OPPONENT: ", "RYWAL: ") + CH_OPP[sv_ch], 2)
    text(8, 76, T("DIFFICULTY: ", "POZIOM: ") + snum(sv_ch + 1) + "/4", 3)
    text(8, 85, T("REWARD: ", "NAGRODA: ") + snum(100 + sv_ch * 50) + T(" COINS", " MONET"), 12)
    text(8, 93, T("WIN TO ADVANCE. DRAW = GOLDEN GOAL.", "WYGRANA = AWANS. REMIS = ZLOTY GOL."), 50)
  }

  rect(0, 102, 160, 18, 4)
  rect(0, 102, 160, 1, 5)
  if sv_ch >= 4 {
    text(4, 105, T("A REPLAY FINAL   B BACK", "A REWANZ FINALU   B POWROT"), 3)
  } else {
    text(4, 105, T("A PLAY MATCH   B BACK", "A ZAGRAJ MECZ   B POWROT"), 3)
  }
  text(4, 112, T("COINS ", "MONETY ") + snum(sv_coins) + T("   TEAM ", "   DRUZYNA ") + snum(teamOvr()), 50)
  if toast_t > 0 {
    rect(40, 93, 80, 9, 5)
    outline(40, 93, 80, 9, 12)
    text(46, 95, toast_s, 12)
  }
}

function updateStory() {
  if button_pressed("b") or button_pressed("select") {
    enterMenu()
    return
  }
  if button_pressed("a") {
    if sv_ch >= 4 {
      startMatch(0, 3, 3, 0, 0, 1, QUARTER_FRAMES, ATTACK_FRAMES, 0)
    } else {
      startMatch(0, sv_ch, sv_ch, 0, 0, 1, QUARTER_FRAMES, ATTACK_FRAMES, 0)
    }
    sfx("whistle")
  }
}

# ---------------------------------------------------------------- how to play
function drawHelp() {
  sprite("bg", 0, 0)
  rect(3, 3, 154, 114, 4)
  outline(3, 3, 154, 114, 5)
  text(8, 7, T("HOW TO PLAY", "JAK GRAC"), 12)
  rect(8, 15, 144, 1, 5)
  let lines = [T("MOVE: ARROWS OR WASD", "RUCH: STRZALKI LUB WASD"), T("A: PASS OR TACKLE", "A: PODAJ LUB ODBIERZ"), T("B: HOLD AND RELEASE TO SHOOT", "B: PRZYTRZYMAJ I STRZELAJ"), T("UP/DOWN WHILE AIMING", "GORA/DOL: CELOWANIE"), T("B IN DEFENCE: SWITCH PLAYER", "B W OBRONIE: ZMIEN ZAWODNIKA"), T("START OR ESC: PAUSE AND SAVE", "START LUB ESC: PAUZA I ZAPIS"), T("7 A SIDE: KEEPER + 6 FIELD", "7 NA 7: BRAMKARZ + 6 W POLU"), T("BENCH: SUB AFTER A RED CARD", "LAWKA: ZMIANA PO CZERWONEJ"), T("4 QUARTERS, 30 S ATTACK CLOCK", "4 KWARTY, ZEGAR ATAKU 30S"), T("20 S EXCLUSION - 3RD: RED CARD", "WYKLUCZENIE 20S - 3. CZERWONA"), T("FOUL IN YOUR 5 M ZONE: PENALTY", "FAUL W 5M: RZUT KARNY"), T("WIN MATCHES FOR COINS AND CARDS", "WYGRYWANIE DAJE MONETY I KARTY")]
  let i = 0
  while i < 12 {
    text(6, 19 + i * 7, lines[i], 1)
    i += 1
  }
  rect(0, 102, 160, 18, 4)
  rect(0, 102, 160, 1, 5)
  text(4, 105, T("B BACK", "B POWROT"), 3)
  text(4, 112, T("READ THE POOL LINES: 2 M, 5 M, 6 M", "LINIE BASENU: 2 M, 5 M, 6 M"), 50)
}

function updateHelp() {
  if button_pressed("b") or button_pressed("a") or button_pressed("start") or button_pressed("select") {
    enterMenu()
  }
}

# ---------------------------------------------------------------- quick match
function drawQuick() {
  sprite("bg", 0, 0)
  rect(8, 18, 144, 74, 4)
  outline(8, 18, 144, 74, 5)
  text(14, 23, T("QUICK MATCH", "SZYBKI MECZ"), 12)
  rect(14, 31, 132, 1, 5)
  let diffs = [T("EASY", "LATWY"), T("NORMAL", "SREDNI"), T("HARD", "TRUDNY")]
  let i = 0
  while i < 3 {
    let y = 38 + i * 14
    if i == qk_i {
      rect(12, y - 2, 136, 11, 5)
      outline(12, y - 2, 136, 11, 12)
      text(16, y, ">", 12)
      text(24, y, CH_OPP[i], 12)
      text(122, y, diffs[i], 12)
    } else {
      text(24, y, CH_OPP[i], 2)
      text(122, y, diffs[i], 3)
    }
    i += 1
  }
  text(14, 82, T("YOUR TEAM ", "TWOJA DRUZYNA ") + snum(teamOvr()), 50)

  rect(0, 102, 160, 18, 4)
  rect(0, 102, 160, 1, 5)
  text(4, 105, T("A PLAY   B BACK", "A ZAGRAJ   B POWROT"), 3)
  text(4, 112, T("QUICK MATCHES PAY COINS - NO CAREER", "SZYBKIE MECZE: MONETY, BEZ KARIERY"), 50)
}

function updateQuick() {
  if button_pressed("up") {
    qk_i -= 1
    if qk_i < 0 { qk_i = 2 }
    sfx("tick")
  }
  if button_pressed("down") {
    qk_i += 1
    if qk_i > 2 { qk_i = 0 }
    sfx("tick")
  }
  if button_pressed("b") or button_pressed("select") {
    enterMenu()
    return
  }
  if button_pressed("a") {
    startMatch(1, qk_i, qk_i, 0, 0, 1, QUARTER_FRAMES, ATTACK_FRAMES, 0)
    sfx("whistle")
  }
}

# ---------------------------------------------------------------- result
function drawResult() {
  sprite("bg", 0, 0)
  rect(16, 12, 128, 86, 4)
  outline(16, 12, 128, 86, 12)
  if res_outcome == 2 {
    if ui_pl == 1 { text(58, 18, T("VICTORY!", "ZWYCIESTWO!"), 12) }
    else { text(64, 18, T("VICTORY!", "ZWYCIESTWO!"), 12) }
  } else if res_outcome == 1 {
    if ui_pl == 1 { text(69, 18, T("DRAW", "REMIS"), 2) }
    else { text(72, 18, T("DRAW", "REMIS"), 2) }
  } else {
    if ui_pl == 1 { text(64, 18, T("DEFEAT", "PORAZKA"), 48) }
    else { text(68, 18, T("DEFEAT", "PORAZKA"), 48) }
  }
  rect(22, 26, 116, 1, 5)

  text(24, 33, "MARLINS", 8)
  text(114, 33, res_opp_s, 11)
  text(70, 42, snum(res_hs) + " - " + snum(res_as), 2)
  rect(24, 50, 112, 1, 5)

  if res_coins > 0 {
    text(24, 56, T("PRIZE +", "NAGRODA +") + snum(res_coins) + T(" COINS", " MONET"), 12)
  } else {
    text(24, 56, T("NO PRIZE", "BRAK NAGRODY"), 3)
  }
  if res_promoted == 1 {
    if sv_ch >= 4 {
      sprite("trophy", 72, 62)
      text(26, 84, T("YOU ARE THE CHAMPION!", "JESTES MISTRZEM!"), 12)
    } else {
      text(24, 67, T("CHAPTER COMPLETE!", "ROZDZIAL ZAKONCZONY!"), 15)
      text(24, 76, T("NEW CHAPTER UNLOCKED", "NOWY ROZDZIAL ODBLOKOWANY"), 2)
    }
  }
  if res_mode == 1 {
    text(24, 67, T("QUICK MATCH PAYS COINS", "SZYBKI MECZ DAJE MONETY"), 50)
  }
  rect(0, 102, 160, 18, 4)
  rect(0, 102, 160, 1, 5)
  text(4, 105, T("A CONTINUE   B MENU", "A DALEJ   B MENU"), 3)
  text(4, 112, T("COINS ", "MONETY ") + snum(sv_coins) + T("   BEST WIN ", "   REKORD ") + snum(sv_best_gf) + "-" + snum(sv_best_ga), 50)
}

function updateResult() {
  if res_t < 30 {
    res_t += 1
    return
  }
  if button_pressed("b") or button_pressed("select") {
    enterMenu()
    return
  }
  if button_pressed("a") {
    if res_mode == 0 {
      screen = SCR_STORY
      sfx("select")
    } else {
      enterMenu()
    }
  }
}

# ---------------------------------------------------------------- squad screen
function slotHasCard(slot, id) {
  if slot == 0 { if c_pos[id] == 1 { return 1 } return 0 }
  if c_pos[id] == 0 { return 1 }
  return 0
}

function weakestFieldSlot() {
  let best = 1
  let i = 2
  while i < N_P {
    if ovrOf(sv_line[i]) < ovrOf(sv_line[best]) { best = i }
    i += 1
  }
  return best
}

function assignCard(id) {
  let slot = 1
  if c_pos[id] == 1 { slot = 0 } else { slot = weakestFieldSlot() }
  let cur = sv_line[slot]
  if inLineup(id) == 1 {
    # already a starter: nothing to change
    return 1
  }
  if ovrOf(id) > ovrOf(cur) {
    let j = 0
    while j < N_P {
      if sv_line[j] == id { sv_line[j] = cur }
      j += 1
    }
    sv_line[slot] = id
    return 1
  }
  return 0
}

function openPicker(slot) {
  pk_n = 0
  let i = 0
  while i < N_CARDS {
    if sv_owned[i] == 1 and slotHasCard(slot, i) == 1 {
      pk_list[pk_n] = i
      pk_n += 1
    }
    i += 1
  }
  pk_i = 0
  let cur = sv_line[slot]
  i = 0
  while i < pk_n {
    if pk_list[i] == cur { pk_i = i }
    i += 1
  }
  pk_open = 1
  sfx("select")
}

function drawPicker() {
  rect(14, 12, 132, 92, 4)
  outline(14, 12, 132, 92, 12)
  text(18, 16, T("CHOOSE CARD", "WYBIERZ KARTE"), 12)
  rect(18, 23, 124, 1, 5)
  let top = 0
  if pk_i > 7 { top = pk_i - 7 }
  let row = 0
  while row < 8 {
    let idx = top + row
    if idx < pk_n {
      drawMiniRow(16, 26 + row * 9, 128, pk_list[idx], 0)
      if idx == pk_i { outline(16, 26 + row * 9, 128, 8, 12) }
    }
    row += 1
  }
  text(18, 98, T("A PICK  B CANCEL  UP/DOWN", "A WYBIERZ  B ANULUJ  GORA/DOL"), 3)
}

function updatePicker() {
  if button_pressed("up") {
    pk_i -= 1
    if pk_i < 0 { pk_i = pk_n - 1 }
    sfx("tick")
  }
  if button_pressed("down") {
    pk_i += 1
    if pk_i >= pk_n { pk_i = 0 }
    sfx("tick")
  }
  if button_pressed("b") or button_pressed("select") {
    pk_open = 0
    sfx("back")
    return
  }
  if button_pressed("a") {
    if pk_n > 0 {
      let id = pk_list[pk_i]
      let old = sv_line[sq_slot]
      let j = 0
      while j < N_P {
        if sv_line[j] == id and j != sq_slot { sv_line[j] = old }
        j += 1
      }
      sv_line[sq_slot] = id
      saveAll()
      pk_open = 0
      sfx("select")
      toast(T("LINEUP SAVED", "SKLAD ZAPISANY"), 70)
    }
  }
}

function refreshLineup() {
  # keep the lineup valid even if saved cards change
  sanitizeLineup()
}

function drawSquad() {
  sprite("bg", 0, 0)
  rect(0, 0, 160, 12, 4)
  rect(0, 12, 160, 1, 5)
  let tabs = [T("LINEUP", "SKLAD"), T("CARDS", "KARTY"), T("PACKS", "PAKIETY")]
  let tx = [6, 56, 106]
  let i = 0
  while i < 3 {
    if i == sq_tab {
      rect(tx[i] - 3, 2, 36, 8, 5)
      text(tx[i], 4, tabs[i], 12)
    } else {
      text(tx[i], 4, tabs[i], 3)
    }
    i += 1
  }

  if sq_tab == 0 {
    i = 0
    while i < N_P {
      let y = 15 + i * 11
      let cid = sv_line[i]
      rect(4, y, 62, 10, 5)
      if i == sq_slot { outline(4, y, 62, 10, 12) } else { outline(4, y, 62, 10, 3) }
      text(7, y + 3, slotLbl(i), 3)
      text(18, y + 3, c_short[cid], 2)
      text(50, y + 3, snum(ovrOf(cid)), rarColor(c_rar[cid]))
      i += 1
    }
    drawCardFull(72, 13, sv_line[sq_slot], 82)
    rect(0, 92, 160, 10, 4)
    outline(0, 92, 160, 10, 5)
    text(4, 95, T("TEAM ", "DRUZYNA ") + snum(teamOvr()), 12)
    text(64, 95, T("BENCH ", "LAWKA ") + snum(benchCount()), 50)
  }

  if sq_tab == 1 {
    # owned cards list
    rect(2, 14, 74, 86, 4)
    outline(2, 14, 74, 86, 5)
    let top = 0
    if col_i > 9 { top = col_i - 9 }
    let row = 0
    while row < 10 {
      let idx = top + row
      if idx < N_CARDS {
        if sv_owned[idx] == 1 {
          drawMiniRow(4, 17 + row * 8, 70, idx, 0)
        } else {
          rect(4, 17 + row * 8, 70, 8, 51)
          text(8, 19 + row * 8, "???", 50)
        }
        if idx == col_i { outline(4, 17 + row * 8, 70, 8, 12) }
      }
      row += 1
    }
    if sv_owned[col_i] == 1 {
      drawCardFull(80, 16, col_i, 78)
    } else {
      rect(80, 16, 78, 80, 4)
      outline(80, 16, 78, 80, 5)
      text(90, 40, T("NOT OWNED YET", "BRAK KARTY"), 50)
      text(90, 50, T("OPEN A PACK!", "OTWORZ PAKIET!"), 12)
    }
  }

  if sq_tab == 2 {
    # pack art
    rect(10, 20, 46, 80, 4)
    outline(10, 20, 46, 80, 12)
    rect(13, 23, 40, 74, 52)
    outline(13, 23, 40, 74, 12)
    rect(13, 23, 40, 9, 12)
    text(25, 25, "PACK", 52)
    sprite("star", 26, 38)
    text(31, 57, "?", 12)
    text(24, 85, "3 CARDS", 2)

    # odds panel
    rect(60, 20, 96, 72, 4)
    outline(60, 20, 96, 72, 5)
    text(64, 24, T("CARD PACK", "PAKIET KART"), 2)
    text(64, 36, T("3 RANDOM CARDS", "3 LOSOWE KARTY"), 3)
    text(64, 47, T("BRONZE 55%", "BRAZ 55%"), 36)
    text(64, 56, T("SILVER 30%", "SREBRO 30%"), 3)
    text(64, 65, T("GOLD 12%", "ZLOTO 12%"), 12)
    text(64, 74, T("LEGEND 3%", "LEGENDA 3%"), 25)
    text(64, 84, T("COST ", "KOSZT ") + snum(PACK_COST), 12)
    text(104, 84, T("OWNED ", "MASZ ") + snum(ownedCount()) + "/" + snum(N_CARDS), 50)
  }

  rect(0, 102, 160, 18, 4)
  rect(0, 102, 160, 1, 5)
  if sq_tab == 0 {
    text(4, 105, T("A CHANGE  B BACK  < > TAB", "A ZMIEN  B WROC  < > ZAKLADKA"), 3)
  } else if sq_tab == 1 {
    text(4, 105, T("A TO LINEUP  B BACK  < > TAB", "A DO SKLADU  B WROC  < > ZAKLADKA"), 3)
  } else {
    text(4, 105, T("A OPEN PACK  B BACK  < > TAB", "A OTWORZ  B WROC  < > ZAKLADKA"), 3)
  }
  text(4, 112, T("COINS ", "MONETY ") + snum(sv_coins), 12)

  if pk_open == 1 { drawPicker() }
  if toast_t > 0 {
    rect(42, 90, 76, 10, 5)
    outline(42, 90, 76, 10, 12)
    text(50, 93, toast_s, 12)
  }
}

function ownedCount() {
  let n = 0
  let i = 0
  while i < N_CARDS {
    if sv_owned[i] == 1 { n += 1 }
    i += 1
  }
  return n
}

function rollRarity() {
  let r = random(0, 100)
  if r < 3 { return 3 }
  if r < 15 { return 2 }
  if r < 45 { return 1 }
  return 0
}

function drawRandomCard(r) {
  let pool = 0
  let i = 0
  while i < N_CARDS {
    if c_rar[i] == r { pool += 1 }
    i += 1
  }
  let pick = rndInt(0, pool)
  i = 0
  let k = 0
  while i < N_CARDS {
    if c_rar[i] == r {
      if k == pick { return i }
      k += 1
    }
    i += 1
  }
  return 0
}

function openPack() {
  if sv_coins < PACK_COST {
    sfx("back")
    toast(T("NOT ENOUGH COINS", "ZA MALO MONET"), 80)
    return
  }
  sv_coins -= PACK_COST
  sfx("pack")
  let i = 0
  while i < 3 {
    let id = drawRandomCard(rollRarity())
    rv_cards[i] = id
    if sv_owned[id] == 1 {
      rv_dup[i] = 1
      sv_coins += dupCoins(c_rar[id])
    } else {
      rv_dup[i] = 0
      sv_owned[id] = 1
    }
    i += 1
  }
  rv_i = 0
  saveAll()
  screen = SCR_REVEAL
  sfx("card")
}

function updateSquad() {
  if pk_open == 1 {
    updatePicker()
    return
  }
  if button_pressed("left") {
    sq_tab -= 1
    if sq_tab < 0 { sq_tab = 2 }
    sfx("tick")
  }
  if button_pressed("right") {
    sq_tab += 1
    if sq_tab > 2 { sq_tab = 0 }
    sfx("tick")
  }
  if button_pressed("b") or button_pressed("select") {
    enterMenu()
    return
  }
  if sq_tab == 0 {
    if button_pressed("up") {
      sq_slot -= 1
      if sq_slot < 0 { sq_slot = N_P - 1 }
      sfx("tick")
    }
    if button_pressed("down") {
      sq_slot += 1
      if sq_slot >= N_P { sq_slot = 0 }
      sfx("tick")
    }
    if button_pressed("a") {
      openPicker(sq_slot)
    }
  } else if sq_tab == 1 {
    if button_pressed("up") {
      col_i -= 1
      if col_i < 0 { col_i = N_CARDS - 1 }
      sfx("tick")
    }
    if button_pressed("down") {
      col_i += 1
      if col_i >= N_CARDS { col_i = 0 }
      sfx("tick")
    }
    if button_pressed("a") {
      if sv_owned[col_i] == 1 {
        let put = assignCard(col_i)
        saveAll()
        sfx("select")
        if put == 1 { toast(T("IN LINEUP", "W SKLADZIE"), 60) } else { toast(T("ON THE BENCH", "NA LAWCE"), 60) }
      } else {
        sfx("back")
        toast(T("NOT OWNED", "BRAK KARTY"), 60)
      }
    }
  } else {
    if button_pressed("a") {
      openPack()
    }
  }
}

# ---------------------------------------------------------------- reveal
function drawReveal() {
  sprite("bg", 0, 0)
  rect(0, 0, 160, 12, 4)
  rect(0, 12, 160, 1, 5)
  text(8, 4, T("NEW CARD ", "NOWA KARTA ") + snum(rv_i + 1) + "/3", 12)
  text(118, 4, T("COINS ", "MONETY ") + snum(sv_coins), 50)
  let id = rv_cards[rv_i]
  drawCardFull(39, 15, id, 82)
  rect(0, 102, 160, 18, 4)
  rect(0, 102, 160, 1, 5)
  if rv_dup[rv_i] == 1 {
    text(6, 105, T("DUPLICATE +", "DUPLIKAT +") + snum(dupCoins(c_rar[id])) + T(" COINS", " MONET"), 49)
  } else {
    text(6, 105, T("NEW IN COLLECTION!", "NOWA W KOLEKCJI!"), 15)
  }
  text(6, 112, T("A CONTINUE", "A DALEJ"), 3)
}

function updateReveal() {
  if button_pressed("a") or button_pressed("start") {
    if rv_i < 2 {
      rv_i += 1
      sfx("card")
    } else {
      screen = SCR_SQUAD
      sq_tab = 2
      sfx("select")
    }
  }
}

# ---------------------------------------------------------------- match helpers
let gk_h_t = 0
let gk_a_t = 0
let pause_n = 0

function statSpeed(v) { return 6.4 + v * 0.075 }

function stepAxis(cur, tgt, spd, dt) {
  let d = tgt - cur
  let st = spd * dt
  if d > st { return cur + st }
  if d < -st { return cur - st }
  return tgt
}

function carrierX() {
  if b_team == 0 { return hx[b_idx] }
  return axp[b_idx]
}
function carrierY() {
  if b_team == 0 { return hy[b_idx] }
  return ayp[b_idx]
}

function syncBall() {
  if b_mode == 0 {
    let cx = carrierX()
    let cy = carrierY()
    if b_team == 0 { bx = cx + 1.1 } else { bx = cx - 1.1 }
    by = cy + 0.6
    bz = 0.0
  }
}

function hCanPlay(i) {
  if h_card[i] == 2 { return 0 }
  if h_excl[i] > 0 { return 0 }
  return 1
}

function aCanPlay(i) {
  if a_card[i] == 2 { return 0 }
  if a_excl[i] > 0 { return 0 }
  return 1
}

function hExclNow() {
  let n = 0
  let i = 1
  while i < N_P {
    if h_excl[i] > 0 and h_card[i] != 2 { n += 1 }
    i += 1
  }
  return n
}

function aExclNow() {
  let n = 0
  let i = 1
  while i < N_P {
    if a_excl[i] > 0 and a_card[i] != 2 { n += 1 }
    i += 1
  }
  return n
}

function pickHomeActive() {
  let best = -1
  let bd = 99999.0
  let i = 1
  while i < N_P {
    if hCanPlay(i) == 1 {
      let dx = hx[i] - bx
      let dy = hy[i] - by
      let d = dx * dx + dy * dy
      if d < bd { bd = d; best = i }
    }
    i += 1
  }
  if best == -1 {
    if hCanPlay(0) == 1 { return 0 }
    return 1
  }
  return best
}

function anyHome() {
  let i = 1
  while i < N_P {
    if hCanPlay(i) == 1 { return i }
    i += 1
  }
  if hCanPlay(0) == 1 { return 0 }
  return 1
}

function anyAway() {
  let i = 1
  while i < N_P {
    if aCanPlay(i) == 1 { return i }
    i += 1
  }
  if aCanPlay(0) == 1 { return 0 }
  return 1
}

function say(s, t) {
  comm_s = s
  comm_t = t
}

function fitHome(i) {
  let id = h_cid[i]
  h_spd[i] = c_spd[id]
  h_pas[i] = c_pas[id]
  h_def[i] = c_def[id]
  if i == 0 { h_sht[0] = 30; h_sav = c_sav[id] } else { h_sht[i] = c_sht[id] }
}

function fillBench() {
  h_bench_n = 0
  let bi = 0
  while bi < N_B {
    let best = -1
    let bo = -1
    let c = 0
    while c < N_CARDS {
      if sv_owned[c] == 1 and inLineup(c) == 0 {
        let used = 0
        let q = 0
        while q < h_bench_n {
          if h_bench[q] == c { used = 1 }
          q += 1
        }
        if used == 0 and ovrOf(c) > bo {
          bo = ovrOf(c)
          best = c
        }
      }
      c += 1
    }
    if best != -1 {
      h_bench[h_bench_n] = best
      h_bench_n += 1
    }
    bi += 1
  }
}

function subHome(i) {
  let want = 0
  if i == 0 { want = 1 }
  let q = 0
  while q < h_bench_n {
    let id = h_bench[q]
    if c_pos[id] == want {
      h_cid[i] = id
      h_card[i] = 0
      h_exc[i] = 0
      h_excl[i] = 0
      fitHome(i)
      hx[i] = 6.0
      hy[i] = 15.0 + ((i % 3) - 1) * 5.0
      h_move[i] = 0
      let r = q
      while r < h_bench_n - 1 {
        h_bench[r] = h_bench[r + 1]
        r += 1
      }
      h_bench_n -= 1
      return 1
    }
    q += 1
  }
  return 0
}

function initMatchLineup() {
  let i = 0
  while i < N_P {
    h_cid[i] = sv_line[i]
    h_card[i] = 0
    h_exc[i] = 0
    h_excl[i] = 0
    a_card[i] = 0
    a_exc[i] = 0
    a_excl[i] = 0
    h_move[i] = 0
    a_move[i] = 0
    i += 1
  }
  i = 0
  while i < N_P {
    fitHome(i)
    i += 1
  }
  fillBench()
  h_yc = 0
  h_rc = 0
  a_yc = 0
  a_rc = 0
  m_pen = 0
  pen_ready = 0
  pen_t = 0
  pen_shot = 0
  let base = 39 + m_diff * 9 + m_opp_i * 2
  if base > 90 { base = 90 }
  a_spd[0] = base - 8
  a_sht[0] = 0
  a_pas[0] = base - 4
  a_def[0] = base - 10
  a_sav = base + 4
  if a_sav > 95 { a_sav = 95 }
  let k = 1
  while k < N_P {
    a_spd[k] = base + A_SPD_OFF[k - 1]
    a_sht[k] = base + A_SHT_OFF[k - 1]
    a_pas[k] = base + A_PAS_OFF[k - 1]
    a_def[k] = base + A_DEF_OFF[k - 1]
    k += 1
  }
  k = 0
  while k < N_P {
    a_spd[k] = clamp(a_spd[k], 24.0, 96.0)
    a_pas[k] = clamp(a_pas[k], 24.0, 96.0)
    a_def[k] = clamp(a_def[k], 24.0, 96.0)
    a_sht[k] = clamp(a_sht[k], 24.0, 96.0)
    k += 1
  }
  a_sht[0] = 0
}

function resetKickoff(who) {
  hx[0] = 4.6
  hy[0] = 15.0
  hx[1] = 42.0
  hy[1] = 15.0
  hx[2] = 32.0
  hy[2] = 6.0
  hx[3] = 32.0
  hy[3] = 24.0
  hx[4] = 42.0
  hy[4] = 6.0
  hx[5] = 42.0
  hy[5] = 24.0
  hx[6] = 32.0
  hy[6] = 15.0
  axp[0] = 67.4
  ayp[0] = 15.0
  axp[1] = 40.0
  ayp[1] = 15.0
  axp[2] = 40.0
  ayp[2] = 24.0
  axp[3] = 40.0
  ayp[3] = 6.0
  axp[4] = 30.0
  ayp[4] = 24.0
  axp[5] = 30.0
  ayp[5] = 15.0
  axp[6] = 30.0
  ayp[6] = 6.0
  kick_team = who
  b_mode = 0
  b_evt = 0
  bz = 0.0
  bvx = 0.0
  bvy = 0.0
  b_cool = 0
  charging = 0
  charge = 0.0
  m_pen = 0
  pen_ready = 0
  pen_t = 0
  pen_shot = 0
  m_clock = ATTACK_FRAMES
  steal_prot = 0
  if who == 0 { steal_prot = 60 }
  tack_cd_h = 0
  tack_cd_a = 70
  ai_shoot_cd = 70
  ai_pass_cd = 70
  gk_h_t = 0
  gk_a_t = 0
  if who == 0 {
    hx[1] = 35.5
    hy[1] = 15.0
    b_team = 0
    b_idx = 1
    active = 1
  } else {
    axp[1] = 36.5
    ayp[1] = 15.0
    b_team = 1
    b_idx = 1
    active = pickHomeActive()
  }
  syncBall()
}

function startMatch(mode, opp, diff, hs, as, quarter, time, clock, golden) {
  m_mode = mode
  m_opp_i = opp
  if m_opp_i < 0 { m_opp_i = 0 }
  if m_opp_i > 3 { m_opp_i = 3 }
  m_opp = CH_OPP[m_opp_i]
  m_opp_s = CH_OPP_SHORT[m_opp_i]
  if diff < 0 { diff = 0 }
  if diff > 3 { diff = 3 }
  if quarter < 1 { quarter = 1 }
  if quarter > 4 { quarter = 4 }
  m_diff = diff
  m_hs = hs
  m_as = as
  m_qtr = quarter
  m_time = time
  m_clock = ATTACK_FRAMES
  m_golden = golden
  ms_on = 0
  initMatchLineup()
  kick_team = 0
  if quarter == 2 or quarter == 4 { kick_team = 1 }
  paused = 0
  charging = 0
  charge = 0.0
  pause_i = 0
  screen = SCR_MATCH
  resetKickoff(kick_team)
  m_state = 0
  m_state_t = 80
  splash_t = 0
  say(T("KICK OFF - 30 S ATTACK CLOCK", "WYRZUT - ZEGAR ATAKU 30S"), 140)
}

function saveMatchState() {
  ms_on = 1
  ms_mode = m_mode
  ms_diff = m_diff
  ms_opp = m_opp_i
  ms_hs = m_hs
  ms_as = m_as
  ms_qtr = m_qtr
  ms_time = m_time
  ms_clock = ATTACK_FRAMES
  ms_golden = m_golden
  saveAll()
}

function resumeMatch() {
  if ms_on != 1 { return }
  let mode = ms_mode
  let opp = ms_opp
  let diff = ms_diff
  let hs = ms_hs
  let as = ms_as
  let quarter = ms_qtr
  let time = ms_time
  let clock = ms_clock
  let golden = ms_golden
  ms_on = 0
  startMatch(mode, opp, diff, hs, as, quarter, time, clock, golden)
  if golden == 1 { m_time = 0 }
  saveAll()
  sfx("whistle")
}

# ---------------------------------------------------------------- cards
function cardHome(i, kind) {
  if kind == 2 {
    h_card[i] = 2
    h_rc += 1
    if active == i { active = pickHomeActive() }
    sfx("card")
    say(T("RED CARD! ", "CZERWONA KARTKA! ") + c_short[h_cid[i]] + T(" IS OUT", " OPUSZCZA BASEN"), 200)
  } else {
    h_card[i] = 1
    h_yc += 1
    sfx("card")
    say(T("YELLOW CARD - ", "ZOLTA KARTKA - ") + c_short[h_cid[i]], 160)
  }
}

function cardAway(i, kind) {
  if kind == 2 {
    a_card[i] = 2
    a_rc += 1
    sfx("card")
    say(T("RED CARD! ", "CZERWONA KARTKA! ") + m_opp_s + " " + snum(i + 1) + T(" IS OUT", " OPUSZCZA BASEN"), 200)
  } else {
    a_card[i] = 1
    a_yc += 1
    sfx("card")
    say(T("YELLOW CARD - ", "ZOLTA KARTKA - ") + m_opp_s + " " + snum(i + 1), 160)
  }
}

# ---------------------------------------------------------------- exclusions, free throws, penalties
function excludeHome(i) {
  if h_exc[i] >= 2 {
    h_excl[i] = 0
    cardHome(i, 2)
    if subHome(i) == 1 {
      sfx("card")
      say(T("RED CARD - SUB: ", "CZERWONA - ZMIANA: ") + c_short[h_cid[i]], 220)
    }
    return 2
  }
  h_exc[i] += 1
  h_excl[i] = EXCL_FRAMES
  hx[i] = 1.0
  hy[i] = 27.6
  h_move[i] = 0
  if active == i { active = pickHomeActive() }
  sfx("card")
  say(T("EXCLUSION 20S - ", "WYKLUCZENIE 20S - ") + c_short[h_cid[i]], 200)
  return 1
}

function excludeAway(i) {
  if a_exc[i] >= 2 {
    a_excl[i] = 0
    cardAway(i, 2)
    a_exc[i] = 0
    a_card[i] = 0
    axp[i] = 66.0
    ayp[i] = 15.0 + ((i % 3) - 1) * 5.0
    say(T("RED CARD - SUB FOR ", "CZERWONA - ZMIANA W ") + m_opp_s, 220)
    return 2
  }
  a_exc[i] += 1
  a_excl[i] = EXCL_FRAMES
  axp[i] = 71.0
  ayp[i] = 2.4
  a_move[i] = 0
  sfx("card")
  say(T("EXCLUSION 20S - ", "WYKLUCZENIE 20S - ") + m_opp_s + " " + snum(i + 1), 200)
  return 1
}

function freeThrowHome(fx, fy) {
  let t = -1
  let bd = 99999.0
  let i = 1
  while i < N_P {
    if hCanPlay(i) == 1 {
      let dx = hx[i] - fx
      let dy = hy[i] - fy
      let d = dx * dx + dy * dy
      if d < bd { bd = d; t = i }
    }
    i += 1
  }
  if t == -1 {
    if hCanPlay(0) == 1 { t = 0 } else { return }
  }
  hx[t] = clamp(fx, 1.8, 66.8)
  hy[t] = clamp(fy, 1.4, 28.6)
  b_mode = 0
  b_evt = 0
  b_cool = 0
  b_team = 0
  b_idx = t
  bz = 0.0
  bvx = 0.0
  bvy = 0.0
  charging = 0
  charge = 0.0
  active = t
  steal_prot = 110
  let j = 1
  while j < N_P {
    if aCanPlay(j) == 1 {
      let ex = axp[j] - hx[t]
      let ey = ayp[j] - hy[t]
      let d = fsqrt(ex * ex + ey * ey)
      if d < 3.2 {
        let nx = -1.0
        let ny = 0.0
        if d > 0.01 { nx = ex / d; ny = ey / d }
        axp[j] = clamp(hx[t] + nx * 3.2, 1.4, 70.6)
        ayp[j] = clamp(hy[t] + ny * 3.2, 1.2, 28.8)
      }
    }
    j += 1
  }
  syncBall()
}

function freeThrowAway(fx, fy) {
  let t = -1
  let bd = 99999.0
  let i = 1
  while i < N_P {
    if aCanPlay(i) == 1 {
      let dx = axp[i] - fx
      let dy = ayp[i] - fy
      let d = dx * dx + dy * dy
      if d < bd { bd = d; t = i }
    }
    i += 1
  }
  if t == -1 {
    if aCanPlay(0) == 1 { t = 0 } else { return }
  }
  axp[t] = clamp(fx, 5.2, 70.4)
  ayp[t] = clamp(fy, 1.4, 28.6)
  b_mode = 0
  b_evt = 0
  b_cool = 0
  b_team = 1
  b_idx = t
  bz = 0.0
  bvx = 0.0
  bvy = 0.0
  charging = 0
  charge = 0.0
  active = pickHomeActive()
  steal_prot = 110
  let j = 1
  while j < N_P {
    if hCanPlay(j) == 1 {
      let ex = hx[j] - axp[t]
      let ey = hy[j] - ayp[t]
      let d = fsqrt(ex * ex + ey * ey)
      if d < 3.2 {
        let nx = 1.0
        let ny = 0.0
        if d > 0.01 { nx = ex / d; ny = ey / d }
        hx[j] = clamp(axp[t] + nx * 3.2, 1.8, 66.8)
        hy[j] = clamp(ayp[t] + ny * 3.2, 1.2, 28.8)
      }
    }
    j += 1
  }
  syncBall()
}

function awardPenalty(side) {
  m_pen = side
  m_state = 5
  m_state_t = 0
  pen_ready = 0
  pen_shot = 0
  pen_t = 70
  charging = 0
  charge = 0.0
  if side == 1 {
    say(T("PENALTY SHOT FOR MARLINS!", "RZUT KARNY DLA MARLINS!"), 220)
  } else {
    say(T("PENALTY SHOT FOR ", "RZUT KARNY DLA ") + m_opp_s + "!", 220)
  }
}

function setupHomePenalty() {
  let best = -1
  let bs = -1
  let i = 1
  while i < N_P {
    if hCanPlay(i) == 1 and h_sht[i] > bs {
      bs = h_sht[i]
      best = i
    }
    i += 1
  }
  if best == -1 {
    pen_ready = 0
    m_state = 0
    m_state_t = 60
    resetKickoff(0)
    say(T("NO TAKER - KICK OFF", "BRAK STRZELCA - WYRZUT"), 120)
    return
  }
  pen_idx = best
  hx[best] = 58.5
  hy[best] = 15.0
  h_move[best] = 0
  active = best
  b_mode = 0
  b_evt = 0
  b_team = 0
  b_idx = best
  charging = 0
  charge = 0.0
  aim_y = 15.0
  m_clock = ATTACK_FRAMES
  syncBall()
  pen_ready = 1
  sfx("tick")
  say(T("PENALTY - AIM UP/DOWN, HOLD B", "KARNY - CEL GORA/DOL, B"), 120)
}

function setupAwayPenalty() {
  let best = -1
  let bs = -1
  let i = 1
  while i < N_P {
    if aCanPlay(i) == 1 and a_sht[i] > bs {
      bs = a_sht[i]
      best = i
    }
    i += 1
  }
  if best == -1 {
    pen_ready = 0
    m_state = 0
    m_state_t = 60
    resetKickoff(1)
    say(T("NO TAKER - KICK OFF", "BRAK STRZELCA - WYRZUT"), 120)
    return
  }
  pen_idx = best
  axp[best] = 13.5
  ayp[best] = 15.0
  a_move[best] = 0
  b_mode = 0
  b_evt = 0
  b_team = 1
  b_idx = best
  m_clock = ATTACK_FRAMES
  syncBall()
  pen_ready = 2
  pen_t = 40
  say(T("PENALTY SHOT - ", "RZUT KARNY - ") + m_opp_s, 120)
}

function updatePenalty(dt) {
  if pen_ready == 0 {
    if pen_t > 0 {
      pen_t -= 1
      return
    }
    if m_pen == 1 { setupHomePenalty() } else { setupAwayPenalty() }
    return
  }
  if pen_ready == 1 {
    if charging == 0 and button_pressed("b") {
      charging = 1
      charge = 0.0
      aim_y = 15.0
    }
    if charging == 1 {
      charge += dt * 1.6
      if charge > 1.0 { charge = 1.0 }
      if button("up") { aim_y -= 8.5 * dt }
      if button("down") { aim_y += 8.5 * dt }
      aim_y = clamp(aim_y, 10.0, 20.0)
      if button_released("b") {
        let pw = charge
        charging = 0
        charge = 0.0
        pen_ready = 0
        pen_shot = 1
        m_state = 1
        homeShoot(pw)
      }
    }
    return
  }
  if pen_ready == 2 {
    if pen_t > 0 {
      pen_t -= 1
      return
    }
    pen_ready = 0
    pen_shot = 1
    m_state = 1
    aiShoot(pen_idx)
  }
}

# ---------------------------------------------------------------- passing
function homePass() {
  let from = active
  if b_mode != 0 or b_team != 0 { return }
  let best = -1
  let bs = -9999.0
  let i = 0
  while i < N_P {
    if i != from and hCanPlay(i) == 1 {
      let fwd = 0.0
      if from == 0 { fwd = hx[i] * 0.5 } else { fwd = hx[i] - hx[from] }
      let dx = hx[i] - hx[from]
      let dy = hy[i] - hy[from]
      let d = fsqrt(dx * dx + dy * dy)
      let sc = fwd * 1.5 - d * 0.6 + random(0, 2)
      if sc > bs { bs = sc; best = i }
    }
    i += 1
  }
  if best == -1 {
    gk_h_t = 0
    return
  }
  b_mode = 1
  b_evt = 1
  b_team = 0
  b_idx = best
  b_recv = best
  b_int = 0
  charging = 0
  charge = 0.0
  active = best
  # can an opponent cut the pass out? roll at the start of the pass
  let mx = (bx + hx[best]) * 0.5
  let my = (by + hy[best]) * 0.5
  let j = 1
  while j < N_P {
    if aCanPlay(j) == 1 {
      let ex = axp[j] - mx
      let ey = ayp[j] - my
      if ex * ex + ey * ey < 14.0 and random(0, 1) < 0.32 { b_int = 1 }
    }
    j += 1
  }
  sfx("pass")
}

function aiPass(from) {
  if b_mode != 0 or b_team != 1 { return }
  let best = -1
  if from == 0 {
    let bxv = 999.0
    let k = 1
    while k < N_P {
      if aCanPlay(k) == 1 and axp[k] < bxv {
        bxv = axp[k]
        best = k
      }
      k += 1
    }
  } else {
    let bs = 9999.0
    let k = 1
    while k < N_P {
      if k != from and aCanPlay(k) == 1 {
        let dx = axp[k] - axp[from]
        let dy = ayp[k] - ayp[from]
        let d = fsqrt(dx * dx + dy * dy)
        let sc = axp[k] + d * 0.35
        if sc < bs { bs = sc; best = k }
      }
      k += 1
    }
    if best == -1 and aCanPlay(0) == 1 { best = 0 }
  }
  if best == -1 { return }
  b_mode = 1
  b_evt = 1
  b_team = 1
  b_idx = best
  b_recv = best
  b_int = 0
  let mx = (bx + axp[best]) * 0.5
  let my = (by + ayp[best]) * 0.5
  let j = 1
  while j < N_P {
    if hCanPlay(j) == 1 {
      let ex = hx[j] - mx
      let ey = hy[j] - my
      if ex * ex + ey * ey < 14.0 and random(0, 1) < 0.28 { b_int = 1 }
    }
    j += 1
  }
  ai_pass_cd = 80
  sfx("pass")
}

function updatePassBall(dt) {
  let tx = 0.0
  let ty = 0.0
  if b_team == 0 {
    tx = hx[b_recv]
    ty = hy[b_recv]
  } else {
    tx = axp[b_recv]
    ty = ayp[b_recv]
  }
  let dx = tx - bx
  let dy = ty - by
  let d = fsqrt(dx * dx + dy * dy)
  let spd = 30.0
  if d > 0.01 {
    bx += dx / d * spd * dt
    by += dy / d * spd * dt
  }
  bx = clamp(bx, 1.0, 71.0)
  by = clamp(by, 1.0, 29.0)
  bz = 0.3
  if b_int == 1 {
    let o = 1 - b_team
    let i = 0
    while i < N_P {
      let ox = 0.0
      let oy = 0.0
      let ok = 1
      if o == 0 {
        ox = hx[i]
        oy = hy[i]
        if hCanPlay(i) != 1 { ok = 0 }
      } else {
        ox = axp[i]
        oy = ayp[i]
        if aCanPlay(i) != 1 { ok = 0 }
      }
      if ok == 1 {
        let ex = ox - bx
        let ey = oy - by
        if ex * ex + ey * ey < 2.4 {
          b_mode = 0
          b_evt = 0
          b_team = o
          b_idx = i
          bz = 0.0
          m_clock = ATTACK_FRAMES
          charging = 0
          charge = 0.0
          if o == 1 { active = pickHomeActive() }
          syncBall()
          sfx("steal")
          say(T("INTERCEPTED!", "PRZECHWYT!"), 100)
          return
        }
      }
      i += 1
    }
  }
  if d < 1.8 {
    b_mode = 0
    b_evt = 0
    b_idx = b_recv
    bz = 0.0
    if b_team == 0 { active = b_recv }
    syncBall()
  }
}

# ---------------------------------------------------------------- tackling
function homeTackle() {
  if tack_cd_h > 0 { return }
  if steal_prot > 0 { return }
  let i = active
  if i == 0 { return }
  if hCanPlay(i) != 1 { return }
  if b_mode != 0 or b_team != 1 { return }
  if b_idx == 0 { return }
  let dx = axp[b_idx] - hx[i]
  let dy = ayp[b_idx] - hy[i]
  if dx * dx + dy * dy > 9.5 { return }
  tack_cd_h = 45
  let p = 0.30 + (h_def[i] - a_pas[b_idx]) * 0.01
  p = clamp(p, 0.08, 0.72)
  let r = random(0, 1)
  if r < p {
    b_team = 0
    b_idx = i
    b_mode = 0
    b_evt = 0
    charging = 0
    charge = 0.0
    m_clock = ATTACK_FRAMES
    syncBall()
    sfx("steal")
    say(T("BALL WON!", "ODEBRANA PILKA!"), 80)
    return
  }
  if r < p + 0.30 {
    sfx("whistle")
    let fx = axp[b_idx]
    let fy = ayp[b_idx]
    if fx < 13.5 and random(0, 1) < 0.55 {
      awardPenalty(2)
      return
    }
    let rc = random(0, 1)
    let ex = 0
    if h_card[i] == 1 {
      if rc < 0.50 { ex = 1 }
    } else {
      if rc < 0.28 { ex = 1 } else if rc < 0.42 { cardHome(i, 1) }
    }
    if ex == 1 {
      excludeHome(i)
      freeThrowAway(fx, fy)
      m_clock = ATTACK_RESET
    } else {
      freeThrowAway(fx, fy)
      if h_card[i] != 1 { say(T("FOUL - FREE THROW ", "FAUL - RZUT WOLNY ") + m_opp_s, 120) }
    }
  } else {
    say(T("MISSED TACKLE", "NIEUDANY ODBIOR"), 60)
  }
}

function awayTackle(i) {
  if steal_prot > 0 { return }
  if aCanPlay(i) != 1 { return }
  let carrier = b_idx
  if hCanPlay(carrier) != 1 { return }
  tack_cd_a = 50
  let p = 0.17 + (a_def[i] - h_pas[carrier]) * 0.009
  p = clamp(p, 0.06, 0.62)
  let r = random(0, 1)
  if r < p {
    b_team = 1
    b_idx = i
    b_mode = 0
    b_evt = 0
    charging = 0
    charge = 0.0
    m_clock = ATTACK_FRAMES
    active = pickHomeActive()
    syncBall()
    sfx("steal")
    say(T("TACKLED!", "ODEBRANA!"), 80)
    return
  }
  if r < p + 0.22 {
    sfx("whistle")
    let fx = hx[carrier]
    let fy = hy[carrier]
    if fx > 58.5 and random(0, 1) < 0.55 {
      awardPenalty(1)
      return
    }
    let rc = random(0, 1)
    let ex = 0
    if a_card[i] == 1 {
      if rc < 0.42 { ex = 1 }
    } else {
      if rc < 0.20 { ex = 1 } else if rc < 0.34 { cardAway(i, 1) }
    }
    if ex == 1 {
      excludeAway(i)
      freeThrowHome(fx, fy)
      m_clock = ATTACK_RESET
    } else {
      freeThrowHome(fx, fy)
      if a_card[i] != 1 { say(T("FOUL - FREE THROW MARLINS", "FAUL - RZUT WOLNY MARLINS"), 120) }
    }
  }
}

# ---------------------------------------------------------------- shooting
function homeShoot(power) {
  if b_mode != 0 or b_team != 0 { return }
  let i = active
  if i == 0 { return }
  let dist = 68.6 - hx[i]
  let ty = aim_y
  let nd = 999.0
  let k = 1
  while k < N_P {
    if a_card[k] != 2 {
      let ddx = axp[k] - hx[i]
      let ddy = ayp[k] - hy[i]
      let dd = ddx * ddx + ddy * ddy
      if dd < nd { nd = dd }
    }
    k += 1
  }
  let press = 0.0
  if nd < 16.0 { press = (16.0 - nd) / 16.0 }
  let isPen = pen_shot
  pen_shot = 0
  let err = (100 - h_sht[i]) * 0.04 * (1.0 + press * 0.9) * (1.25 - power * 0.45) + 0.25
  if isPen == 1 { err = err * 0.65 }
  ty = ty + (random(0, 1) - 0.5) * 2.0 * err
  let onT = 1
  if ty < 12.0 or ty > 18.0 { onT = 0 }
  let saveP = a_sav / (a_sav + h_sht[i] * (0.9 + power * 0.5))
  let corner = iabs(ty - 15.0) / 3.0
  saveP = saveP - corner * 0.07 * (0.5 + power * 0.5)
  saveP = saveP + clamp((dist - 16.0) / 110.0, 0.0, 0.14)
  saveP = saveP - power * 0.10 - press * 0.05
  saveP = clamp(saveP, 0.10, 0.86)
  if isPen == 1 { saveP = saveP * 0.40 + 0.04 }
  if aExclNow() > 0 { saveP = saveP - 0.10 }
  saveP = clamp(saveP, 0.04, 0.86)
  b_sh_res = 0
  if onT == 0 { b_sh_res = 2 }
  else if random(0, 1) < saveP { b_sh_res = 1 }
  if b_sh_res == 2 {
    if ty < 12.0 { ty = 10.2 } else if ty > 18.0 { ty = 19.8 }
  }
  b_mode = 2
  b_evt = 2
  b_sh_team = 0
  b_sh_t = 0
  b_sh_dur = 14 + dist * 0.45
  if b_sh_dur > 42 { b_sh_dur = 42 }
  b_sh_x0 = hx[i]
  b_sh_y0 = hy[i]
  b_sh_ty = ty
  b_sh_gx = 68.6
  b_sh_pow = power
  sfx("shot")
  if power > 0.75 { say(T("WHAT A SHOT!", "CO ZA STRZAL!"), 70) }
  else { say(T("SHOT!", "STRZAL!"), 60) }
}

function aiShoot(i) {
  let dist = axp[i] - 3.4
  let gk_y = hy[0]
  let ty = 13.2
  if gk_y > 15.0 { ty = 16.8 }
  if gk_y > 17.0 { ty = 12.6 }
  if gk_y < 13.0 { ty = 17.4 }
  let isPen = pen_shot
  pen_shot = 0
  let err = (100 - a_sht[i]) * 0.045
  if isPen == 1 { err = err * 0.65 }
  ty = ty + (random(0, 1) - 0.5) * err * 2.0
  let onT = 1
  if ty < 12.0 or ty > 18.0 { onT = 0 }
  let saveP = h_sav / (h_sav + a_sht[i] * 1.15)
  let corner = iabs(ty - 15.0) / 3.0
  saveP = saveP - corner * 0.06 + clamp((dist - 14.0) / 100.0, 0.0, 0.10)
  saveP = clamp(saveP, 0.12, 0.85)
  if isPen == 1 { saveP = saveP * 0.40 + 0.04 }
  if hExclNow() > 0 { saveP = saveP + 0.10 }
  saveP = clamp(saveP, 0.04, 0.85)
  b_sh_res = 0
  if onT == 0 { b_sh_res = 2 }
  else if random(0, 1) < saveP { b_sh_res = 1 }
  if b_sh_res == 2 {
    if ty < 12.0 { ty = 10.2 } else { ty = 19.8 }
  }
  b_mode = 2
  b_evt = 2
  b_sh_team = 1
  b_sh_t = 0
  b_sh_dur = 16 + rndInt(0, 16)
  b_sh_x0 = axp[i]
  b_sh_y0 = ayp[i]
  b_sh_ty = ty
  b_sh_gx = 3.4
  b_sh_pow = 0.6
  ai_shoot_cd = 100
  charging = 0
  sfx("shot")
  say(m_opp_s + T(" SHOOTS!", " STRZELA!"), 70)
}

function updateShotBall(dt) {
  b_sh_t += 1
  let t = b_sh_t / b_sh_dur
  if t > 1.0 { t = 1.0 }
  bx = b_sh_x0 + (b_sh_gx - b_sh_x0) * t
  by = b_sh_y0 + (b_sh_ty - b_sh_y0) * t
  bz = 4.0 * 2.6 * t * (1.0 - t) + 0.6
  if b_sh_t >= b_sh_dur { resolveShot() }
}

function resolveShot() {
  let res = b_sh_res
  let team = b_sh_team
  b_mode = 0
  b_evt = 0
  bz = 0.0
  m_clock = ATTACK_RESET
  if res == 0 {
    goal_team = team
    m_state = 2
    m_state_t = 140
    splash_t = 30
    splash_x = b_sh_gx
    splash_y = b_sh_ty
    sfx("goal")
    if team == 0 {
      m_hs += 1
      sv_goals += 1
      goal_by = c_name[h_cid[b_idx]]
      say(T("GOAL! ", "GOL! ") + c_short[h_cid[b_idx]] + "!", 300)
    } else {
      m_as += 1
      goal_by = m_opp_s
      say(T("GOAL FOR ", "GOL DLA ") + m_opp_s, 300)
    }
    return
  }
  let to = 1 - team
  b_team = to
  b_idx = 0
  charging = 0
  charge = 0.0
  if team == 0 {
    active = pickHomeActive()
    gk_a_t = 0
  } else {
    active = 0
    gk_h_t = 0
  }
  if res == 1 {
    sfx("save")
    if team == 0 { say(T("SAVED BY THE KEEPER!", "BRAMKARZ BRONI!"), 110) }
    else { say(T("WHAT A SAVE!", "CO ZA OBRONA!"), 110) }
  } else {
    sfx("splash")
    if team == 0 { say(T("WIDE OF THE GOAL!", "NIE W BRAMKE!"), 110) }
    else { say(T("OFF TARGET!", "NIE CELNIE!"), 110) }
  }
  steal_prot = 35
  syncBall()
}

# ---------------------------------------------------------------- AI movement
function moveHomeAI(dt) {
  let i = 1
  while i < N_P {
    if hCanPlay(i) != 1 or i == active {
      if hCanPlay(i) != 1 { h_move[i] = 0 }
    } else {
      let tx = 30.0
      let ty = 15.0
      let sp = statSpeed(h_spd[i])
      if b_mode == 0 and b_team == 0 {
        let hb = b_idx
        if hb != 0 and hx[hb] > 52.0 {
          tx = FA_X[i - 1]
          ty = FA_Y[i - 1]
        } else {
          tx = FB_X[i - 1]
          ty = FB_Y[i - 1]
        }
      } else if b_mode == 0 and b_team == 1 {
        if b_idx == 0 {
          tx = FD_X[i - 1]
          ty = FD_Y[i - 1]
        } else if aCanPlay(i) == 1 {
          tx = axp[i] - 6.0
          ty = ayp[i] + 3.5
          if tx < 6.0 { tx = 6.0 }
          if tx > 64.0 { tx = 64.0 }
          if ty < 3.0 { ty = 3.0 }
          if ty > 27.0 { ty = 27.0 }
        } else {
          tx = 24.0
          ty = 15.0 + DEF_Y[i - 1] * 1.6
        }
      } else if b_mode == 1 {
        tx = bx
        ty = by
      } else {
        tx = hx[i]
        ty = hy[i]
        sp = 0.0
      }
      let oldx = hx[i]
      let oldy = hy[i]
      hx[i] = stepAxis(hx[i], tx, sp, dt)
      hy[i] = stepAxis(hy[i], ty, sp, dt)
      hx[i] = clamp(hx[i], 1.6, 64.0)
      hy[i] = clamp(hy[i], 1.2, 28.8)
      if iabs(hx[i] - oldx) + iabs(hy[i] - oldy) > 0.01 { h_move[i] = 1 } else { h_move[i] = 0 }
    }
    i += 1
  }
  if active != 0 and hCanPlay(0) == 1 {
    let gy = 15.0
    if b_mode == 0 {
      if b_team == 0 { gy = hy[b_idx] } else { gy = by }
    } else {
      gy = by
    }
    gy = 15.0 + (gy - 15.0) * 0.55
    gy = clamp(gy, 11.5, 18.5)
    hy[0] = stepAxis(hy[0], gy, 8.0, dt)
    hx[0] = stepAxis(hx[0], 4.6, 6.0, dt)
  }
}

function moveAwayAI(dt) {
  let i = 1
  while i < N_P {
    if aCanPlay(i) != 1 {
      a_move[i] = 0
    } else {
      let sp = statSpeed(a_spd[i])
      let tx = 40.0
      let ty = 15.0
      let carrying = 0
      if b_mode == 0 and b_team == 1 and b_idx == i {
        carrying = 1
        tx = 2.0
        ty = 15.0 + (ayp[i] - 15.0) * 0.3
        let nd = 999.0
        let k = 0
        while k < N_P {
          if hCanPlay(k) == 1 {
            let ddx = axp[i] - hx[k]
            let ddy = ayp[i] - hy[k]
            let dd = ddx * ddx + ddy * ddy
            if dd < nd { nd = dd }
          }
          k += 1
        }
        if nd < 6.5 {
          if hy[1] < ayp[i] { ty = ayp[i] + 6.0 } else { ty = ayp[i] - 6.0 }
          if ty < 3.0 { ty = 3.0 }
          if ty > 27.0 { ty = 27.0 }
        }
        let up = 0
        if hExclNow() > 0 { up = 1 }
        if axp[i] < 27.5 and ai_shoot_cd <= 0 {
          if axp[i] < 13.0 or random(0, 1) < 0.045 + up * 0.05 {
            aiShoot(i)
            return
          }
        }
        if ai_pass_cd <= 0 and nd < 13.0 and random(0, 1) < 0.06 + up * 0.03 {
          aiPass(i)
          return
        }
      } else if b_mode == 0 and b_team == 1 {
        if b_idx == 0 or axp[b_idx] < 20.0 {
          tx = 72.0 - FA_X[i - 1]
          ty = FA_Y[i - 1]
        } else {
          tx = 72.0 - FB_X[i - 1]
          ty = FB_Y[i - 1]
        }
        if tx < 5.4 { tx = 5.4 }
      } else if b_mode == 0 and b_team == 0 {
        if b_idx == 0 {
          tx = 72.0 - FD_X[i - 1]
          ty = FD_Y[i - 1]
        } else {
          let best = -1
          let bd = 99999.0
          let k = 1
          while k < N_P {
            if aCanPlay(k) == 1 {
              let ddx = axp[k] - hx[b_idx]
              let ddy = ayp[k] - hy[b_idx]
              let dd = ddx * ddx + ddy * ddy
              if dd < bd { bd = dd; best = k }
            }
            k += 1
          }
          if best == i {
            tx = hx[b_idx]
            ty = hy[b_idx]
            if bd < 5.2 and tack_cd_a <= 0 and steal_prot <= 0 and b_idx != 0 {
              awayTackle(i)
              return
            }
          } else if hCanPlay(i) == 1 {
            tx = hx[i] + 6.0
            ty = hy[i] - 3.5
            if tx > 66.0 { tx = 66.0 }
            if tx < 5.4 { tx = 5.4 }
            if ty < 3.0 { ty = 3.0 }
            if ty > 27.0 { ty = 27.0 }
          } else {
            tx = 40.0
            ty = 15.0 + DEF_Y[i - 1] * 1.6
          }
        }
      } else if b_mode == 1 {
        tx = bx
        ty = by
      } else if b_mode == 2 {
        tx = axp[i]
        ty = ayp[i]
        sp = 0.0
      } else {
        tx = axp[b_idx] - 14.0
        ty = 15.0
      }
      let oldx = axp[i]
      let oldy = ayp[i]
      axp[i] = stepAxis(axp[i], tx, sp, dt)
      ayp[i] = stepAxis(ayp[i], ty, sp, dt)
      axp[i] = clamp(axp[i], 1.4, 70.6)
      ayp[i] = clamp(ayp[i], 1.2, 28.8)
      if carrying == 0 and axp[i] < 5.2 { axp[i] = 5.2 }
      if iabs(axp[i] - oldx) + iabs(ayp[i] - oldy) > 0.01 { a_move[i] = 1 } else { a_move[i] = 0 }
    }
    i += 1
  }
  # away keeper patrols the goal line
  let gy = 15.0
  if b_mode == 0 {
    if b_team == 1 and b_idx != 0 { gy = ayp[b_idx] } else { gy = by }
  } else {
    gy = by
  }
  gy = 15.0 + (gy - 15.0) * 0.55
  gy = clamp(gy, 11.5, 18.5)
  ayp[0] = stepAxis(ayp[0], gy, 8.0, dt)
  axp[0] = 67.4
}

function updateMatch(dt) {
  if paused == 1 {
    updatePause()
    return
  }
  if button_pressed("start") or button_pressed("select") {
    openPause()
    return
  }
  if comm_t > 0 {
    if comm_t < 90000 { comm_t -= 1 }
  }
  if splash_t > 0 { splash_t -= 1 }
  if m_state == 5 {
    updatePenalty(dt)
    return
  }
  if m_state == 3 {
    if button_pressed("a") or button_pressed("start") or button_pressed("select") {
      m_qtr += 1
      if m_qtr > 4 { m_qtr = 4 }
      m_state = 0
      m_state_t = 70
      m_time = QUARTER_FRAMES
      resetKickoff(1 - kick_team)
      say(T("QUARTER ", "KWARTA ") + snum(m_qtr), 120)
      sfx("whistle")
    }
    return
  }
  if m_state == 4 {
    if button_pressed("a") or button_pressed("start") or button_pressed("select") {
      finishMatch()
    }
    return
  }
  if m_state == 0 {
    m_state_t -= 1
    if m_state_t <= 0 { m_state = 1 }
    return
  }
  if m_state == 2 {
    m_state_t -= 1
    if m_state_t <= 0 {
      m_state = 0
      m_state_t = 55
      resetKickoff(1 - goal_team)
    }
    return
  }
  # live play
  if m_golden == 0 {
    m_time -= 1
    if m_time <= 0 {
      endQuarter()
      return
    }
  }
  m_clock -= 1
  if m_clock <= 0 {
    shotClockViolation()
    return
  }
  if tack_cd_h > 0 { tack_cd_h -= 1 }
  if tack_cd_a > 0 { tack_cd_a -= 1 }
  if steal_prot > 0 { steal_prot -= 1 }
  if b_cool > 0 { b_cool -= 1 }
  if ai_shoot_cd > 0 { ai_shoot_cd -= 1 }
  if ai_pass_cd > 0 { ai_pass_cd -= 1 }
  let et = 0
  while et < N_P {
    if h_excl[et] > 0 {
      h_excl[et] -= 1
      if h_excl[et] == 0 {
        hx[et] = 6.0
        hy[et] = 15.0 + ((et % 3) - 1) * 5.0
        say(T("BACK IN PLAY - ", "POWROT - ") + c_short[h_cid[et]], 80)
      }
    }
    if a_excl[et] > 0 {
      a_excl[et] -= 1
      if a_excl[et] == 0 {
        axp[et] = 66.0
        ayp[et] = 15.0 + ((et % 3) - 1) * 5.0
      }
    }
    et += 1
  }
  if b_mode == 2 {
    updateShotBall(dt)
    return
  }
  let homeBall = 0
  if b_mode == 0 and b_team == 0 { homeBall = 1 }
  if homeBall == 1 {
    active = b_idx
  } else {
    if hCanPlay(active) != 1 { active = pickHomeActive() }
    if active == 0 and b_mode == 0 and b_team == 0 { active = b_idx }
  }
  # input
  let ix = 0
  let iy = 0
  if button("left") { ix -= 1 }
  if button("right") { ix += 1 }
  if button("up") { iy -= 1 }
  if button("down") { iy += 1 }
  if charging == 1 { ix = 0; iy = 0 }
  # switch player in defence
  if homeBall == 0 and b_mode == 0 {
    if button_pressed("b") {
      let nxt = -1
      let k = 1
      while k < N_P and nxt == -1 {
        let cand = active + k
        if cand >= N_P { cand -= N_P }
        if cand != 0 and hCanPlay(cand) == 1 { nxt = cand }
        k += 1
      }
      if nxt != -1 {
        active = nxt
        sfx("tick")
      }
    }
  }
  # controlled player movement
  let sp = statSpeed(h_spd[active])
  if charging > 0 { sp = sp * 0.45 }
  if ix != 0 or iy != 0 {
    let vx = ix + iy
    let vy = iy - ix
    if ix != 0 and iy != 0 {
      vx = vx * 0.7071
      vy = vy * 0.7071
    }
    hx[active] += vx * sp * dt
    hy[active] += vy * sp * dt
    h_move[active] = 1
  } else {
    h_move[active] = 0
  }
  if active == 0 {
    hx[0] = clamp(hx[0], 1.6, 24.0)
  } else {
    hx[active] = clamp(hx[active], 1.6, 70.4)
    let carry = 0
    if b_mode == 0 and b_team == 0 and b_idx == active { carry = 1 }
    if carry == 0 and hx[active] > 66.8 { hx[active] = 66.8 }
  }
  hy[active] = clamp(hy[active], 1.2, 28.8)

  # pass from the ball carrier
  if homeBall == 1 {
    if button_pressed("a") {
      homePass()
    } else if active == 0 {
      gk_h_t += 1
      if gk_h_t > 220 {
        gk_h_t = 0
        homePass()
        if b_mode != 1 {
          b_team = 1
          b_idx = 0
          if aCanPlay(1) == 1 { b_idx = 1 }
          m_clock = ATTACK_FRAMES
          active = pickHomeActive()
          syncBall()
        }
      }
    }
  }

  if b_mode == 0 and b_team == 0 {
    if active != 0 {
      if charging == 0 and button_pressed("b") {
        charging = 1
        charge = 0.0
        aim_y = 15.0 + (hy[active] - 15.0) * 0.18
        aim_y = clamp(aim_y, 13.0, 17.0)
      }
      if charging == 1 {
        charge += dt * 1.6
        if charge > 1.0 { charge = 1.0 }
        if button("up") { aim_y -= 8.5 * dt }
        if button("down") { aim_y += 8.5 * dt }
        aim_y = clamp(aim_y, 10.0, 20.0)
        if button_released("b") {
          let pw = charge
          charging = 0
          charge = 0.0
          homeShoot(pw)
        }
      }
    }
  } else {
    charging = 0
    charge = 0.0
    if b_mode == 0 and b_team == 1 and button_pressed("a") and steal_prot <= 0 {
      homeTackle()
    }
  }

  # AI
  moveHomeAI(dt)
  moveAwayAI(dt)

  # away keeper releases the ball quickly
  if b_mode == 0 and b_team == 1 and b_idx == 0 {
    gk_a_t += 1
    if gk_a_t >= 32 {
      gk_a_t = 0
      aiPass(0)
      if b_mode != 1 {
        b_team = 0
        b_idx = pickHomeActive()
        m_clock = ATTACK_FRAMES
        active = b_idx
        syncBall()
      }
    }
  } else {
    gk_a_t = 0
  }

  # ball
  if b_mode == 1 {
    updatePassBall(dt)
  } else if b_mode == 0 {
    syncBall()
  }
}

function endQuarter() {
  sfx("buzzer")
  charging = 0
  charge = 0.0
  if m_qtr < 4 {
    m_state = 3
    m_state_t = 0
    if m_qtr == 2 {
      say(T("HALF TIME", "PRZERWA"), 99999)
    } else {
      say(T("END OF QUARTER ", "KONIEC KWARTY ") + snum(m_qtr), 99999)
    }
  } else {
    if m_hs == m_as and m_mode == 0 and m_golden == 0 {
      m_golden = 1
      m_time = 0
      resetKickoff(0)
      m_state = 0
      m_state_t = 80
      say(T("GOLDEN GOAL - NEXT GOAL WINS", "ZLOTA BRAMKA - NASTEPNY GOL WYGRYWA"), 200)
    } else {
      m_state = 4
      m_state_t = 0
      say(T("FULL TIME", "KONIEC MECZU"), 99999)
    }
  }
}

function shotClockViolation() {
  sfx("whistle")
  let to = 1 - b_team
  b_mode = 0
  b_evt = 0
  b_team = to
  b_idx = 1
  if to == 0 { b_idx = anyHome() } else { b_idx = anyAway() }
  m_clock = ATTACK_FRAMES
  charging = 0
  charge = 0.0
  steal_prot = 30
  if to == 0 { active = b_idx } else { active = pickHomeActive() }
  syncBall()
  say(T("30S ATTACK - TURNOVER", "AK 30S - PILKA DLA RYWALA"), 150)
}

function finishMatch() {
  let outcome = 0
  if m_hs > m_as { outcome = 2 }
  else if m_hs == m_as { outcome = 1 }
  res_outcome = outcome
  res_mode = m_mode
  res_hs = m_hs
  res_as = m_as
  res_opp = m_opp
  res_opp_s = m_opp_s
  res_opp_x = 54
  if m_opp_i == 1 { res_opp_x = 60 }
  if m_opp_i == 2 { res_opp_x = 60 }
  if m_opp_i == 3 { res_opp_x = 48 }
  res_t = 0
  res_promoted = 0
  res_coins = 0
  if m_mode == 0 {
    if outcome == 2 {
      res_coins = 100 + m_opp_i * 50
      if sv_ch < 4 and m_opp_i == sv_ch {
        sv_ch += 1
        res_promoted = 1
      }
    }
  } else {
    if outcome == 2 { res_coins = 60 + m_diff * 30 }
    else if outcome == 1 { res_coins = 20 }
    else { res_coins = 10 }
  }
  sv_coins += res_coins
  if outcome == 2 {
    sv_wins += 1
    let margin = m_hs - m_as
    if margin > sv_best_margin or (margin == sv_best_margin and m_as < sv_best_ga) {
      sv_best_margin = margin
      sv_best_gf = m_hs
      sv_best_ga = m_as
    }
    sfx("win")
  } else if outcome == 1 {
    sfx("cheer")
  } else {
    sfx("lose")
  }
  ms_on = 0
  saveAll()
  screen = SCR_RESULT
}

# ---------------------------------------------------------------- pause
function openPause() {
  paused = 1
  pause_i = 0
  sfx("select")
}

function updatePause() {
  if button_pressed("up") {
    pause_i -= 1
    if pause_i < 0 { pause_i = 2 }
    sfx("tick")
  }
  if button_pressed("down") {
    pause_i += 1
    if pause_i > 2 { pause_i = 0 }
    sfx("tick")
  }
  if button_pressed("start") or button_pressed("select") or button_pressed("b") {
    paused = 0
    sfx("back")
    return
  }
  if button_pressed("a") {
    if pause_i == 0 {
      paused = 0
      sfx("select")
    } else if pause_i == 1 {
      saveMatchState()
      paused = 0
      screen = SCR_MENU
      menu_i = 0
      buildMenu()
      toast(T("MATCH SAVED", "MECZ ZAPISANY"), 90)
      sfx("select")
    } else {
      saveMatchState()
      paused = 0
      screen = SCR_QUIT
      prev_screen = SCR_MATCH
      quit_i = 0
      sfx("select")
    }
  }
}

# ---------------------------------------------------------------- match drawing
function flr(x) {
  let m = x % 1
  if m < 0 { m += 1 }
  return x - m
}

function ceilN(x) {
  let v = x - (x % 1)
  if v < x { return v + 1 }
  return v
}

function drawMatchFrame() {
  sprite("bg", 0, 0)

  # aiming marker at the away goal while charging a shot
  if (charging == 1 or pen_ready == 1) and screen == SCR_MATCH and paused == 0 {
    let gx = flr(isoX(68.6, aim_y))
    let gy = flr(isoY(68.6, aim_y))
    rect(gx - 1, gy - 2, 3, 4, 12)
    rect(gx - 2, gy - 1, 5, 2, 12)
    rect(gx, gy - 1, 1, 2, 2)
  }

  # marker under the active home player
  let mxs = flr(isoX(hx[active], hy[active]))
  let mys = flr(isoY(hx[active], hy[active]))
  sprite("marker", mxs - 7, mys - 3)

  # depth-sorted entities: home players, away players, ball
  let ek = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]
  let ei = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]
  let ed = [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0]
  let n = 0
  let i = 0
  while i < N_P {
    if h_card[i] != 2 {
      ek[n] = 0
      ei[n] = i
      ed[n] = hx[i] + hy[i]
      n += 1
    }
    if a_card[i] != 2 {
      ek[n] = 1
      ei[n] = i
      ed[n] = axp[i] + ayp[i]
      n += 1
    }
    i += 1
  }
  ek[n] = 2
  ei[n] = 0
  ed[n] = bx + by + 0.2
  n += 1

  # insertion sort by depth (small list)
  let a = 1
  while a < n {
    let tk = ek[a]
    let ti = ei[a]
    let td = ed[a]
    let b = a - 1
    let go = 1
    while b >= 0 and go == 1 {
      if ed[b] > td {
        ek[b + 1] = ek[b]
        ei[b + 1] = ei[b]
        ed[b + 1] = ed[b]
        b -= 1
      } else {
        go = 0
      }
    }
    ek[b + 1] = tk
    ei[b + 1] = ti
    ed[b + 1] = td
    a += 1
  }

  let e = 0
  while e < n {
    let k = ek[e]
    let idx = ei[e]
    if k == 0 {
      let sx = flr(isoX(hx[idx], hy[idx]))
      let sy = flr(isoY(hx[idx], hy[idx]))
      if idx == 0 {
        let nm = "hk0"
        if splash_t > 0 { nm = "hk1" }
        sprite(nm, sx - 4, sy - 7)
      } else {
        let nm = "h0"
        if h_move[idx] == 1 {
          let fr = (anim / 7) % 2
          if fr == 0 { nm = "h1" } else { nm = "h2" }
        }
        if idx == active and b_mode == 0 and b_team == 0 { nm = "h0" }
        if idx == active and charging == 1 { nm = "h1" }
        sprite(nm, sx - 4, sy - 7)
      }
    } else if k == 1 {
      let sx = flr(isoX(axp[idx], ayp[idx]))
      let sy = flr(isoY(axp[idx], ayp[idx]))
      if idx == 0 {
        let nm = "ak0"
        if splash_t > 0 { nm = "ak1" }
        sprite(nm, sx - 4, sy - 7)
      } else {
        let nm = "a0"
        if a_move[idx] == 1 {
          let fr = (anim / 7) % 2
          if fr == 0 { nm = "a1" } else { nm = "a2" }
        }
        sprite(nm, sx - 4, sy - 7)
      }
    } else {
      let sx = flr(isoX(bx, by))
      let sy = flr(isoY(bx, by))
      if bz > 0.4 {
        sprite("shadow", sx - 5, sy - 3)
      }
      let ballY = sy - 6 - flr(bz * 3.0)
      sprite("ball", sx - 3, ballY)
    }
    e += 1
  }

  if splash_t > 0 {
    let sx = flr(isoX(splash_x, splash_y))
    let sy = flr(isoY(splash_x, splash_y))
    sprite("splash", sx - 7, sy - 4)
  }

  drawMatchHud()
}

function drawMatchHud() {
  # top bar
  rect(0, 0, 160, 18, 4)
  rect(0, 18, 160, 1, 5)
  text(4, 2, "MAR", 12)
  text(20, 2, snum(m_hs) + " - " + snum(m_as), 2)
  text(48, 2, m_opp_s, 2)
  # cards
  if h_yc > 0 { rect(80, 3, 3, 4, 12) }
  if h_rc > 0 { rect(85, 3, 3, 4, 48) }
  if a_yc > 0 { rect(94, 3, 3, 4, 12) }
  if a_rc > 0 { rect(99, 3, 3, 4, 48) }
  let q_s = "Q" + snum(m_qtr)
  if m_golden == 1 { q_s = "GG" }
  text(114, 2, q_s, 3)
  if m_golden == 1 and m_time == 0 {
    text(136, 2, "+", 12)
  } else {
    text(136, 2, clockText(m_time), 12)
  }
  # attack clock (30 s, 20 s after reset)
  let sc = 3
  if m_clock <= 300 { sc = 49 }
  text(4, 11, "AK " + snum(ceilN(m_clock / 60.0)), sc)
  # exclusion timers (20 s)
  let hx_t = 0
  let ax_t = 0
  let i = 1
  while i < N_P {
    if h_excl[i] > hx_t { hx_t = h_excl[i] }
    if a_excl[i] > ax_t { ax_t = a_excl[i] }
    i += 1
  }
  if hx_t > 0 {
    text(56, 11, "H OUT " + snum(ceilN(hx_t / 60.0)), 48)
  }
  if ax_t > 0 {
    text(108, 11, "A OUT " + snum(ceilN(ax_t / 60.0)), 48)
  }
  # bottom bar
  rect(0, 108, 160, 12, 4)
  rect(0, 108, 160, 1, 5)
  if pen_ready == 1 {
    text(4, 111, T("PENALTY: HOLD B TO SHOOT, UP/DOWN AIM", "KARNY: B STRZAL, CEL GORA/DOL"), 12)
  } else if comm_t > 0 {
    text(4, 111, comm_s, 2)
  } else {
    text(4, 111, T("A PASS/TACKLE  B SHOOT/SWITCH", "A PODAJ/ODBIERZ  B STRZEL/ZMIEN"), 50)
  }

  # charge bar
  if charging == 1 {
    rect(104, 97, 52, 6, 5)
    rect(105, 99, flr(charge * 50.0), 2, 12)
    text(104, 91, T("POWER", "SILA"), 3)
  }

  # state banners
  if m_state == 0 {
    rect(40, 42, 80, 30, 4)
    outline(40, 42, 80, 30, 12)
    if m_golden == 1 {
      if ui_pl == 1 { text(56, 47, T("GOLDEN GOAL", "ZLOTA BRAMKA"), 12) }
      else { text(52, 47, T("GOLDEN GOAL", "ZLOTA BRAMKA"), 12) }
    } else {
      if ui_pl == 1 { text(64, 47, T("KICK OFF", "WYRZUT"), 12) }
      else { text(64, 47, T("KICK OFF", "WYRZUT"), 12) }
    }
    text(48, 58, "MAR " + snum(m_hs) + " - " + snum(m_as) + " " + m_opp_s, 2)
  }
  if m_state == 2 {
    rect(40, 38, 80, 40, 4)
    outline(40, 38, 80, 40, 12)
    if ui_pl == 1 { text(72, 44, T("GOAL!", "GOL!"), 12) }
    else { text(70, 44, T("GOAL!", "GOL!"), 12) }
    if goal_team == 0 {
      text(68, 54, goal_by, 2)
    } else {
      text(68, 54, m_opp_s, 2)
    }
    text(48, 64, "MAR " + snum(m_hs) + " - " + snum(m_as) + " " + m_opp_s, 3)
  }
  if m_state == 3 {
    rect(32, 34, 96, 46, 4)
    outline(32, 34, 96, 46, 12)
    if m_qtr == 2 {
      if ui_pl == 1 { text(66, 40, T("HALF TIME", "PRZERWA"), 12) }
      else { text(62, 40, T("HALF TIME", "PRZERWA"), 12) }
    } else {
      if ui_pl == 1 { text(50, 40, "KONIEC KWARTY " + snum(m_qtr), 12) }
      else { text(62, 40, "END OF Q" + snum(m_qtr), 12) }
    }
    text(48, 52, "MAR " + snum(m_hs) + " - " + snum(m_as) + " " + m_opp_s, 2)
    text(60, 64, T("A START Q", "A KWARTA ") + snum(m_qtr + 1), 3)
  }
  if m_state == 4 {
    rect(32, 36, 96, 44, 4)
    outline(32, 36, 96, 44, 12)
    if ui_pl == 1 { text(68, 42, T("FULL TIME", "KONIEC"), 12) }
    else { text(62, 42, T("FULL TIME", "KONIEC"), 12) }
    text(48, 53, "MAR " + snum(m_hs) + " - " + snum(m_as) + " " + m_opp_s, 2)
    let line = T("A CONTINUE", "A DALEJ")
    if m_hs > m_as { line = T("A VICTORY!", "A ZWYCIESTWO!") }
    else if m_hs < m_as { line = T("A DEFEAT", "A PORAZKA") }
    if ui_pl == 1 { text(54, 64, line, 3) }
    else { text(56, 64, line, 3) }
  }
  if m_state == 5 and pen_ready != 1 {
    rect(32, 40, 96, 34, 4)
    outline(32, 40, 96, 34, 12)
    if ui_pl == 1 { text(58, 46, "RZUT KARNY!", 12) }
    else { text(54, 46, "PENALTY SHOT!", 12) }
    if m_pen == 1 {
      text(66, 56, "MARLINS", 8)
    } else {
      text(68, 56, m_opp_s, 11)
    }
    if ui_pl == 1 { text(62, 65, T("5 M LINE", "LINIA 5 M"), 3) }
    else { text(64, 65, T("5 M LINE", "LINIA 5 M"), 3) }
  }
}

function drawPause() {
  rect(26, 22, 108, 80, 4)
  outline(26, 22, 108, 80, 12)
  if ui_pl == 1 { text(68, 27, T("PAUSED", "PAUZA"), 12) }
  else { text(67, 27, T("PAUSED", "PAUZA"), 12) }
  rect(32, 36, 96, 1, 5)
  let labels = [T("RESUME", "WRACAM"), T("SAVE AND MENU", "ZAPISZ I MENU"), T("QUIT MENU", "WYJSC Z MECZU")]
  let i = 0
  while i < 3 {
    let y = 44 + i * 13
    if i == pause_i {
      rect(32, y - 2, 96, 9, 5)
      text(37, y, ">", 12)
      text(43, y, labels[i], 12)
    } else {
      text(43, y, labels[i], 2)
    }
    i += 1
  }
  text(34, 85, "MAR " + snum(m_hs) + " - " + snum(m_as) + " " + m_opp_s, 3)
}

# ---------------------------------------------------------------- main loop
function init() {
  if language() == "pl" { ui_pl = 1 }
  random_seed(20261216)
  loadGame()
  anim = 0
  screen = SCR_MENU
  menu_i = 0
  quitFlag = 0
  buildMenu()
}

function on_escape() {
}

function update(dt) {
  anim += 1
  if toast_t > 0 { toast_t -= 1 }
  if quitFlag == 1 { return false }
  if screen == SCR_MENU { updateMenu() }
  else if screen == SCR_STORY { updateStory() }
  else if screen == SCR_SQUAD { updateSquad() }
  else if screen == SCR_HELP { updateHelp() }
  else if screen == SCR_QUICK { updateQuick() }
  else if screen == SCR_RESULT { updateResult() }
  else if screen == SCR_REVEAL { updateReveal() }
  else if screen == SCR_QUIT { updateQuit() }
  else if screen == SCR_MATCH { updateMatch(dt) }
  if quitFlag == 1 { return false }
  return true
}

function draw() {
  if screen == SCR_MENU { drawMenu() }
  else if screen == SCR_STORY { drawStory() }
  else if screen == SCR_SQUAD { drawSquad() }
  else if screen == SCR_HELP { drawHelp() }
  else if screen == SCR_QUICK { drawQuick() }
  else if screen == SCR_RESULT { drawResult() }
  else if screen == SCR_REVEAL { drawReveal() }
  else if screen == SCR_QUIT { drawQuit() }
  else if screen == SCR_MATCH {
    drawMatchFrame()
    if paused == 1 { drawPause() }
  }
}
