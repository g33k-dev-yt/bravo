Bravo - A Moron Bytes Game Studio Product
=========================================

Bravo Virtual Console - runtime gier .brv (EasyScript, ekran 160x120, paleta 256 kolorow).

Uruchomienie
------------
Dwuklik: bravo.exe

Otworzy sie launcher z biblioteka gier z folderu games\.
Sterowanie:

  Strzalki / WSAD / mysz   poruszanie po bibliotece
  Enter / A (pad)          uruchom gre
  Podwojny klik            uruchom gre mysza
  /                        szukaj (wpisz tytul, Enter zatwierdza, Esc czysci)
  L                        jezyk interfejsu: ENGLISH (domyslny) / POLSKI
  T                        sortowanie biblioteki: A-Z / Z-A / OSTATNIO GRANE
  R                        odswiez liste gier
  I                        znajdz i zaimportuj luźne pliki .brv (pad: X)
  Esc                      wyjscie (w grze: powrot do launchera)
  F11                      pelny ekran

Launcher pamieta miedzy uruchomieniami: jezyk, wyszukiwanie, sortowanie,
otwarta polke/kategorie i ostatnio wybrana gre. Pusta biblioteka zamiast
ogolnego komunikatu pokazuje pelna sciezke folderu games\, ktorego szukal Bravo.

Kolekcje (wlasne polki)
-----------------------
  N                        nowa kolekcja (wpisz nazwe, Enter tworzy, Esc anuluje)
  C                        dodaj/usun zaznaczona gre z otwartej kolekcji
  X                        zmien nazwe otwartej kolekcji
  Delete                   usun otwarta kolekcje (Enter potwierdza, Esc anuluje)
  Pad: L1 dodaj/usun, R1 nowa kolekcja

Kolekcja otwiera sie jak kategoria: kliknij ja na liscie po lewej albo dojdz
strzalkami (lewo/prawo na krawedzi siatki). W widoku kolekcji najpierw sa gry
nalezace do polki (znaczek * na okladce), a za nimi reszta biblioteki (znaczek
+), wiec C od razu dodaje lub usuwa gre. Pusto polka pokazuje podpowiedz
w stopce. Kolekcje zapisuja sie w bravo_data\launcher_state.json; gry usuniete
z folderu games\ znikaja z polek przy nastepnym starcie.

Gdy w polu szukania miga kursor, wpisywane litery ida do filtra: Enter wtedy
zatwierdza wyszukiwanie (nie uruchamia gry), a L/R sa wylaczone. Esc czysci
pole i wraca do biblioteki.

W grze:

  Strzalki / WSAD          kierunki
  Z / X                    A / B
  Enter                    Start
  Shift                    Select
  Esc                      powrot do launchera
  F3                       debug overlay (FPS, instrukcje, pamiec; BRAVO_DEBUG=1 startuje z wlaczonym)
  F12 / L1+R1 (pad)        zrzut ekranu do bravo_data\screenshots\shot_NNNN.ppm

Gra, ktora sie wywali (blad skryptu, wyjatek, bledu ochrony pamieci), nie
zabija launchera: Bravo pokazuje komunikat o kodzie bledu i wraca do biblioteki.

Wlasne mapowanie klawiatury (opcjonalne)
----------------------------------------
Plik bravo_data\input.json w formacie akcja -> lista nazw klawiszy, np.:

  {
    "up": ["up", "w"], "down": ["down", "s"],
    "left": ["left", "a"], "right": ["right", "d"],
    "a": ["z", "k", "space"], "b": ["x", "j"],
    "start": ["enter"], "select": ["shift"]
  }

Akcje: up, down, left, right, a, b, start, select. Nazwy klawiszy: strzalki,
litery a-z, cyfry 0-9, space, enter, kp_enter, shift, rshift, tab, backspace,
escape, f1..f12, przecinek/kropka/myslnik itp. (comma, period, minus, equals,
slash, backslash, semicolon, apostrophe, lbracket, rbracket, grave, delete,
home, end, pageup, pagedown, insert). Niepodane akcje zostaja na domyslnych.
Zly plik (nieznana akcja/klawisz, pusta lista, blad JSON) jest zglaszany na
stderr, a Bravo gra dalej na domyslnym mapowaniu. F3, F12, F11 i Esc dzialaja
zawsze, niezaleznie od input.json.

Narzedzia wiersza polecen i zmienne srodowiskowe
------------------------------------------------
  bravo --version
  bravo --check gra.brv
  bravo --check folder_z_grami        (sprawdza wszystkie .brv w folderze)
  bravo --check folder_z_manifest.json (gra z manifest.json, np. examples\*)
  bravo --check luzny_skrypt.es
  bravo --shot out.ppm gra.brv --steps=N
  bravo --format skrypt.es           (kanoniczne formatowanie na ekran)
  bravo --format skrypt.es --write   (zapisuje plik atomowo: Bravo: zapisano ...)
  bravo sciezka\do\projektu          (tryb deweloperski BravoGE)
  BRAVO_TIMING=1    czasy startu: Bravo: start launcher: ...
  BRAVO_MEMORY=1    liczby pamieci okladek: Bravo: pamiec: ...
  BRAVO_DEBUG=1     start gry z wlaczonym debug overlay
  BRAVO_LANG=pl     jezyk komunikatow CLI (en/pl)
  BRAVO_INSTR_LIMIT=N  limit instrukcji VM na jedno wywolanie
  BRAVO_PROFILE=1   po --shot wypisuje profil VM: Bravo: profile: instr=... evals=...
  BRAVO_SEED=N      ziarno losowosci dla --shot (dziesietne, domyslnie 77)

