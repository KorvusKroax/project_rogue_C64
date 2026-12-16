# 10. Platform: Commodore 64

Ez a fejezet a hardverközeli követelményeket írja le: memória, képernyő, karakterkészlet, billentyűzet, időzítés, lemezkezelés. A játékszabályok (0–9. fejezet) ezektől függetlenek; a program a kettő között egy vékony **platformréteget** használ (képernyő írása, billentyű olvasása, lemezművelet, időzítés), így a hardverközeli kód egy helyen van ([10.9](#109-fejlesztői-build-és-determinizmus)). Ahol egy megoldás csak ajánlás (pl. pontos memóriacímek), ott ez jelölve van; az eszközlánc választása (assembler, C fordító) ezeket módosíthatja.

## 10.1 Célgép
- Commodore 64 vagy 64C, PAL és NTSC; bővítés (REU, gyorstöltő, SuperCPU) nem szükséges, de nem is zavarhat.
- Lemezegység: 1541 / 1571 / 1581 vagy kompatibilis (SD2IEC, emulátor), 8–11. eszközszám.
- A program négy PRG fájl:
  - a `rogue` a játék a szövegeivel és a KERNAL alatti kóddal együtt, egy önkibontó tömörített fájlban (2026-12-15 óta, [a program és a szövegek egy fájlban](https://github.com/KorvusKroax/project_rogue_C64/issues/70); [10.2](#102-memória), Egy fájl);
  - a `title`, a `death` és a `victory` a képernyőmodul ([10.10](#1010-képernyőmodul)). Ezeket a fordító a játékkal egy menetben írja ki, a régiójuk nevével, ezért nincs `rogue.` előtagjuk.

  A fordító a szövegeket és a KERNAL alatti kódot is külön fájlba írja (`texts`), a szövegek régiójának nevével, amely nem tartalmazhat pontot, ezért ennek sincs `rogue.` előtagja. A kiadási build ezt a programmal együtt tömöríti; a fejlesztői build és a tesztprogramok lemezén külön fájl marad, és a játék induláskor tölti be.

  A játék `LOAD"ROGUE",8,1` (vagy `,8` + `RUN`) után indul, egy BASIC-indítósorral (`SYS`). A modul fájljait a játék tölti be. A kiadás egy lemezkép, amelyen a négy fájl rajta van.
- A programból nincs kilépés a BASIC-be: a játék vége után a címképernyő jön ([0.1](00_attekintes.md#01-indítás)), a gépet újraindítással lehet elhagyni. Így a kilépéskor semmit nem kell visszaállítani (megszakításvektorok, ROM-lapozás, a BASIC zero page-e).
- Fejlesztéshez és teszteléshez: VICE (x64sc) emulátor. **A játékot csak VICE-ban próbáltuk ki**, valódi gépen nem, mert nincs hozzá gép. A kiadás előtt (2026-12-11, [M11-04](https://github.com/KorvusKroax/project_rogue_C64/issues/48)) a kiadási build valódi meghajtó-emulációval futott: 1541-gyel a 8. és a 11., 1571-gyel a 9., 1581-gyel a 10. egységről indítva. Mindegyiken lefutott az indulás, a négy modul betöltése, a mentés, a betöltés, a ranglista olvasása és írása, a beállításfájl írása, és újraindításkor a beolvasása. A `device` opciót a menüben 9-re állítva a mentés, a betöltés és a ranglista egy 1581-esre ment a 9. egységen, a beállításfájl a játék lemezére. JiffyDOS, gyorstöltő cartridge és SD2IEC nincs kipróbálva (JiffyDOS-ROM nem volt).
- Az 1581 az írást a sávgyorsítótárából csak később viszi ki a lemezre: ha a lemezt közvetlenül a lezárás után kiveszik (vagy a gépet kikapcsolják), a fájl félbemaradhat. Ez a meghajtó tulajdonsága, minden programnál így van; a próbán néhány másodperc futás elég volt.

## 10.2 Memória
**Konfiguráció:** játék közben a BASIC és a KERNAL ROM is ki van lapozva (`$01 = $35`), így a `$A000–$BFFF` és a `$E000–$FFF9` RAM is használható; csak az I/O van bent. A KERNAL csak lemezművelet idejére lapozódik be (`$01 = $36`, [10.7](#107-lemezkezelés)), a fejlesztői buildben és a tesztprogramokban induláskor a szövegek betöltésére is. Egy szöveg kiolvasásának idejére minden ROM és az I/O is kilapozódik (`$01 = $30`), mert a szövegek a `$D000–$FFF9` alatti RAM-ban vannak (lásd lent).

**Megszakítás:** a saját raszter-IRQ kezelő ([10.6](#106-időzítés)) két belépéssel fut. Kilapozott KERNAL mellett a RAM-beli `$FFFE/$FFFF` vektoron át jön, és a belépés maga menti el az A, X és Y regisztert; bekapcsolt KERNAL mellett (lemezművelet) a `$0314/$0315` vektoron át, ekkor a mentést a KERNAL már elvégezte. Utána a kezelő közös: mindkét esetben maga lépteti a jiffy órát (az UDTIM, `$FFEA` nélkül), és maga állítja vissza a regisztereket (mint a `$EA81`). Szöveg kiolvasása közben a megszakítás tiltva van, így ekkor az IRQ nem fut. A RESTORE billentyű NMI-jét a tiltás nem állítja meg, ezért mindkét helyen egy azonnal visszatérő kezelőre mutat: a KERNAL-lal a `$0318/$0319` vektoron át, kilapozott ROM mellett a RAM-beli `$FFFA/$FFFB` vektoron át. Emiatt a `$FFFA–$FFFF` 6 bájtjára sem szöveg, sem kód nem kerülhet.

**Ajánlott memóriatérkép:**

| tartomány | tartalom |
|---|---|
| `$0000–$00FF` | zero page – a KERNAL lemezrutinjai által használt címeket meg kell hagyni, vagy lemezművelet előtt elmenteni |
| `$0100–$01FF` | hardveres verem (256 bájt: rekurzió nincs, [2.5](02_szintgeneralas.md#25-szobák-rajzolása)) |
| `$0200–$03FF` | KERNAL munkaterület |
| `$0400–$07FF` | az RNG bájtonkénti szorzótáblái (4 × 256 bájt, [10.5](#105-aritmetika)); az alapértelmezett képernyő áthelyezve. A lemezre nem kerülnek, és induláskor nem nullázódnak: az `rng_init` tölti fel őket |
| `$0801–$087F` | BASIC-indítósor |
| `$0880–$BFFF` | fő régió (46 976 bájt): kód, állandó adatok, változók, a fordító szoftveres verme (512 bájt, `#pragma stacksize`, lásd lent), a végén a játékállapot-blokk (lent, Játékállapot); a blokk helyére töltődnek a képernyőmodul fájljai ([10.10](#1010-képernyőmodul)) |
| `$C000–$C3FF` | képernyőmemória (VIC 3. bank) |
| `$C400–$C7FF` | pufferek (1 KB, lapozás nélkül elérhető): a fejlesztői buildben és a tesztprogramokban induláskor a szövegek betöltésének puffere (lásd lent), utána az üzenetek, a nevek, a listasor, a felfedezések listája és a labirintus verme (2026-11-27-én a `$C6E7`-ig, 280 bájt szabad). A lemezre nem kerülnek, és induláskor nem nullázódnak, sőt a szövegek betöltése után a szövegfájl utolsó darabja marad itt. Ezért csak olyan puffer kerülhet ide, amely a betöltés közben nem kell, és amelybe olvasás előtt mindig írás történik; az előző üzenetet (CTRL-P) a játék új játéknál és betöltés után üríti |
| `$C800–$CFFF` | saját karakterkészlet (2 KB) |
| `$D000–$DFFF` | I/O, színmemória (`$D800`); alatta RAM: szövegek |
| `$E000–$FFF9` | KERNAL ROM, játék közben kilapozva; alatta RAM: a KERNAL alatti kód és a `$D000–$DFFF` alá nem fért szövegek (lásd lent) |
| `$FFFA–$FFFF` | KERNAL ROM; alatta RAM: az NMI-, RESET- és IRQ-vektor, játék közben ezek érvényesek |

**A mért kiosztás** (2026-12-16, a képernyők és feliratok finomítása után, kiadási build, a `.map` fájlból):

| terület | méret | tartalom | szabad |
|---|---|---|---|
| `$0400–$07FF` | 1 024 | az RNG szorzótáblái | 0 |
| `$0801–$087F` | 127 | BASIC-indítósor (82) | – |
| `$0880–$BFFF` fő régió | 46 976 | kód 36 775, a kódszakasz táblái és szövegei 322 (és 3 bájt igazítás), kezdőértékes adatok (főleg állandó táblák, a beállításblokk) 1 122, változók 143, verem 512 (ebből a függvények keretei 438, a dinamikus veremből 72 bájt használható), a játékállapot-blokk 8 096 | 0 |
| `$C000–$C3FF` | 1 024 | képernyő | – |
| `$C400–$C7FF` | 1 024 | pufferek 1 010 | 14 |
| `$C800–$CFFF` | 2 048 | karakterkészlet | – |
| `$D000–$DFFF` | 4 096 | szövegek (tömörítve) | 0 |
| `$E000–$FFF9` | 8 186 | a KERNAL alatti kód 5 106 és táblái 85, a szövegek maradéka 2 950 | 44 |

A játékállapot-blokk címén (`$A060`) a programfájlban az indítókód (620 bájt, ebből 538 kód; 2026-12-15-én 591, illetve 509, a szövegbetöltő kimaradása előtt 993, illetve 893) van, a játék közben pedig a képernyőmodulok ([10.10](#1010-képernyőmodul)); ezek nem foglalnak külön helyet.

A fő régió kódja funkciócsoportonként (bájt; 2026-12-12-én mérve, a ranglista elhagyása előtt; 2026-12-16-ig a kód összesen 53 bájttal kisebb, a táblák és szövegek 95 bájttal nagyobbak lettek). A fordító az egyszer hívott függvényeket beolvasztja a hívóba, ezért a függvények méretét a köztes kód (`.int`) forrásfájl-arányai szerint osztottuk szét; fájlonként kb. ±10%. A kiemelt kódrészek (`outline`, [10.8](#108-erőforrás-keretek)) és a paramétereket előkészítő belépők (`@proxy`) a köztes kódban nem szerepelnek, ezért külön sorban vannak. A státuszsor kódját (278 bájt) a köztes kód a `screen` fájlnak tulajdonítja; itt a megjelenítéshez számít.

| csoport | fájlok | kód |
|---|---|---|
| tárgyak | `items`, `item_names`, `pack`, `equipment` (a gyűrűkkel), `potions`, `scrolls`, `sticks`, `detection` (az észlelés-képernyő) | 9 666 |
| harc | `combat` (a hajítással és a sugarak találataival) | 4 309 |
| megjelenítés | `message`, `view`, `map` (a beépülő elérők), `text_list`, `input` (a súgó és a jel magyarázata közös kérdésével), `status` | 3 798 |
| platform és alap | `screen`, `platform`, `key`, `key_codes`, `disk`, `rng`, `num`, a fordító könyvtára (371: szorzás, osztás, a megszakítás belépői) | 3 580 |
| szörnyek | `monsters`, `chase` | 3 577 |
| felderítés, mozgás | `explore`, `move` | 3 119 |
| játékciklus, parancsok | `main`, `game`, `timers` | 2 566 |
| kiemelt kódrészek | (134 alprogram) | 1 351 |
| mentés és betöltés | `save` (a futáshossz-kódolással) | 1 162 |
| csapdák, éhség | `traps`, `hunger` | 1 158 |
| `@proxy` belépők | | 1 018 |
| játékos | `player` | 725 |
| szint: lépcsők, szintváltás | `level` | 686 |
| jel magyarázata | `identify` | 113 |

A KERNAL alatt: a szintgenerálás és a szint benépesítése (`corridors` 1 952, a `level` generáló és benépesítő része 1 044, `rooms` 960), a súgó (`help` 497, és a billentyűtáblája 44 bájt), a felfedezések listája (`discoveries` 486, és a táblája 12 bájt), a beolvasztott képernyő- és szörnyelérők 37, kiemelt kódrészek és belépők 154 (14 alprogram), egyéb táblák 29; összesen 5 215 bájt (2026-12-16-án 5 191, mert a súgó kódja 24 bájttal kisebb lett, [10.8](#108-erőforrás-keretek)). A képernyőmodulok kódja: [10.10](#1010-képernyőmodul).

**Verem:** a fordító szoftveres vermének 512 bájtja (a fejlesztői buildben és a tesztprogramokban 2026-12-02 óta nagyobb, 2026-12-03 óta 576) a régió végén van. A teteje a függvények rögzített helyű keretei a helyi változóiknak, alattuk a dinamikus verem. A `.map` fájl STACK sora a megmaradt dinamikus verem, a keretek a sor vége (`StackEnd`) és a régió vége között vannak. A dinamikus verem 2 bájttal a `StackEnd` alatt indul, ezért a STACK sornál 2 bájttal kevesebb használható. A dinamikus vermet csak a listák visszahívásai használják (`show_text_list` és `draw_list_entries` 3–3 bájt), legfeljebb 6 bájtot; a tesztprogramokban a tesztfuttató (`run_test_table`) még 4-et, összesen legfeljebb 10-et. A `build.bat` figyelmeztet, ha ennél kevesebb használható. 2026-11-28-án, az M07-01 végén a keretek a fejlesztői buildben 474, a játékban 360 bájtot foglalnak (a nem időkritikus fájlok méretre fordítása előtt 383, illetve 293 bájtot); a dinamikus veremből a fejlesztői buildben 36, a játékban 150, a tesztprogramokban legalább 143 bájt (`monsters`) használható. Ha a keretek tovább nőnek, a verem mérete (`#pragma stacksize`, `platform.c`) növelhető, a szabad hely rovására. 2026-12-02-én, a játékos sugara után a keretek a fejlesztői buildben 516 bájtot foglaltak, ezért ott a verem 544 bájt lett; 2026-12-03-án, a sárkánytűz után (a szörnyek köréből a láng, a találat, a halál és az üzenet lánca) 556 bájtot, ezért 576; a dinamikus veremből a játékban 70, a fejlesztői buildben 18 bájt használható. Az elhelyezési terv első lépése után ([10.8](#108-erőforrás-keretek)) a keretek a játékban 457 bájtot foglalnak, a dinamikus veremből 53 bájt használható; a fejlesztői buildben (`-Os -Oo`) változatlanul 556, illetve 18. A játék teljes `-Os -Oo` fordítása után (2026-12-04) a játékban 66 bájt használható.

**Szövegek:** minden játékszöveg ([1.4.4](01_adatmodell_es_flagek.md#144-szövegek)) a `$D000–$FFF9` alatti RAM-ban van (12 282 bájt, a KERNAL alatti kóddal közösen; a rezidens szövegek a végén tömörítés nélkül kb. 10,2 KB-ot foglalnának; 2026-11-30-án a szakasz tömörítve 5 306 bájt, tömörítés nélkül 7 291 lenne). A szövegek és a tábláik egy külön szakaszban (`texts`) vannak, amely `$D000`-nál kezdődik; ami a `$D000–$DFFF` alá nem fér, az a KERNAL alatti kód elé, mögé vagy közé kerül. A folytatásukra a `$C400–$C7FF` már nem jöhet szóba, mert ott pufferek vannak.
- **Kiolvasás:** a megszakítás tiltása, `$01 = $30`, a szöveg átmásolása a hívó pufferébe a fő régióban, közben a párkódok kibontásával (lent, Tömörítés), legfeljebb a megadott hosszig, a `$01` visszaállítása, végül a megszakítás régi állapota (tiltott megszakítás mellett hívva tiltva marad). Bármely címről olvas, mert `$01 = $30` mellett a fő régió ugyanúgy látszik, így a hívónak nem kell tudnia, hol a szöveg. Táblaelemnél a mutató kiolvasása és a szöveg másolása egy lapozásban történik; ha a táblaelem címe továbbadódik (pl. üzenet mintájaként vagy helyőrzőjeként), csak a mutató olvasódik ki, és a szöveget a felhasználás helye másolja.
- **A kiadásban** a szövegek a programmal együtt, a kibontáskor kerülnek a helyükre (lent, Egy fájl); betöltés nincs.
- **Betöltés** (a fejlesztői buildben és a tesztprogramokban; 2026-12-15-ig a játékban is): induláskor, az első szövegkiírás előtt, arról az egységről, amelyről a program betöltődött (8 alatti egységszámnál a 8-asról). A fájl a `$D000`-s betöltési címmel kezdődik, és a szövegek mellett a KERNAL alatti kódot is tartalmazza, a köztük lévő hézaggal együtt. A `LOAD` a `$D000–$DFFF` alá nem írhat, mert ott az I/O látszik, ezért a fájl 256 bájtos darabokban a `$C400`-as pufferbe olvasódik, és minden darab `$01 = $30` mellett másolódik a helyére. A kód határait a fordító nem adja meg ([README, Oscar64-hibák](../../README.md#oscar64-hibák-és-megkerülésük), 16.), ezért a betöltés a fájl végéig olvas, legfeljebb a `$FFF9`-ig. Csak akkor sikeres, ha a betöltési cím a szövegek eleje, a fájl az összes szöveget tartalmazta, belefért, és hiba nélkül véget ért. Közben a 24. sorban „loading...” látszik, hibánál ugyanott „insert the game disk and press space”, és szóközre újra ([10.7](#107-lemezkezelés)). Az átvitel itt kb. 360 bájt/s: 2026-12-01-jén a 9,1 KB-os fájl (36 blokk) 25,4 másodperc, az ezt megelőző `rogue` program (136 blokk) 86,9. A KERNAL alatti kód előtt (újramérve) a tömörített, 5,3 KB-os fájl (21 blokk) 15,1, a program (150 blokk) 96,2 másodperc volt, így a kód csak átköltözött, és a betöltés összesen kb. 1 másodperccel hosszabb (111,3 helyett 112,3). Tömörítés nélkül (7,3 KB, 29 blokk) a szövegfájl 20,6 másodperc volt. Szöveg nélküli programban (pl. egy tesztprogramban) a fájl a KERNAL alatti kóddal, `$E000`-tól kezdődik; ha kód sincs, a fordító betöltési cím nélküli fájlt ír ([README, Oscar64-hibák](../../README.md#oscar64-hibák-és-megkerülésük), 13.), és nincs mit betölteni.
- **Tömörítés:** fordításkor, bájtpár-kódolással: a `compress_texts.py` a `texts.c`-ből készíti el a tömörített változatukat ([1.4.4](01_adatmodell_es_flagek.md#144-szövegek)), hogy a ROM-ok alatt kódnak is jusson hely ([10.8](#108-erőforrás-keretek)). Induláskor nincs kibontás, a szövegek tömörítve töltődnek be, és csak a kiolvasás bontja ki őket, így a betöltés rövidebb lett. Mérve (2026-11-30): a ROM-ok alatt a játékban 4 991 helyett 6 976, a fejlesztői buildben 5 020 helyett 6 983 bájt szabad; a kibontó a fő régióban 48 bájt; a kör ideje átlagosan nem változott, a leghosszabb körök 1–3%-kal hosszabbak. 2026-12-10 óta a párok egymásba ágyazhatók, legfeljebb 5 mélységig ([1.4.4](01_adatmodell_es_flagek.md#144-szövegek); a súgó helyéért, [10.8](#108-erőforrás-keretek)): a 9 905 bájt nyers szöveg egyszintű párokkal 6 471, beágyazottakkal 5 769 bájt (702 bájttal kevesebb); a kibontó a fő régióban 20 bájttal nagyobb, és 5 bájtot a pufferekben használ.

**Egy fájl:** a kiadási buildben a `build.bat` a fordító két fájlját, a programot (`rogue.prg`) és a szövegeket a KERNAL alatti kóddal (`texts.prg`) az Exomizerrel (3.1.2, zlib licenc) egy önkibontó fájlba tömöríti (`exomizer sfx sys`), és ez kerül a lemezre `rogue` néven. A `LOAD` csak a tömörített fájlt tölti be a BASIC területére; a `RUN` után a kibontó minden ROM-ot és az I/O-t is kilapozza (`$01 = $38`), így a `$D000–$DFFF` alá is ki tud bontani, majd visszaállítja a `$01`-et (`$37`), és a BASIC-indítósor `SYS` címére ugrik. A kibontás a `$0334`-től kezdődő táblát, a verem lapját és néhány zero page-címet használ; ezek a játék indulása előtt szabadok. A beépített képernyőeffektje nincs bekapcsolva (`-n`), mert a `$DBE7`-re, a szövegek közé írna. A kibontás elején, még a `$01` átállítása előtt, egy saját részlet (`-s`) kikapcsolja a képernyőt (`$D011`), a keretet és a hátteret feketére állítja (`$D020`, `$D021`): kikapcsolt képernyő mellett a VIC nem veszi el a processzortól a ciklusokat, így a kibontás kb. 0,4 s-mal rövidebb, és a képernyő a kibontás alatt egyenletesen fekete. A képernyőt a játék a képernyő beállításakor kapcsolja vissza, a saját színei után ([10.3](#103-képernyő-és-karakterkészlet)), amelyekben a keret és a háttér szintén fekete, így a képernyő a „loading...” megjelenéséig végig fekete. Mérve (2026-12-15, 1541, [10.7](#107-lemezkezelés), Sebesség): a két fájl 39 600 + 12 263 bájtja tömörítve 36 075 bájt (143 blokk, előtte 158 + 49); a betöltés 90,8 s, a kibontás 6,9 s (bekapcsolt képernyővel 7,3 s), a címképernyőig 105,7 s a 141,4 helyett.

**Kód a KERNAL alatt:** a `$E000–$FFF9` alatti RAM-ban, egy külön kódszakaszban (`code_under_kernal`), a szövegekkel egy fájlban, így velük együtt kerül a helyére (fent, Egy fájl és Betöltés). `$E000` alatt nem lehet kód, mert ott `$01 = $35` mellett az I/O látszik. Csak olyan kód kerülhet ide, amely lemezművelet közben nem fut, és lemezműveletet sem hív, közvetve sem: a megnyitástól a lezárásig a KERNAL be van lapozva ([10.7](#107-lemezkezelés)), és az ide mutató visszatérési cím a ROM-ba vezetne. Most a szintgenerálás van itt (a `rooms.c`, a `corridors.c`, és a `level.c`-ből a `generate_level`, a `new_level` és 2026-12-02 óta a szint benépesítése, [10.8](#108-erőforrás-keretek)), 2026-12-10 óta a súgó (`help.c`), 2026-12-11 óta a felfedezések listája (`discoveries.c`) is (helyette az észlelés-képernyő, `detection.c`, visszakerült a fő régióba, [10.8](#108-erőforrás-keretek)); a szintgenerálás mérete: a játékban 4 663, a fejlesztői buildben 4 099 bájt (a benépesítés előtt 3 817 / 3 235). Mérve (2026-12-01): a szabad hely a fő régióban a játékban 280-ról 4 048, a fejlesztői buildben 208-ról 3 344 bájtra nőtt; a ROM-ok alatt 6 976 / 6 983 helyett 3 157 / 3 748 bájt szabad, mind a KERNAL alatt; a kör és a szintgenerálás ideje nem változott.

**Indítókód:** a csak induláskor, az első játék előkészítése előtt futó kód (a platform és a képernyő beállítása, a karakterkészlet másolása, a fejlesztői buildben és a tesztprogramokban a szövegek betöltése, az RNG-táblák feltöltése; 2026-12-06-án 802 bájt, 2026-12-15-én a játékban 591, 2026-12-16-án 620) a programfájlban a játékállapot-blokk címén van, egy saját szakaszban (`startup_code`), és az első játék előkészítése felülírja. Indításkor ezen a címen a BASIC ROM látszik, ezért a `main` az első hívás előtt kilapozza (`$01 = $36`). A szakaszba csak a `main` (a tesztprogramokban az `init_test_program`) hívhat, és a függvényei címét sem szabad venni, mert a játék közben ott már a játékállapot vagy a képernyőmodul van; ezt minden fordítás után egy szkript ellenőrzi ([README](../../README.md#build)). Mivel a programfájl a blokk címéig összefüggő, a fő régió szabad része, kezdőérték nélküli változói és verme is nullákként a fájlba kerül, így a fájl a megtakarításnál többel nő. Mérve (2026-12-06, a mentéssel): a fő régióban a játékban −136 (nem fért el) helyett 632, a fejlesztői buildben 16 / 72 helyett 792 / 840 bájt szabad; a program 147 helyett 157 blokk, a betöltése 100,4 másodperc (a szövegfájlé 30,5), a mért kb. 400 bájt/s-mal becsülve kb. 7 másodperccel hosszabb; a tesztprogramok fájlja is a blokk címéig tart, mindegyik kb. 39,8 KB.

**Játékállapot:** a teljes perzisztens állapot ([1.4.5](01_adatmodell_es_flagek.md#145-térképrétegek)) egyetlen összefüggő blokk (kb. 8,5 KB), mert a mentés és a betöltés ezt egyben írja és olvassa ([10.7](#107-lemezkezelés)). A blokk a fő régió végén, a `$BFFF`-ig tartó saját régióban van; a kezdőcíme a méretéből adódik (2026-12-05-én 8 096 bájt, `$A060`), így a fő régió többi része annyival rövidebb, amennyivel a blokk nő. A képernyőmodul fájljai erre a címre töltődnek ([10.10](#1010-képernyőmodul)). Kezdőérték nélküli terület: a lemezre nem kerül, és a fordító indítókódja sem nullázza, ezért új játék előtt a játék nullázza (a tesztprogramok is az elején), mert a modul betöltése után a tartalma érvénytelen. Ami nem kerül bele:
- a beállításblokk, mert a képernyőmodul is használja; a mentés ettől még kiírja ([10.10](#1010-képernyőmodul));
- a videomemória, a pufferek, az állandó táblák és a szövegek.

## 10.3 Képernyő és karakterkészlet
- **VIC beállítás:** 3. bank (`$C000–$FFFF`), képernyő `$C000`, karakterkészlet `$C800` (ajánlás). Szöveges mód, 40×25, normál (nem többszínű, nem kiterjesztett háttérszínű) karakterek.
- **Színek:** keret és háttér fekete, minden karakter világosszürke (15). A színek és a színmemória induláskor egyszer állnak be, az indítókód elején, a képernyő bekapcsolása előtt, így már az első betöltés („loading...”) alatt is a játék színei látszanak. (Színes jelek: opcionális kiegészítés, a játékszabályokat nem érinti.)
- **Karakterkészlet** (2 KB, 256 jel): a 32..126. jel az azonos ASCII-kódú karakter (ASCII-hű betűkészlet, kis- és nagybetűkkel, a PETSCII-ből hiányzó `\` `^` `_` `{` `|` `}` `~` jelekkel is); a 128..254. jel az előző fél inverze (bitenkénti negálás). A 0..31. jel szabad. A 127. és 255. jel nem használt.
- **Írás:** a videomemóriába közvetlenül a jel kódja kerül (ASCII, inverznél +128); a KERNAL képernyőrutinjai (CHROUT a képernyőre) nem használhatók.
- **Sor törlése a végéig**, **inverz megjelenítés**, **teljes képernyő törlése**: a platformréteg egyszerű műveletei.
- A görgetéshez ([3.5](03_latoter_es_megjelenites.md#35-nézőablak-görgetés)) a térképterület (22 × 40 = 880 bájt) újrarajzolása a SCREEN rétegből egy képkockán belül elvégezhető; hardveres finom görgetés nem kell.

## 10.4 Billentyűzet
- **Mátrixolvasás:** a raszter-IRQ minden képkockában végigolvassa a 8×8-as billentyűmátrixot (CIA1 `$DC00` oszlopkiválasztás, `$DC01` sorolvasás). A KERNAL billentyűrutinja (SCNKEY/GETIN) nem használatos, ezért az IRQ nem a `$EA31`-re ugrik. Játék közben a KERNAL ki van lapozva, így a jiffy órát a kezelő maga lépteti, és a regisztereket is maga állítja vissza ([10.2](#102-memória)).
- **Módosítók:** bal SHIFT, jobb SHIFT, SHIFT LOCK (a bal SHIFT-tel azonos mátrixpont), CTRL, C=. A logikai billentyű a lenyomott nem-módosító billentyűből és a módosítókból áll elő a [4.2.0](04_jatekciklus_es_parancsok.md#420-billentyűzet) táblázata szerint: egy-egy táblázat adja a billentyű ASCII-kódját módosító nélkül és SHIFT-tel; CTRL vagy C= + betű = a betű kódja `& $1F`.
- **Leütés:** egy billentyű akkor számít leütésnek, ha az előző olvasáskor nem volt lenyomva; a még nyomva tartott billentyűk nem takarják el. Egy képkockában legfeljebb egy leütés számít: az új billentyűk közül a mátrix-sorrendben első, a többi a következő képkockákban, így egyik sem vész el. A módosítók és a kód nélküli billentyűk (a függőleges kurzor, a SHIFT + CLR/HOME, bekapcsolás nélkül az F) nem számítanak. Az F-billentyűk csak akkor adnak kódot, ha a fejlesztői kód induláskor bekapcsolja őket ([10.9](#109-fejlesztői-build-és-determinizmus)); a kiadási változatban ez nem történik meg. A ghosting (szellemleütés) kezelése nem szükséges.
- **Ismétlés:** a parancsra váró állapotban 16 képkocka nyomva tartás után ismétlődik, utána 4 képkockánként ([4.2.0](04_jatekciklus_es_parancsok.md#420-billentyűzet)). A játék csak a parancsra várakozás idejére kapcsolja be, és az ismételt kód csak üres pufferbe kerül.
- **Puffer:** 8 elemű körpuffer, mind a 8 hely használható; az IRQ ír bele, a játék olvas belőle. Tele pufferbe érkező leütés eldobódik. Ürítés: „billentyűpuffer ürítése” és a `flush` opció.
- **RUN/STOP:** ESC-ként viselkedik, nem szakítja meg a programot. A KERNAL STOP-jelzőjét (`$91`) az UDTIM frissítené; nélküle induláskor egyszer `$FF`-re (nincs lenyomva) áll, így egy lemezrutin sem lát benne STOP-ot.
- **Botkormány:** az 1. porti botkormány a billentyűmátrix vonalait zavarja; ha opcionálisan támogatott, a 2. portot kell használni.

## 10.5 Aritmetika
- **RN:** `seed = seed × 11109 + 13849` (mod 2³²): 32×16 bites szorzás + 32 bites összeadás; az eredmény felső 16 bitje az RN ([0.2](00_attekintes.md#02-alapprimitívek)).
  - **Bájtonkénti szorzótáblák:** a seed minden bájtjának a szorzó alsó (`$65`) és felső (`$2B`) bájtjával vett szorzata táblából jön (4 × 256 bájt a fő régión kívül, a `$0400–$07FF` területen, [10.2](#102-memória); induláskor feltöltve, `rng_init`), és a szorzat bájtoszloponként, átvitellel adódik össze, mint az írásbeli szorzásnál; a 3. bájt fölötti rész elveszik. Egy `RN` kb. 170 µs (az Oscar64 általános 32 bites szorzójával kb. 750 µs), bitre ugyanazzal a sorozattal.
  - **Tábla nélkül:** eltolással és összeadással is számolható (`$2B65`: az alsó bájt 0., 2., 5., 6., a felső 0., 1., 3., 5. bitje), kb. 410 µs. A fő régióban ez már nem adna helyet, mert a táblák nem ott vannak, csak a `$0400–$07FF` szabadulna fel.
- **rnd(n):** 16 bites előjel nélküli maradékos osztás.
- **32 bites előjel nélküli** összeadás/kivonás telítéssel (felül 16 777 215-nél, alul 0-nál: exp, arany, pontszám), **16 bites előjeles** összeadás/kivonás és összehasonlítás (hp, food_left), 16×8 bites szorzás (értékszámítás).
- **Táblázatok szorzás helyett:**
  - **négyzettábla:** 0..79 négyzetei (80 × 16 bit = 160 bájt); a `dist2` két kiolvasás és egy összeadás;
  - **sorcím-tábla:** a térképrétegek soronkénti kezdő eltolása, `(y − 1) × 80` (22 × 16 bit = 44 bájt); a mezőindex egy kiolvasás és egy összeadás.
- **8 bites számolás, ahol elég:** koordináták, számlálók, kis értékek; a 16 bites művelet a 6502-n két-háromszor lassabb. Ahol egy érték biztosan elfér 8 biten, ott nem használunk 16 bitet.
- **Szám kiírása:** egyetlen, előjeles 32 bites értéket váró rutin, decimálisan (az arany és a tapasztalat 16 777 215-nél telítődik, így belefér; a 32 bites seedet a fejlesztői menü az utolsó jegyét külön kiírva jeleníti meg, így előjel nélkül, a teljes tartományban), a státuszsor (3.3) és az üzenetek formázásához (`%d`, `%-Nd`, `%Nd`).
- Lebegőpontos számítás nincs.

## 10.6 Időzítés
- **Raszter-IRQ** képkockánként egyszer (PAL 50 Hz, NTSC 60 Hz): billentyűolvasás, képkocka-számláló, jiffy óra (`$A0–$A2`, a kezelő maga lépteti, a KERNAL nélkül, [10.2](#102-memória)).
- **Futás:** nincs állandó ütem, mint az eredetiben sem: egy futólépés annyi ideig tart, mint egy kör ([10.8](#108-erőforrás-keretek)). A lépések ideje ezért kicsit egyenetlen (a szobába lépés vagy sok ébren lévő szörny lassítja). Döntés (2026-12-11, [M11-04](https://github.com/KorvusKroax/project_rogue_C64/issues/48)): a korábban tervezett 3–4 képkockás ütem akkor született, amikor egy kör átlag 3–5 képkocka volt; ma kb. 1, így az ütem a futást a harmadára lassítaná, a ritka hosszú lépéseket pedig rövidebb ütem sem egyenlítené ki.
- **Animációs késleltetés:** a dobott tárgy és a lövedék lépésenként 2 képkockát vár, a sugár (7.6) lépésenként 2-t, és a teljes sugár a visszarajzolás előtt még 10 képkockáig látszik. Csak a kirajzolt lépések várnak: a nézőablakon kívüliek, az üzenetsáv által takartak és a dobott tárgy nem látható lépései nem ([3.5](03_latoter_es_megjelenites.md#35-nézőablak-görgetés), [7.4](07_harc.md#74-hajítás-t)).
- **Seed:** új játéknál, a név bekérése után (a RETURN leütésekor) a 32 bites seed bájtjai: CIA1 A időzítő alsó bájtja, felső bájtja, a raszter-sor (`$D012`) és a jiffy-számláló alsó bájtja, mindegyik XOR-olva a jiffy-számláló többi bájtjával ([0.2](00_attekintes.md#02-alapprimitívek)). Ha az eredmény 0, a seed 1.
- A játéklogika soha nem függ az időtől: az időzítés csak a megjelenítést és a seed kezdőértékét érinti.

## 10.7 Lemezkezelés
**Rutinok:** a KERNAL szabványos rutinjai (SETLFS, SETNAM, OPEN, CHKIN/CHKOUT, CHRIN/CHROUT, READST, CLRCHN, CLOSE), a `device` opció egységszámával ([4.2.5](04_jatekciklus_es_parancsok.md#425-rendszer)). Játék közben a KERNAL ki van lapozva ([10.2](#102-memória)): a lemezréteg a fájl megnyitása előtt belapozza (`$01 = $36`), a lezárása után kilapozza, sikertelen megnyitás után is, ezért a lezárás ekkor is kell. Közben nem futhat KERNAL alatti kód, és az IRQ a `$0314/$0315` vektoron át jön.

**Fájlok** (a szövegek és a képernyőmodul fájljai PRG, a többi SEQ):
| fájl | tartalom |
|---|---|
| `texts` | a játék szövegei és a KERNAL alatti kód ([10.2](#102-memória)); csak a fejlesztői build és a tesztprogramok lemezén, a kiadásban a `rogue` része |
| `title`, `death`, `victory` | képernyőmodul ([10.10](#1010-képernyőmodul)) |
| a `file` opció neve (alapból `rogue.sav`) | mentett játék |
| `rogue.cfg` | beállítások és a velük mentett név |

- **Fájlnevek:** ASCII-ból PETSCII-re alakítva: `a`–`z` → `$41–$5A`, `A`–`Z` → `$C1–$DA`, a többi nyomtatható karakter változatlan. A fájlnév nem tartalmazhat `:` `,` `*` `?` `=` `@` karaktert (ezekre a bekérés nem enged).
- **Hibacsatorna:** minden művelet után a 15. csatornáról a `kód,szöveg,sáv,szektor` sor olvasható; 00–19 rendben, egyébként „disk error: <kód>,<szöveg>”, a szöveg úgy, ahogy a meghajtó küldi (az 1541 a vessző után szóközt tesz, pl. „disk error: 62, FILE NOT FOUND”). Ha az egység nincs bekapcsolva (READST: `DEVICE NOT PRESENT`), az üzenet „disk error: device not present”.
- **Létezés-ellenőrzés:** a fájl megnyitása olvasásra, majd a hibacsatorna: `00` → létezik, `62` → nem létezik.
- **Felülírás:** a régi fájl törlése a `S0:<név>` paranccsal, majd új fájl írása. Az `@0:` (save-with-replace) parancs **nem** használható, mert az 1541 DOS-ban hibás.
- **Betöltés utáni törlés:** szintén `S0:<név>`, de a háttérben: a parancs a 15. csatorna neve, a megnyitás csak elküldi, és a meghajtó utána dolgozik rajta. A hibacsatorna kiolvasása, de a lezárása is megvárná, ezért a csatorna nyitva marad, és az eredmény élő játékosnál az első parancs előtt, az első leütés után olvasódik ki; addig a játékos már a játék képernyőjét látja. Halott játékosnál az eredmény rögtön kiolvasódik ([4.2.5](04_jatekciklus_es_parancsok.md#425-rendszer)). A függő törlést a következő SEQ-megnyitás és a következő törlés előbb befejezi (az eredménye ekkor elvész); a PRG-megnyitás nem, ezért az előtt a hívónak kell kiolvasnia.
- **A játék lemeze:** a képernyőmodult (a fejlesztői buildben és a tesztprogramokban a szövegeket is) a játék arról az egységről tölti be, amelyről ő maga betöltődött. Ha valamelyik nem tölthető be, mert nincs a lemezen, csonka, vagy az egység nem válaszol, a 24. sorban, a „loading...” helyén „insert the game disk and press space” jelenik meg (lent, Állapotjelzések). Szóközre a játék újra próbálkozik, amíg sikerül.
- **Hiányzó fájl:** a `rogue.cfg` hiánya nem hiba: ilyenkor az alapértékek maradnak. A fájl induláskor olvasódik, közvetlenül azután, hogy a játék a lemezéről betöltődött, mert ekkor a játék lemeze bizonyosan bent van.

**Mentésfájl formátuma:**
| eltolás | méret | tartalom |
|---|---|---|
| 0 | 8 | `ROGUE64` + 0 |
| 8 | 1 | formátumverzió – minden olyan változtatásnál nő, amely után egy régi mentés betöltése hibás állapotot adna: a beállításblokk vagy az állapotblokk elrendezése, egy mező értékeinek jelentése (pl. flagbitek, típuskódok, táblák sorrendje), vagy a mentésfájl saját formátuma (a szabály a kódban: `SAVE_FORMAT_VERSION`, `state.h`) |
| 9 | 2 | a beállításblokk és az állapotblokk együttes hossza, kibontva (alacsony bájt előbb) |
| 11 | n | a beállításblokk, utána az állapotblokk, futáshossz-kódolással tömörítve, majd elrejtve (lent); az n nincs a fájlban: a kibontás a két blokk hosszáig tart |
| 11+n | 2 | 16 bites összeg a fájlba írt, elrejtett bájtokból (alacsony bájt előbb); így bármely egy bájtjuk megváltozása megváltoztatja |

Futáshossz-kódolás: a két blokk külön, egy futás nem nyúlik át a blokk végén. Az egyforma bájtok egy futása legfeljebb 257 bájtonként egy darab: az egy bájtos futás maga a bájt, a hosszabb kétszer a bájt, utána a további egyforma bájtok száma (0–255). Kibontáskor ha egy futás első bájtja után ugyanaz a bájt jön, a következő bájt a darabszám. A `saves` program hat mentése ([10.9](#109-fejlesztői-build-és-determinizmus)) így 8 148 helyett 1 431–2 816 bájt (6–12 blokk a 33 helyett).

Elrejtés: a tömörített bájtokon, `c[i] = b[i] XOR key[i mod len(key)] XOR c[i−1]` (`c[−1] = 0`), a kulcs a `"rogue 5.4.4 c64"` szöveg ASCII-bájtjai. Ha az azonosító, a verzió, a hossz vagy az összeg nem egyezik, a kibontásban egy futás túlnyúlna a blokkon, vagy a fájl nem ér véget az összeg után, a betöltés „Sorry, saved game is out of date.” üzenettel leáll ([4.2.5](04_jatekciklus_es_parancsok.md#425-rendszer)).

**Beállításfájl:** a játék saját egységén (amelyről a játék betöltődött), nem a `device` egységen; csak a címképernyőről indított beállítások menüje után íródik, a régi fájl előbb törlődik ([4.2.5](04_jatekciklus_es_parancsok.md#425-rendszer)). Az elején egy formátumverzió-bájt (minden olyan változtatásnál nő, amely után egy régi fájlból hibás beállítások lennének; a szabály a kódban: `OPTIONS_FILE_FORMAT_VERSION`, `state.h`), utána a beállításblokk ([10.10](#1010-képernyőmodul)) a mezői sorrendjében: a logikai opciók bitjei egy bájtban, az `inven`, a név, a gyümölcs és a mentésfájl neve rögzített hosszú, nullával lezárt mezőkben, végül a `device`. A fájl figyelmen kívül marad, ha ismeretlen a verziója, rövidebb vagy hosszabb a vártnál, egy szöveg nincs nullával lezárva, vagy az `inven`, illetve a `device` érvénytelen; ilyenkor, és lemezhibánál is, csendben az alapértékek maradnak.

**Sebesség:** a KERNAL soros átvitele 1541-gyel kb. 360–400 bájt/s olvasásra, kb. 330 bájt/s írásra; ehhez jön fájlonként a megnyitás és a lezárás (kb. 1–2 s), felülírásnál a régi fájl törlése (a mentésfájlé kb. 3 s). Mérve 2026-12-10-én (a mentés és a betöltés 2026-12-12-én, [M12-04](https://github.com/KorvusKroax/project_rogue_C64/issues/52); az indulás 2026-12-15-én, [a program és a szövegek egy fájlban](https://github.com/KorvusKroax/project_rogue_C64/issues/70)) a kiadási buildben, VICE-ban, 1541-es meghajtó-emulációval, PAL-on ([M11-04](https://github.com/KorvusKroax/project_rogue_C64/issues/48)):

| művelet | idő |
|---|---|
| indulás: a `LOAD"*",8,1`-től a címképernyőig | 105,7 s (beállításfájllal 106,3 s); a szövegek külön fájljával 141,4 s (141,8 s) volt |
| – a `rogue` program a szövegekkel, tömörítve (36 075 bájt) | 90,8 s; külön fájlokban a program (40 006 bájt) 100,9, a szövegfájl (11 811 bájt) 33,0 s volt |
| – a kibontás | 6,9 s ([10.2](#102-memória), Egy fájl) |
| – a beállításfájl beolvasása | 1,5 s, ha nincs; 1,9 s, ha van. A szövegfájl után 0,8, illetve 1,2 s volt: valószínűleg azért hosszabb, mert a meghajtó motorja a kibontás alatt leáll, és újra fel kell pörögnie (az 1571-en, amely máshogy kezeli a motort, 0,6 s) |
| – a `title` (2 300 bájt) | 6,6 s (2026-12-16; 2 277 bájttal 6,4 s volt) |
| a képernyőmodulok betöltése | [10.10](#1010-képernyőmodul) |
| mentés (a `saves` program hat mentése, 1 431–2 816 bájt) | átlagosan 9,6 s, a leghosszabb 13,1 s (2 816 bájt): a fájl keresése 1,2, a megnyitás 1,1, az írás 4,6–8,9, a lezárás 1,5–2,1; felülírásnál ehhez jön a régi fájl törlése; utána a `title` betöltése. A tömörítés előtt (8 161 bájt) 29,5 s volt |
| betöltés (ugyanezek) | átlagosan 7,6 s, a leghosszabb 10,7 s, a megnyitástól a játék képernyőjéig: a megnyitás 1,8, az olvasás a lezárással 4,5–8,4, a mentésfájl törlése a háttérben ([M12-07](https://github.com/KorvusKroax/project_rogue_C64/issues/65), 2026-12-12); ha a játékos rögtön leüt egy billentyűt, a parancs még 2,7–4,2 s-ot vár a törlésre. Ugyanígy mérve a háttérbeli törlés előtt átlagosan 11,2 s, a tömörítés előtt 30,8 s volt |
| a beállításfájl írása | 4,0 s |

Más meghajtóval (ugyanígy mérve): az 1571 (a C64 módjában) az 1541 sebességével olvas és ír: az indulás 104,9 s (a szövegek külön fájljával 141,1 s volt); a mentés átlagosan 9,1 s (a leghosszabb 12,0 s), a betöltés átlagosan 11,2 s (a leghosszabb 15,5 s; a mentésfájl törlése 3,8–5,4 s). Az 1581 gyorsabb: az indulás 84,3 s (a szövegek külön fájljával 112,9 s volt; .d81 lemezképpel, ugyanazzal a négy fájllal); a mentés átlagosan 5,8 s (a leghosszabb 7,4 s), a betöltés átlagosan 7,7 s (a leghosszabb 10,2 s). A mentés és a betöltés 2026-12-12-én mérve, .d71, illetve .d81 lemezképpel. A tömörítés előtt az 1571-en 26,5 és 34,3 s, az 1581-en 16,4 és 22,3 s volt. A háttérbeli törléssel a leghosszabb betöltés (`fulltables`) a játék képernyőjéig az 1571-en 10,7 s, az 1581-en 8,9 s; rögtöni leütésnél a parancs még 5,6, illetve 1,8 s-ot vár a törlésre.

A játék vége után a szóközre várások között 1541-gyel a lemezes várakozás halálnál 11,4 s (a `death` 4,8 és a `title` 6,5 s), kilépésnél és győzelemnél 7,4 s (a `title`), győzelemnél előtte a `victory` 7,1 s; mérve 2026-12-15-én, ugyanígy. A kiadási lemezképen a modulok a könyvtársáv mellett, a 19–20. sávon vannak (a `c1541` így helyezi el őket); az Oscar64 lemezképén a 9–10. sávon voltak, akkor halálnál 12,2 s (a `death` 5,3 és a `title` 6,8 s), kilépésnél és győzelemnél 7,8 s volt (2026-12-13, [M12-09](https://github.com/KorvusKroax/project_rogue_C64/issues/67)). A ranglistával kb. 25 s volt (halálnál a `death`, a `title`, a `scores` és a ranglista).

**Állapotjelzések** (E25, [4.3](04_jatekciklus_es_parancsok.md#43-szintváltás-és-játék-vége)): a lemezműveletek alatt egy felirat mutatja, mi történik, akkor is, ha a művelet rövid. Ezek nem üzenetek: nem az üzenetsávba kerülnek, a CTRL-P nem hozza vissza őket, és a sor többi része üres. A helyük attól függ, mi látszik a képernyőn: ha a játéktér (térkép, státuszsor, üzenetsáv), a 0. sorban; ha a képernyő törölve van, vagy teljes képernyős kép van rajta (címképernyő, sírkő, eladási lista, a kilépés sora), a 24. sorban. A hiányzó játéklemez kérése („insert the game disk and press space”, fent) annak a feliratnak a sorában jelenik meg, amelyet felvált; szóköz után a felirat visszakerül.
- A 0. sorban: a játék mentése („saving...”); utána a sor törlődik. Sikertelen mentés után nincs képernyőtörlés, a játék folytatódik ([4.2.5](04_jatekciklus_es_parancsok.md#425-rendszer)).
- A 24. sorban:
  - induláskor a beállításfájl és a `title` betöltése alatt, a fejlesztői buildben és a tesztprogramokban a szövegeké alatt is „loading...”, a címképernyőig (a fejlesztői buildben az indítóképernyőig, a tesztprogramokban a képernyő törléséig);
  - a mentett játék betöltése („restoring...”); a játék képernyője, illetve hiba után a „--Press space to continue--” váltja fel;
  - a beállítások mentése („saving...”); a `y` után a kérdés sora törlődik; utána a címképernyő, illetve hiba után a „--Press space to continue--” jön;
  - a képernyőmodul betöltése ([10.10](#1010-képernyőmodul)) „loading...”: a halál és a győzelem üzenete után a törölt képernyőn (`death`, `victory`); a játék végi képernyők (sírkő, eladási lista, a kilépés sora) alatt (`title`), ahol a betöltés után a „--Press space to continue--” váltja fel; a sikeres mentés, illetve a sikertelen vagy ESC-pel félbehagyott betöltés után a törölt képernyőn (`title`), utána várakozás nélkül a címképernyő jön.

## 10.8 Erőforrás-keretek
| tétel | becslés / cél |
|---|---|
| fő régió (`$0880–$BFFF`) | 46 976 bájt; ebbe kell beférnie a kódnak, az állandó tábláknak és a játékállapotnak. Az RNG szorzótáblái (1 KB) és a pufferek (1 KB) a fő régión kívül vannak ([10.2](#102-memória)). A kiadási buildben 0, a fejlesztői buildben 224 (`dev monsters`), illetve 248 bájt (`dev items`) szabad (2026-12-16, a képernyők és feliratok finomítása után, lent). |
| kód | a kiadási buildben (2026-12-16) a fő régióban 36 775 bájt, a KERNAL alatt 5 106 (és 85 bájt tábla), az indítókódban 538, a képernyőmodulokban 3 485 (a szövegeik és tábláik nélkül: `title` 1 895, `death` 622, `victory` 968; [10.2](#102-memória), [10.10](#1010-képernyőmodul)) |
| szövegek (üzenetek, nevek, súgó, szótagok) | kb. 11,5 KB tömörítés nélkül, a specifikációból mérve: üzenetek 6,5 KB, nevek és szótagok 2,8 KB, súgó és jelleírások 1,0 KB (a súgósorok jel + leírás formában, a futássorok kiíráskor összerakva), győzelmi képernyő és sírkő 1,1 KB. A fő régión kívül vannak, a `$D000–$FFF9` alatti RAM-ban (12 282 bájt, a KERNAL alatti kóddal közösen, [10.2](#102-memória)). A címképernyő, a győzelmi képernyő, a sírkő és a ranglista szövegei (kb. 1,3 KB) a képernyőmodulban vannak, így a ROM-ok alatt kb. 10,2 KB foglalt. Mérve (2026-11-24): a szövegek és a tábláik 4 825 bájtot foglalnak a ROM-ok alatt. Az áthelyezésük a betöltővel együtt a szabad helyet a játékban 4 376-ról 8 216, a fejlesztői buildben 192-ről 3 944 bájtra növelte. Mérve (2026-11-30): a szövegek 6 504 bájtja tömörítve 4 285 bájt és a párok táblája 256 (30%-kal kevesebb, [1.4.4](01_adatmodell_es_flagek.md#144-szövegek)); a szakasz a mutatótáblákkal 5 306 bájt, tömörítés nélkül 7 291 volt. Mérve (2026-11-30, a specből): a még hiányzó, a ROM-ok alá kerülő szövegek tömörítés nélkül kb. 3,6 KB (súgó és jelleírások 0,8 KB, csapdák 0,8 KB, beállítások 0,2 KB, a többi üzenet), tömörítve a mutatókkal együtt kb. 2,4–2,6 KB; így a játék végén a ROM-ok alatt kb. 4,5 KB marad kódra; ebből 2026-12-01 óta 3 817 bájtot a szintgenerálás foglal, kb. 0,6–0,7 KB marad. |
| képernyőmodul | három fájl, a legnagyobb (`title`) 2 300 bájt (2026-12-16); egyszerre egy töltődik a játékállapot-blokk helyére, így nem foglal külön helyet ([10.10](#1010-képernyőmodul)) |
| állandó táblák (szörnyek, tárgyak, erő, xp) | kb. 1,5 KB |
| játékállapot (perzisztens blokk) | kb. 8,5 KB |
| képernyő + karakterkészlet | 3 KB |
| **szintgenerálás** | legfeljebb 3,5 másodperc (175 képkocka), 2026-12-04 óta, amióta a játék egészében `-Os -Oo`-val fordul (lent, az elhelyezési tervnél); előtte 3 másodperc (150 képkocka) |
| **egy kör** (szörnymozgással, rajzolással, görgetés nélkül) | átlagban legfeljebb 3 képkocka, a szokásos 3–5 ébren lévő szörnnyel; egy-egy kör tovább tarthat (szobába lépés, sok gyorsított vagy repülő szörny). Az alvó szörny nem mozog, nem számít bele. A körök öntesztje (`turns`) minden futáskor méri ([10.9](#109-fejlesztői-build-és-determinizmus)); a szörnymozgás elkészültekor, gyorsítás előtt mélységtől függően átlagosan 2,6–5,3 képkocka volt, nagy részét a szörnyek lépése vitte el (a következő mező és a cél választása), a többit a körülnézés |
| **futás** | egy lépés annyi, mint egy kör; állandó ütem nincs ([10.6](#106-időzítés)) |
| **görgetés** | legfeljebb 2 képkocka |

Mérve (2026-12-10, [M11-04](https://github.com/KorvusKroax/project_rogue_C64/issues/48), a `level` és a `turns` tesztprogrammal, amelyek a játékkal azonos `-Os -Oo` kódot futtatják; az 1., 10., 26. és 40. mélységen): a szintgenerálás leglassabb szintje 70 / 146 / 172 / 142 képkocka; a kör átlaga 0,93 / 0,87 / 0,99 / 1,30 képkocka, a leghosszabb kör 3,2 / 2,9 / 3,0 / 4,5, minden szörny ébren 2,0 / 1,3 / 2,5 / 2,6. A görgetés teljes újrarajzolása kb. 18 300 ciklus, kb. 0,93 képkocka ([3.5](03_latoter_es_megjelenites.md#35-nézőablak-görgetés)). Mind a kereten belül van.

A képkockában megadott keretek PAL-ra értendők (50 Hz, képkockánként kb. 19 700 ciklus), és a tesztprogramok is PAL-on mérik őket. NTSC-n (60 Hz) egy képkocka kb. 13%-kal kevesebb ciklus, így ugyanaz a munka több képkocka, de másodpercben ugyanannyi.

A szabad memóriát a fő régióban és a ROM-ok alatt a fordítás írja ki (a `.map` fájlból), a táblák foglaltságát a fejlesztői mód mutatja ([1.4.1](01_adatmodell_es_flagek.md#141-táblák-és-listák)).

**A hely terve** (2026-11-27): a becslés szerint a játék végéig több kód jön, mint amennyi hely van, ezért a lehetőségek fel vannak mérve, és eldőlt, melyik mikor jön.

**A hátralévő kód becslése:** az eredeti forrás függvényei megjegyzések, szóközök és szövegek nélkül, karakterben mérve, készre és hátralévőre osztva. A kész rész a mi kódunkban átlagosan kb. 0,5 bájt eredeti karakterenként, a legutóbb elkészült felszerelés és a szörnyek tárgyai 0,83, mert sok bennük a különleges eset. A hátralévő rész (29 572 karakter) így kb. 15–24 KB kód. A 2026-11-23-i becslés ugyanerre a részre 12,7–18,8 KB volt.

**Frissítés az M7 után** (2026-11-30): a bájitalok, a kijelzési hatások és a tekercsek az eredetiben 11 739 karakter, a mi kódunkban (az M07-05 végi állapothoz mérve, a platform változásai nélkül) 7 035 bájt, karakterenként 0,60; a becslés rájuk 5,8–9,5 KB volt. A változók és az állandók együtt csak 28 bájttal nőttek. A hátralévő rész 17 834 karakter: 0,5–0,83 bájttal kb. 8,9–14,8 KB, az M7 arányával kb. 10,7 KB kód.

| feladat | KB, 2026-11-27 | KB, 2026-11-30 (az M7 arányával) |
|---|---|---|
| bájitalok, időzítők, kijelzési hatások | 3,6–5,9 | kész, a tekercsekkel együtt 7,0 |
| tekercsek | 2,2–3,6 | kész (lásd fent) |
| gyűrűk, hajítás | 1,3–2,1 | 1,3–2,1 (1,5) |
| pálcák, sugarak | 2,2–3,7 | 2,3–3,8 (2,7) |
| csapdák, éhség, regeneráció, vándorlók | 1,7–2,8 | 1,7–2,9 (2,1) |
| játék vége, lemez, mentés | 0,9–1,5 | 0,9–1,5 (1,1) |
| beállítások, súgó, jel magyarázata (`/`) | 1,6–2,6 | 1,6–2,7 (2,0) |
| a parancsfeldolgozás hátralévő része | 1,1–1,8 | 1,1–1,8 (1,3) |
| C64-es többletek: kétfeles észlelés-képernyők (E11), lemezírás, a képernyőmodul hívása, a szövegek kibontása, a KERNAL kilapozása | kb. 1,2 | kb. 0,8: a lemezírás és a modul hívása (a többi kész, kb. 0,4) |
| táblák, a játékállapot bővülése | 0,5–1 | 0,5–1 |
| **összesen** | **kb. 16,5–26** | **kb. 10–17 (12,3)** |

**A lehetőségek** (a forrás másolatán mérve; a szabad hely a játékban, illetve a fejlesztői buildben; a kör ideje a képkocka százalékában, a szintgenerálás a leglassabb szint képkockában, az 1., 10., 26. és 40. mélységen, [10.9](#109-fejlesztői-build-és-determinizmus)):

| lehetőség | szabad hely | sebesség | tesztek |
|---|---|---|---|
| a kiinduló állapot | 5 984 / 2 672 bájt | kör: 60 / 53 / 62 / 86%; szint: 58 / 112 / 130 / 110 | átmennek |
| méretre fordítás, szűk kör: `item_names`, `pack`, `text_list`, `discoveries`, `equipment`, `input`, `status`, `player`, `state`, `main`, `platform`, `disk` | +440 / +328 bájt | kör: 1–2%-kal lassabb; szint: változatlan | átmennek |
| méretre fordítás, bővebb kör: a szűk kör, valamint `game`, `combat`, `message`, `monsters`, `items` | +1 432 / +1 376 bájt | kör: 64 / 57 / 66 / 94%, 5–9%-kal lassabb; szint: változatlan | átmennek |
| teljes `-Os` | +3 760 / +3 816 bájt | kör: kb. 25%-kal lassabb; szint: a 26. mélységen 150, a keret határán | egy teszt csak az Oscar64 hibájának megkerülésével megy át (lásd lent) |
| a fejlesztői build kettéosztása (szörnyek és térkép, illetve tárgyak) | – / +848, illetve +1 032 bájt | – | – |
| szövegtömörítés: bájtpár-kódolás, legfeljebb 128 pár a szövegekben nem használt 128–255 kódokon | a ROM-ok alatt: a mostani szövegeken 33%, egy nagyobb katalógusmintán 38–42%; a kibontó kb. 72 bájt; a tervezett kb. 10,2 KB szövegnél kb. 3,3–3,7 KB | a kiolvasás lassulása nincs mérve | – |
| kód a KERNAL alatt (`$E000–$FFF9`, a szövegek után): játék közben kilapozott KERNAL, saját IRQ-belépés | tömörítés nélkül kb. 2 KB, tömörítéssel kb. 5,5 KB; mérve (2026-12-01, a szintgenerálással): +3 768 / +3 136 bájt a fő régióban | a kód nem lassul; a szövegfájl betöltése KB-onként kb. 3 másodperccel hosszabb (kb. 360 bájt/s), de a program ugyanannyival rövidebb: mérve összesen +1 másodperc ([10.2](#102-memória)) | átmennek |
| ritkán használt kód lemezes modulként (mentés és betöltés, beállítások, súgó) | kb. 1–2 KB | betöltés minden használatkor | – |

A méretre fordítás veszélye az Oscar64 egy hibája: ha egy függvény a saját paraméterének címét adja át, és a hívott függvény ezen át megváltoztatja, a hívó a következő hívásnál elavult értéket használ ([README, Oscar64-hibák](../../README.md#oscar64-hibák-és-megkerülésük)). A méretre fordított fájlokban ezért a paramétert előbb helyi változóba kell másolni.

**Döntés**, ebben a sorrendben:
1. A bájitalok előtt: méretre fordítás a bővebb körre. Az új, ritkán futó kód (pl. a bájitalok, a tekercsek, a beállítások) is eleve méretre fordul; a körönként futó és a szintgeneráló kód marad `-O2`. 2026-11-27-én elkészült a mért eredménnyel: a szabad hely 7 416 / 4 048 bájt, a kör 63 / 56 / 65 / 94%, a szintgenerálás 58 / 112 / 130 / 111 képkocka, a tesztek átmennek.
2. A tekercsek után: szövegtömörítés (fordításkor, a `texts.c`-ből), a KERNAL játék közben kilapozva, kód a KERNAL alatt. A szövegtömörítés 2026-11-30-án elkészült a mért eredménnyel: a ROM-ok alatt 4 991 / 5 020 helyett 6 976 / 6 983 bájt szabad, a fő régióban 376 / 304 helyett 328 / 256 (a kibontó 48 bájt); a kör átlaga változatlan (60 / 53 / 63 / 92%), a leghosszabb körök 1–3%-kal hosszabbak; a `texts` betöltése 20,6 helyett 15,3 másodperc; a tesztek átmennek. A KERNAL kilapozása és a kód a KERNAL alatt 2026-12-01-jén elkészült a mért eredménnyel: a KERNAL kilapozása a fő régióban 48 bájt (328 / 256 helyett 280 / 208 szabad); a KERNAL alá a szintgenerálás került (3 817 bájt), utána a fő régióban 4 048 / 3 344, a ROM-ok alatt 3 157 / 3 748 bájt szabad; a kör (60 / 53 / 63 / 91%) és a szintgenerálás (58 / 111 / 130 / 109 képkocka) nem változott; a betöltés összesen 111,3 helyett 112,3 másodperc; a tesztek átmennek.
3. Ha a fejlesztői build újra betelik: a fejlesztői build `-Os`-sel fordul. 2026-11-29-én, a hallucináció után elkészült (a fejlesztői build addig nem fért el): a szabad hely a játékban 3 248, a fejlesztői buildben 2 816 bájt; a fejlesztői build sebességét a `turns` és a `level` tesztprogram `-Os`-sel fordított változata mutatja: a kör 73 / 65 / 76 / 106% (`-O2`-vel 60 / 53 / 63 / 91%), a szintgenerálás 64 / 131 / 151 / 128 képkocka, a 26. mélységen egy képkockával a keret fölött. A játék és a tesztprogramok `-O2`-vel fordulnak.
4. Végső tartalékként: a játék is `-Os`-sel fordul (a bővebb kör után még kb. +2,3 KB, a kör kb. 25%-kal lassabb), utána a ritkán használt kód lemezes modulként.

A négy lépés a lemezes modulok nélkül kb. 15 KB helyet ad (a kiinduló 5 984 bájt, a bővebb kör +1,4 KB, a tömörítés és a kód a KERNAL alatt kb. +5,5 KB, a teljes `-Os` kb. +2,3 KB), és a méretre fordított új kód kb. 8%-kal kisebb. Ez a becslés alsó végéhez elég, a felsőhöz nem: kb. 1–10 KB hiányozhat. Ennek egy részét a lemezes modulok adhatják (kb. 1–2 KB), a többire a kód egyszerűsítése jöhet szóba. A becslést mérföldkövenként a mért kódméret alapján újra kell nézni.

**A hely az M7 után** (2026-12-01, a KERNAL alatti kód után; a 2026-11-30-i, előtte készült felmérés a játékban kb. 9–10, a fejlesztői buildben kb. 5,7–6,7 KB-ot talált): a fő régióban a játékban 4 048, a fejlesztői buildben 3 344 bájt szabad. Ami még nyerhető:
- kód a KERNAL alatt: a 3 157 / 3 748 szabad bájtból a hátralévő szövegek (tömörítve kb. 2,4–2,6 KB, fent, a szövegeknél) után kb. 0,6 / 1,2 KB;
- a játék teljes `-Os`-sel: a forrás másolatán mérve +2 568 bájt a fő régióban és +583 a KERNAL alatt (a KERNAL alatti kód előtt +3 192 volt, mert a szintgenerálás még a fő régióban volt); a fejlesztői build már így fordul;
- lemezes modulok: kb. 1–2 KB.

A játékban ez kb. 8,8–9,8 KB a kb. 10–17 KB-os (az M7 arányával 12,3 KB-os) igényhez: kb. 0–8 KB, az M7 arányával kb. 2,5–3,5 KB hiányozhat. A fejlesztői buildben nincs `-Os`-tartalék, így ott kb. 5,5–6,5 KB jut, kb. 3,5–11,5 KB, az M7 arányával kb. 6 KB hiányozhat: a fejlesztői build előbb telik be, mint a játék; ott a kettéosztás (fent, a lehetőségeknél: +848, illetve +1 032 bájt) vagy fejlesztői funkciók elhagyása jöhet szóba.

**A hely az M08-02 után** (2026-12-02; a kiosztás a [10.2](#102-memória)-ben): a fő régióban a játékban 1 824, a fejlesztői buildben 1 168, a KERNAL alatt 2 843 / 3 442 bájt szabad. A gyűrűk és a hajítás kb. 2,2 KB-ot foglaltak, a becslés 1,3–2,1 KB volt. A hátralévő rész (kód és szöveg) kb. 13–14 KB a kb. 4,7 KB szabad hely mellett; a teljes `-Os`, a lemezes modulok és a kisebb tételek után is kb. 2,5–3,5 KB hiányozhat.
- **Elv:** a kiadott játékban a kód összefüggő egységenként kerül egy-egy területre (fő régió, KERNAL alatt, lemezes modul); egy funkciócsoport (pl. a tárgyak) nem oszlik meg a területek között azért, mert épp ott volt hely. A fejlesztői build felosztása ettől független.
- **A pálcák előtt** (M08-03): a szint benépesítése (a `level` fájl `place_…` függvényei, a kezdő tárgyak és a játékos helye) a szintgenerálás mellé, a KERNAL alá került, így a pálcák a többi tárggyal együtt a fő régióba férhetnek (becslés: 2,3–3,8 KB). Mérve (2026-12-02): a fő régióban a játékban 2 664, a fejlesztői buildben 2 064 bájt szabad (+840 / +896), a KERNAL alatt 1 997 / 2 578. A `generate_level` nem olvadhat a `new_level`-be (`__noinline`), mert akkor a benépesítés helyi változói a `new_level` keretébe kerülnének, és a fejlesztői buildben a dinamikus veremből 2 bájt maradna; így 18 marad (a játékban 140).
- **A fejlesztői buildben** (2026-12-02, a magic missile után): a fő régióban 808 bájt maradt, ezért ott (és a tesztprogramokban) a `sticks.c` a KERNAL alatt van (`#ifdef DEVMODE`); a játékban a fő régióban marad. Utána a fejlesztői buildben a fő régióban 1 536, a KERNAL alatt 1 583 bájt szabad. 2026-12-03-án, a csapdák hatásainál (M09-01) a csapdák szövegei már nem fértek el a ROM-ok alatt, ezért a `sticks.c` eleje a sugárral (`fire_bolt`) a fő régióba került, csak a sugár utáni része (a drain life, a szörnyre ható pálcák és az elsütés) maradt a KERNAL alatt. A csapdák hatásaival együtt mérve: a fejlesztői buildben a fő régióban 984, a KERNAL alatt 807 bájt szabad; a csapdák issue-jának végén (2026-12-04, a `^` parancs, a keresés és a térképezés csapdái után) 768, illetve 719, a játékban 1 024, illetve 955.
- **Kódrészek kiemelése** (2026-12-02, a játékos sugaránál, amely már nem fért el: a játékban kb. 190 bájt hiányzott): a méretre fordított fájlok az Oscar64 `outline` beállításával fordulnak (`#pragma optimize(size, outline)`): a fordító az ismétlődő utasítássorokat alprogramokba emeli ki. Mérve a sugárral együtt: a játékban a fő régióban 1 912, a KERNAL alatt 1 772 bájt szabad (a nyereség kb. 2,1 KB); a fejlesztői buildben 2 672 / 864 (a fejlesztői build `-Os`-e ezt nem tartalmazta). A kör átlaga 60 / 54 / 63 / 92% (előtte 60 / 53 / 63 / 91%), a leghosszabb kör 3–5%-kal hosszabb, a szintgenerálás nem változott; a tesztek átmennek. A `noinline` beállítás együtt vele többet ártott, mint használt (a játékban 24 bájt maradt), mert az egyszer hívott függvények beolvasztása elmaradt. A fejlesztői buildben a fordító vermének keretei a sugár hívási láncával 516 bájtot foglalnak, ezért ott a verem 544 bájt (a játékban 512).
- **Az M8 végén:** a teljes elhelyezési terv a mért számokkal, lent.

**Az elhelyezési terv** (2026-12-03, az M8 végén; a kiosztás a [10.2](#102-memória)-ben): a játékban a fő régióban 792, a KERNAL alatt 1 705 bájt szabad (összesen 2 497), a fejlesztői buildben 1 976, illetve 395.

**Az M8 mérése:** a gyűrűk, a hajítás, a pálcák és a sugarak az eredetiben 7 105 karakter, a mi kódunkban 6 270 bájt (a fő régió és a KERNAL alatti kód együtt, az M8 eleje és vége között, mindkettő `outline` nélkül fordítva, a forrás másolatán), karakterenként 0,88 (az M7-ben 0,60); a becslés rájuk 3,6–5,9 KB volt. A szövegek tömörítve 606 bájttal nőttek. Az `outline` a mostani kódon a fő régióban 2 208 bájtot hoz, a méretre fordított kód kb. 9%-át.

**A hátralévő igény:** az eredeti hátralévő része karakterben, 0,55–0,80 bájttal (az M7 és az M8 aránya, az `outline` nyereségével):

| egység | eredeti, karakter | KB | hely a játék végén |
|---|---|---|---|
| csapdák (hatás, keresés, `^`) | 1 431 | 0,8–1,1 | fő régió; az elhelyezésük a szintgenerálással a KERNAL alatt |
| éhség, evés | 1 214 | 0,7–1,0 | fő régió |
| regeneráció, vándorlók | 789 | 0,4–0,6 | fő régió |
| a hátralévő parancsok | kb. 800 | 0,4–0,6 | fő régió |
| játék vége, lemezréteg, mentés, betöltés | 1 849 | 1,0–1,5 | fő régió |
| C64-es többlet: lemezírás, a modul hívása | – | kb. 0,8 | fő régió |
| súgó, jel magyarázata, beállítások | 3 260 | 1,8–2,6 | KERNAL alatt (a beállítások menüje, a súgó, a jel magyarázata), fő régió (a beállításfájl írása) |
| táblák, a játékállapot bővülése | – | 0,5–1 | fő régió |
| a hiányzó szövegek (nyersen kb. 2,8 KB) | – | 2,1–2,3 | ROM-ok alatt (lent) |
| **összesen** | | **kb. 8,5–11,5** | |

A hátralévő parancsoknál az eredeti `command` függvény 40%-a (2 185 karakter) helyett kb. 800 karakter, mert a tárgyparancsok (köztük a `P`, az `R`, a `=`, a `t` és a `z`) már készek. A címképernyő, a sírkő, a győzelmi képernyő és a ranglista a képernyőmodulban van ([10.10](#1010-képernyőmodul)), ezért nincs benne; az M12 opcionális kiegészítői sem.

**A lehetőségek** (a forrás másolatain mérve, 2026-12-03; a szabad hely változása a fő régióban, illetve a KERNAL alatt; a szintgenerálás a leglassabb szint képkockában, a kör átlaga a képkocka százalékában, az 1., 10., 26. és 40. mélységen, [10.9](#109-fejlesztői-build-és-determinizmus)):

| lehetőség | szabad hely | szintgenerálás | kör |
|---|---|---|---|
| a kiinduló állapot | 792 / 1 705 bájt | 58 / 112 / 131 / 110 | 62 / 54 / 64 / 97% |
| a fő régió `-O2`-s fájljai méretre (`explore`, `chase`, `move`, `view`, `rng`, `num`, `platform/screen`, `platform/key`), a `map` nélkül | +1 248 / +9 bájt | 59 / 112 / 132 / 110 | 60 / 53 / 64 / 98%, a leghosszabb kör 6–15%-kal hosszabb |
| ugyanez a `map`-pel | +2 440 / +465 bájt | 69 / 137 / 158 / 137 | 85 / 77 / 90 / 120% |
| a játék teljes `-Os -Oo`-val | +3 320 / +703 bájt | 70 / 141 / 162 / 139 | 87 / 79 / 92 / 123% |
| a fejlesztői build `-Os -Oo`-val (most `-Os`) | +504 / +141 bájt | – | – |

Mindegyik változatban csak a szint- és a körteszt futott, és mindkettő átment; a 158 és a 162 képkocka a 150-es kereten túl van. A sebesség zöme a `map` beépülő elérőin múlik: méretre fordítva nem olvadnak a hívóba, ezért a kód kb. 1,6 KB-tal kisebb (a fő régióban 1,2, a KERNAL alatt 0,5), de a kör kb. 20–45%-kal, a szintgenerálás kb. 20%-kal lassabb. Teljes `-Os`-sel is a kör átlaga legfeljebb 1,23 képkocka, így a futás 3–4 képkockás ütemén belül marad (a leghosszabb kör 4,5 képkocka).

**Döntés** (2026-12-03), ebben a sorrendben:
1. Az M9 előtt: a fő régió `-O2`-s fájljai a `map` kivételével méretre fordulnak, és a fejlesztői build `-Os -Oo`-val fordul ([M08-04](https://github.com/KorvusKroax/project_rogue_C64/issues/61)). 2026-12-03-án elkészült a mért eredménnyel: a játékban a fő régióban 2 040, a KERNAL alatt 1 714, a fejlesztői buildben 2 480, illetve 536 bájt szabad; a szintgenerálás 59 / 113 / 132 / 111 képkocka, a kör átlaga 60 / 53 / 64 / 99%, a leghosszabb kör 5–15%-kal hosszabb; a görgetés másolóciklusa nem változott; a tesztek átmennek.
2. A fejlesztői buildbe nem kerülnek bele a nem játékmechanikai egységek: a mentés és a betöltés, a beállítások, a súgó és a jel magyarázata, és a képernyőmodul hívása ([10.9](#109-fejlesztői-build-és-determinizmus)). Ezek a szövegeikkel együtt kb. 4–6 KB-ot adnak, ez nagyjából fedezi a fejlesztői build kb. 4–7 KB-os hiányát (a fenti `-Oo` és a 3. pont indítókódja és modulja után); ha nem elég, a fejlesztői parancsok kettéosztása jön (fent, a lehetőségeknél, 2026-11-27-i mérés). A kettéosztás 2026-12-04-én, az M9 közben, a vándorló szörnyeknél kellett ([M09-03](https://github.com/KorvusKroax/project_rogue_C64/issues/39)), mert a fejlesztői buildben a fő régióban 48 bájt maradt, a KERNAL alatt 159, és a vándorló kb. 270 bájtja egyikbe sem fért; a kettéosztás után a vándorlóval a szörnyes buildben 576, a tárgyasban 664 bájt szabad a fő régióban (a KERNAL alatt 152, illetve 159).
3. Amikor a hely elfogy (az M9 kódja és szövege kb. 2,8–3,6 KB, így valószínűleg már az M9 közben), ebben a sorrendben:
   - a játék teljes `-Os -Oo`-val fordul, a szintgenerálás kerete ekkor kb. 165 képkocka (3,3 s). 2026-12-04-én, az M09-02 után elkészült ([M09-03](https://github.com/KorvusKroax/project_rogue_C64/issues/39)), a tesztprogramok is így fordulnak, hogy a játékba kerülő kódot teszteljék és mérjék; a fájlonkénti `#pragma optimize(size, outline)` ezzel fölöslegessé vált, kikerült (a játék és a fejlesztői build lemezképe ettől bájtra azonos maradt). A mért eredmény: a játékban a fő régióban 2 432, a KERNAL alatt 1 424 bájt szabad (előtte 248, illetve 703); a szintgenerálás 71 / 147 / 173 / 142 képkocka (előtte 60 / 117 / 140 / 114), a csapdák elhelyezése óta a 165-ös kereten túl, ezért a keret 175 képkocka (3,5 s); a kör átlaga 93 / 87 / 99 / 130% (előtte 67 / 62 / 73 / 104%), a leghosszabb kör 4,4 képkocka; a tesztek átmennek;
   - indítókód a játékállapot-blokk címén: a csak induláskor futó kód (a platform és a képernyő beállítása, a karakterkészlet másolása, a szövegek betöltése, a seed; a `.map` szerint kb. 0,7–0,9 KB) a programfájlban a játékállapot-blokk címén van, és az első játék előkészítése felülírja. Futásidőben és betöltésben nem kerül semmibe. Feltétele, hogy a blokk ne legyen induláskor nullázott terület (a képernyőmodul beágyazása is ezen múlt volna, de az elmarad: [10.10](#1010-képernyőmodul)), és ki kell próbálni, hogy az Oscar64 megengedi-e az átfedő régiót. 2026-12-06-án, a mentés közben elkészült ([M10-04](https://github.com/KorvusKroax/project_rogue_C64/issues/43)), mert a mentéssel a játék kb. 136 bájttal nem fért el; az átfedő régiót az Oscar64 elfogadja. A mért eredmény ([10.2](#102-memória), Indítókód): a fő régióban 768 bájttal több szabad (a játékban 632, a fejlesztői buildben 792 / 840); futásidőben nem kerül semmibe, de a betöltésben igen, mert a programfájl a blokk címéig összefüggő: a program 10 blokkal hosszabb, a betöltése kb. 7 másodperccel; a tesztek átmennek;
   - az új játék előkészítése (a játékos, az álnevek, a kezdő felszerelés) a képernyőmodulba ([10.10](#1010-képernyőmodul)): kb. 0,5 KB, a modul betöltése kb. 1,5 másodperccel hosszabb. 2026-12-06-án, a címképernyő elején elkészült ([M10-05](https://github.com/KorvusKroax/project_rogue_C64/issues/44)): a `title` kódja ebből 651 bájt, a játékban a fő régióban 1 328 bájt szabad (előtte 632); a fejlesztői buildben és a tesztprogramokban az előkészítés a fő régióban marad, ott 32 bájttal kevesebb szabad (672 / 712), mert külön függvény lett; a tesztek átmennek;
   - a meglévő kód átnézése méretre (ismétlődések, közös segédfüggvények); a nyereség előre nem becsülhető;
   - végső esetben egyszerűsítés a specben (pl. kevesebb beállítás, rövidebb súgósorok és üzenetek), pontonként döntve.

Elvetve:
- **Az indulási idő rövidítése gyorstöltővel:** az indulási idő nem cél, csak a játék közbeni mentés és betöltés ideje ([M12-04](https://github.com/KorvusKroax/project_rogue_C64/issues/52)). A tömörített programfájl 2026-12-15-én mégis bekerült, mert így a program és a szövegek egy fájl lehet ([10.2](#102-memória), Egy fájl): az indulás 1541-gyel 141,4 helyett 105,7 s ([10.7](#107-lemezkezelés), Sebesség).
- **Játék közbeni lemezes modul:** a súgóra vagy a beállításokra nem lehet másodperceket várni, a mentés és a betöltés egyedül pedig nem ad helyet, mert ahhoz több modulnak kellene egy betöltési területen osztoznia.
- **A karakterkészlet közvetlenül a ROM-ból:** a VIC 0. bankjával kb. 2 KB-ot adna, de a ROM-ból hiányzó `\` `^` `_` `` ` `` `{` `|` `}` `~` jelek helyére nincs jó jel, és a saját karakterkészlet lehetősége elveszne.

Csak akkor jön szóba, ha a fentiek nem elegendők:
- **Az RNG-táblák elhagyása:** 1 KB a `$0400–$07FF`-en, de egy RN 2,4-szer lassabb, és a hely csak külön betöltéssel lenne kódra használható.
- **A `map` elérőinek célzott beolvasztása:** a két méretre fordított változat között, legfeljebb kb. 1,6 KB, részleges lassulással.

**Elhelyezés a játék végén:**

| egység | hely |
|---|---|
| körönként futó játékmenet (felderítés, mozgás, szörnyek, harc, időzítők, a csapdák hatása, éhség, regeneráció, vándorlók), tárgyak, megjelenítés, bevitel, platform | fő régió |
| lemezréteg, mentés, betöltés, a beállításfájl írása, a modul betöltése | fő régió, mert a KERNAL alatt lemezművelet nem lehet ([10.2](#102-memória)) |
| a beállítások menüje, a beállításfájl írása | képernyőmodul (`title`), mert csak a címképernyőről hívhatók |
| súgó, felfedezések listája (`D`) | KERNAL alatt (lent, a súgó a játékban); a lista a fejlesztői buildben (mentés nélkül) a fő régióban, mert ott a KERNAL alatt nincs hely |
| észlelés-képernyő | fő régió: 2026-12-11-én a felfedezések listájával helyet cserélt, mert a mentés tömörítése ([M12-04](https://github.com/KorvusKroax/project_rogue_C64/issues/52)) a fő régióban kb. 72 bájttal nem fért el, a lista pedig a KERNAL alatt 26 bájttal; a csere után a fő régióban 224, a KERNAL alatt 137 bájt szabad |
| jel magyarázata | fő régió (`identify.c`, és a kérdése, az `ask_symbol` az `input.c`-ben, amelyet a súgó is hív), a szövegei a ROM-ok alatt: a súgóval együtt a KERNAL alatt nem fér el ([M12-06](https://github.com/KorvusKroax/project_rogue_C64/issues/64)) |
| szintgenerálás és a szint benépesítése, a csapdák elhelyezésével | KERNAL alatt |
| szövegek | ROM-ok alatt; ami nem fér oda, a fő régióba (a kiolvasás bármely címről működik, [10.2](#102-memória)) |
| indítókód, a beállításfájl beolvasásával (csak induláskor olvasódik, [10.7](#107-lemezkezelés)), a fejlesztői buildben és a tesztprogramokban a szövegek betöltésével | a programfájlban, a játékállapot-blokk címén ([10.2](#102-memória)) |
| címképernyő, sírkő, győzelmi képernyő, és ha kell, az új játék előkészítése | képernyőmodul, a játékállapot-blokk helyén ([10.10](#1010-képernyőmodul)) |

A szövegek a végére tömörítve kb. 8,1 KB-ot foglalnak. A `$D000–$DFFF` 4 KB-ja után a maradék a KERNAL alatt a szintgenerálással (a csapdák elhelyezésével kb. 4,8 KB) együtt kb. 8,9 KB lenne a 8 186 bájtos helyen, így kb. 0,7 KB szöveg a fő régióba kerül. A teljes `-Os` után a szintgenerálás kb. 0,7 KB-tal kisebb, és a szövegek éppen elférnek.

**A mérleg:** a 2 497 szabad bájthoz az 1. lépés kb. 1,3 KB-ot ad (kb. 3,8 KB), a teljes `-Os` további kb. 2,8 KB-ot (kb. 6,5 KB), az indítókód és az új játék előkészítése a modulban együtt kb. 1,2–1,4 KB-ot (kb. 7,7–7,9 KB). A kb. 8,5–11,5 KB-os igényhez így kb. 0,6–3,8 KB hiányozhat; ezt a kód átnézése és az egyszerűsítés fedezi. A becslést mérföldkövenként, a mért kódméret alapján újra kell nézni.

**Az M9 mérése** (2026-12-05): a csapdák, az éhség, a regeneráció és a vándorlók az eredetiben 3 434 karakter, a mi kódunkban 2 365 bájt, karakterenként 0,69 (az M8-ban 0,88, `outline` nélkül). A becslés rájuk 1,9–2,7 KB volt. A mérés módja:
- a kód a fő régióban és a KERNAL alatt együtt;
- az M9 elejéhez és végéhez képest;
- mindkét állapot `-Os -Oo`-val fordítva, a forrás másolatán.

A szövegek nyersen 1 324, tömörítve 805 bájttal nőttek. A szintgenerálás leglassabb szintje 70 / 146 / 173 / 142 képkocka. A kör átlaga 92 / 85 / 98 / 129%, a leghosszabb kör 4,4 képkocka. Mindkettő ugyanannyi, mint a teljes `-Os` után.

**A hátralévő igény az M9 után** (0,55–0,80 bájt karakterenként, mint az M8 után; az M9 aránya, 0,69 is ebbe esik):

| egység | eredeti, karakter | KB |
|---|---|---|
| a hátralévő parancsok | kb. 800 | 0,4–0,6 |
| játék vége, lemezréteg, mentés, betöltés | 1 849 | 1,0–1,5 |
| súgó, jel magyarázata, beállítások | 3 260 | 1,8–2,6 |
| C64-es többlet: lemezírás, a modul hívása | – | kb. 0,8 |
| táblák, a játékállapot bővülése | – | 0,5–1 |
| a hiányzó szövegek (nyersen kb. 1,4–1,7 KB) | – | 0,9–1,1 |
| **összesen** | **kb. 5 900** | **kb. 5,4–7,6** |

A hiányzó szövegek a spec szövegei közül azok, amelyek még nincsenek a `texts.c`-ben. Ebből kimaradnak:
- a győzelmi képernyő és a sírkő, mert a képernyőmodulba kerülnek;
- a már meglévő, de darabokból összerakott üzenetek.

Tömörítve a nyers méret kb. 65%-a.

**A mérleg az M9 után:**
- A játékban 3 260 bájt szabad: a fő régióban 1 832, a KERNAL alatt 1 428.
- A döntés 3. lépésének hátralévő pontjai ehhez kb. 1,2–1,4 KB-ot adnak, így kb. 4,5–4,7 KB lesz:
  - az indítókód a játékállapot-blokk címén, kb. 0,7–0,9 KB;
  - az új játék előkészítése a modulban, kb. 0,5 KB.
- A kb. 5,4–7,6 KB-os igényhez így kb. 0,7–3,1 KB hiányozhat (az M8 után 0,6–3,8 KB). Ezt a kód átnézése és az egyszerűsítés fedezi.

**A mentés és a betöltés mérése** (2026-12-06, [M10-04](https://github.com/KorvusKroax/project_rogue_C64/issues/43)):
- A lemezréteg és a mentés együtt kb. 1 384 bájt a fő régióban; utána a játék kb. 136 bájttal nem fért el. Ezért készült el a döntés 3. lépésének második pontja, az indítókód ([10.2](#102-memória), Indítókód): +768 bájt.
- A játékban a fő régióban 632, a ROM-ok alatt 1 300 bájt szabad (mind a KERNAL alatt); a fejlesztői buildben 704 / 744, illetve 125 / 124. A fejlesztői buildben a kilépés kódja a KERNAL alól a fő régióba került, mert az új szövegektől a tömörítés párjai átrendeződtek, és a `dev items` szövegei 3 bájttal nem fértek el a ROM-ok alatt.
- A betöltést a címképernyő `R` pontja az [M10-05](https://github.com/KorvusKroax/project_rogue_C64/issues/44)-ben kötötte be. Előtte a forrás másolatán, ideiglenes bekötéssel mérve +664 bájt a fő régióban (ebből maga a betöltés 312, a mentéssel közös fájlnév-kérdés 138, a visszafejtés 106) és +65 bájt szöveg a ROM-ok alatt, így a játék kb. 32 bájttal nem férne el. Erről az M10-05-ben döntünk; a terv következő pontja az új játék előkészítése a képernyőmodulban (kb. 0,5 KB). Ez az M10-05 elején elkészült (fent, a döntés 3. lépésénél): utána a fő régióban 1 328 bájt szabad. A bekötés után (a név bekérése, a játék vége utáni címképernyő és a seed után) a fő régióban 472 bájt szabad; a bekötés ára 648 bájt a fő régióban és 65 bájt a ROM-ok alatt. A sikertelen betöltés utáni várakozással (4.2.5) 456 bájt szabad.
- A program 157 blokk (39 811 bájt), a szövegfájl 48 blokk (12 160 bájt).

**A beállítások menüjének mérése** (2026-12-07, [M10-06](https://github.com/KorvusKroax/project_rogue_C64/issues/62)):
- A menü, a `flush` és a bekötésük a fő régióban 864 bájt lett volna, a ROM-ok alatt 143 bájt szöveg; a fő régióban 456 bájt volt szabad, így 408 hiányzott. Ezért a menü kódja (kb. 650 bájt) a KERNAL alá került; a fő régióban a mezőbevitel bővítése, a `flush` és a bekötés maradt.
- Utána a játékban a fő régióban 248, a ROM-ok alatt 406 bájt szabad (mind a KERNAL alatt); a fejlesztői buildben, amelyben a menü nincs benne, 520 / 560, illetve 127 / 126. A szövegfájl a KERNAL alatti kóddal 11 081 helyett 11 878 bájt, a betöltése a mért kb. 418 bájt/s-mal kb. 1,9 másodperccel hosszabb.
- A `fruit` opció (a beállításblokkban, a menü 9. soraként) után a játékban 224 / 385, a fejlesztői buildben 504 / 544, illetve 135 / 134 bájt szabad.
- A beállításfájl után (a beolvasás az indítókódban, az írás és a kérdése a fő régióban) a játékban a fő régióban 80, a KERNAL alatt 373 bájt szabad; az írás a kérdéssel 144 bájt. A program 179 bájttal hosszabb (39 994 bájt), a betöltése kb. 0,4 másodperccel.
- A súgó (kód kb. 613 bájt, a 44 sor szövege tömörítve kb. 680 bájt) a KERNAL alatt 923 bájttal nem fért el; a jel magyarázata becslés szerint további kb. 300–400 bájt. Ezért a beállítások menüje (a kódja, a táblái és a szövegei), a beállításfájl írása és a súgó a `title`-be került, a játékban nincs `o`, és a `?` és a `/` átmenetileg kimarad.
- Utána a játékban a fő régióban 248, a ROM-ok alatt 1 212 bájt szabad (1 211 a KERNAL alatt); a fejlesztői buildben 504 / 544, illetve 134 / 133. A szövegfájl a KERNAL alatti kóddal 11 878 helyett 11 073 bájt, a `title` 1 129 helyett 3 659 bájt. A kb. 418 bájt/s-mal az indulás kb. 4,1 másodperccel, a `title` betöltése minden játék végén kb. 6 másodperccel hosszabb.

**A súgó a játékban** (2026-12-10, [M11-04](https://github.com/KorvusKroax/project_rogue_C64/issues/48)):
- A súgó a `title`-ből a KERNAL alá került, így a játék `?` parancsa és a címképernyő is hívja. Először a saját, tömörítetlen szövegeivel együtt: a KERNAL alatt 1 513 bájt lett (a fenti becslés 1 296 volt), és a ROM-ok alatt kb. 304 bájt hiányzott; a `?` bekötése a fő régió utolsó 8 bájtját is elvitte.
- A szövegei a játék szövegei közé kerültek (tömörítve, kb. 230 bájt nyereség), a kódja egyszerűsödött (kb. 20 bájt): így kb. 66 bájt hiányzott a ROM-ok alatt.
- Ezért a szövegtömörítés párjai egymásba ágyazhatók lettek ([10.2](#102-memória), Tömörítés): 702 bájttal kevesebb, de a kibontó a fő régióban 20 bájttal nagyobb, és a fő régióban 16 bájt hiányzott. Ezért az észlelés-képernyő (`detection.c`) is a KERNAL alá került.
- Utána a játékban a fő régióban 136 bájt (előtte 8), a ROM-ok alatt 473 bájt szabad (előtte 1 209), mind a KERNAL alatt; a fejlesztői buildben 616 / 648 bájt (előtte 488 / 520), illetve 606 / 606 a ROM-ok alatt. A program 39 994 helyett 40 006, a szövegfájl 11 075 helyett 11 811, a `title` 3 722 helyett 2 263 bájt. A kb. 418 bájt/s-mal az indulás kb. 1,7 másodperccel rövidebb (a szövegfájl kb. 1,8 s-mal hosszabb, a `title` kb. 3,5 s-mal rövidebb), a `title` betöltése minden játék végén kb. 3,5 másodperccel rövidebb.

**A jel magyarázata a játékban** (2026-12-12, [M12-06](https://github.com/KorvusKroax/project_rogue_C64/issues/64)):
- Előtte a fő régióban 224, a KERNAL alatt 137 bájt volt szabad. A forrás másolatán, a súgóval együtt a KERNAL alá tett próba 339 bájt lett (kód kb. 201, szöveg 130, a parancs bekötése 8), és a KERNAL alatt 194 bájt hiányzott. Ezért a kód a fő régióba került (`identify.c`, és a kérdése, az `ask_symbol` az `input.c`-ben, ezt a súgó is hívja), a szövegek a ROM-ok alatt vannak. A meglévő szövegeket (`you`, `potion`, `scroll`, `food`, `armor`, `ring`, az amulett neve) hivatkozással használja, és a `text_identify_kinds` három szava is hivatkozás lett: ez 12 bájt a ROM-ok alatt.
- Az ára a fő régióban 144 bájt: kód 128 (ebből az `identify.c` 113), a jelek táblája 18. A ROM-ok alatt 116 bájt: a szövegek tömörítve 5 769 helyett 5 850 bájt, a mutatótáblájukkal együtt 118 bájttal több, a súgó kódja 2 bájttal kisebb. A nézőablak billentyűinek átugrása a kérdésekben ([4.2.0](04_jatekciklus_es_parancsok.md#420-billentyűzet)) nem változtatott a helyen.
- Utána a játékban a fő régióban 80, a KERNAL alatt 21 bájt szabad; a fejlesztői buildben, amelyben a jel magyarázata nincs benne, 472 / 496 bájt (előtte 464 / 496), a ROM-ok alatt 772 / 772 (előtte 769 / 769). A program mérete nem változott (40 006 bájt), a szövegfájl 12 147 helyett 12 263 bájt (48 helyett 49 blokk); a kb. 418 bájt/s-mal az indulás kb. 0,3 másodperccel hosszabb.

**A mentésfájl törlése a háttérben** (2026-12-12, [M12-07](https://github.com/KorvusKroax/project_rogue_C64/issues/65)):
- Előtte a fő régióban 80, a KERNAL alatt 21 bájt volt szabad. A háttérbeli törlés ([10.7](#107-lemezkezelés)) ára a fő régióban 104 bájt (a lemezréteg függő törlése, a betöltés befejezése az első parancs előtt, a leütésre váró, de azt ki nem olvasó várakozás), így 24 bájt hiányzott (kitágított régióval mérve).
- Ezért a tárgytábla ürítése (`clear_item_table`), amelyet csak az új játék előkészítése hív, a `title`-be került: a fő régióban 57 bájt.
- Utána a játékban a fő régióban 32, a KERNAL alatt 21 bájt szabad; a fejlesztői buildben, amelyben a betöltés nincs benne, változatlanul 472 / 496 bájt. A `title` 2 267 helyett 2 318 bájt, a `scores` 6 bájttal nagyobb; a kb. 418 bájt/s-mal az indulás és a `title` betöltése minden játék végén kb. 0,1 másodperccel hosszabb.

**Gyorstöltő az olvasásokhoz: felmérés** (2026-12-13, [M12-08](https://github.com/KorvusKroax/project_rogue_C64/issues/66)):
- Jelöltek (nyílt forrású, meglévő):
  - Krill loadere (v194, 2022, BSD-3, a „Loader by Krill” említését kéri): fájlnév szerint tölt a szabványos könyvtárból, SEQ-fájlt is; 1541, 1570/71, 1581, CMD FD; az IRQ és a képkirajzolás ciklusvesztései megengedettek; az NTSC, az uninstall és a KERNAL-os tartalék ág fordítási opció.
  - A Covert Bitops loader (Cadaver, MIT): csak kétjegyű hexa nevű PRG-fájlokat tölt, a mentésfájlhoz nem jó.
  - DreamLoad (WTFPL): csak blokkszintű olvasás, fájlnév nélkül.
  - Mindhárom a meghajtóban hagyja a kódját, és amíg ott van, a meghajtó nem fogad DOS-parancsot. Ezért minden DOS-művelet (mentés, törlés, a ranglista és a beállításfájl írása) előtt le kell szedni (a meghajtó újraindul), utána újra telepíteni; a telepítőnek ehhez a gépben kell lennie. JiffyDOS-ról egyik sem ír; SD2IEC-en és meghajtó-emuláció nélkül a KERNAL-os olvasás marad.
- Krill loadere a saját beállításainkkal (csak nyers töltés, címre töltés, uninstall, tömörítés nélkül; cc65 2.19-cel fordítva):
  - a telepítő a meghajtókóddal minden meghajtóval 6 995 bájt (NTSC-vel 6 996), csak 1541-gyel 3 224 bájt;
  - a rezidens rész 238–250 bájt (a címre töltés nélkül a legkisebb), a zero page 6 bájt;
  - a csak 1541-es változat 1571-en is működött; 1581-en kiszámíthatatlan, ott a játéknak magának kell felismernie a meghajtót, és a KERNAL-nál maradnia;
  - a gyári bináris rezidens része a `$0200–$0406`-on van, és felülírja a KERNAL vektorait (`$0300–$0333`), ezért mellette a KERNAL IRQ-ja nem futhat.
- Mérve (VICE, 1541, PAL, egy külön próbaprogrammal a játék lemezének másolatán, a CIA2 két összekötött időzítőjével; a gyorsan betöltött adat bájtra egyezett a KERNAL-lal olvasottal):

  | művelet | idő |
  |---|---|
  | KERNAL: a mentésfájl megnyitása, olvasása és lezárása, 2 816 / 1 431 bájt | 8,1 / 4,5 s |
  | gyorstöltő: telepítés (minden meghajtóval / csak 1541) | 1,4–1,6 / 1,2 s |
  | gyorstöltő: ugyanezek a fájlok (a könyvtár keresésével) | 1,9–2,2 / 1,6 s |
  | gyorstöltő: a `death`, a `title`, a `victory`, a `scores` | 0,8–1,2 s (KERNAL-lal 4,8–7,7 s) |
  | 5 500 bájt: gyorstöltővel / KERNAL LOAD-dal | 1,8 / 14,8 s |
  | leszedés (a meghajtó újraindul) | 1,2–1,6 s |
  | az első DOS-parancs (törlés) a leszedés után / máskor | 4,0 / 2,8 s |

- Értékelés:
  - A telepítő a `title`-ben, csak a betöltésre: a betöltés legfeljebb kb. 3 s-mal rövidül (a rövid mentésnél semennyivel), a `title` viszont a telepítővel minden KERNAL-os betöltéskor kb. 8 s-mal hosszabb.
  - Tartósan telepítve (a telepítő a `title`-ben, a rezidens rész tartósan a gépben): a modulok betöltése kb. 4×-esére gyorsul, de minden DOS-művelet előtt leszedés, utána újratelepítés kell. A ranglista írása minden játék végén ilyen, ezért a játék vége kb. 25 s helyett csak kb. 16–18 s. Ranglista nélkül a gyorstöltő játékról játékra megmarad, és a játék vége kb. 3 s. A mentés viszont kb. 11 s-mal, egy betöltött játék vége kb. 9 s-mal, az indulás kb. 10 s-mal hosszabb, mert ezek után a kb. 5,5 KB-os `title` KERNAL-lal töltődik.
  - A ranglista elhagyása magában (gyorstöltő nélkül): a játék vége kb. 11–13 s (a `death` és a `title`), és a fő régióban 32 helyett 232 bájt szabad (a forrás másolatán mérve).
- Döntés (2026-12-13): előbb a ranglista elhagyása, gyorstöltő nélkül; a gyorstöltőről ennek mért eredménye után.
- Döntés a mért eredmény után (2026-12-13, lent, „A ranglista elhagyása”: a játék vége halálnál 12,2 s, kilépésnél és győzelemnél 7,8 s, szabad 232 / 21 bájt): a gyorstöltő nem kerül be. A tartós telepítés kb. 450–550 bájtja nem fér el, és a mentést kb. 11 s-mal, egy betöltött játék végét kb. 9 s-mal, az indulást kb. 10 s-mal lassítaná. A csak a betöltéshez telepített változat legfeljebb kb. 3 s-ot nyerne, de a `title` minden KERNAL-os betöltését kb. 8 s-mal hosszabbítaná. Az olvasás a KERNAL-on át marad ([10.7](#107-lemezkezelés)).

**A ranglista elhagyása** (2026-12-13, [M12-09](https://github.com/KorvusKroax/project_rogue_C64/issues/67)):
- Kikerült a `scores` modul, a `rogue.scr` és a játék eredményének átadása a modulnak; a játék vége után csak a `title` töltődik be ([10.10](#1010-képernyőmodul)).
- Utána a játékban a fő régióban 232 (előtte 32), a KERNAL alatt változatlanul 21 bájt szabad; a fejlesztői buildben, amelyben a ranglista nem volt benne, változatlanul 472 / 496 bájt. A program 40 006 helyett 40 002 bájt, a `title` (az `S` pontja nélkül) 2 318 helyett 2 277 bájt.
- A játék vége 1541-gyel ([10.7](#107-lemezkezelés)): halálnál 12,2 s, kilépésnél és győzelemnél 7,8 s (előtte kb. 25 s).

**A képernyők és feliratok** (2026-12-16, [a képernyők és feliratok finomítása](https://github.com/KorvusKroax/project_rogue_C64/issues/69)):
- Előtte a játékban a fő régióban 240, a KERNAL alatt 21 bájt volt szabad. Ezért az új szövegek a fő régióba kerültek ([1.4.4](01_adatmodell_es_flagek.md#144-szövegek)).
- A változások a fő régióban, sorrendben: a szintváltás felirata −88, az üdvözlés −48, a státuszsor rögzített oszlopai −40, a halál üzenete `--More--`-val −48, a győzelemé −48 bájt. A sírkő és a címképernyő a képernyőmodulban van, a fő régiót nem érinti; a címképernyő `?` pontja (rögtön a teljes súgó) után a súgó kódja a KERNAL alatt 24 bájttal kisebb lett. Az állapotjelzések +32 bájtot adtak, mert a színek beállítása az indítókódba került.
- Utána a játékban a fő régióban 0, a KERNAL alatt 44 bájt szabad; a dinamikus veremből változatlanul 72 bájt használható. A fejlesztői buildben 224 / 248 bájt (előtte 504 / 544), a ROM-ok alatt 772 / 772; a robotprogramban, amelyből az üdvözlés és a státuszsor kimaradt ([10.9](#109-fejlesztői-build-és-determinizmus)), 296.
- A `title` 2 277 helyett 2 300 bájt (10 blokk a 9 helyett), az induláskori betöltése 6,6 s (előtte 6,4–6,6 s); a `death` 1 142, a `victory` 2 068 bájt, a blokkszámuk nem változott. A `rogue` 36 075 helyett 36 177 bájt, változatlanul 143 blokk.

## 10.9 Fejlesztői build és determinizmus
- A játéklogika (0–9. fejezet) csak a platformrétegen át éri el a hardvert, így a hardverközeli kód egy helyen van.
- **Fejlesztői build:** külön fordítási beállítással készül. Benne van a játék, a fejlesztői parancsok játék közben, és azok a belső ellenőrzések (hamis feltételnél hibaüzenet a forrásbeli hellyel, majd leállás), amelyekre itt is van hely. A fejlesztői kód ritkán fut, ezért méretre fordul; a fejlesztői build egészében is méretre fordul, az ismétlődő kódrészek alprogramba kiemelésével (`-Os -Oo`), különben nem férne el ([10.8](#108-erőforrás-keretek)). Induláskor kiírja a seedet, amely itt kézzel is megadható; a RETURN indítja a játékot. Címképernyő nincs, így névbekérés és „Hello…” sincs (a név az alapérték), a betöltés pedig nincs benne; az üdvözlés („Welcome to the Dungeons of Doom!”, [4.3](04_jatekciklus_es_parancsok.md#43-szintváltás-és-játék-vége)) megvan. A játék vége után (halál, győzelem, kilépés) a 24. sorban „--Press space to continue--”, és szóközre új játék indul, a seed a hardveres időzítőkből ([10.6](#106-időzítés)). A kiadott változatban egyik sincs benne. 2026-12-04 óta a fejlesztői build kétféle, mert egyben nem fér el (lent, a fejlesztői parancsoknál): a szörnyes a szörnyek és a térkép parancsaival, a tárgyas a tárgyak parancsával és kimutatásaival; a játék, a seed, a közös parancsok és az ellenőrzések mindkettőben ugyanazok. A nem játékmechanikai egységek (a mentés és a betöltés, a beállítások, a súgó és a jel magyarázata, a képernyőmodul hívása) viszont a fejlesztői buildbe nem kerülnek bele, mert nem férnének el ([10.8](#108-erőforrás-keretek), az elhelyezési terv); ezeket a kiadási build és a tesztprogramok próbálják ki.
- **Tesztprogramok:** az öntesztek és a tesztképernyők nem a fejlesztői buildben vannak, hanem külön programokban, a fejlesztői build beállításával fordítva (a robotprogram kivétel, lent). A belső ellenőrzések közül azok, amelyekre a fejlesztői buildben nincs hely (most a térképírásé), csak itt vannak. Mindegyikbe csak az kerül, amit a tesztjei hívnak, így a játék és a tesztek nem osztoznak a memórián.
  - A nem interaktív programok a tesztjeiket egymás után lefuttatják, az eredményt a képernyőre írják, és a végén az emulátornak is jelzik (VICE: a hibakereső cartridge kilépési kódja), így egy szkript lefordíthatja, lefuttathatja és kiértékelheti mindet. A hosszú tesztek gyorsított (warp) módban futnak, és ESC-re leállnak; az eredmény ilyenkor az addigi próbákból jön. Ilyen a szint-önteszt: 1000 véletlen szint rögzített magokkal, az 1., 10., 26. és 40. mélységen, majd 100 szinten körök a játékos lépésével és üldöző szörnyekkel, közben egy kör ideje (a képernyőre másolás nélkül); normál sebességen percekig tart.
  - **Robotprogram** (`robot`): nem interaktív, de teszttábla helyett a játékot egy robot játssza, és minden kör után ellenőrzi a játékállapot invariánsait. Saját fordítási beállítással készül, mert a tesztprogramokéval nem férne el: csak a játék és a robot van benne, a fejlesztői parancsok, a mentés és a betöltés, a beállítások, a súgó és a térképírás ellenőrzése nélkül. 2026-12-16 óta az új játék üdvözlése és a státuszsor sincs benne ([3.3](03_latoter_es_megjelenites.md#33-státuszsor), [4.3](04_jatekciklus_es_parancsok.md#43-szintváltás-és-játék-vége)), mert nem fértek el, és a robot nem olvassa a képernyőt; a státuszsor rajzolását a `core` tesztprogram ellenőrzi. A leütéseket a robot adja: a billentyűre váró játékkód tőle kéri őket, így a valódi parancsút fut, a kérdésekkel, a listákkal és a `--More--`-ral együtt. A robot a saját véletlenszámaival dönt, a játék seedjéből indítva; a játék RN-jét nem hívja, így egy seeddel a játék és a robot leütései is ugyanazok.
    - *Parancsok, sorrendben:* a lépcsőn lemegy (lebegve nem, mert ott a `>` nem visz időt); éhesen eszik; páncél, illetve fegyver nélkül felvesz, illetve megfog egyet a csomagból; a szomszédos szörnyet megtámadja, néha `f`-fel; sebesülten (a HP a maximum fele alatt) pihen és keres (`s`); folyosón többnyire fut, a `follow_passages` bekapcsolva; néha véletlen tárgyparancs (`q`, `r`, `z`, `t`, `w`, `W`, `T`, `P`, `R`, `d`, `c`), számprefixes keresés vagy lépés, illetve futás; különben lép a lépcső felé, ha már látta, egyébként egy véletlen kijárat felé, néha véletlen irányba. A tárgyparancsok kérdéseire előre eltett választ ad: többnyire a csomag egy betűjét, néha egy nem létezőt, néha ESC-et; a dobás és a pálca irányát, a gyűrű kezét, az elnevezés nevét. Más kérdésre és várakozásra többnyire szóköz, néha ESC, RETURN vagy betű. A `Q`, az `S` és a súgó nincs a parancsai között; a `Q`-t csak a játék befejezéséhez üti.
    - *Játékok:* 50, a seedek 1-től sorban. A kezdő mélység a játék sorszáma szerint körbe 1, 1, 10, 26, 40; a mélyebben induló játékos a 8., 13., illetve 16. tapasztalati szint küszöbéről indul, a HP-t a szintlépés dobja hozzá. Egy játék a halálig vagy 2 000 körig tart; utána a robot kilép (`Q`), mert az nem tölt be képernyőmodult.
    - *Invariánsok minden kör után:* a játékos HP-ja legfeljebb a maxhp, az ereje 3..31, a csomagja legfeljebb 23 helyet foglal, járható mezőn áll, és a szobája a mezőjéé; a szörnyeké is: járható mezőn, nem a játékoséval közösen, a szobájuk a mezőjüké, a HP-juk legfeljebb a maxhp, a céljuk a játékos vagy egy padlón fekvő tárgy; a `TILE_MONSTER` bit pontosan a szörnyek mezőin van, egy mezőn legfeljebb egy szörny áll; minden foglalt tárgy pontosan egy listában van (padló, csomag, egy szörny csomagja), a `game.item_count` a foglalt helyek száma, a padló tárgyainak mezőjén a jelük áll, szörny csomagjában nincs a szoba aranya; a kézben tartott tárgy, a páncél és a gyűrűk üresek vagy a csomagban vannak; a névkészlet minden foglalt helyére pontosan egy hivatkozás jut (típusismeret vagy tárgycímke), szabad helyre egy sem.
    - *Eredmény:* sérült invariánsnál a neve, a seed, a mélység és a kör, és a program hibával véget ér; a seedből a kezdő mélység is adódik, így a hiba megismételhető. ESC-re a folyó játék a kilépéssel véget ér, és nem jön több. A végén a lejátszott játékok száma (ESC után „STOP”), az összes kör és a legnagyobb mélység. 2026-12-10-én: 43 225 kör, legnagyobb mélység 40, 10–11 milliárd ciklus (warp módban kb. 12 perc); a futtató szkript ciklushatára 12 milliárd.
  - **Mentésíró program** (`saves`): nem interaktív; a szélsőséges állapotok mentéseit írja a kiadási build kézi ellenőrzéséhez. Az állapotokat a játék saját függvényei állítják elő (szintgenerálás, tárgy- és szörnylétrehozás, bájitalivás), mindegyiken lefutnak a robotprogram invariánsai, és a játék mentése írja ki őket a program lemezére. A seedek rögzítettek, így minden futás ugyanazokat a mentéseket írja.
    - `level254`: a 254. szint, a játékos a lépcsőn, a legnagyobb tapasztalati szinten, a legszélesebb státuszsorral (999 999 arany, 999(999) HP, Hungry);
    - `fullpack`: tele csomag véletlen tárgyakkal, a játékos mellett egy tárgy a padlón;
    - `fulltables`: betelt tárgytábla (a tárgyak a padlón) és szörnytábla (alvó szörnyek a mélységhez illő típussal), a 10. mélységen, a játékos a 8. tapasztalati szinten;
    - `cursed`: minden kézben átkozott tárgy: a kezdő buzogány és gyűrűs ing, és a két kézen egy-egy −1-es gyűrű (protection, add strength);
    - `effects`: egyszerre vak, hallucináló, zavarodott és lebegő játékos, a bájitalok megivásával; a zavarodottság és a lebegés 300 körig tart, hogy az ellenőrzés alatt ne járjon le;
    - `amulet`: az 1. szint, a játékos amulettel a lépcsőn, a legmélyebb elért szint a 26., a csomagban a kezdőfelszerelés mellett 7 véletlen tárgy, a játékos a 13. tapasztalati szinten.

    A mentésben a beállításblokk és a játékállapot-blokk ugyanakkora, mint a játékban, ezért a kiadási build betölti: a címképernyő `R` pontjával, a program lemezével a 9-es egységen és a beállításokban `device` = 9; a `file` kérdésére `n`, utána a mentés neve. A betöltés törli a mentést, így mindegyik egyszer tölthető be; a program újrafuttatása újra megírja őket.
  - A tesztképernyők egy interaktív programban vannak, menüből: karakterkészlet, billentyűzet, üzenetsáv és nézőablak, státuszsor; mindegyikből az ESC lép vissza a menübe.
- **Fejlesztői parancsok** játék közben az F-billentyűkön (F1–F8, a párosak SHIFT-tel), így egyik játékparancsot sem takarják el. Egyik sem visz el időt. Az F1, az F3 és az F8 mindkét fejlesztői buildben megvan; az F2, az F4, az F5 és az F6 csak a szörnyesben, az F7 és a névkészlet foglaltsága csak a tárgyasban; a másik buildben a billentyűjük nem csinál semmit. A tesztprogramokban mindegyik benne van, a robotprogramban egyik sem. A szörnyes buildben (és a tesztprogramokban) nincs `Q` (kilépés), mert nem fér el; a tesztek a kérdést közvetlenül hívják. A robotprogramban van.
  - **F1:** új szint: a mélységet a sávban kéri be („depth (1-254): ”); számra arra a mélységre ugrik, üres mezőn RETURN-re új szint jön ugyanazon a mélységen, ESC-re vagy hibás számra elmarad.
  - **F2:** szörny létrehozása betű alapján (A..Z, kis- vagy nagybetűvel; a betűt a sávban kéri be, ESC-re vagy nem betűre elmarad) a játékos melletti szabad mezőre: a mező járható, a játékosról látható, és nem áll rajta szörny. Utána az üzenetsor a szörnytábla foglaltságát mutatja (pl. „monsters: 17/40”); ha nincs szabad mező, vagy betelt a tábla, a szörny nem jön létre, és az üzenet ezzel kezdődik.
  - **F3:** az `inven` opció váltása körbe: clear → overwrite → slow → clear ([4.2.5](04_jatekciklus_es_parancsok.md#425-rendszer)), mert a fejlesztői buildben nincs beállítások menü; az új módot az üzenetsor mutatja (pl. „inventory style: overwrite”).
  - **F4:** a szint összes szörnye felébred és üldöz (`runto`, [6.4](06_szornyek.md#64-ébresztés)); utána az üzenetsor a szörnyek számát mutatja.
  - **F5:** a teljes térkép be- és kikapcsolása. Bekapcsolva a képernyőn a MAP látszik a játékossal és a szörnyekkel: a titkos folyosó-mező inverz `#`, a titkos ajtó inverz `+`, a szörny a betűje, az ébren lévő (ISRUN) inverzen. A térkép minden akció előtt teljesen újrarajzolódik, mert a szörnyek a látott térkép változása nélkül is lépnek és ébrednek. A nézőablak közben is a játékost követi, és új szinten is bekapcsolva marad. A SCREEN réteg közben is frissül, így kikapcsoláskor a normál nézet pontosan visszaáll. Bekapcsolt állapotban más a keret színe.
  - **F6:** a szint összes szörnyének lassítása ki és be: ha van nem lassított szörny, mindegyik lassított (ISSLOW) lesz, különben egyik sem; az új állapotot az üzenetsor mutatja.
  - **F7:** tárgy létrehozása jel alapján (`!` `?` `:` `)` `]` `=` `/` `*` `,`; a jelet a sávban kéri be), altípusos típusnál utána az altípus számát is (a [8.2](08_targyak.md#82-bájitalok-q)–[8.7](08_targyak.md#87-pálcákbotok-z) táblák `#` oszlopa, ételnél 0 = ration, 1 = gyümölcs; a kérdés a tartományt is mutatja, pl. „which (0-13)”); ESC-re, ismeretlen jelre vagy hibás számra elmarad. A tárgy a véletlen generálással azonos kezdőértékeket kap: darabszám, kötegazonosító, bónusz és átok, töltés, gyűrűmód ([8.1](08_targyak.md#81-generálás)–[8.7](08_targyak.md#87-pálcákbotok-z)); az arany mennyisége a mélység szerinti véletlen érték ([2.7](02_szintgeneralas.md#27-arany-és-kezdő-szörnyek-szobánként-nem-fantom-szoba)). A tárgy a játékos melletti szabad mezőre kerül: üres padló- vagy folyosó-mező, a játékosról látható, és nem áll rajta szörny. Utána az üzenetsor a tárgy nevét ([8.8](08_targyak.md#88-azonosítás-és-nevek)), a tárgytábla foglaltságát és a program indulása óta mért csúcsértékét mutatja (pl. „created a blue potion; items: 37/96, peak 52”); ha nincs szabad mező, vagy betelt a tábla, a tárgy nem jön létre, és az üzenet a hibával kezdődik.
  - **F8:** a futás két opciójának váltása körbe ([4.2.5](04_jatekciklus_es_parancsok.md#425-rendszer)), mert a fejlesztői buildben nincs beállítások menü: egyik sem → `follow_passages` → `jump_to_run_end` → mindkettő → egyik sem. Az új állapotot az üzenetsor mutatja (pl. „follow passages: on, jump to run end: off”).
- **A névkészlet foglaltsága:** a `c` és a `q` parancs után, ha a kérdésére tárgyat kapott ([4.2.6](04_jatekciklus_es_parancsok.md#426-tárgyválasztás-listák-és-tárgyparancsok)), az üzenetsor a névkészlet foglaltságát is mutatja (pl. „names: 5/32”, [1.4.1](01_adatmodell_es_flagek.md#141-táblák-és-listák)).
- **Determinizmus:** ugyanazzal a programváltozattal és ugyanazzal a seeddel ugyanaz a szint és ugyanaz a dobássorozat jön létre, és mentés, majd betöltés után a játék ugyanúgy folytatódik. Az RN-t csak a játéklogika hívhatja; a megjelenítés, a görgetés, az animáció és az időzítés soha.
- A cél az eredeti játékszabályok követése, nem az eredeti program dobássorozatának bájtra pontos utánzása: kódváltozás után ugyanaz a seed más játékot adhat.

## 10.10 Képernyőmodul
A címképernyő, a sírkő és a győzelmi képernyő három külön fájlban van, mert ezekre csak a játékon kívül van szükség. A modul a három fájl közös neve.

| fájl | tartalma | méret (becslés) | betöltés |
|---|---|---|---|
| `title` | címképernyő és menü, a név bekérése, az új játék előkészítése, a beállítások menüje, a beállításfájl írása | 2 300 bájt (mérve, 2026-12-16) | induláskor 6,6 s (mérve, 2026-12-16), a játék vége után 6,5–7,4 s (mérve, 2026-12-15, 2 277 bájttal; a súgóval 10,4 s volt) |
| `death` | a sírkő, vagy a sírkő nélküli „Killed by…” sor | 1 142 bájt (mérve, 2026-12-16) | 4,8 s (mérve, 2026-12-15) |
| `victory` | a győzelmi képernyő, az eladás és az eladási lista | 2 068 bájt (mérve, 2026-12-16) | 7,1 s (mérve, 2026-12-15) |

A betöltési idők 1541-gyel, a kiadási lemezképről ([10.7](#107-lemezkezelés)), ahol a fájlok a 19–20. sávon vannak; az Oscar64 lemezképén, a 9–10. sávon a `title` 6,4–7,8, a `death` 4,8–5,3, a `victory` 6,9–7,4 s volt (2026-12-10 és 2026-12-13).

A méretek becslése még abból indult ki, hogy minden fájlba saját képernyő-, billentyű- és lemezrutinok kerülnek; a fájlok a játék rutinjait hívják (lent), így kisebbek lesznek.

Ranglista nincs (2026-12-13, [M12-09](https://github.com/KorvusKroax/project_rogue_C64/issues/67)): a `scores` fájl, amely a `rogue.scr`-t beolvasta, frissítette, visszaírta és kiírta (2 243 bájt), megszűnt, mert 1541-gyel a játék vége utáni lemezes várakozásnak kb. a fele volt: a betöltése 6,8–7,3 s, a fájl olvasása és írása 4,8–7,0 s ([10.7](#107-lemezkezelés)).

A játék a fájlokat a játékállapot-blokk helyére tölti be ([10.2](#102-memória)), egyszerre egyet. Ekkor a blokk tartalmára már nincs szükség: új játéknál újra kitöltődik, betöltésnél a mentésből jön. Kivétel a `victory` és a `title`: ezek csak a térképrétegek helyére töltődnek, mert az eladáshoz a csomag és a tárgyak ismerete még kell, a `title` pedig az új játékhoz a térképrétegek előtti részt tölti ki (lent).

- **Fordítás:** a fájlok a játékkal egy menetben fordulnak, overlayként, mint a `texts` ([10.2](#102-memória)). Mindegyiknek saját régiója van a játékállapot-blokkban, a 2-es banktól kezdve: a `death`-é a blokk elején, a `victory`-é és a `title`-é a térképrétegek elején (a `map_characters`-től a blokk végéig, kb. 5,3 KB). A fordító a régiót külön fájlba írja, a régió nevével, ezért a fájlok neve `rogue.` előtag nélküli; a kiadási lemezképre a `build.bat` a `c1541`-gyel írja őket, változatlanul ([10.1](#101-célgép)). A fájl a betöltési címmel kezdődik. Ha egy fájl nem fér el a régiójában, a fordítás hibával leáll.
  - A modul függvényei a játék részei: a játék közvetlenül hívja őket, és ők is hívják a játék függvényeit (képernyő, billentyűzet, lemez, szövegek), és látják a változóit. Ezért nem kell saját képernyő- és lemezrutin, közös fejlécfájl rögzített címekkel, és a zero page mentése sem.
  - A játékállapot-blokkot a modul nem használhatja, mert a betöltés felülírja. Amire a modulnak szüksége van belőle, azt a játék a betöltés előtt a blokkon kívülre másolja (lent, átadott adatok). A betöltés után a játék sem olvashat semmit a blokkból, ami belőle rajzol (térkép, státuszsor, az üzenetsáv törlése), amíg egy új játék vagy egy mentés betöltése újra ki nem tölti. Ezért a játék vége után, a `title` betöltése után az üzenetsáv rajzolás nélkül alaphelyzetbe áll: üres és egysoros, így a törlése és a következő üzenet nem rajzolja vissza a térkép sorát a két soros sáv alól.
  - Kivétel a `victory` és a `title`: a blokk térképrétegek előtti részét (a csomag, a tárgytábla, a tárgyak ismerete, a névkészlet, az arany) olvashatják és írhatják, mert a betöltésük azt nem írja felül; a `title` az új játékhoz nullázza és kitölti. Ezért a térképrétegeknek a blokk végén kell maradniuk.
  - A modul a `$C400–$C7FF` puffereit használhatja, mert a játék ezekbe olvasás előtt mindig ír, az előző üzenetet (CTRL-P) pedig új játéknál és betöltés után üríti ([10.2](#102-memória)).
- **A játék vége:**
  - **Halál:** a halál üzenete („You die...”) és a `--More--` után ([4.3](04_jatekciklus_es_parancsok.md#43-szintváltás-és-játék-vége)) a játék törli a képernyőt, és betölti a `death`-et; közben a 24. sorban „loading...” ([10.7](#107-lemezkezelés), Állapotjelzések). A fájl kirajzolja a sírkövet (`tombstone` opció nélkül a „Killed by…” sort, [4.3](04_jatekciklus_es_parancsok.md#43-szintváltás-és-játék-vége)), és visszatér.
  - **Győzelem:** a győzelem üzenete („You climb out into the daylight...”) és a `--More--` után a játék törli a képernyőt, és betölti a `victory`-t, közben „loading...”. A fájl kirajzolja a győzelmi képernyőt, szóközre eladja a csomag tárgyait, és kiírja az eladási listát ([4.3](04_jatekciklus_es_parancsok.md#43-szintváltás-és-játék-vége)).
  - **Utána a `title`:** a játék akkor tölti be, amikor a sírkő vagy az eladási lista már a képernyőn van. A betöltés alatt a játékos azt olvassa, a 24. sorban „loading...”.
  - **A várakozás:** a `title` eldobja a betöltés alatt leütött billentyűket, a 24. sorba, a „loading...” helyére kiírja a „--Press space to continue--”-t, és szóközre jön a címképernyő. Az eladási lista utolsó oldala ezért nem vár külön, és a 24. sorát üresen hagyja ([4.3](04_jatekciklus_es_parancsok.md#43-szintváltás-és-játék-vége)).
  - **Kilépés:** nincs sírkő; a játék törli a képernyőt, kiírja a kilépés sorát ([4.3](04_jatekciklus_es_parancsok.md#43-szintváltás-és-játék-vége)), és rögtön a `title`-t tölti be, közben a sor látszik; a várakozás ugyanígy jön.
  - **Sikeres mentés:** a játék törli a képernyőt, és betölti a `title`-t (közben „loading...”); a várakozás elmarad, a címképernyő következik.
- **A `title` máskor is betöltődik:**
  - induláskor;
  - ha a címképernyő `R` pontja után nincs betöltött játék (ESC vagy hiba), mert a mentés olvasása a fájlt felülírhatta; előtte a képernyő törlődik, közben a 24. sorban „loading...”.

  A címképernyő `O` pontja után a fájl még a memóriában van, nem töltődik újra.
- **A címképernyő:** a cím („ROGUE”) a 3., az alcím („Exploring the Dungeons of Doom”) az 5. sorban, mindkettő középre igazítva; a menü a 11. sortól, soronként egy pont, egy közös oszlopban, amely a leghosszabb pontot igazítja középre; a verziószám („v1.0”) a 24. sor bal szélén ([0.1](00_attekintes.md#01-indítás)). A menüpont betűje kis- és nagybetűvel is jó, más billentyű nem csinál semmit. A menü sorai: `N - New game`, `R - Restore saved game`, `O - Options`, `? - Help`. A menüben `N`-re a név bekérése; a seedet utána a játék állítja elő ([10.6](#106-időzítés)). A `?` kérdés nélkül rögtön a teljes súgót mutatja ([4.2.6](04_jatekciklus_es_parancsok.md#426-tárgyválasztás-listák-és-tárgyparancsok)).
- **Rajzolás:** a fájlok a képernyőket a saját szövegeikből rajzolják ki, nem kész képernyőképként, így kicsik maradnak és gyorsan töltődnek. A saját szövegeik a fájlban vannak, nem a játék szövegei között. Később grafika is kerülhet beléjük, például a címképernyőre.
- **Halálokok:** a halálokok és a szörnyek neve a játék szövegei között van ([10.2](#102-memória)), a `death` onnan olvassa őket a sírkőhöz.
- **Visszatérés a játékba:** a `death` és a `victory` csak visszatér. A `title` visszaadja a választást (`N`, `R` vagy `O`); új játéknál a nevet a beállításblokkba írja. A súgót (`?`) maga hívja, utána újra a címképernyő jön.
  - A betöltést és az új játék indítását (a seedtől és a „Hello…” üzenettől) a játék végzi.
  - A beállítások menüje és a beállításfájl írása a `title`-ben van, mert csak a címképernyőről hívhatók; a menüt és a fájl írását a játék az `O` választás után hívja, amíg a fájl a memóriában van. A tesztprogramokban a menü a KERNAL alatt, a fájl írása a fő régióban van, mert ott nincs címképernyő. A súgó a KERNAL alatt van ([10.2](#102-memória)), mert a játék is hívja; a `title` onnan a teljes súgót hívja, és utána várakozás nélkül újra a címképernyőt rajzolja ([4.2.6](04_jatekciklus_es_parancsok.md#426-tárgyválasztás-listák-és-tárgyparancsok)).
  - Az új játék előkészítése (a blokk térképrétegek előtti részének nullázása, a tárgytábla ürítése, a játékos, az álnevek, a szintszámlálók, a kezdőfelszerelés) a `title`-ben van, mert a fő régióban nem fér el ([10.8](#108-erőforrás-keretek), az elhelyezési terv). Ezért a fájl a játékállapot-blokk térképrétegeire töltődik, mert azokat csak az első szintgenerálás írja felül. A fejlesztői buildben és a tesztprogramokban az előkészítés a fő régióban van, mert ott nincs címképernyő ([10.9](#109-fejlesztői-build-és-determinizmus)), a tesztek pedig a modul betöltése nélkül hívják.
- **Átadott adatok:** a játékállapot-blokkon kívül, mert a betöltés a blokkot felülírja: a hívás paraméterei, vagy a fő régió közönséges változói.
  - A játéktól a modulnak: a `death` a halálok kódját (szörnybetű, vagy kód az arrow, bolt, dart, hypothermia és starvation okokra) és a levonás utáni aranyat a hívás paramétereként kapja, a nevet és a `tombstone` opciót a beállításblokkból olvassa. A `victory` a csomagot és az aranyat a játékállapot-blokkból olvassa (fent, a kivétel).
  - A `title`-tól a játéknak: a választás, új játéknál a név a beállításblokkban.
- **Beállításblokk:** a beállítások ([4.2.5](04_jatekciklus_es_parancsok.md#425-rendszer)) és a név a játékállapot-blokkon kívül vannak, mert a modul is használja őket: a nevet, a `tombstone` és a `device` opciót. A mentés az állapotblokk előtt ezt is kiírja ([10.7](#107-lemezkezelés)).
- **Betöltés:** a játék lemezéről, arról az egységről, amelyről a játék betöltődött, közvetlenül a helyére (a blokk a fő régióban van, a KERNAL elérheti). Sikeres, ha a fájl a blokkon belüli címmel (a régiója elejével) kezdődik, belefér, és hiba nélkül véget ér. Közben a 24. sorban „loading...”, amely utána is ott marad, és a következő képernyő váltja fel; ha nem sikerül, ugyanott „insert the game disk and press space”, és szóközre újra ([10.7](#107-lemezkezelés)).
- **A `title` külön fájl marad, induláskor sem a programfájlba ágyazva** (döntés: 2026-12-06, [M10-05](https://github.com/KorvusKroax/project_rogue_C64/issues/44)). A betöltés ideje kb. 1 s a fájl megnyitása, plusz a bájtok száma kb. 390–420 bájt/s-mal (mérve: a szövegfájlon 418 bájt/s; 2026-12-07-én a képernyőmodulokon 4,0–10,4 s, a lemez későbbi fájljai fél másodperccel lassabban). A programfájl egyben töltődik, ezért a beágyazott `title`-ig a köztes üres részt is tartalmaznia kellene: az indítókód vége ($A386) és a `title` vége ($AFAF) között 3 113 bájt, kb. +7,4 s induláskor, a külön fájl 2,6 s-ával szemben. A játék vége után a `title`-t így is be kell tölteni, mert addigra a térkép felülírja.
