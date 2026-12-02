# Contra: Hard Corps na Amigę 68060 (kod 68000 z Mega Drive, sposób C)

@C:/Workprojects/AmigaGAMES/PORTING_PLAN.md
@C:/Workprojects/AmigaGAMES/AmiAgent/AMIAGENT.md

**Przed pierwszym krokiem przeczytaj w całości `C:\Workprojects\AmigaGAMES\MegaDrive_PORTING.md`**
(sprzęt Mega Drive, sposób C pod mmu.library, renderer VDP, dźwięk, F10, wydanie; rozdział 0 „Szybki
start” i **rozdział 9 – wnioski z drugiego portu, RoboCop vs Terminator**). Potem
`C:\Workprojects\AmigaGAMES\RoboCop-VS-Terminator\docs\PORTING.md` (cały dziennik drugiego portu:
narzędzia, pułapki, pomiary, kolejność pracy).

To trzeci port z Mega Drive. **Kopiuj działający kod z RoboCopa** (`RoboCop-VS-Terminator\`), nie z Urban
Strike: RoboCop ma poprawki wspólnego kodu, których Urban Strike nie ma (rejestr wersji PAL, okno VDP,
pauza bez vsync, frameskip, MOVE16 bez vsync, narzędzia diagnozy). Zmieniaj tylko to, co zależy od gry.

Ogólne zasady, sprzęt, maszyny testowe, procedury i wydanie są w `PORTING_PLAN.md`. Gdy coś tutaj różni
się od planu, obowiązuje ten plik, a różnicę trzeba zapisać w `docs/PORTING.md` (sekcja „Decyzje”).

Nazwa wydania (do potwierdzenia przez użytkownika w fazie 0): **Contra Hard Corps**, szuflada i ZIP
`ContraHardCorps`, programy `Contra` (okno startowe) i `ContraNative` (gra), klucz WARP HUB
`contrahardcorps`, repo GitHub według wzoru `cizar-szymon/Amiga_Game_<Nazwa>`. Nazwy plików w paczce
najwyżej 30 znaków razem z `.info` (RoboCop: teksty `RoboCop*.txt`, bo `RoboCopVsTerminator_release_en.txt`
było za długie).

---

## Cel

- **Contra: Hard Corps (Konami, 1994)** z Mega Drive na Amigę z kartą Warp: **68060**, RTG Warpa, kod
  gry 68000 wykonywany **natywnie** (sposób C).
- Cel wydajności: pełne tempo, każda klatka. RoboCop na Warp 1260 Extreme (100 MHz): render + wysłanie
  9,9 ms na klatkę, 31–39 % wolnego CPU w grze. Contra jest dużo cięższa graficznie (dużo sprite'ów,
  efekty) – mierzyć, nie zakładać.

---

## ROM (odczytany 1.12.2026)

| Pole | Wartość |
|---|---|
| Plik | `Contra - Hard Corps (USA, Korea).md` (zwykły BIN) w katalogu projektu – **przenieść do `private/rom/contra.md`** |
| Rozmiar | 2 097 152 B (2 MB), ROM `$000000–$1FFFFF`, RAM `$FF0000–$FFFFFF`, **bez SRAM** |
| Nagłówek | `SEGA GENESIS`, `(C)T-95 1994.SEP`, „CONTRA HARDCORPS”, `GM T-95106-00` (Konami = T-95) |
| Region w nagłówku | `UJ` – **wersja NTSC** (USA, Korea). Wersja europejska PAL to inna gra w nagłówku: **„Probotector”** (roboty zamiast ludzi) |
| I/O | **`J6` – pad 6-przyciskowy obsługiwany** (Urban Strike i RoboCop: tylko `J`) |
| Suma w nagłówku | `$2E7C`, zgodna z obliczoną (sprawdzić, czy gra ją liczy – RoboCop nie liczył, Urban Strike tak) |
| CRC32 | `C579F45E` |
| MD5 | `2bd30479556da5c310d8f2a1fe66e8fa` |
| SHA-1 | `68ea84146105bda91f6056932ff4fb42aa3eb4a7` |

**ROM jest prywatny:** `private/rom/` (w `.gitignore`), nigdy w gicie, w `releases/` ani na publicznym
GitHubie. Pełna paczka z ROM-em (i nagraniami dźwięków) tylko na prywatnym serwerze RP4 (WARP HUB z kłódką).

### Pierwsze obserwacje (przegląd bajtów 1.12.2026 – potwierdzić)

- Wektory: SSP `$FFFFFF00`, PC `$200` (jak Urban Strike). Kod startowy `$200` – standardowy Segi
  (`tst.l $A10008`, `move a6,usp` pod `$234`), bez TMSS.
- **VBlank (poziom 6) `$3FA` robi całą pracę gry**: `movem.l d0-d7/a0-a6,-(a7)`, potem kilkanaście
  `jsr` (logika, VDP), flagi w RAM `$FFA078` (blokada wejścia), `$FFA0DE` (licznik). **Inaczej niż
  RoboCop** (tam VBlank tylko ustawiał flagę, a pracę robiła pętla główna). Skutki:
  - migawka obrazu raczej **po handlerze VBlank** (jak Urban Strike: `us_vblank_call` w wyjątku taska),
    nie przy wejściu do czekania (RoboCop) – sprawdzić, gdzie gra pisze do VDP;
  - handler VBlank jest długi i wykonuje się w wyjątku taska Exec – zmierzyć jego czas;
  - flaga `$FFA078` = „VBlank w toku” (gra nie wchodzi drugi raz) – nie psuć jej łatkami.
- **HBlank (poziom 4) → `$FFFFE004` – adres w RAM-ie gry**: handler HBlank jest w RAM (kopiowany albo
  podmieniany skok). **Gra najpewniej używa przerwań HBlank do efektów w trakcie klatki** (zmiana
  przewijania / palety na linii – typowe w Contrze). Renderer „cała klatka naraz” może nie wystarczyć.
  To **największe ryzyko** tego portu – zbadać jako pierwsze (rozdział „Faza 0”, punkt 3).
- Poziom 2 → `$3F6` (`RTE`).
- Surowe trafienia: licznik HV `$C00008` – **9 odwołań** (`$BB6`, `$205CC`, `$205E2`, `$5B280`,
  `$5B326`, `$5B4EE`, `$75176`, `$77C58`, `$78D46` – sprawdzić, które to kod), rejestr wersji `$A10001` –
  3 (`$3AE`, `$C0A`, `$5C48` – region / PAL), **`STOP #imm` – 2** (pętla czekania na przerwanie? w kodzie
  z Urban Strike `priv_trap` traktuje `STOP` jako wyjście – trzeba zamienić na czekanie na VBlank),
  `TAS` 231, `MOVEP` dużo – na surowych bajtach, rozstrzygnie pokrycie kodu.
