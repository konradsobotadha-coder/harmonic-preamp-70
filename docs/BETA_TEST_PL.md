# Harmonic Preamp 70 0.5.0 beta — instrukcja testów

**To wersja testowa, nie produkcyjna.** Zapisz kopię sesji, zacznij od niskiej głośności odsłuchu i zachowaj zapas poziomu.

## Instalacja
- Windows 64-bit: rozpakuj ZIP, skopiuj cały folder `Harmonic Preamp 70.vst3` do `C:\Program Files\Common Files\VST3` (lub katalogu VST3 używanego przez host), przeskanuj wtyczki w DAW.
- macOS Apple Silicon: rozpakuj ZIP, zainstaluj cały pakiet `Harmonic Preamp 70.component` w `~/Library/Audio/Plug-Ins/Components` (utwórz katalog, jeśli go nie ma), przeskanuj AU w DAW. Mac Intel i macOS VST3 nie są objęte tym wydaniem.
- AU w CI jest podpisane ad hoc, bez notarizacji. Jeżeli macOS blokuje wtyczkę, nie wyłączaj zabezpieczeń — zanotuj komunikat i zgłoś błąd. Wersja do normalnej dystrybucji wymaga odpowiedniego podpisu i notarizacji.
- Nazwa w DAW: Harmonic Preamp 70, producent Saturday Audio Solutions.

## Lista testów
- [ ] DAW wykrywa wtyczkę, otwiera okno, nie zawiesza się.
- [ ] Pełny panel mieści się w oknie przy różnych skalach; napisy i skale są czytelne.
- [ ] PREAMP, COMP/LIMIT, COMP ON/OFF, HARMONICS: ruch dźwigni dokładnie lewo/prawo. HPF/EQ/LPF: góra/dół.
- [ ] Każda dioda i tryb GR/IN/OUT miernika VU odpowiadają rzeczywistemu stanowi.
- [ ] Każda gałka, automatyka i parametry działają, Input/Output mają kroki 1 dB przy obracaniu, wartości można wpisać dokładnie.
- [ ] Odsłuch mono/stereo, 44.1/48/96 kHz, bufory 64/128/512/1024, eksport offline. Brak trzasków, zawieszeń i nieuzasadnionych skoków głośności.
- [ ] PREAMP OFF, EQ OFF (w tym filtry), COMP/LIMIT, HARMONICS OFF, master bypass, MIX 0/100, AGC. Porównuj z wyrównanym poziomem.
- [ ] Zapis i ponowne otwarcie sesji, kopiowanie instancji, kilka instancji, automatyka. Sprawdź stare sesje — zakres Output zmienił mapowanie automatyki.
- [ ] Weryfikuj opóźnienie raportowane hostowi (32 próbki). Limit nie jest limiterem true-peak.

## Zgłoszenie błędu
Podaj system i wersję, architekturę CPU, DAW i wersję, VST3/AU, częstotliwość próbkowania, bufor, kroki odtworzenia, oczekiwany/rzeczywisty rezultat, ewentualny log awarii.
Zgłoszenia: https://github.com/konradsobotadha-coder/harmonic-preamp-70/issues
