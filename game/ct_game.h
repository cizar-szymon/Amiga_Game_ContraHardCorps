/* game/ct_game.h – adresy i wzorce zależne od Contra: Hard Corps (USA, Korea), SHA-1 68ea8414…
 *
 * Wiedza o kodzie gry (bez bajtów ROM-u poza krótkimi wzorcami do sprawdzenia przed łatką).
 * Ustalenia: docs/PORTING.md („Ustalenia z ROM-u”). Wspólne dla PC i Amigi.
 */
#ifndef CT_GAME_H
#define CT_GAME_H

/* Wektor resetu (PC z $4) = $200, SSP = $FFFFFF00. */
#define CT_RESET_PC    0x00000200UL

/* Suma kontrolna ROM-u: pętla $37A–$380 sumuje słowa, $384 cmp.w $18E,d0 ;
   $388 beq.b $39E (dobra), inaczej czerwony ekran bez końca ($38A–$39C).
   Łatka w kopii ROM-u: beq.b → bra.b ($67 → $60 pod $388). */
#define CT_CHK_SITE    0x000388UL

/* Pętla główna: $3E2 andi #$F8FF,sr ; $3E6 move.l $A1B8.w,d0 ; $3EA beq.b $3E6 ;
   jmp (a0). Cała praca gry jest w VBlanku. Łatka HAL: 6 B $3E6 → jsr + nop? (do ustalenia). */
#define CT_IDLE_SITE   0x0003E6UL
#define CT_IDLE_PAT    { 0x20, 0x38, 0xA1, 0xB8, 0x67, 0xFA }

/* VBlank (wektor $78) = $3FA: movem, jsr $8F4, jsr $AF8 (VDP/DMA), licznik $A0DE,
   blokada wejścia $A078; $46E andi #$F8FF,sr – dalej logika gry przy włączonych
   przerwaniach (HBlank i kolejny VBlank mogą przyjść w trakcie). */
#define CT_VBLANK      0x000003FAUL
#define CT_VBLANK_IPL0 0x0000046EUL
#define CT_VBL_BUSY    0x00FFA078UL

/* HBlank (wektor $70) → $FFFFE004 w RAM-ie: kod samomodyfikujący
     cmpi.b #$D0,$C00008 ; bcc koniec ; move.w #$8A00,$C00004 (R10=0)
     move.l #$400x0010,$C00004 (zapis VSRAM pod x) ; move.w (tabela).w,$C00000
     addq.w #2,$FFE022 (wskaźnik tabeli) ; rte
     koniec: move.w #$8AFF,$C00004 ; rte
   Tytuł: VSRAM 0 (plan A) z tabeli $E100; poziom 1: VSRAM 2 (plan B) z $E29E. */
#define CT_HINT_CODE   0x00FFE004UL

/* Rozgrywka trwa: $FFA082 = 1 (0 na logo, tytule, wyborze postaci, fabule, GAME OVER).
   Ten sam bajt VBlank sprawdza przed pauzą ($490 tst.b $A082.w). Sprawdzone zrzutami
   z PC i z Amigi 2 (DUMPEVERY). ($FFA09E = 1 to ekran fabuły, nie rozgrywka.) */
#define CT_INGAME      0x00FFA082UL

/* Migawka obrazu: $468 jsr $1EDBE (ostatnie wywołanie przed $46E andi #$F8FF,sr –
   koniec części VDP handlera VBlank). Łatka: jsr do HAL (migawka), HAL kończy jmp $1EDBE. */
#define CT_SNAP_SITE   0x000468UL
#define CT_SNAP_PAT    { 0x4E, 0xB9, 0x00, 0x01, 0xED, 0xBE }
#define CT_SNAP_NEXT   0x0001EDBEUL

/* Pętla główna: `move.l $A1B8.w,d0 ; beq.b $3E6` (6 B) → jsr HAL; HAL wraca z d0 =
   wartość $FFA1B8 ≠ 0 (dalej $3EC movea.l d0,a0 ; jmp (a0)). */
#define CT_IDLE_VAR    0x00FFA1B8UL

/* Dźwięk: skrzynka komend Z80 $1E00 (68k: $A8098 wpisuje bajt z kolejki $FF9C10, gdy 0;
   sterownik Z80 zeruje). Komendy $01-$D9 dźwięki/muzyka, $F1-$FF sterujące ($F4 pauza,
   $F5 wznowienie). */
#define CT_SND_MAILBOX 0x1E00

#endif
