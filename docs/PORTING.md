# Contra: Hard Corps – port na Amigę 68060 (sposób C)

Dziennik portu: stan, decyzje, ustalenia z ROM-u, pomiary. Ogólny plan: `AmigaGAMES\PORTING_PLAN.md`,
wiedza o Mega Drive: `AmigaGAMES\MegaDrive_PORTING.md`, zasady projektu: `CLAUDE.md`.
Kod skopiowany z RoboCopa (`md/`, `port/pc/`, `port/amiga/native/`, `launcher/`, `tools/`);
`port/amiga/` jest jeszcze w stanie RoboCopa (do dopasowania w fazie 3).

## Stan prac

| Krok | Stan |
|---|---|
| 0.1 ROM w `private/rom/contra.md`, sumy, nagłówek, repo (`git init`, ROM poza gitem) | ✅ 1.12.2026 |
| 0.2 Wersja PC: ROM w Musashi, **model linii** (HBlank, licznik HV, potwierdzanie przerwań), renderer wzorcowy linia po linii | ✅ logo → tytuł → wybór postaci → fabuła → poziom 1 |
| 0.3 Wektory, start, VBlank, pętla główna, suma ROM-u | ✅ (niżej) |
| 0.4 Skan wykonanego kodu (20 000 klatek, 9260 instrukcji): `STOP`, `TAS`, `MOVEP`, zapisy A7, licznik HV | ✅ |
| 0.5 HBlank i efekty w trakcie klatki | ✅ rozpoznane (niżej); sposób na Amidze do decyzji |
| 0.6 Tryby VDP | ⏳ częściowo (tytuł, poziom 1); potrzebny dłuższy przebieg przez poziomy |
| 0.7 Dźwięk (sterownik Konami) | ⏳ |
| 0.8 Pad 6-przyciskowy, przyciski | ⏳ (A na wyborze postaci = wybór; A strzał, B skok – do potwierdzenia) |
| 0.9 Decyzje użytkownika | ✅ D1 (NTSC 60 Hz z vsync), D2 (HBlank interpreterem) |
| 2.1 PC: model linii, symulacja HBlanku (`md/hint_sim.c`) sprawdzona z Musashi | ✅ 97,8 % klatek identycznych; różnice = 1-klatkowe opóźnienia przy przejściach |
| 2.2 PC: szybki renderer linia po linii (`md/vdp_lines.inc`) | ✅ plany 0 różnic / 573 mln pikseli; sprite'y bez limitów na linię (różnice kilka px/klatkę) |
| 2.3 `md.c`: wypełnianie VRAM przez DMA (tryb 2) – wcześniej **nigdy nie wykonywane** | ✅ Contra używa 2× na klatkę |
| 3.1 Amiga 2 (A4000 + Warp 7060): gra natywnie od logo do poziomu 1 z bossem, vsync 60 Hz | ✅ 1.12.2026 |
| 3.2 Dźwięk (nagrania komend Konami, skrzynka Z80 `$1E00`) | ✅ Amiga 2: Paula, 0 przerw, muzyka wczytywana na żądanie – **odsłuch użytkownika ⏳** |
| 4 Wydajność: render 11–12 ms, tempo logiki 96,6 %, pomijane klatki obrazu | ⏳ |
| Zgłoszenia 0.04: bug001 boss (przewijanie kolumn B szybką drogą, 144 → 20,5 ms), bug002 logo H32 na środku | ✅ 2.12.2026 (niżej) |
| Runda 2 bossa (render 20,5 → 16,3 ms, gra przy bossie 33–37 → ok. 42 kl./s), wydanie 0.05 | ✅ 2.12.2026 (niżej) |

## ROM

| Pole | Wartość |
|---|---|
| Plik | `private/rom/contra.md` (BIN, 2 097 152 B), nigdy w gicie |
| Nagłówek | `SEGA GENESIS`, `(C)T-95 1994.SEP`, `CONTRA HARDCORPS`, `GM T-95106-00`, region `UJ`, I/O `J6`, bez SRAM |
| Suma w nagłówku | `$2E7C` = obliczona; **gra ją sprawdza** (`$37A`–`$39C`, przy błędzie czerwony ekran) |
| CRC32 / SHA-1 | `C579F45E` / `68ea84146105bda91f6056932ff4fb42aa3eb4a7` |

## Ustalenia z ROM-u

### Start, pętla główna, VBlank
- SSP `$FFFFFF00`, PC `$200` (standardowy kod Segi). Wektory wyjątków `$5A0+` = `bra *`.
- `$37A`: suma kontrolna ROM-u, `$384 cmp.w $18E,d0 / $388 beq` – na Amidze łatka `beq → bra`.
- Rejestr wersji `$A10001`: `$3AE` (start), `$C08` i `$5C46` (`btst #6` = PAL). **Na konsoli PAL gra
  zatrzymuje się na logu Konami** (sprawdzone na PC, 1500 klatek) – ten ROM działa tylko jako NTSC.
- **Pętla główna `$3E2`: `andi #$F8FF,sr`, potem `$3E6 move.l $A1B8.w,d0 / beq $3E6`, `jmp (a0)`.**
  Cała gra jest w VBlanku; pętla główna tylko czeka (na Amidze łatka czekania w tym jednym miejscu).
- **VBlank `$3FA`**: `jsr $8F4`, `jsr $AF8` (wysyłka do VDP), licznik opóźnienia `$A0DE`, blokada
  `$A078` (VBlank w toku – drugi VBlank wychodzi od razu), kilkanaście `jsr`, **`$46E andi #$F8FF,sr`**
  i dalej cała logika gry przy włączonych przerwaniach. W rozgrywce próbki PC na PC (Musashi) to głównie
  pętla obiektów `$522C` w VBlanku – na Mega Drive gra zajmuje większość klatki.
- Wniosek dla Amigi: wyjątek VBlank taska (jak Urban Strike) wystarcza; obniżenie IPL w VBlanku obsługuje
  już `priv_trap` (`andi #,sr`, zaległy VBlank). Migawka obrazu: po części VDP handlera (przy `$46E`
  albo po `jsr $AF8`) – do sprawdzenia.

### Skan wykonanego kodu (pokrycie PC, 20 000 klatek: tytuł, wybór, poziom 1)
- `STOP`, `TAS`, `MOVEP`, `RESET`: **brak** w wykonanym kodzie (trafienia z przeglądu bajtów to dane).
- Zapis stałej do A7: brak w wykonanym kodzie poza startem (SSP z wektora) – do potwierdzenia na Amidze.
- Licznik HV `$C00008`: czyta go **tylko handler HBlank w RAM-ie** (57 000 odczytów); 9 trafień w ROM-ie
  z przeglądu bajtów nie jest wykonywanych.