- Pady: `$A10003` 1 odwołanie abs.l (procedura odczytu przez rejestr adresowy) – szukać sekwencji
  4 × TH (pad 6-przyciskowy).
- Dźwięk: brak napisów GEMS / SMPS – **sterownik Konami** (Z80). Nieznany protokół komend.

---

## Jak pracować – w skrócie

1. **Faza 0** według `MegaDrive_PORTING.md` rozdział 7 i 9. Narzędzia **skopiować z
   `RoboCop-VS-Terminator\tools\`** (`rom_header.py` – uwaga: wypisanie tytułu japońskiego rzuca błąd
   kodowania w konsoli Windows, ustaw `PYTHONIOENCODING=utf-8`; `rom_scan.py`, `analysis/disasm_start.py`,
   `analysis/find_refs.py`, `analysis/scan_cov.py`, `analysis/find_state_byte.py`, `gems_parse.py` jako wzór).
   **Mapa kodu: pokrycie z wersji PC (`US_PCCOV`) zamiast Ghidry** – headless Ghidra 11.0.1 zawiesiła się
   przy RoboCopie (23 s CPU w 40 min).
2. **Faza 2 (PC)**: skopiować `RoboCop-VS-Terminator\md\` i `port\pc\` (Musashi + SDL2, `build.ps1` –
   zmienia katalog roboczy, wołać pełną ścieżką). Gra NTSC: `US_NTSC=1` (127 841 cykli na klatkę). Opcje
   PC: `US_CHECK_RENDER`, `US_VDPSTATS`, `US_PCCOV`, `US_DUMP_FRAMES`, `US_VDPDUMP`/`US_VDPLOAD`,
   `US_SNDLOG`, `US_AUDIO`/`US_WAV`, `US_SCRIPT_FILE`, `US_SHOT_EVERY`. Wzorzec obrazu: **MAME** (renderer
   portu nie zna efektów liniowych – porównać z MAME, nie tylko z własnym wzorcem).
3. **Faza 3 (Amiga)**: skopiować `RoboCop-VS-Terminator\port\amiga\` (`native/`, `launcher/`,
   `version.h`) i dopasować punkty zależne od gry (lista niżej i w `MegaDrive_PORTING.md` rozdział 0).
   Skrypty jednorazowej przeróbki RoboCopa (`tools/analysis/patch_native_rc*.py`) pokazują, co trzeba
   było zmienić – zrobić to samo dla Contry, nie kopiować ich w ciemno. **Najpierw WinUAE** (decyzja
   użytkownika: łatwiej zresetować po zawieszeniu), prawdziwe Amigi potem.
4. **Faza 4–5**: optymalizacja według pomiarów na prawdziwej Amidze, wydanie jak RoboCop
   (`tools/make_release.sh`, `make_zip.py` – lista programów z bitem E, `docs/release/amiga`, ikona z
   kadru gry `make_icon.py`, WARP HUB, RP4).

Każdy krok kończyć sprawdzeniem i wpisem w `docs/PORTING.md`. Na Amigach: blokady (`lock.py`), przed
startem `titles`/`Status` (nie zatrzymywać programu użytkownika). Commity lokalne; push, WARP HUB i RP4
tylko na prośbę użytkownika.

---

## Faza 0 – rzeczy do ustalenia w tej grze

1. ROM do `private/rom/contra.md`, `.gitignore` (`private/`, `build/`, `/*.md` poza `CLAUDE.md` i
   `README.md`), `.gitattributes` (`releases/** -text`), `git init`, pierwszy commit (bez ROM-u!).
2. Na PC: ROM w Musashi, zrzuty co 100 klatek, przejście tytuł → gra. **Region:** gra NTSC sprawdza
   `$A10001` – ustawić `md.ntsc = 1` (wartość `$A0`); zobaczyć, czy w PAL (`$E0`) pokazuje blokadę
   (RoboCop pokazywał). Decyzja PAL/NTSC niżej (punkt 9).
3. **HBlank i efekty w trakcie klatki (najważniejsze):**
   - co jest pod `$FFE004` w RAM (zrzut `US_DUMP_FRAMES`), kto to tam wpisuje, czy rejestr 0 bit 4
     (IE1) jest włączany i jaki licznik w rejestrze 10;
   - co handler HBlank zmienia (VSRAM, przewijanie, paleta CRAM, rejestry) i na których liniach;
   - odczyty licznika HV (9) – kod czy dane, do czego;
   - model w `md/md.c` nie wywołuje HBlanku wcale (PC: przerwanie co klatkę). Jeśli gra go potrzebuje:
     na PC dodać przeplot linia po linii z przerwaniem poziomu 4, a w rendererze zapis zmian na linię
     (lista „od linii N: przewinięcie/paleta X”) i rysowanie pasami. Na Amidze handler HBlank gry można
     wywoływać „na sucho” w czasie renderu (symulacja linii) albo przechwycić jego zapisy – **zmierzyć
     koszt, zdecydować z użytkownikiem**.
4. **`STOP #imm`:** gdzie jest w wykonanym kodzie (`US_PCCOV` + `scan_cov.py`). Jeśli pętla główna
   czeka na VBlank instrukcją `STOP`, w `priv_trap.c` zamienić `STOP` z „wyjście” na sen do VBlanku
   (Wait na sygnał wake, potem wejście w VBlank jak przy obniżeniu IPL).
5. Czekanie na klatkę (próbkowanie PC `[pcsample]` na Amidze, pętle na flagach) – w RoboCopie jedna
   procedura `$18A3E2` (łatka w jednym miejscu), w Urban Strike 14 miejsc. Tu VBlank robi całą pracę,
   więc pętla główna może być pusta (`STOP` albo `bra *`) – wtedy łatka to sen do VBlanku.
6. **Tryby VDP w grze** (`US_VDPSTATS=1` w długim przebiegu, wszystkie poziomy): H40/H32, V28/V30,
   **przewijanie co linię / co 8 linii (rejestr 11)**, **przewijanie pionowe co 2 kolumny**, **okno**,
   **cień/podświetlenie (rejestr 12 bit 3)**, rozmiar planów. Czego brakuje w `md/vdp_render.c`,
   dopisać z kontrolą `US_CHECK_RENDER` (0 różnic z rendererem wzorcowym) **i porównaniem z MAME**.
7. **Pad 6-przyciskowy:** gra ma `J6`. Sprawdzić sekwencję 4 × TH w procedurze odczytu i co robią X/Y/Z
   (wybór broni?). `md.c` udaje pad 3-przyciskowy – trzeba dopisać 6-przyciskowy (protokół w
   `MegaDrive_PORTING.md` 2.5), jeśli gra z niego korzysta. Przyciski w Contra Hard Corps (sprawdzić
   na PC zrzutami jak w RoboCopie): strzał, skok, zmiana broni, tryb strzelania / ślizg.
8. **Dźwięk Konami:** znaleźć ładowanie sterownika Z80 (kopia do `$A00000`, potem reset Z80), sposób
   wysyłania komend z 68k (RAM Z80 – adres, kolejka czy pojedynczy bajt, numery). Narzędzia z RoboCopa:
   log zapisów 68k → RAM Z80 w `md.c` (wzór `[gems]`), nagrania sekwencji na PC (`US_GEMSREC` – wzór:
   po inicjalizacji 68k stoi, komendy wpisywane do RAM Z80), konwersja `snd_convert_rc.py` (muzyka mono
   gdy L−R ≈ 0, pętle z głosowania okien), na Amidze odczyt komend z RAM Z80 w tykaczu (`snd_gems_poll`).
   Konami może czekać na odpowiedź Z80 (bajt gotowości) – Urban Strike musiał podawać `$A0004F=$FF`.
9. **Decyzje użytkownika** (zapisać w `docs/PORTING.md`):
   - **ROM: Contra Hard Corps (USA, NTSC 60 Hz) czy Probotector (Europa, PAL 50 Hz)?** Plan mówi
     „domyślnie PAL”, ale ten ROM jest NTSC; gra pisana pod 60 Hz. Na ekranie 50 Hz (PAL bez RTG?) /
     60 Hz (HDMI Warpa) – NTSC 60 Hz na HDMI daje płynny obraz z vsync (jak Urban Strike, `SYSTEM=AUTO`).
   - nazwa wydania, dźwięk (nagrania jak RoboCop / wierny), klawisze i joystick, efekty HBlank (koszt),
     licencja (RoboCop / Urban Strike: GPL 2), czy nagrania dźwięków w paczce publicznej (RoboCop: nie).

**Wyjście z fazy 0:** decyzje zaakceptowane, lista kroków w `docs/PORTING.md`.

---

## Punkty zależne od gry w `port/amiga/native` (do znalezienia na nowo)

| Co | RoboCop (wzór) | Contra |
|---|---|---|
| wektor resetu | `$21E` (`RC_RESET_PC` w `game/rc_game.h`) | `$200` |
| zapisy stałej do A7 | `$17B4E0 lea $FFF080,a7` | znaleźć (`scan_cov.py`, kategoria `sp`) |
| czekanie na klatkę | `$18A438` `tst.b $FF0072 / beq` → `jsr` HAL | prawdopodobnie `STOP` / pusta pętla – punkt 4–5 |
| migawka obrazu | przy wejściu do czekania | prawdopodobnie po handlerze VBlank |
| suma kontrolna ROM-u | nie liczy | sprawdzić (odwołania do `$18E`) |
| rozpoznanie „trwa rozgrywka” | zmienne `$FFF0CC = $FFF0E0 = 1` (`find_state_byte.py`) | znaleźć tak samo (zrzuty RAM z PC w grze i poza nią) |
| zapisy RAM gry w `main_native.c` | usunięte (`$FF10B4`, `$FF10C0` z Urban Strike zatrzymywały grę) | **żadnych** – sprawdzić `grep 0x00FF` i `gram_base[` |
| dźwięk | GEMS: bufor `$1B40`, wskaźnik `$36` w RAM Z80 | sterownik Konami – punkt 8 |
| teksty (okno, F10, Esc, `$VER`, nazwy plików) | `RoboCop`, `RoboCopNative` | `Contra`, `ContraNative` |
| WinUAE | `C:\amiga-dev\winuae\RoboCop_A1200_OS32_net.uae` (wolumeny `ROBO:`, `RROM:`) | skopiować i zmienić wolumeny |

---

## Pułapki z RoboCopa (nie powtarzać)

- **`shot` AmiAgenta na ekranie gry (8 bit) pokazuje błędną zawartość, nie tylko kolory.** Obraz
  oceniać `clutshot` (`Diablo\tools\amiga\bin\clutshot` → `RAM:clutshot.ppm`) albo `VDPDUMP` + render na PC.
- Gra może przyjmować Start tylko bez innych przycisków – skrypty wejść puszczają resztę przy Starcie.
- Skrypt wejść z sztywnymi czasami z PC nie pasuje na Amigę (start trwa inaczej): do pomiarów
  `AUTOSTART` (Start tylko poza rozgrywką, co 5 s) + `AUTOPAD` **bez Startów** (Start w grze = pauza).
- `heredoc` w Bash zamienia `\n` w Pythonie na znak nowej linii w kodzie C – zmiany kodu przez Edit
  albo skrypty `.py` zapisane plikiem.
- Skrypt przeróbki pliku po znaczniku końca szukanym od początku pliku zdublował fragment kodu – szukać
  końca za początkiem (`s.index(end, start)`).
- `Remove-Item` z gwiazdką na katalogach projektu jest blokowany – nadpisywać pliki zamiast kasować.
- Na PC `robocop_pc.exe` zajęty przez działające nagrywanie nie da się przelinkować – linkować pod inną
  nazwą albo czekać.

---

## Układ katalogów (jak RoboCop)

```
Contra\
  CLAUDE.md, README.md, COPYING, .gitignore, .gitattributes (releases/** -text)
  docs/PORTING.md, docs/release/amiga/    stan, decyzje, pomiary; teksty dla graczy PL/EN
  md/                                     kopia z RoboCopa (warstwa Mega Drive) + dopisane tryby VDP / HBlank
  game/                                   wiedza o kodzie gry (bez bajtów ROM): adresy, łatki (ct_game.h)
  port/pc/, port/amiga/native/, port/amiga/launcher/, port/amiga/version.h
  tools/                                  narzędzia z RoboCopa
  private/                                rom/, analysis/, sounds/, pełne ZIP-y – nigdy w gicie
  releases/amiga/                         wydanie (faza 5)
```

---

## Ryzyka (mierzyć, nie zgadywać)

- **Efekty w trakcie klatki (HBlank w RAM, licznik HV)** – renderer i model VDP mogą wymagać pracy
  linia po linii; koszt na 060 nieznany.
- Gra ciężka graficznie (dużo sprite'ów, duzi bossowie, możliwe cień/podświetlenie i przewijanie co
  linię) – render może być znacznie droższy niż 8,5 ms RoboCopa.
- Logika w VBlanku: długi wyjątek taska, inna migawka obrazu, możliwy `STOP` w pętli głównej.
- Nieznany sterownik dźwięku Konami; możliwy uścisk dłoni z Z80.
- Pad 6-przyciskowy w HAL-u.
- Prawo: żadnych bajtów ROM-u w repo publicznym ani w wydaniu (`tools/find_rom_bytes.py --git`,
  `make_release.sh` sprawdza paczkę).
