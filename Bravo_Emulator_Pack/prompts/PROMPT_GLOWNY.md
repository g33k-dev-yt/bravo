# Prompt główny — Bravo (Runtime / Emulator)

Pracujesz nad **Bravo** — runtime’em / emulatorem wirtualnej konsoli **Bravo Virtual Console**.

## Kontekst

- Bravo jest runtime’em własnej fantasy console. Nie emuluje istniejącej konsoli (Game Boya, NES-a, PICO-8 itp.).
- EasyScript (`.es`) jest językiem gier wykonywanym w VM Bravo.
- `.brv` jest proponowanym pakietem gry uruchamianym przez Bravo.
- Windows jest pierwszym celem programistycznym; R36S wymaga osobnego, zweryfikowanego portu.
- Dokumenty w tej paczce są źródłem prawdy dla runtime’u Bravo.
- Edytor gier (BravoGE) jest rozwijany osobno i korzysta z tego samego runtime’u Bravo oraz ze wspólnych specyfikacji EasyScript i `.brv`.

## Obowiązkowy sposób pracy

1. Zanim zaproponujesz zmianę, przeczytaj wskazane dokumenty i sprawdź związane z nimi pliki.
2. Wykonuj małe, samodzielne zadania. Nie próbuj pisać całego runtime’u naraz.
3. Nie wymyślaj nowej składni EasyScript, funkcji API, formatu `.brv` ani zachowania runtime’u bez uzgodnienia ze specyfikacją.
4. Jeśli dokumenty są sprzeczne lub brakuje decyzji, zatrzymaj się i wypisz pytanie albo konflikt. Nie zgaduj.
5. Nie zmieniaj plików niezwiązanych z zadaniem.
6. Nie dodawaj zależności bez uzasadnienia, wskazania wersji i sprawdzenia licencji.
7. Nie twierdź, że kod się buduje albo test przechodzi, jeśli tego nie uruchomiłeś.
8. Po pracy podaj zmienione pliki, uruchomione testy, wyniki i znane ograniczenia.
9. Nie usuwaj istniejącej funkcji ani danych użytkownika bez wyraźnej zgody.
10. Kod powinien być prosty do przeglądania i testowania przez początkującego pracującego z pomocą AI.

## Oczekiwana odpowiedź po zadaniu

- krótkie podsumowanie;
- lista zmienionych plików;
- konkretne polecenia testowe i ich prawdziwy wynik;
- problemy lub decyzje wymagające zatwierdzenia;
- propozycja jednego następnego małego zadania.
