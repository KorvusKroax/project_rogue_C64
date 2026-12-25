Szállj le a Végzet Tömlöceibe, keresd meg Yendor amulettjét a 26. szinten vagy mélyebben, és hozd fel a felszínre – Commodore 64-en.

Ez a *Rogue: Exploring the Dungeons of Doom* 5.4.4-es változatának újraírása, annak a klasszikusnak, amelyről a roguelike műfaj a nevét kapta. A szabályok, a szörnyek, a tárgyak és az üzenetek az eredetiéi; a képernyő, a billentyűzet, a beállítások és a lemezkezelés a C64-hez igazodik.

## Amit tud

- A Rogue 5.4.4 teljes játéka: mind a 26 szörny, minden bájital, tekercs, gyűrű, varázspálca és bot, fegyver és páncél, csapdák, sötét szobák és labirintusok, Yendor amulettje és a visszaút a felszínre.
- A 80 oszlopos tömlöc egy 40 oszlopos nézetben, amely követi a játékost, és a kurzorbillentyűkkel görgethető.
- Címképernyő, súgó a játékban, és lemezre menthető beállítások.
- Mentés és betöltés lemezre; 8–11-es eszközszám, és ha kell, a mentések egy második meghajtón.
- Az eredeti számos hibájának javítása.

## Hogyan kell játszani

Egy Commodore 64 kell (PAL vagy NTSC) 1541-es, 1571-es vagy 1581-es meghajtóval, vagy egy emulátor, például a VICE. Csatold a `rogue.d64`-et (vagy írd ki lemezre), aztán gépeld be:

```
LOAD"ROGUE",8,1
RUN
```

A betöltés 1541-en kb. 1 perc 50 másodperc (1581-en kb. 1 perc 30 másodperc); emulátorban a warp mód jóval lerövidíti. Játék közben hagyd a lemezt a meghajtóban: a játék minden játszma végén újra betölti a címképernyőt.

A parancsok az eredetiéi: mozgás a `h` `j` `k` `l` `y` `u` `b` `n` billentyűkkel, a `?` az összes parancs listája. A felhasználói kézikönyv a letöltésben van (`manual.txt`).

**A letöltésben:** `rogue.d64` (a játék), `manual.txt` (a kézikönyv), `LICENSE.txt`.

**Ebben a változatban nincs:** szín, hang, joystick és mozgás a kurzorbillentyűkkel, ranglista, gyorstöltő.

## Tesztelés

Ezt a változatot csak a VICE emulátorban próbáltam ki, főleg PAL-on, 1541-es, 1571-es és 1581-es meghajtó-emulációval. Valódi C64-en, JiffyDOS-szal, gyorstöltő cartridge-dzsel vagy SD2IEC-kel még nem futott. Valódi gépről érkező visszajelzésnek nagyon örülök.

## Készítők és licenc

A *Rogue*-ot Michael Toy, Ken Arnold és Glenn Wichman alkotta. Ezt a C64-es változatot Károly Balázs tervezte és irányította; a kód megírásában Claude (az Anthropic mesterséges intelligenciája) segített, az ő irányításával és ellenőrzésével. A játék C nyelven, az Oscar64 fordítóval készült, és Exomizerrel van tömörítve. A logót Claude készítette, a borítóképet a Google Gemini; a végleges borítót Claude állította össze a kettőből, az ő útmutatása szerint. Nem hivatalos újraírás: az eredeti szerzőkhöz nem kapcsolódik, és ők nem támogatják.

A Rogue 5.4.4 BSD-stílusú licence alatt terjeszthető; az új kódra ugyanezek a feltételek vonatkoznak.

Forráskód, a teljes kézikönyv és hibabejelentés: https://github.com/KorvusKroax/project_rogue_C64