### HBlank i efekty w trakcie klatki (najważniejsze ryzyko)
- Wektor HBlank → `$FFFFE004`: **mały kod samomodyfikujący** w RAM-ie (przy każdej linii, R10 = 0):
  `cmpi.b #$D0,$C00008 / bcc koniec`, `R10 = 0`, zapis VSRAM pod adres z rozkazu (`$FFE018`),
  `move.w (tabela).w,$C00000`, `addq.w #2,$FFE022` (następne słowo tabeli), `rte`; od linii `$D0`
  `R10 = $FF` (koniec). Ten sam wzór na tytule (VSRAM 0 = plan A z `$E100`, rozciąganie logo) i na
  poziomie 1 (VSRAM 2 = plan B z `$E29E`, tło co linię).
- Statystyka (`[fx]`, 20 000 klatek): VSRAM zmieniany w trakcie klatki w **13 414 klatkach** (cała
  rozgrywka), przewijanie poziome inne w różnych liniach w ~2450 (tryb R11 = 3, co linię – z tablicy
  w VRAM, nie z HBlanku), zmiany CRAM w trakcie klatki: **0**, rejestrów (poza R10): pojedyncze klatki
  przy przełączaniu ekranów. Cień/podświetlenie: 0. H32: 511 klatek (logo Konami).
- **Wniosek:** obraz potrzebuje przewinięcia pionowego na linię (tabela VSRAM) i poziomego co linię;
  paleta jest stała w klatce, więc ekran 8-bit CLUT nadal wystarcza.

### Model linii w wersji PC (1.12.2026)
- `md.c`: `md.line_mode`, bieżąca linia, licznik HBlank z R10, oczekujące VINT/HINT kasowane przy
  potwierdzeniu (Musashi `M68K_EMULATE_INT_ACK` włączone – wcześniej poziom 6 wisiał na zawsze, co przy
  grze obniżającej maskę w VBlanku dawałoby zapętlenie), status: bit 3 VBlank tylko w VBlanku, bit 2 HBlank,
  bit 9 FIFO puste; licznik HV z linii i cykli w linii (NTSC 262 linie, 487 cykli). `US_OLDFRAME=1` = stary model.
- `md/vdp_ref.c`: **renderer wzorcowy linia po linii** (stan VDP zapisany na początku każdej linii:
  rejestry, VSRAM, CRAM, przewinięcie poziome tej linii): H32/H40, przewijanie poziome całość/8 linii/linia,
  pionowe całość/2 kolumny, okno, sprite'y z limitami na linię i maskowaniem, priorytety, cień/podświetlenie.
  Zrzuty `US_SHOT_EVERY` w modelu linii idą przez niego (RGB). Szybki renderer (`vdp_render.c`) jeszcze nie
  zna efektów linii – `US_CHECK_RENDER` porównuje go ze starym wzorcem.
- Skrypt wejść: `tools/autopad/gen_script.py` (`walk`: start, wybór Raya, fabuła, marsz z ogniem);
  zestawienie zrzutów: `tools/contact_sheet.py`.

## Amiga: jak gra działa natywnie (1.12.2026)

- Łatki w kopii ROM-u (i w stronie-cieniu `$0-$FFF`, bo wszystkie są poniżej `$1000`):
  `$388 beq → bra` (suma ROM-u), `$3E6` pętla główna → `jsr ct_hal_idle_asm` (wraca z d0 = `$FFA1B8`),
  `$468 jsr $1EDBE` → `jsr ct_hal_snap_asm` (koniec części VDP handlera VBlank, potem `jmp $1EDBE`).
- **VBlank w zwykłym kontekście zadania:** gra śpi w `ct_hal_idle_c`; VBlank (sygnał tykacza) wyjątek zadania
  tylko zapisuje do licznika `g_vb_due`, a pętla czekania woła handler gry (`$3FA`, cała logika). Gdy VBlank
  przyjdzie, kiedy gra pracuje (logika, render portu), też jest **odkładany** (licznik do 4) zamiast
  zagnieżdżonego wywołania – gra zbyłaby go blokadą `$A078` i straciła klatkę logiki przez spóźnienie
  zrobione przez render portu. Zapas: 30 tyknięć bez pętli czekania → stare dostarczenie z wyjątku.
- **Migawka przy `$468`:** symulacja HBlanku (`md_hint_frame`) zmienia VSRAM / R10 jak prawdziwe
  przerwania i zapisuje stan każdej linii; **render dopiero w pętli czekania** (po logice), z pominięciem
  klatki obrazu, gdy czekają zaległe VBlanki (najwyżej 3 pod rząd). Sprawdzenie na PC (`US_HINTCHECK=3`):
  render z VRAM po logice = render z VRAM przy `$468` w 99,5 % klatek (różnice przy przejściach ekranów).
- Tykacz nie rysuje sam (wspólne pamięci podręczne renderera – obraz częściowy); po 5 tyknięciach bez
  migawki prosi zadanie gry o render bieżącego stanu (`g_fallback_req`, ekrany bez pełnego VBlanku gry).
- Rozgrywka: `$FFA082 = 1` (`CT_INGAME`); `$FFA09E` = 1 to ekran fabuły.
- Diagnostyka: `DUMPEVERY=N` (co N tyknięć `RAM:ctdump_NN.bin`: VDP, klatka **w chwili wysłania**, RAM gry),
  `tools/dump_sheet.py` (arkusz PNG). `VDPDUMP` zapisuje też RAM gry. **`clutshot` przy vsync (potrójny
  bufor) pokazuje nieaktualny bufor ekranu** – oceniać klatki z `DUMPEVERY`.
- Błąd wspólnego renderera (dotyczy też RoboCopa i Urban Strike na Amidze): maska przezroczystości liczyła
  6 bitów indeksu, a kolory 17–19 idą na pióra 64–66 (bit 6) – piksele tych kolorów w planie A i sprite'ach
  nakładane OR-em. Poprawione (`>> 6`) w `cell_row_msk` i `ac_merge8`.

### Pomiary (Amiga 2: A4000 + Warp 7060, 68060; scena `AUTOSTART AUTOPAD=ct_perf.txt AUTOQUIT=5400`, 90 s)

