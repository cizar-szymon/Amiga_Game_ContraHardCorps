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
