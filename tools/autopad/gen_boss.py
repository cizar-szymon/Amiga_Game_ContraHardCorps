"""Skrypt wejœæ do pierwszego bossa (olbrzymi robot z okiem, poziom 1, ok. klatki 25 000 na PC).
U¿ycie: python gen_boss.py WYJSCIE KONIEC   (PC: US_SCRIPT_FILE=..., US_POKE="0:FFFA0C:3:1" = ¿ycia co klatkê)
B = strza³, C = skok (A to zmiana broni), prawo trzymane, góra od klatki 23100 (wspinaczka).
Wersja Amigi: tools/autopad/boss1.txt = zdarzenia od klatki 3205 (pocz¹tek rozgrywki) przesuniête
o -3205; ContraNative AUTOSTART AUTOPADREL AUTOPAD=boss1.txt AUTOPOKE=0:FFFA0C:3:1."""
import sys
out=sys.argv[1]; end=int(sys.argv[2])
ev=[]
def tap(f,b,n=6): ev.append((f,b,'+')); ev.append((f+n,b,'-'))
tap(1900,'start'); tap(2500,'a')
f=2700
while f<5000: tap(f,'b'); f+=120
ev.append((5000,'right','+'))
f=5000
while f<end:
    ev.append((f,'b','+')); ev.append((f+20,'b','-'))
    if (f//25)%6==0: tap(f+3,'c',12)
    f+=25
ev.append((23100,'up','+')); ev.append((end,'up','-'))
ev.append((end,'right','-'))
ev.sort()
open(out,'w').write(''.join(f'{a}:{b}{c}\n' for a,b,c in ev))