Format bledow skryptu: Bravo: <plik>:<wiersz>:<kolumna> - <opis> (kreska
dluga). Przy literowce Bravo dopisuje podpowiedz: . Czy chodzilo o "nazwa"?
(np. nieznana nazwa "plaeyr_x". Czy chodzilo o "player_x"?). Formatter
--format uzywa tych samych regul co Format document w Easy-Code i jest
idempotentny. Wersja zapisu gier to teraz !bravo-save v2 (znaki tabulacji,
nowej linii i backslash sa escapowane); stare pliki v1 nadal sie wczytuja,
a plik z nieznana wersja jest traktowany jak uszkodzony (kopia .corrupt,
odtworzenie z .bak).

Dodawanie gier
--------------
Wrzuc pliki .brv do folderu games\ i wcisnij R w launcherze.

Dwuklik na pliku .brv (skojarzenie rejestruje instalator): Bravo sprawdza
paczek, kopiuje go do biblioteki i otwiera launcher z nowa gra. Z wiersza
polecen:  bravo.exe --import gra.brv  oraz  bravo.exe --import-scan folder
(kopiuje kazdy poprawny .brv znaleziony w folderze i podfolderach; uszkodzone
i juz zaimportowane pomija). Klawisz I w launcherze (pad: X) szuka luźnych
.brv w Pobranych, na Pulpicie, obok bravo.exe i w biezacym folderze, pokazuje
licznik znalezionych i pyta przed importem (Enter = importuj, Esc = anuluj).
Jesli folder programu jest tylko do czytania (Program Files), import idzie do
%LOCALAPPDATA%\Bravo\games - launcher czyta oba foldery. Zapisy sa
przypisane do id gry, wiec podmiana paczki na nowsza wersje ich nie kasuje.

Zawartosc
---------
  bravo.exe                         runtime + launcher
  games\simple_chess.brv            pelne szachy (3 poziomy bota, EN/PL)
  games\waterpolo.brv               pilka wodna 7 na 7: kariera, karty, sklad (EN/PL)
  games\tiny_garden.brv             demo
  games\star_dodger.brv             demo
  games\brick_buster.brv            demo
  assets\branding\bravo_text_logo.png   logo w naglowku
  launcher_preview.png              podglad launchera (ENGLISH)
  launcher_preview_pl.png           podglad launchera (POLSKI)
  bravo_data\                       tworzy sie przy pierwszym uzyciu:
                                    launcher_state.json (ustawienia),
                                    input.json (opcjonalne mapowanie klawiszy),
                                    screenshots\shot_NNNN.ppm (zrzuty F12)

Uwagi
-----
- Jezyk: domyslnie angielski. Klawisz L lub klik na znaczek EN/PL w prawym gornym
  rogu przelacza jezyk; wybor zapisuje sie w ustawieniach launchera.
- Czas gry: Bravo mierzy dlugosc kazdej sesji. W panelu szczegolow widac TIME
  (laczny czas danej gry), a w stopce "TIME" to suma dla calej biblioteki.
  Czas dolicza sie po powrocie z gry do launchera.
- Zapis stanu gier: folder bravo_saves\ obok bravo.exe. Zapisy sa atomowe
  (bravo_saves\<id>\saves.txt przez plik tymczasowy, z kopia saves.txt.bak).
  Uszkodzony saves.txt trafia do saves.txt.corrupt, a Bravo odtwarza dane
  z saves.txt.bak; komunikat o odzyskaniu pokazuje sie na stderr.
- Czas gry: mierzony w milisekundach i zapisywany od razu po powrocie z gry,
  wiec liczy sie tez po zamknieciu Bravo bez powrotu do launchera.
- Szachy: bot nie gra juz "na slepo". Latwy wybiera dobre ruchy z malym
  marginesem losowosci, sredni i trudny licza ruchy do przodu i doliczaja
  wymiany, wiec nie oddaja figur za darmo i widza mata o ruch wczesniej.
- Ustawienia launchera: bravo_data\launcher_state.json (jezyk, ostatnio grane,
  liczba uruchomien i czas gry, kolekcje).
- Grafika: 160x120, indeksowana paleta 256 kolorow (po jednym bajcie na piksel).
  Paleta gry lezy w assets\palette.json w zrodlach; w Aseprite ustaw tryb
  Indexed z ta paleta i eksportuj PNG - Bravo wczytuje indeksowane obrazki bez
  konwersji.
- Gra bez karty dzwiekowej dziala, tylko bez dzwieku (to nie blad).
- Klawiatura: Bravo przejmuje fokus po starcie i po powrocie z gry. Jesli
  klawisze nie reaguja, kliknij okno Bravo (fokus mogl przejac inny program),
  albo sprawdz, czy w polu szukania nie miga kursor.
- Krotkie nacisniecia w grze sa zapamietywane miedzy klatkami, wiec szybkie
  taps nie gina juz przy dluzszej klatce.
