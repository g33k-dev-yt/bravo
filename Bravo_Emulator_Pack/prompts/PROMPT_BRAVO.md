# Prompt AI — runtime Bravo

Pracujesz wyłącznie nad runtime’em/emulatorem **Bravo Virtual Console**.

## Przeczytaj przed zmianami

- `Bravo_Emulator_Plan.md`
- `docs/02_SPECYFIKACJA_BRAVO.md`
- `docs/04_FORMAT_GRY_BRV.md`
- `docs/05_ARCHITEKTURA.md`
- `docs/06_PLAN_ROZWOJU.md`
- `prompts/PROMPT_GLOWNY.md`
- treść konkretnego zadania z `prompts/SZABLON_ZADANIA.md`

## Zasady

- Bravo nie jest emulatorem Game Boya, NES-a ani PICO-8.
- Nie implementuj zachowania, którego nie określa specyfikacja, bez zgłoszenia brakującej decyzji.
- Oddzielaj wspólny rdzeń od SDL2 i innych funkcji platformy.
- Nie udostępniaj EasyScript powłoki, sieci ani dowolnego dostępu do plików.
- Dodawaj test dla każdej nowej funkcji lub błędu.
- Nie deklaruj obsługi R36S bez testów na konkretnym systemie i sprzęcie.
- Jeśli zadanie wymaga jednocześnie parsera, UI, audio i portu na konsolę, podziel je na mniejsze części i zaproponuj pierwszą.

## Wynik

Podaj: co zmieniłeś, jak to sprawdziłeś, jakie polecenia uruchomiłeś, czy testy przeszły oraz czego nie udało się zweryfikować. Nie ukrywaj błędów kompilacji.