| Wersja | VBlanki gry / tyknięcia | Render | Wolne CPU w grze | Uwagi |
|---|---:|---:|---:|---|
| render przy `$468` (w handlerze VBlank, IPL 6) | 5319 / 5400* | 10,1 ms | 40 % | *część zagnieżdżona (bez logiki) |
| render w pętli czekania, plan A z kafelków na linię | 3788 / 5400 | 14,5 ms | 0 % | tykacz rysował równolegle – obraz częściowy |
| + tykacz bez renderu, pusty wiersz kafelka, wiersze bez komórek wysokich | 4746 / 5400 | 11,1 ms | 8–10 % | tempo gry 88 % |
| + plan A z pamięci podręcznej | | 11,1 ms | | A 5,2 → 3,4 ms |
| + VBlanki odkładane do pętli czekania | **5216 / 5400** | 11,8 ms | 0 % | tempo logiki ~100 %, 1176 klatek obrazu pominiętych |

| + plan B i niski A w jednym przebiegu linii (`line_ba_fused`) | 5215 / 5400 | 11,7 ms | 0 % | B+A 7,0 → 6,6 ms w rozgrywce |
| + aktualizacja komórek tylko widocznych (znacznik klatki) | | | | aktualizacja B 0,9 ms, A 0,7 ms – bez zmiany (opóźnienia pamięci) |
| (nieudane) komórki wysokie z listy kolumn | | | | plany wysokie 4,5 → 6,5 ms – wycofane |

Wnioski (Amiga 2): render linia po linii jest ograniczony pamięcią, nie obliczeniami – przebieg B+A czyta
2 × 320 B i zapisuje 320 B na linię (~215 KB na klatkę), każdy przypadkowy odczyt tablic komórek / VRAM
to chybienie L1 (8 KB). Pomiary między przebiegami różnią się (AUTOPAD dochodzi do różnych miejsc poziomu)
– do dalszej optymalizacji potrzebna **stała scena** (zapis stanu / AUTOPOKE).

#### Stała scena (1.12.2026, Amiga 1: A1200 + Warp 1260, 68060)

Zrzuty `DUMPEVERY=1 DUMPFROM=3000` (40 kolejnych klatek poziomu 1 z bossem, `RAM:ctdump_NN.bin`) i tryb
`ContraNative <rom> renderbench RAM:ctdump 40 6 [CHECK]`: stan VDP + RAM gry → symulacja HBlanku →
`md_render_frame_lines`, czasy tylko renderu (pierwszy obieg rozgrzewa pamięci podręczne). `CHECK`
rysuje każdą klatkę też starą drogą i porównuje piksele. Powtarzalność: ±10 µs między przebiegami.

| Zmiana | Render | Przygot. | B+A nisko | Plany wysoko | Zgodność |
|---|---:|---:|---:|---:|---|
| punkt wyjścia (0.02) | 12,96 ms | 1,20 | 5,13 | 3,87 | – |
| B wysoki z pamięci podręcznej (`s_bh`), wiersze z komórkami wysokimi z `cells_update` zamiast przeglądu całych tablic nazw 64×64 | 10,92 ms | 0,48 | 5,01 | 2,54 | CHECK 0 px |
| (nieudane) wszystkie plany w jednym przebiegu, piksele wysokie z bitem 7 (`HIBIT`) | 12,92 ms | | 7,54 | 1,98 | CHECK 0 px – wyłączone |
| (bez zmian) bufory planów przesunięte w zestawach L1 o 512 B | 10,83 ms | | | | |
| okno (HUD, 40 linii) z pamięci podręcznej (`s_wcache`) | **9,56 ms** | 0,49 | 4,93 | 1,26 | CHECK 0 px |

Gra (Amiga 1, `AUTOSTART AUTOPAD=ct_perf.txt AUTOQUIT=5400`, 90 s): render 11,8 → **9,5 ms**, pominiętych
klatek obrazu 929 → **341**, VBlanki odłożone 757 → 242, wolne CPU 4 → 10 %. PC `US_CHECK_LINES=1`
(5401 klatek, `walk.txt`): plany 0 różnych pikseli; sprite'y – znane różnice (limity / maskowanie).
Teraz największe: B+A nisko 4,9 ms (ograniczone pamięcią: ~900 B na linię), sprite'y 1,0 ms,
aktualizacja B/A 1,5 ms.

Druga runda (1.12.2026, Amiga 1; `renderbench ... WT` = bufor klatki write-through):

