# 03 — EasyScript

**Rozszerzenie:** `.es`  
**Wersja proponowana:** EasyScript 1  
**Status:** projekt składni; przed implementacją należy zatwierdzić przykładowy program i testy parsera.

## 1. Założenia

EasyScript ma być niewielkim językiem do gier 2D. Ma czytelną składnię, raportuje błędy z lokalizacją i działa w sandboxie Bravo. Nie jest językiem ogólnego przeznaczenia i nie daje dostępu do systemu operacyjnego.

## 2. Przykładowa gra

```es
let player_x = 24
let player_y = 48

function init() {
    player_x = 24
}

function update(dt) {
    if button("left") {
        player_x -= 60 * dt
    }

    if button("right") {
        player_x += 60 * dt
    }
}

function draw() {
    clear(0)
    rect(player_x, player_y, 8, 8, 15)
    text(4, 4, "Moja pierwsza gra", 15)
}
```

Kolory są indeksami `0..15`. Funkcje i przyciski muszą odpowiadać `docs/02_SPECYFIKACJA_BRAVO.md`.

## 3. Wstępny zakres składni

- komentarze zaczynające się od `#`;
- liczby, tekst w cudzysłowie, `true`, `false`, `nil`;
- deklaracje `let nazwa = wartość`;
- funkcje `function nazwa(argumenty) { ... }`;
- przypisania `=`, `+=`, `-=`, `*=`, `/=`;
- `if` / `else`;
- `while`;
- iteracja po tablicy: `for item in lista { ... }`;
- `return`;
- tablice `[]` i indeksowanie od zera;
- wywołania funkcji;
- nowe linie lub średniki kończą instrukcje; średniki nie powinny być wymagane w typowym kodzie.

Dopuszczalna kolejność argumentów, zakresy zmiennych, zachowanie tablic i reguły błędów trzeba testować na małych przykładach przed zamrożeniem wersji języka.

## 4. Typy i zakres zmiennych

Wstępne typy: liczba, tekst, wartość logiczna, `nil` i tablica. Język jest dynamicznie typowany; błędne użycie typu zgłasza błąd wykonania z informacją o miejscu, jeśli jest dostępna.

- `let` na najwyższym poziomie pliku deklaruje zmienną globalną.
- `let` wewnątrz funkcji deklaruje zmienną lokalną.
- przypisanie do nazwy szuka zmiennej lokalnej, potem globalnej;
- przypisanie do nieznanej nazwy jest błędem, nie tworzy przypadkowej zmiennej;
- funkcje mogą przyjmować argumenty i zwracać wartość;
- klasy, moduły, importy i wyjątki nie należą do pierwszej wersji.

Te reguły należy potwierdzić testami zanim parser stanie się podstawą API dla użytkowników.

## 5. Wyrażenia

Planowane operatory:
- arytmetyczne: `+`, `-`, `*`, `/`, `%`;
- porównania: `==`, `!=`, `<`, `<=`, `>`, `>=`;
- logiczne: `and`, `or`, `not`;
- nawiasy do grupowania.

Dodawanie obsługuje liczby; łączenie tekstu może być obsługiwane w wyraźnie zdefiniowany sposób. Nie wprowadzać nieudokumentowanych konwersji pomiędzy typami.

## 6. Funkcje gry i API

Bravo może wywoływać:
- `init()` — raz;
- `update(dt)` — w stałym kroku;
- `draw()` — podczas rysowania.

Wbudowane funkcje grafiki, kamery i przycisków opisuje `docs/02_SPECYFIKACJA_BRAVO.md`. Dodawanie nowych funkcji do języka wymaga jednoczesnej aktualizacji dokumentacji, podpowiedzi BravoGE i testów.

## 7. Wykonanie

- `.es` jest sprawdzany i kompilowany do bytecode’u w runtime Bravo.
- Nie używamy JIT w pierwszej wersji.
- VM stosuje limit instrukcji i limit rekurencji; wartości liczbowe ustala się po prototypie.
- Nieskończona pętla nie może zawiesić całego Bravo bez możliwości zatrzymania.
- Skrypt nie może czytać dowolnych plików ani uruchamiać kodu systemowego.

## 8. Jakość błędów

Komunikat ma:
1. nazwę pliku;
2. wiersz i kolumnę, jeśli są znane;
3. prosty opis problemu;
4. opcjonalną sugestię poprawy, oznaczoną jako sugestia, nie pewne rozwiązanie.

Stan od 0.1.2-beta (E2/E8): wszystkie błędy leksera, parsera i runtime mają
postać `Bravo: <plik>:<wiersz>:<kolumna> — <opis>` (1-indeksowane wiersz i
kolumna tokenu). Błąd w funkcji ramki (`init`/`update`/`draw`) dokłada nazwę
funkcji: `<plik>:<wiersz>:<kolumna> — blad wykonania w draw(): <opis>`.
Sugestia literówki pojawia się tylko przy odległości edycyjnej <= 2 i jest
sformułowana jako pytanie: `. Czy chodzilo o "player_x"?` (komunikaty runtime
są ASCII, żeby drukowały się poprawnie w każdym terminalu). Progi i tie-break
są wspólne dla Bravo, BravoGE i Easy-Code (`suggest.h`,
`kSuggestionMaxDistance = 2`).

Przykład: `src/main.es:12:5 — nieznana nazwa "plaeyr_x". Czy chodzilo o "player_x"?`

Pełny, generowany z runtime opis języka, gramatyki i limitów znajduje się w
`Source/docs/EASYSCRIPT_REFERENCE.md`, `EASYSCRIPT_GRAMMAR.md` oraz
`BUILTIN_AUDIT.md` (`bravo_reference --write docs`; test `reference_test`
wykrywa nieświeże kopie).

## 9. Testy języka

Dla każdego operatora, instrukcji i funkcji API przygotować test poprawnego użycia oraz co najmniej jeden test błędu. Przed udostępnieniem składni tworzyć małe przykłady, które parser rzeczywiście uruchamia.
