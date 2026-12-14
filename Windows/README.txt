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
  R                        odswiez liste gier
  Esc                      wyjscie (w grze: powrot do launchera)
  F11                      pelny ekran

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

Dodawanie gier
--------------
Wrzuc pliki .brv do folderu games\ i wcisnij R w launcherze.

Zawartosc
---------
  bravo.exe                         runtime + launcher
  games\simple_chess.brv            pelne szachy (3 poziomy bota, EN/PL)
  games\tiny_garden.brv             demo
  games\star_dodger.brv             demo
  games\brick_buster.brv            demo
  assets\branding\bravo_text_logo.png   logo w naglowku
  launcher_preview.png              podglad launchera (ENGLISH)
  launcher_preview_pl.png           podglad launchera (POLSKI)

Uwagi
-----
- Jezyk: domyslnie angielski. Klawisz L lub klik na znaczek EN/PL w prawym gornym
  rogu przelacza jezyk; wybor zapisuje sie w ustawieniach launchera.
- Czas gry: Bravo mierzy dlugosc kazdej sesji. W panelu szczegolow widac TIME
  (laczny czas danej gry), a w stopce "TIME" to suma dla calej biblioteki.
  Czas dolicza sie po powrocie z gry do launchera.
- Zapis stanu gier: folder bravo_saves\ obok bravo.exe.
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