| Zmiana | Stała scena | Gra (90 s) | Uwagi |
|---|---:|---|---|
| (nieudane) renderer pasami 8/16/32 linii (`BAND=n`) | 10,8 / 10,1 / 9,8 ms (bez pasów 9,5) | | wyłączone, CHECK 0 px |
| bufory klatki **write-through** (mmu.library, kontekst gry; 68060 copyback wczytuje linię przed zapisem) | 9,70 → **9,03 ms** (B+A 4,95 → 4,31) | render 9,45 → 8,95 ms | opcja `NOWT` |
| aktualizacja komórek maską kolumn na wiersz (`NOROWMASK`) | 8,85 → 8,75 ms | | przerysowań tylko ~5 komórek na klatkę – koszt to samo sprawdzanie |
| migawka linii: CRAM tylko linii 0, VSRAM 4 B (pełny przy R11 bit 2), pola szybkiego renderera na początku struktury 240 B wyrównanej do 16 | md_hint_frame 0,53 ms | md_hint_frame 1,36 → **1,04 ms**, logika 3,8 → **3,0 ms** | PC: CRAM wszystkich linii (porównania) |
| stany linii też write-through | | 1,04 → 1,01 ms | bez znaczenia |
| **DMA 68k → VRAM blokiem** (`md.c`: VRAM, krok 2, źródło w RAM/ROM, bez zawinięcia – `memcpy` i jedna wersja na kafelek; ~480 słów na klatkę, 93 % tą drogą) | | logika 3,0 → **2,5 ms** (maks. 54 → 25 ms), wolne CPU 19 → **23 %** (koniec sceny 20 %), pominiętych klatek ~360 → ~240 | PC: 37 zrzutów co 150 klatek bajt w bajt jak przed zmianą |
| **limity sprite'ów w szybkiej drodze** (20 sprite'ów / 320 px na linię w H40, maskowanie X = 0 – jak `md/vdp_ref.c`; najpierw sumy różnicowe, dokładnie tylko linie ponad limitem; raz na klatkę; `NOSPRLIMITS`) | 8,83 → 9,05 ms (scena z bossem) | | PC `US_CHECK_LINES`: różnice sprite'ów 83 860 → **2657 px** w 5401 klatkach, plany 0 (reszta: niski sprite wcześniej na liście zakrywa wysoki) |
| odświeżanie komórek: komórka widoczna w poprzednim renderze sprawdzana tylko znacznikami zmian bloków VRAM (`md_tile_dirty` ustawiany w `md.c` przy zapisie, czyszczony po renderze; `NOCHGMAP`). Wersja z porównaniem 2048 wersji co klatkę nic nie dawała (10 KB odczytów) | 9,13 → **8,78 ms** (aktualizacja B/A 0,74 → 0,58 ms każda) | render ~8,7 ms, wolne CPU 22 % (koniec sceny 19 %), pominiętych ~240 | CHECK 0 px, PC plany 0 |
| **jedna warstwa sprite'ów jak w VDP**: wysoki sprite za niskim (dalej na liście) nie wychodzi na wierzch – komórki wysokiego sprite'a nachodzące na przedni niski rysowane piksel po pikselu z zasłanianiem (`NOSPRLAYER`) | 8,83 → 8,99 ms (scena z bossem) | gra działa, wolne CPU 20 % | PC `US_CHECK_LINES`: **0 różnych pikseli także ze sprite'ami** (5401 klatek; było 2657) – szybka droga = wzorzec |
| (nieudane, sprite'y) pasy 8/16/32 linii dla samych sprite'ów (`SPRBAND=n`); komórki sprite'ów przy krawędzi ekranu tablicami zamiast `tile_pixel` | pasy wolniej (10,4/9,6/9,3 vs 9,0 ms); krawędź −0,1 ms | | rozbicie: rysowanie ~99 komórek 0,9 ms, limity 0,19 ms, reszta pętli 0,3 ms |
| **Y sprite'a 9 bitów** (10 tylko w przeplocie, jak VDP i wzorzec): sprite z bitem 9 (boss) znikał w szybkiej drodze | | | PC 0 różnic |
| (wyłączone, `LINECOPY`) kopia na kartę tylko linii o zmienionym podpisie (przewinięcia, wersje wierszy komórek i okna, suma sprite'ów z wersjami kafelków) – kopiuje 34–41 % linii, ale `LCVERIFY` (odczyt bufora ekranu po kopii) znalazł 110–285 linii z resztkami sprite'ów (pasy 8 linii) – brakuje jeszcze jakiegoś wejścia podpisu; **użytkownik widział błędy obrazu** w tych testach. Domyślnie pełna kopia: `LCVERIFY` 0 różnych linii | | | do zbadania |
| **przyczyna resztek przy `LINECOPY`**: suma sprite'ów linii mieszała pola XOR-em i jednym mnożeniem – dwa sprite'y przesuwane razem o 8 px zmieniały ten sam bit z przeciwnym znakiem i suma się nie zmieniała (PC `US_LCCHECK=1`: symulacja 3 buforów ekranu, sprite'y 9 i 10 bossa x 344→320). Poprawka: każdy sprite i podpis linii przez finalizer MurmurHash3 (`fmix32`) | | | PC `US_LCCHECK` 5401 klatek: **0 różnych linii**, kopiowane 43–46 % (co klatkę / co 2.); na Amidze jeszcze nie sprawdzone (Amiga 1 zajęta, Amiga 2 poza siecią) – `LINECOPY` dalej domyślnie wyłączone |
| **kopia tylko zmienionych linii włączona domyślnie** (`NOLINECOPY` wyłącza) | | Amiga 1, 90 s: `LCVERIFY` 0 różnych linii z 1 193 024; kopiowane 37 % linii; kopia na kartę 1,61 → **0,72 ms**, wolne CPU 20 → **26 %** (koniec sceny 16 → 23 %), pominiętych 259 → 245 | |

Klatka w grze teraz (Amiga 1, 90 s, wartości różnią się między przebiegami o ~0,5 ms): logika gry
(handler VBlank z migawką linii) ~3,0 ms, render ~9,0 ms, kopia na kartę (tykacz) 1,5 ms, mikser 0,27 ms,
**wolne CPU 18–19 %** (koniec sceny stale 16 %; przed fazą 4: 4 %), pominiętych klatek obrazu ~280–450
(przed: 929). Interpreter HBlanku: ~20 wywołań na klatkę po ~5 rozkazów – tani. PC `US_CHECK_LINES`:
plany 0 różnych pikseli (5401 klatek).

Następne (faza 4): renderer pasami w L1 (wszystkie przebiegi na paśmie 8–16 linii, potem jedna
kopia – bez wielokrotnego odczytu i zapisu bufora 70 KB); stała scena pomiarowa ✅; plany wysokie tańsze (B wysoki z pamięci podręcznej z maską);
sprite'y z limitami na linię (wierność); render do VRAM karty (PORTING_PLAN faza 4 p. 1).

## Zgłoszenia do 0.04 (2.12.2026, Amiga 1 gracza: A1200 + Warp 1260, RTG 8 bit 59,9 Hz, Paula, pad CD32)

Pliki z serwera gier: `reports/20261202-204335-44` (bug001) i `20261202-204450-45` (bug002). Zrzuty i zapisy
stanu zrobione na ekranie GAME OVER / logo, nie przy bossie – scena odtworzona na PC skryptem.

### bug001: pierwszy boss ok. 5 kl./s

- **Dojście do bossa na PC:** `tools/autopad/gen_boss.py` (B = strzał, C = skok, prawo; góra od klatki 23100
  na wspinaczkę) + **życia `$FFFA0C` = 3 w każdej klatce** (`US_POKE="0:FFFA0C:3:1"`; PC: klatka 0 w `US_POKE`
  = co klatkę; `$FFA1F9` to tylko licznik na pasku). Boss (olbrzymi robot z okiem) od ok. klatki 24 700.
  Uwaga: stary `walk` z `gen_script.py` strzelał A (= zmiana broni) i stał w miejscu.
- **Przyczyna:** przy bossie gra włącza **R11 = $07 – przewijanie pionowe co 2 kolumny** (plan B przechyla się
  kolumnami; VSRAM A = 0 wszędzie). Szybki renderer odsyłał każdą klatkę z R11 bit 2 do drogi wzorcowej
  (`md_render_frame_ref`, piksel po pikselu): **144 ms na klatkę** na Amidze 1.
- **Poprawka (`md/vdp_lines.inc`):** kolumny planu B w szybkiej drodze. Kolumna ekranu jak we wzorcu
  (`c = ((x − (hs & 15) + 16) >> 4) − 1`, obcięte do 0..19), linia dzielona na odcinki 16 px (`vcol_segs`);
  plan B dalej z pamięci podręcznej `s_bc` / `s_bh` – `cells_update` dostaje „wirtualne linie” (linia × różne
  wiersze komórek kolumn), więc aktualizuje każdą widoczną komórkę; B nisko składany do bufora linii (`s_lineb`,
  L1) i łączony z niskim A w `line_ba_fused_src`; B wysoko odcinkami (`line_bh_seg`). Gdy wszystkie kolumny
  mają tę samą wartość – zwykła droga bez zmian. Kolumny planu A (nie występują w Contrze) – dalej wzorzec.
  Klatki z kolumnami kopiowane na kartę w całości (podpisy linii nie znają przewinięć kolumn). `NOVCOL` = stara droga.
- **Sprawdzenie PC** (`US_CHECK_LINES=1`, 40 000 klatek do bossa i dalej): **0 różnych pikseli** (plany i sprite'y),
  renderów z kolumnami B szybką drogą 14 356 (porównanie rysuje każdą klatkę dwa razy: bez i ze sprite'ami).
- **Stała scena z bossem** (`US_CTDUMP=… US_CTDUMP_FROM=26000`: 40 klatek z PC w formacie `DUMPEVERY`,
  `ContraNative <rom> renderbench RAM:ct/bd 40 3 [CHECK]`, Amiga 1: A1200 + Warp 1260, 68060):

| Wersja | Render (średnio) | Klatki z kolumnami (20) | Klatki bez kolumn (16) | CHECK |
|---|---:|---:|---:|---|
| 0.04 (wszystko wzorcem) | **144,0 ms** | | | |
| kolumny B szybką drogą | 22,2 ms | 28,9 ms | 15,5 ms | 0 px |
| + B nisko przez bufor linii i fused z A, wiersze `cells_update` bez powtórzeń | **20,5 ms** | 25,6 ms | 15,6 ms | 0 px |

  Rozbicie klatki z kolumnami: aktualizacja B 2,0 ms, B+A nisko 9,3 ms, plany wysoko 10,8 ms (boss leży
  w wysokich komórkach B: 208 linii; A wysoko 184 linie). Odczyt `s_bc` / `s_bh` w kolumnach to inny wiersz
  bufora co 16 px – ograniczone pamięcią, jak cała droga linii.

  **Runda 2** (decyzja użytkownika „przyspieszyć bossa”, 2.12.2026). Sceny z PC (`US_CTDUMP`): `bd` (boss,
  40 klatek od 26 000; 0–19 prawie wszystkie z kolumnami), `bu` (= `bd` 24–39, bez kolumn), `la` (poziom 1,
  autostrada, 6000–6039), `lb` (poziom 1, tunel z robotem kroczącym, 12 000–12 039). Renderbench, Amiga 1:

| Zmiana | bd (40) | bd 0–19 | bu (16) | la | lb | Sprawdzenie |
|---|---:|---:|---:|---:|---:|---|
| punkt wyjścia (runda 1) | 20,5 ms | 25,6 | 15,6 | | | |
| znaczniki „kolumny różne” liczone w `md_line_capture` (`pad[0]`) zamiast przeglądu VSRAM 224 linii przy renderze (przygotowanie 1,6–1,9 → 0,5 ms) | 19,7 | | | 12,5 | 13,3 | CHECK 0 px |
| plany wysokie w przebiegu wspólnym (bit 7, `line_all_fused`) **samoczynnie od 120 linii z komórkami wysokimi** (`md_render_hibit = 2`; `HIBITMIN=`, `NOHIBIT`, `HIBIT` = zawsze); kolumny B przez bufor linii `s_lineh` | 17,7 | | 14,1 | 12,5 (zawsze: 15,2) | 10,9 | CHECK 0 px, PC 0 |
| przebieg wspólny: B niski nie czytany pod pełną komórką niskiego A; puste komórki B wysokiego bez czytania `s_bh` | 17,7 | 23,0 | 12,5 | 12,6 (zawsze: 13,9) | 10,5 | CHECK 0 px, PC 0 |
| kolumny: B niski i wysoki jedną pętlą po 20 odcinkach bez listy odcinków (`vcol_fill2`; `NOVCOLFILL2` = stara) | **16,2** | **19,4** | **12,5** | 12,6 | **10,5** | CHECK 0 px, PC 0 |
| (nieudane) odcinki B pod pełnym niskim A bez odczytu (`VCOLCOVER`, 31 % odcinków) | 16,5 | 20,5 | | | | sprawdzanie komórek droższe niż odczyt – wyłączone |
| podpisy linii także w klatkach z kolumnami (przewinięcie i wersja wiersza każdej kolumny) – kopia na kartę tylko zmienionych linii | – | – | – | – | – | PC `US_LCCHECK` 40 000 klatek (co klatkę i co 2.): 0 złych linii, kopiowane 62–64 % |
| (nieudane) znaczniki komórek A w jednym bajcie (`s_ac_flag`) | 16,7 | | 12,7 | 12,0 | 10,6 | w szumie ±0,3 ms – wycofane |
| maska bajtów niezerowych 3 rozkazami (`NZ7`) zamiast 13 we wszystkich nakładaniach | 15,9–16,2 | | 12,1 | 12,3 | 10,5 | CHECK 0 px (bd, la), PC 0 |
| bufory linii kolumn przesunięte o 16 − (hs & 15): zapisy odcinków wyrównane do 16 | 16,3 | 20,1 (przed: 20,4–20,9 w tym samym przebiegu) | **12,0** | 12,6 | 10,4 | CHECK 0 px, PC 0 |
| **0.04 dla porównania (ta sama seria)** | **144,4** | | **143,9** | **12,6** | **13,0** | (0.04: R11 bit 2 = cała klatka wzorcem, także bez różnic w kolumnach) |

  PC `US_CHECK_LINES` (40 000 klatek, porównanie bez bitu 7) po każdej zmianie: 0 różnych pikseli, także
  z `US_HIBITMIN=0` (przebieg wspólny w każdej klatce) i `US_HIBIT=0`. Wniosek z rundy 2: koszt kolumn był
  w dużej części narzutem pętli (lista odcinków, wywołania), nie samą pamięcią.
- **Gra na Amidze 1** (`AUTOSTART AUTOPADREL AUTOPAD=boss1.txt AUTOPOKE=0:FFFA0C:3:1`, `boss1.txt` = skrypt PC od
  początku rozgrywki; `AUTOPADREL`: czasy od pierwszego tyknięcia z `$FFA082 = 1`, przed nim A / B co kilka
  sekund na wybór postaci i teksty fabuły; `AUTOPOKE` z tyknięciem 0 = co tyknięcie; wiersz `[okres]` co 10 s
  w dzienniku). Przebieg 34 000 tyknięć (9,5 min): skrypt doszedł do bossa ok. 22 000 tyknięć od początku rozgrywki
  (jak na PC), dalej 9 okresów walki z bossem. **Przy bossie: VBlanki gry 598–601 na 600 tyknięć (logika w pełnym
  tempie 60 Hz), pominiętych klatek obrazu 230–280 na 600 → ok. 33–37 kl./s obrazu, render średnio 13,5 ms**
  (z klatkami bez kolumn), klatek z kolumnami B 100–160 na 10 s, wolne CPU 0–7 %. Przed bossem: 0–20 pominiętych
  na 600, render 12,8–13,0 ms. Gracz na 0.04: ok. 5 kl./s i spowolniona gra (render wzorcem 144 ms > 16,7 ms klatki).
  Przebiegu „przed” w grze nie powtarzałem (renderbench to samo pokazuje deterministycznie).

  **Gra po rundzie 2** (ten sam skrypt, Amiga 1, trzy przebiegi po 9,5 min; wersja wydania 0.05 = ostatni):

| Wersja | Boss: pominiętych / 600 | Boss: kl./s obrazu | Boss: render | Boss: wolne CPU (okresy 5 s) | Poziom 1 przed bossem: pominiętych / render |
|---|---:|---:|---:|---:|---|
| runda 1 | 230–280 | 33–37 | 13,5 ms | 0–7 % | 0–20 / 12,8–13,0 ms |
| + przebieg wspólny samoczynnie, `vcol_fill2` | 166–220 | 38–43 | 12,7 ms | | 0–2 / 9,8–10,5 ms |
| + podpisy linii kolumn, `NZ7` | 168–224 | 38–43 | 12,8 ms | | 0 / 10,0–10,1 ms |
| **0.05** (+ wyrównane bufory linii) | **150–214** (średnio 182) | **39–45** (średnio 42) | 12,9 ms | **16–22 %** | **0 / 10,0–10,2 ms** |

  We wszystkich: VBlanki gry 599–601 na 600 tyknięć (logika w pełnym tempie 60 Hz). Pomijane klatki przy bossie
  to prawie dokładnie klatki z kolumnami B (110–180 na 10 s): render takiej klatki ok. 20 ms (bez kolumn 12 ms),
  logika 2,5 ms, kopia na kartę 1,0 ms, mikser 0,3 ms – nie mieści się w 16,7 ms. Wolne CPU przy bossie średnio
  ok. 20 %, bo klatki bez kolumn mieszczą się z zapasem.
  **Koniec optymalizacji bossa w tej rundzie:** ostatnie kroki dawały po 0,3 ms (w szumie pomiaru). Pełne 60 kl./s
  przy bossie wymaga ok. 8 ms mniej w klatce z kolumnami – dalsze możliwości (większa praca): pętla przebiegu
  wspólnego w asemblerze, aktualizacja komórek B bez „wirtualnych linii” (2,0 ms zamiast 0,65), render tylko
  zmienionych linii (podpisy przed renderem, sprite'y z maską linii).
- **Logo Konami na prawdziwej Amidze** (Amiga 1, 0.05, `DUMPEVERY=3 DUMPFROM=1000`, `dump_sheet.py`): na środku.
### bug002: logo Konami przesunięte w lewo

- Logo Konami jest w **H32** (256 px; w Contrze tylko ten ekran, ok. 511 klatek). Droga wzorcowa rysuje H32 od
  lewej krawędzi klatki 320, reszta tłem – środek logo wypadał na x ≈ 135 zamiast 160. Na konsoli obraz H32
  wypełnia ekran tak samo jak H40 (MAME pokazuje 256 px na całą szerokość), więc środek obrazu = środek ekranu.
- Poprawka jak w Ranger X: `md_h32_center()` (`vdp_lines.inc`) po renderze w `main_native.c` – przesunięcie
  o 32 px, brzegi kolorem tła (logo ma białe tło, więc brzegi też białe), kopia klatki w całości.
- Sprawdzenie (WinUAE, `DUMPEVERY=3 DUMPFROM=1000`, `dump_sheet.py`): logo na środku (przesunięte o +32 px
  względem zrzutu bug002). PC (zrzuty BMP wzorca) zostaje 256 px od lewej – porównania bez zmian.

## Wspólne poprawki portów MD (3.12.2026, z BattleTech / SoR2; `MegaDrive_PORTING.md` rozdz. 8)

| Punkt | Dotyczy Contry? | Co zrobione |
|---|---|---|
| 1. `bus_fast.c` `is_md_io()` – adres maskowany do 24 bitów (Fast RAM `$42xxxxxx` brany za port Z80/YM/VDP) | tak (ten sam kod) | pierwsza linia: górny bajt adresu `$00` albo `$FF`, inaczej to pamięć (BattleTech 9a8a0cb) |
| 2. Ekran RTG wyższy niż 224 linie | tak – Amiga 1 daje tryb „csgfx:320x240 8bit” (16 linii pod obrazem spoza bitmapy) | wysokość ekranu i okna z `DTAG_DIMS` trybu (224 < h ≤ 256), obraz na środku (`g_scr_y0`), pasy piórem 255 (czarne) w `blit_move16` (także przy kopii tylko zmienionych linii i `LCVERIFY`) i `WriteChunkyPixels`. H32 (logo) już wyśrodkowane w buforze 320 |
| 3. Rejestry sterujące portów `$A10008–$A1000D` | tak – kod startowy `$200: tst.l $A10008 / tst.w $A1000C` (było `$FF` → zawsze ścieżka resetu `$28C`) i `$34C: btst #6,$A1000D` | `$A10009/B/D` = ostatnio zapisana wartość (po włączeniu 0), `$A10008/A/C` = 0 (BattleTech d5c9c5d). PC: RAM przy MAME 0.289 (`genesis`, bez wejść) bliżej niż przed zmianą (klatka 2500: 242 różnych bajtów zamiast 416, reszta to fazy animacji); ustawienia po starcie gry takie same jak przed zmianą (życia `$FFFA0C` = 3, `$FFFA00–1F` bajt w bajt) – Contra nie ma ustawień zależnych od tego testu |
| 4. `lines_slow` bez `md_render_pk_forget` | nie – Contra nie ma zachowanego tła (`pk`); każda klatka rysowana w całości, a po klatce drogą wzorcową podpisy linii są nieważne (pełna kopia na kartę) | – |
| 5. Nagłówek WAV nagrań 52 781 Hz także w NTSC | tak – nagrania z `US_NTSC=1` mają 53 267 próbek/s (240 s = 12 784 100 próbek = 887,8 na klatkę; nagrywarka bez błędu „+czas sterownika” z SoR2), nagłówek mówił 52 781 → na Amidze dźwięki o 0,9 % za niskie i za wolne | `md_audio.c`: nagłówek według `md.ntsc`; **bez przegrywania:** `tools/fix_wav_rate.py` poprawił nagłówki 217 nagrań w `private/sounds/raw`, konwersja od nowa (`snd_convert_ct.py --limit-ids …`, kilka minut): `private/sounds/amiga` 150 MB (stare 0.05 w `private/sounds/amiga_0.05`), nagrania o 0,9 % krótsze, pętle przeliczone (np. B8 12,2–219,0 s → 12,2–217,0 s). Nowe dźwięki trafią do pełnej paczki przy następnym wydaniu |

Sprawdzenie PC: `US_CHECK_LINES` 40 000 klatek do bossa i dalej – 0 różnych pikseli, przebieg gry taki sam (klatek z kolumnami 14 356 jak przed zmianą).
Amiga 1 (A1200 + Warp 1260, 3.12.2026, krótki test): tryb „csgfx:320x240 8bit”, ekran 240 linii z obrazem na środku;
logo → tytuł → wybór postaci → poziom 1 (skrypt `boss1.txt`, ok. 110 s), 600 VBlanków gry na 600 tyknięć w rozgrywce;
Esc w grze → pytanie → Esc = powrót do tytułu, na tytule Esc, Esc = wyjście; procesu gry po wyjściu brak. `Avail FLUSH`
przed / po: Chip bez zmian, Fast −14 760 B (dziennik `RAM:ct/md.log` 11 KB w RAM:). Zrzut `shot` AmiAgenta na ekranie
8-bit ma złe kolory i treść – pasów nie da się na nim ocenić (do obejrzenia przez użytkownika).

## Dźwięk (1.12.2026)

- **Protokół Konami:** `$A8042` (d0.b = numer; przyjmuje `$01-$D9` i `$F1-$FF`) dopisuje bajt do kolejki 256 B
  w RAM-ie gry `$FF9C10` (indeks zapisu `$FF9D10`); `$A8098` w każdym VBlanku (`$462`), gdy skrzynka Z80
  `$A01E00` = 0, przekazuje tam jeden bajt (BUSREQ, IPL 7). Sterownik Z80 (wgrany przez `$A8142`) zeruje
  skrzynkę. Inne zapisy 68k do RAM-u Z80 – tylko wgranie sterownika.
- Komendy sterujące (PC, `US_KSEQ="BE@0,F1@180"`): **`$F1` cisza od razu, `$FA` wyciszenie ok. 2,5 s,
  `$F4` pauza, `$F5` wznowienie**, `$F2`/`$F3` muzyki nie zmieniają.
- Nagrania na PC: `US_KREC=katalog US_KREC_IDS=01-D9` (po klatce 400 68k stoi, `$F1`, potem numer do skrzynki,
  WAV do ciszy albo 240 s), `port/pc/build/krec.ps1` (kilka procesów). Muzyka (pętla, 240 s): `$B8–$CB`,
  `$D0–$D3`…; reszta to efekty (0,2–3,6 s). `$01` cisza. Konwersja: `tools/snd_convert_ct.py --limit-ids …`
  → `private/sounds/amiga` (USN2, 8 bit, 22 030 Hz; muzyka stereo – Konami panoramuje).
- **Amiga:** tykacz `snd_konami_poll` czyta i zeruje skrzynkę `$1E00` (bez łatania gry) → mikser Pauli
  (`snd_paula.c`). **Muzyka na żądanie:** nagrania utworów to 3–10 MB (razem ~120 MB) – w pamięci tylko
  efekty (3,4 MB); utwór wczytuje proces `contra-sndload` przy pierwszym starcie, w pamięci najwyżej 2 utwory
  (zwalnianie pod `Forbid`, gdy mikser czeka). Amiga 2: wczytanie ≤ 560 ms, 0 przerw Pauli, mikser 0,27 ms
  na tyknięcie, pamięć po wyjściu co do bajta. `SNDPRELOAD` = wszystko z góry.
- **Muzyka tylko z tablicy utworów gry (1.12.2026, jak poprawka RoboCopa).** Tablica utworów w ROM-ie
  `$A782` (słowa, indeks = numer utworu): `$B7, $CA, $CB, $B8–$BE, $D0–$D3, $CF, $BF–$C9, $CD, $CC, $CE`.
  `snd_convert_ct.py` bierze ją domyślnie (`--music-ids`; `""` = stara reguła „≥ 10 s albo LIMIT”).
  Zmiana w `sounds/` (5 plików): `$D9` (szum, płaski widmowo, powtarza się co ~1,1 s, nie jest w tablicy)
  był muzyką i zastąpiłby utwór poziomu – teraz efekt z pętlą, 20 s mono (było 240 s stereo, 5,3 MB);
  krótkie utwory `$B7, $CC, $CD, $CE` (3,5–7,6 s) przeszły z efektów do muzyki. Odwołania do `$00D9` w ROM-ie
  (`$13B30`, `$147C0`) to tablice klatek animacji, nie dźwięk. Amiga 2, 90 s gry: 216 nagrań, efekty
  3887 KB, brak próbki 0, przerwy Pauli 0, wczytań muzyki 3 (najdłuższe 620 ms).
- Do sprawdzenia: odsłuch (głośność efektów wobec muzyki – szczyt miksu 8192 = obcinanie), miejsca pętli.
- Przyciski (PC, zrzuty): **B = strzał, C = skok, A = zmiana broni** – domyślne klawisze z RoboCopa pasują
  (Z = strzał, X = skok, A = broń).

## Zgłoszenia błędów: WarpReport (1.12.2026, `MegaDrive_REPORT.md`)

- F10 / Help → pauza (bez VBlanków gry, dźwięk wyciszony) → `user/bugNNN/` (`bugNNN.txt`, `bugNNN-screen.bmp`,
  `bugNNN.bin`) → osobny proces `contra-report` (kontekst domyślny): `WBenchToFront` + `SystemTags` z czekaniem
  na `<szuflada gry>/WarpReport GAME="Contra Hard Corps" VERSION=Contra-<v> FILE …` → ekran gry z powrotem,
  koniec pauzy. Bez programu WarpReport w szufladzie – stare okienko w grze. Wyjście z gry przy otwartym
  WarpReport czeka na jego zamknięcie. Przedrostek na serwerze gier: `Contra-` (strona `/contra`).
- WarpReport kopiowany do szuflady gry przez `tools/make_release.sh` (z `MegaDrive_common/WarpReport/build`).
- **Test Amiga 2 (1.12.2026):** z pełnego ekranu gry F10 → okno „Contra Hard Corps: report a bug” na Workbenchu
  → Ctrl-C (rc 5) → ekran gry na wierzchu i aktywny, gra dalej, wyjście normalne; po teście bez procesów gry
  i WarpReport. Wysyłka `SEND TEXT="TEST Contra"` z plikami bug001 (210 KB): **REPORTED 37**, dotarło na serwer.

## Do decyzji użytkownika

1. ~~ROM / system~~ – rozstrzygnięte: D1.
2. ~~Efekty HBlank~~ – D2 (wstępnie): na Amidze** – propozycja: HAL rozpoznaje wzór handlera w `$FFE004` (sprawdzone bajty)
   i przy migawce obrazu liczy przewinięcie pionowe każdej linii z tabeli w RAM-ie (koszt bliski 0);
   gdy kod jest inny – zapas: wykonanie handlera „na sucho” 224 razy (licznik HV udawany, ok. 5 dostępów
   do VDP na linię przez szybki bus error, szacunek 2–4 ms na klatkę – do zmierzenia). Renderer szybki
   dostaje przewijanie poziome i pionowe na linię.
3. Nazwa wydania (`Contra Hard Corps`, `ContraHardCorps`, `Contra` / `ContraNative`), dźwięk (nagrania
   jak RoboCop), sterowanie (pad 6-przyciskowy – do zbadania), licencja (GPL 2), nagrania poza paczką publiczną.

## Decyzje

- D1 (1.12.2026, użytkownik): **NTSC 60 Hz, VBlank gry z odświeżania ekranu.** Obraz na Amidze (HDMI
  Warpa) jest 60 Hz, więc gra chodzi jako konsola USA (`$A10001 = $A0`, `md.ntsc = 1`), a każdy VBlank
  gry wyzwala odświeżenie ekranu RTG (potrójny bufor, czekanie na `dbi_SafeMessage`, jak Urban Strike
  `SYSTEM=AUTO` przy 60 Hz – `MegaDrive_PORTING.md` 4.11). Bez sygnału z karty – takt 60 Hz z
  `timer.device`. Wersja PAL (Probotector) odpada. Klatka obrazu idzie na ekran w tym samym
  odświeżeniu, bez powtarzania i gubienia klatek.
- D2 (1.12.2026, przyjęte wstępnie – użytkownik nie zgłosił uwag): HBlank na Amidze przez rozpoznanie wzoru
  handlera `$FFE004` i przewinięcie na linię z tabeli w RAM-ie; zapas – handler wykonywany „na sucho”.
- D3 (1.12.2026, użytkownik, wszystkie porty Mega Drive): **po Play okno startowe `Contra` się zamyka.**
  Gra startuje asynchronicznie (`SystemTags` z `SYS_Asynch`, osobne uchwyty `NIL:` na wejście i wyjście,
  zamyka je system po końcu gry), a program startowy kończy pracę. Brak ROM-u albo nieudany start
  (`rc == -1`) – requester, okno zostaje. Zastępuje zachowanie z 30.11.2026 (okno czekało w czasie gry
  z zajętym wskaźnikiem). Przełącznik testowy (jak Urban Strike): zmienna `ENV:ContraAutoPlay` = od razu
  „Play” bez zapisu ustawień (`SetEnv ContraAutoPlay 1`, po teście **koniecznie** `UnSetEnv ContraAutoPlay`).
  Test Amiga 2 (1.12.2026): start jak z ikony (`WBStart`), 2 cykle – po starcie z przodu ekran gry, okna
  startowego i jego procesu nie ma, proces `ContraNative` działa; po Ctrl-C lista procesów jak przed
  startem, Fast RAM wolna o 1 KB więcej niż przed (brak wycieku), Chip bez zmian.
- D4 (1.12.2026, użytkownik): **bez joysticka 1-przyciskowego** – gra potrzebuje 3 przycisków (strzał B,
  skok C, broń A; pad MD ma 4 z Startem). Urządzenia w oknie startowym: klawiatura,
  `JOY2A` „1 strzał, 2 broń, Spacja skok”, `JOY2B` „1 strzał, 2 skok, Spacja broń”, pad CD32.
  Stare `CONTROL=JOY1` (prefs, argument) = `JOY2B`.
- Okno startowe (2.12.2026, polecenie użytkownika przez koordynatora WARP HUB, wszystkie porty MD): przy
  działaniach nazwy z tej gry zamiast liter Segi – PL „Zmiana broni / Strzal / Skok”, EN „Change weapon /
  Fire / Jump” (A / B / C; X/Y/Z gra nie używa, model pada jest 3-przyciskowy); okno nie ma DE (język
  z locale: PL albo EN). Pole obok działania zależy od trybu: klawiatura – klawisz (do zmiany), JOY2A –
  Przycisk 2 / Przycisk 1 / Spacja, JOY2B – Spacja / Przycisk 1 / Przycisk 2 (przycisk „Zmien” wyłączony,
  stałe), pad CD32 – kolor przycisku (do zmiany); Start i pauza zawsze klawisz albo przycisk pada.
  Najdłuższa nazwa 13 znaków (104 px topaz 8) mieści się między lampką a kolumną pól; okno 400 px.
  Test WinUAE (A1200 060, OS 3.2, Workbench 1280×1024, język EN): okno w `RAM:`, tryb ustawiany plikiem
  `Contra.prefs` (AmiAgent nie ma myszy), zrzut każdego trybu – `docs/img/launcher_controls.png`
  (klawiatura, JOY2A, JOY2B, pad CD32): nazwy i pola mieszczą się, „Zmien” wyłączone przy stałych
  przyciskach joysticka. Wersja PL (dłuższe „Zmiana broni” = 12 znaków) nie oglądana na zrzucie.
- D5 (2.12.2026, użytkownik): **wydanie 0.04 na publicznym GitHubie** (zmiana wcześniejszego „tylko RP4”);
  RP4 na osobny sygnał. Publiczny `main` jak RoboCop: jeden commit na wydanie z drzewem mastera bez
  `tools/public_exclude.txt` (`tools/push_public.sh`, test bajtów ROM-u); `releases/amiga` w gicie
  (`check_release.py`: 21 plików ZIP-a takich samych w gicie). Paczka 0.04 tylko publiczna
  (`make_release.sh --no-full`) – pełna 0.04 dopiero przed RP4, bo `make_private` bierze najnowszą.
  Pełna 0.04 zrobiona 2.12.2026 na prośbę koordynatora (zgoda użytkownika „contra: wydanie z nowym
  oknem sterowania”): `private/ContraHardCorps-0.04-full.zip` 115 156 132 B (243 pliki, ROM +
  219 plików dźwięków), 0.03-full do `private/old/`. Publiczny ZIP przebudowany miał tę samą zawartość
  (inne daty) – zostaje wersja z gita (= GitHub `main` 4bfc5fa). `find_rom_bytes --git`: 0 z 302.
  RP4 robi warphub-50.
