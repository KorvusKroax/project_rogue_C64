# Függelék – üzenetkatalógus

A játék összes üzenete, a megjelenés helyzetével. Szabályok ([3.4](03_latoter_es_megjelenites.md#34-üzenetsor)):
- Az üzenetek a kétsoros, 40 oszlopos üzenetsávba kerülnek, szótördeléssel; a szövegek maguk nem rövidülnek.
- Az üzenetsávba írt szöveg első betűje **nagybetűre** változik (kivéve a listasorokat: a csomaglista sorát, pl. „a) …”, és a `D` sorát; valamint a súgósort). Az alábbi táblákban a forrásbeli kisbetűs alak szerepel.
- A szövegek a záró pont nélkül szerepelnek: az üzenet lezárásakor kerül a végükre, ha nem írásjelre végződnek ([3.4](03_latoter_es_megjelenites.md#34-üzenetsor)). A mondatok közötti egy szóköz (pl. „you can't. It appears…”) a szöveg része.
- `<…>` = behelyettesített érték; `<szín>` hallucináció alatt véletlen bájitalszín ([8.8](08_targyak.md#88-azonosítás-és-nevek)), egyébként a megadott szín (`pick_color`).
- **hallucinálva** oszlop: ha üres, nincs külön változat.

> **C64-javítás (J17):** az alábbi elírások javítva szerepelnek a táblákban:
>
> | eredeti | javított |
> |---|---|
> | the missle vanishes with a puff of smoke / missle vanishes | the missile vanishes with a puff of smoke / missile vanishes |
> | the munchies are interfering with your motor capabilites | … motor capabilities |
> | what a tripy feeling! | what a trippy feeling! |
> | you feel in touch with the Universal Onenes | … the Universal Oneness |
> | hey, this tastes great. It make you feel warm all over | … It makes you feel warm all over |
> | you pack turns <szín>! | your pack turns <szín>! |
> | that's Inedible! | that's inedible! |
> | you are frozen by the the ice monster | you are frozen by the ice monster |

## Parancsciklus, általános
| helyzet | normál | hallucinálva |
|---|---|---|
| alvás/ájulás/fagyás vége | you can move again | |
| ismeretlen billentyű | illegal command '<bill>'; CTRL-kódnál `^` + nagybetű, mint a súgóban (pl. `'^A'`), a törlésnél `'^?'` | |
| `a` első parancsként | you haven't typed a command yet | |
| irány bekérése | which direction? | |
| `f` olyan irányba, ahol nincs látott szörny | I see no monster there | |
| foglalt tárgy újrahasználata | That's already in use | |
| átkozott tárgy levétele | you can't. It appears to be cursed | |
| `)` | you are wielding (<b>) <név> / you are wielding nothing | |
| `]` | you are wearing (<b>) <név> / you are wearing nothing | |
| `=` (kezenként külön üzenet) | you are wearing (<b>) <név> on left hand / you are wearing nothing on right hand | |

## Mozgás, lépcső
| helyzet | normál | hallucinálva |
|---|---|---|
| medvecsapdában lépne | you are still stuck in the bear trap | |
| flytrap fogja | you are being held | |
| `m` tárgyra; tele csomagnál a „there's no room in your pack” után | you moved onto <név> | |
| `,` üres mezőn | there is nothing here to pick up | |
| lebegve `>` `<`, és `,` tárgyon (üres mezőn lebegve is „there is nothing here to pick up”) | You can't. You're floating off the ground! | |
| `>` nem lépcsőn, vagy a 254. szinten | I see no way down | |
| `<` nem lépcsőn | I see no way up | |
| `<` amulett nélkül | your way is magically blocked | |
| `<` sikeres | you feel a wrenching sensation in your gut | |
| szintváltás közben (`>`, csapóajtó / `<`) | descending... / ascending... (felirat a 24. sorban, nem üzenet, [4.3](04_jatekciklus_es_parancsok.md#43-szintváltás-és-játék-vége)) | |
| szintlépés | welcome to level <n> | |

## Tárgyak kezelése
| helyzet | normál | hallucinálva |
|---|---|---|
| tárgy bekérése | which object do you want to <cél>? (* for list): | |
| üres csomag | you aren't carrying anything | |
| `a` ismétlés, elfogyott | you ran out | |
| rossz betű | '<b>' is not a valid item | |
| `*` lista, nincs megfelelő | you don't have anything appropriate | |
| `i` üres csomag | you are empty handed | |
| lista vége | --Press space to continue-- | |
| felvétel | you now have <név> (<b>) | |
| tele csomag | there's no room in your pack | |
| arany | you found <n> gold pieces | |
| scare monster másodszor | the scroll turns to dust as you pick it up | |
| lerakás foglalt mezőre | there is something there already | |
| lerakás | dropped <név> | |
| dobott tárgy nem fér le | the <név> vanishes as it hits the ground (fegyvernél a típus, más tárgynál a kategória neve, J8) | |
| `w` páncélra | you can't wield armor | |
| `w` siker | you are now wielding <név> (<b>) | |
| `W` nem páncél | you can't wear that | |
| `W` már van rajta | you are already wearing some. You'll have to take it off first | |
| `W` siker | you are now wearing <név> | |
| `T` nincs páncél | you aren't wearing any armor | |
| `T` siker | you used to be wearing <b>) <név> | |
| `P` nem gyűrű | it would be difficult to wrap that around a finger | |
| `P` két gyűrű van | you already have a ring on each hand | |
| kéz kérdése | left hand or right hand? | |
| kéz – rossz válasz | please type L or R | |
| `P` siker | you are now wearing <név> (<b>) | |
| `R` nincs gyűrű | you aren't wearing any rings | |
| `R` siker | was wearing <név>(<b>) | |
| `c` ételre vagy az amulettre (J26) | you can't call that anything | |
| `c` azonosítottra | that has already been identified | |
| `c` régi név | Was called "<név>" | |
| `c` kérdés (és ismeretlen tárgy használata után) | what do you want to call it? | |
| `c` üres névvel (a név törlése) | you remove the name | |
| `c` (és ismeretlen tárgy használata után), betelt névkészlet | you have no room for more names. Remove a name from something first ([1.4.1](01_adatmodell_es_flagek.md#141-táblák-és-listák)) | |
| `D` kérdés | for what type of object do you want a list? (* for all) | |
| `D` rossz válasz | Please type one of !?=/ (ESCAPE to quit) | |
| `D` semmi | Haven't discovered anything about any <potions/scrolls/rings/sticks> | |
| `/` kérdés ([4.2.4](04_jatekciklus_es_parancsok.md#424-információ-mind-)) | what do you want identified? | |
| `/` válasz | '<jel>': <leírás> (leírások: [4.2.6](04_jatekciklus_es_parancsok.md#426-tárgyválasztás-listák-és-tárgyparancsok)) | |
| `?` kérdés | character you want help for (* for all): | |
| `?` ismeretlen | unknown character '<jel>' | |
| `e` nem ételre | ugh, you would get ill if you ate that | |
| evés: gyümölcs | my, that was a yummy <gyümölcs> | |
| evés: rossz ízű (+1 XP) | yuk, this food tastes awful | bummer, this food tastes awful |
| evés: jó | yum, that tasted good | oh, wow, that tasted good |
| `q` nem bájitalra | yuk! Why would you want to drink that? | |
| `r` nem tekercsre | there is nothing on it to read | |
| `z` nem pálcára | you can't zap with that! | |
| azonosító tekercs: üres csomag | you don't have anything in your pack to identify | |
| azonosító tekercs: nem választott | you must identify something | |
| azonosító tekercs: rossz típus | you must identify a <potion/scroll/weapon/suit of armor/ring, wand or staff> | |

## Bájitalok
| bájital | normál | hallucinálva |
|---|---|---|
| confusion | wait, what's going on here. Huh? What? Who? | what a trippy feeling! |
| hallucination | Oh, wow! Everything seems so cosmic! | (ugyanaz) |
| poison | you feel very sick now (sustain strength gyűrűvel: you feel momentarily sick) | |
| gain strength | you feel stronger, now. What bulging muscles! | |
| see invisible | this potion tastes like <gyümölcs> juice | |
| healing | you begin to feel better | |
| monster detection, ha nincs mit mutatni | you have a strange feeling for a moment, then it passes (egy szöveg, a szó paraméter: strange / normal) | you have a normal feeling … |
| magic detection, ha van | You sense the presence of magic on this level (külön képernyőn; a `--More--`-t a képernyő teszi hozzá) | |
| magic detection, ha nincs | you have a strange feeling for a moment, then it passes | you have a normal feeling … |
| raise level | you suddenly feel much more skillful (+ welcome to level <n>) | |
| extra healing | you begin to feel much better | |
| haste self | you feel yourself moving much faster | |
| haste self, már gyors | you faint from exhaustion | |
| restore strength | hey, this tastes great. It makes you feel warm all over | |
| blindness | a cloak of darkness falls around you | oh, bummer! Everything is dark! Help! |
| levitation | you start to float in the air | oh, wow! You're floating in the air! |

## Tekercsek
| tekercs / helyzet | normál | hallucinálva |
|---|---|---|
| monster confusion | your hands begin to glow <red> | |
| magic mapping | oh, now this scroll has a map on it | |
| hold monster – 1 szörny | the monster freezes | |
| hold monster – több | the monsters around you freeze | |
| hold monster – nincs | you feel a strange sense of loss | |
| sleep | you fall asleep | |
| enchant armor | your armor glows <silver> for a moment | |
| identify … | this scroll is an <identify potion / …> scroll | |
| scare monster | you hear maniacal laughter in the distance | |
| food detection – van | Your nose tingles and you smell food (külön képernyőn; a `--More--`-t a képernyő teszi hozzá) | |
| food detection – nincs | your nose tingles | |
| enchant weapon | your <fegyvernév> glows <blue> for a moment | |
| enchant weapon – nincs fegyver | you feel a strange sense of loss | |
| create monster – nincs hely | you hear a faint cry of anguish in the distance | |
| remove curse | you feel as if somebody is watching over you | you feel in touch with the Universal Oneness |
| aggravate monsters | you hear a high pitched humming noise | |
| protect armor | your armor is covered by a shimmering <gold> shield | |
| protect armor – nincs páncél | you feel a strange sense of loss | |

## Pálcák, botok, sugarak
| helyzet | normál |
|---|---|
| üres pálca | nothing happens |
| light – folyosón | the corridor glows and then fades |
| light – szobában | the room is lit by a shimmering <blue> light |
| drain life – túl gyenge | you are too weak to use it |
| drain life – nincs célpont | you have a tingling feeling |
| magic missile – találat | you hit <szörny> |
| magic missile – mellé | the missile vanishes with a puff of smoke |
| sugár visszapattan | the <bolt/flame/ice> bounces |
| láng a sárkányon | the flame bounces off the dragon |
| sugár eltalálja a szörnyet | the <bolt> hits <szörny> |
| sugár elkerüli a szörnyet | the <bolt> whizzes past <szörny> |
| a sárkány lángja megöli a szörnyet (J6), véletlenszerűen | <szörny> dies / <szörny> is burnt to a crisp |
| sugár eltalálja a játékost | you are hit by the <bolt> |
| sugár elkerüli a játékost | the <bolt> whizzes by you |

## Harc és szörnyek
| helyzet | normál | hallucinálva |
|---|---|---|
| ütés/mellé ([7.7](07_harc.md#77-harci-üzenetek)) | <Támadó> + h_names/m_names + <célpont> | |
| dobott tárgy talál | the <fegyver> hits <szörny> (nem fegyver: you hit <szörny>) | |
| dobott tárgy mellé | the <fegyver> misses <szörny> (nem fegyver: you missed <szörny>) | |
| xeroc leleplezése | wait! That's a xeroc! | heavy! That's a nasty critter! |
| monster confusion elsül | your hands stop glowing <red> | |
| szörny összezavarodik | <szörny> appears confused | |
| szörny meghal | you have defeated <szörny> | |
| Ice monster | you are frozen by <szörny> (pl. by the ice monster, [7.7](07_harc.md#77-harci-üzenetek)) | |
| Rattlesnake – erővesztés | you feel a bite in your leg and now feel weaker | |
| Rattlesnake – sustain gyűrű | a bite momentarily weakens you | |
| Vampire / Wraith szívás | you suddenly feel weaker | |
| Leprechaun | your purse feels lighter | |
| Nymph | she stole <név>! | |
| Medusa pillantása | <szörny>'s gaze has confused you (pl. the medusa's gaze …; ha nem látható: something's gaze has confused you) | |
| rozsda (Aquator, csapda) | your armor appears to be weaker now. Oh my! | |
| rozsda – védett páncél | the rust vanishes instantly | |
| szörnynév, ha nem látható | something | |

## Csapdák és keresés
| helyzet | normál |
|---|---|
| csapóajtó | you fell into a trap! |
| medvecsapda | you are caught in a bear trap |
| altatógáz | a strange white mist envelops you and you fall asleep |
| nyíl talál | oh no! An arrow shot you (halálkor: an arrow killed you) |
| nyíl mellé | an arrow shoots past you |
| dart talál | a small dart just hit you in the shoulder (halálkor: a poisoned dart killed you) |
| dart mellé | a small dart whizzes by your ear and vanishes |
| rozsdacsapda | a gush of water hits you on the head |
| rejtélyes csapda | a 11 üzenet egyike ([9.1](09_csapdak.md#91-rálépés); „your pack turns …” javítva, J17) |
| `^` – van csapda | You have found <csapdanév> |
| `^` – nincs/rejtett | You have found no trap there |
| keresés – titkos ajtó | a secret door |
| keresés – csapda | you found <csapdanév> |

Csapdanevek (hallucinálva véletlen): a trapdoor, an arrow trap, a sleeping gas trap, a beartrap, a teleport trap, a poison dart trap, a rust trap, a mysterious trap.

## Éhség és lejáró hatások
| helyzet | normál | hallucinálva |
|---|---|---|
| éhes lesz | you are starting to get hungry | you are getting the munchies |
| gyenge lesz | you are starting to feel weak | the munchies are interfering with your motor capabilities |
| elájul | you feel too weak from lack of food. You faint | the munchies overpower your motor capabilities. You freak out |
| confusion vége | you feel less confused now | you feel less trippy now |
| vakság vége | the veil of darkness lifts | far out! Everything is all cosmic again |
| hallucináció vége | Everything looks SO boring now. | |
| gyorsítás vége | you feel yourself slowing down | |
| lebegés vége | you float gently to the ground | bummer! You've hit the ground |

## Mentés, kilépés, indítás, vége
| helyzet | szöveg |
|---|---|
| címképernyő | a képen (nem szöveg): Rogue / Exploring the Dungeons of Doom; szövegként: N - New game / R - Restore saved game / O - Options / ? - Help / A Commodore 64 rewrite of Rogue 5.4.4 / by Károly Balázs / Original game (C) 1980-1983, 1985, 1999 / by Michael Toy, Ken Arnold / and Glenn Wichman / v1.0 ([0.1](00_attekintes.md#01-indítás)) |
| név kérdése | what is your name? |
| indítás | Hello <név>, just a moment while I dig the dungeon... |
| mentés – ismert fájlnév | save file (<fájl>)? |
| betöltés – ismert fájlnév | restore file (<fájl>)? |
| mentés, betöltés – rossz válasz | please answer Y or N |
| mentés, betöltés – fájlnév | file name: |
| mentés – létező fájl | File exists. Do you wish to overwrite it? (rossz válaszra: please answer Y or N, ugyanaz a szöveg, mint fent) |
| mentés közben | saving... (állapotjelzés a 0. sorban, [10.7](10_platform.md#107-lemezkezelés)) |
| betöltés közben | restoring... (állapotjelzés a 24. sorban, [10.7](10_platform.md#107-lemezkezelés)) |
| betöltés után | file name: <fájl> |
| betöltés – más verzió vagy hibás fájl | Sorry, saved game is out of date. |
| betöltés – halott játékos | "He's dead, Jim" |
| lemezhiba (mentés, betöltés, beállítások) | disk error: <kód>,<szöveg> (a lemezegység hibacsatornájából, pl. disk error: 62, FILE NOT FOUND) |
| induláskor, a címképernyőig, és a képernyőmodul betöltése közben (a fejlesztői buildben és a tesztprogramokban a szövegek betöltése közben is) | loading... (állapotjelzés a 24. sorban, [10.7](10_platform.md#107-lemezkezelés)) |
| hiányzó játéklemez (a képernyőmodul, vagy a fejlesztői buildben és a tesztprogramokban a szövegek nem tölthetők be) | insert the game disk and press space (a 24. sorban, a „loading...” helyén, [10.7](10_platform.md#107-lemezkezelés)) |
| beállítások mentése | save options to disk? (a címképernyő menüje alatt, a 24. sorban; `y`-ra a helyén saving..., állapotjelzés) |
| kilépés kérdése | really quit? |
| kilépés | You quit with <n> gold pieces |
| halál, a kör üzenetei után | You die... (`--More--`-val, [4.3](04_jatekciklus_es_parancsok.md#43-szintváltás-és-játék-vége)) |
| győzelem, az 1. szintről amulettel felfelé lépve | You climb out into the daylight... (`--More--`-val, [4.3](04_jatekciklus_es_parancsok.md#43-szintváltás-és-játék-vége)) |
| halál/kilépés/győzelem után, a `title` betöltése után | --Press space to continue-- (a 24. sorban; az eredeti „[Press return to continue]” helyett, [4.3](04_jatekciklus_es_parancsok.md#43-szintváltás-és-játék-vége)) |
| győzelem | a lenti felirat és szöveg, a végén --Press space to continue-- |
| győzelem – eladás | Worth  Item, soronként „<b>) <érték>  <név>”, végül „<n>  Gold Pieces” |
| betelt tárgytábla darabolásnál | there's no room for that ([1.4.1](01_adatmodell_es_flagek.md#141-táblák-és-listák)) |

> **C64-eltérés (E5, E6, E7, E8, E25):** kimaradnak a terminálhoz és a Unix fájlrendszerhez kötött üzenetek: „Sorry, the screen must be at least 24x80”, „Sorry, original game was played on a screen with <n> lines. / Current screen only has <n> lines. Unable to restore game”, „Cannot restore from a linked file”, „Cannot unlink file”, valamint a ranglista üzenetei (E8, pl. „The score file is very busy…”). Helyettük a lemezhiba üzenete áll. Új a címképernyő, a név kérdése, a „restore file (<fájl>)?”, a „save options to disk?” és a „there's no room for that”, valamint (E25) a szintváltás felirata, a halál és a győzelem üzenete és az állapotjelzések.

**Győzelmi képernyő** (E11): az eredeti egysoros, 63 oszlopos sávban álló felirat két részre vágva, egymás alatt: a „You” középre igazítva, a „Made It!” a két szó közötti eggyel keskenyebb hézaggal, két oldalán egy-egy oszlop margóval; a „Congratulations…” sor két sorra törve, középre igazítva. A képernyő 0. sorától; a felirat a fölötte, a két szó között és alatta lévő üres sorral, és a „Congratulations…” két sora inverzen, a teljes sorszélességben (0–18. sor), mint az eredetiben a felirat sávja. A szöveg 40 oszlopra tördelve a 20–24. sorban; a „--Press space to continue--” sor nem fér el, ezért elmarad, a képernyő kiírás nélkül vár a szóközre:
```

           @   @
           @   @
           @   @  @@@  @   @
            @@@@ @   @ @   @
               @ @   @ @   @
           @   @ @   @ @  @@
            @@@   @@@   @@ @

 @   @           @         @@@  @     @
 @@ @@           @          @   @     @
 @ @ @  @@@   @@@@  @@@     @  @@@    @
 @   @     @ @   @ @   @    @   @     @
 @   @  @@@@ @   @ @@@@@    @   @     @
 @   @ @   @ @   @ @        @   @  @
 @   @  @@@@  @@@@  @@@    @@@   @@   @

   Congratulations, you have made it
          to the light of day!

You have joined the elite ranks of those
who have escaped the Dungeons of Doom
alive. You journey home and sell all
your loot at a great profit and are
admitted to the Fighters' Guild.
```

## Szövegtáblák máshol
- Harci igék: [7.7](07_harc.md#77-harci-üzenetek) (`h_names`, `m_names`).
- Rejtélyes csapda üzenetei: [9.1](09_csapdak.md#91-rálépés).
- Súgó sorai és a `/` jelleírásai: [4.2.6](04_jatekciklus_es_parancsok.md#426-tárgyválasztás-listák-és-tárgyparancsok).
- Tárgynevek, színek, kövek, anyagok, tekercsfeliratok: [8.8](08_targyak.md#88-azonosítás-és-nevek).
- Halálokok a sírkövön: [4.3](04_jatekciklus_es_parancsok.md#43-szintváltás-és-játék-vége).
- Az opciók menüje (a címképernyő `O` pontja és a játék `o` parancsa): soronként „<sor a menüben>: <érték>” a [4.2.5](04_jatekciklus_es_parancsok.md#425-rendszer) táblázata szerint (logikai: True/False, bekéréskor „(T or F)”; inven: Overwrite/Slow/Clear, bekéréskor „(O, S, or C)”); a végén nincs „--Press space to continue--” (az eredetiben volt, E6), a címképernyőn az utolsó sor után a mentés kérdése jön.

*Nem része a játéknak:* a varázsló mód üzenetei, a belső hibaüzenetek („in some bizarre place (…)”, „warning, connectivity problem on this level”), a rendszerterhelést figyelő fordítási változatok (MAXLOAD, MAXUSERS, CHECKTIME) üzenetei (pl. „Sorry, <név>, but the system is too loaded now.” / „Try again later. Meanwhile, why not enjoy a <gyümölcs>?”), valamint az alshell (`!`) üzenetei.
