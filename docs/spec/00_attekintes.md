# 0. Áttekintés

A *Rogue: Exploring the Dungeons of Doom* 5.4.4-es változatának specifikációja **Commodore 64-re**: a játék minden szabálya, képlete, táblázata és üzenete, valamint mindaz, amit a C64 hardvere miatt másképp kell megoldani. A program ez alapján, az eredeti forrás nélkül megírható.

**Futási környezet:** Commodore 64 (PAL vagy NTSC), 40×25 karakteres képernyő saját karakterkészlettel, a C64 billentyűzete (SHIFT, CTRL, RUN/STOP), 1541-kompatibilis lemezegység (8–11. eszköz) a mentéshez és a beállításokhoz. A hardverközeli részletek: [10. Platform](10_platform.md).

**Jelölések:**
- A pszeudokód C-szerű, egész aritmetikával (osztás lefelé kerekít). „MUST”-szintű szabály minden, ami le van írva – a szokatlannak tűnő viselkedések is (ezeket *Megjegyzés* jelöli).
- **C64-eltérés (E*n*)**: a platform miatt az eredetitől eltérő megoldás (képernyő, billentyűzet, lemez, memória).
- **C64-javítás (J*n*)**: az eredeti forrás egy hibájának vagy kérdéses viselkedésének javítása. Mindegyiknél le van írva az *eredeti* viselkedés is.
- A játék adattáblái annál a fejezetnél vannak, amelyik a szabályaikat leírja; az összes üzenetét a [függelék](fuggelek_uzenetkatalogus.md) tartalmazza. A játék szövegei angolul maradnak.

**A játék röviden:**
- Körökre osztott, egyképernyős, karakteres roguelike.
- A játékos az 1. dungeon szinten kezd. A cél: megszerezni az **Amulettet** (a 26. szinten és mélyebben jelenik meg), majd felmenni vele a lépcsőkön a felszínre. Győzelem: az 1. szinten `<` az Amulettel (`level` 0-ra csökken).
- Minden szint új, véletlenszerűen generált; a korábbi szintek nem tárolódnak (lépcsőn bármelyik irányba mindig új szint generálódik).
- A szint logikailag 80×22 mezős (mint az eredetiben); a 40 oszlopos képernyőn egy görgetett ablak mutatja ([3.5](03_latoter_es_megjelenites.md#35-nézőablak-görgetés)).
- Halál: HP ≤ 0, éhhalál, fagyás (Ice monster), szint/maxhp-elszívás.

## 0.1 Indítás

> **C64-eltérés (E5):** parancssor, környezeti változó és felhasználónév nincs. Az eredeti `rogue`, `rogue <fájl>`, `rogue -r`, `rogue -s` kapcsolók helyett címképernyő-menü van; a `rogue -d` teszt-halál a fejlesztői mód része (lásd az M10-03 issue-t). A terminálméret-ellenőrzés („Sorry, the screen must be at least 24x80”) kimarad.

```
bekapcsolás / betöltés után:
  a kiadásban a program és a szövegek kibontása (10.2): közben a 24. sorban "loading...", a játék színeivel
  hardver előkészítése (10.2): memória-konfiguráció, képernyő (a keret és a háttér fekete, a jelek világosszürkék, 10.3),
     karakterkészlet, megszakítás, billentyűzet
  a 24. sorban "loading..." (állapotjelzés, 10.7), a címképernyőig
  a fejlesztői buildben és a tesztprogramokban a szövegek betöltése a lemezről (10.2): hibánál ugyanott "insert the game disk and
     press space", szóközre újra
  rogue.cfg beolvasása a játék saját egységéről, ha van (4.2.5); hiba esetén csendben az alapértékek
  a title betöltése (képernyőmodul, 10.10); a címképernyőt és a névbekérést ez kezeli
  címképernyő (10.10):
     1–9. sor:            kép (hi-res bitkép): a Rogue felirat egy vízszintes kardon, alatta az alcím,
                          Exploring the Dungeons of Doom
     12–15. sor:          N - New game
                          R - Restore saved game
                          O - Options
                          ? - Help
     18–23. sor, középen: A Commodore 64 rewrite of Rogue 5.4.4
                          by Károly Balázs
                          (üres sor)
                          Original game (C) 1980-1983, 1985, 1999
                          by Michael Toy, Ken Arnold
                          and Glenn Wichman
     24. sor, jobb szélen: v1.0
  N: "what is your name? " (alapérték: a beállításokkal mentett név a rogue.cfg-ből, ennek hiányában "Player"; max. 15 karakter)
     a mezőben a mostani név, a kurzor az első betűjén; az első leütés letörli, üres RETURN-re a név marad (5.4.4 get_str)
     ESC: a név nem változik, vissza a címképernyőre
     seed beállítása (0.2)
     "Hello <név>, just a moment while I dig the dungeon..."
     init: valószínűségi táblák, játékos (5.1), tekercsnevek, bájitalszínek, gyűrűkövek, pálcaanyagok (8.8)
     new_level() (2)
     démonok indítása: szörnymozgás, regeneráció, éhség (AFTER); vándorló-szörny időzítő spread(70) (BEFORE, 6.2)
     főciklus (4.1)
  R: mentett játék betöltése (4.2.5), közben a 24. sorban "restoring..."; utána főciklus
     ESC-re és sikertelen betöltés után (a hibánál szóközre) a képernyő törlése, a title újratöltése ("loading..."), a címképernyő
  O: beállítások (4.2.5), az utolsó sor után a menü alatt, a 24. sorban "save options to disk? " (ESC-re nem), majd vissza a
     címképernyőre (a title még a memóriában van)
  ?: a teljes súgó (4.2.6), utána vissza a címképernyőre
játék vége után (4.3, 10.10):
  halál: a kör üzenetei után "You die...", --More--; a képernyő törlése, a death betöltése ("loading..."), a sírkő
  győzelem: "You climb out into the daylight...", --More--; a képernyő törlése, a victory betöltése ("loading..."), a győzelmi
     képernyő, az eladási lista
  kilépés: a képernyő törlése, a kilépés sora
  utána a title betöltése (közben a sírkő, az eladási lista vagy a kilépés sora látszik, a 24. sorban "loading..."),
     "--Press space to continue--", szóközre a címképernyő
  mentés után a képernyő törlése, a title betöltése ("loading..."), utána várakozás nélkül a címképernyő
```
A forrásban lévő „varázsló” (wizard) mód egy külön fordítási változat hibakereső eszköze, a játék része nem; helyette a fejlesztői mód szolgál ([10.9](10_platform.md#109-fejlesztői-build-és-determinizmus)), amely csak külön fordítási beállítással kerül a programba.

---

## 0.2 Alapprimitívek

```
RN              -> seed = seed * 11109 + 13849;  return (seed >> 16) & 0xFFFF  // 32 bites aritmetika, túlcsordulás eldobva
rnd(n)          -> n == 0 ? 0 : RN % |n|  // 0..|n|-1; n == 0-nál az RN nem fut le
ROLL(count, sides) -> count darab sides oldalú kocka összege: sum(i<count) (rnd(sides) + 1)
spread(n)       -> n - n/20 + rnd(n/10)      // kb. n * 0.95..1.05
dist2(a, b)     -> (a.x-b.x)^2 + (a.y-b.y)^2  // legfeljebb 79²+21² = 6682, 16 biten elfér
```
- Az `RN` a `seed` 16..31. bitjét adja, ezért mindig 0..65535, és az eredeti `abs()` elhagyható. A szorzó (11109 = $2B65) 16 bites, így a lépés egy 32×16 bites szorzás és egy összeadás (6502-n gyors rutinnal, [10.5](10_platform.md#105-aritmetika)).
- Az `rnd` maradékos osztása 16 bites előjel nélküli osztás.

> **C64-eltérés (E13):** **seed** – az eredeti `idő + folyamatazonosító` helyett: új játéknál, a név bekérése után a CIA1 A időzítőjének (16 bit), a raszter-sornak és a jiffy-órának (3 bájt) összekeverése 32 bitre ([10.6](10_platform.md#106-időzítés)). Fejlesztői módban a mag kézzel is megadható.

**Sebzés-string** (`"NxM"` vagy `"NxM/NxM/..."`): `/` mentén szegmensekre bontva, mindegyik szegmens egy önálló támadás `ROLL(N, M)` sebzéssel. `"0x0"` = nulla sebzés (a találat ettől még számít, pl. speciális hatásnál). C64-en nem szövegként, hanem bájtpárok listájaként tárolódik ([1.4](01_adatmodell_es_flagek.md#14-ábrázolás-c64-en)); a táblákban az olvashatóság kedvéért szövegként szerepel.

**Irányok** (8 irány, vi-billentyűk):

| bill. | dx,dy | bill. | dx,dy |
|---|---|---|---|
| h | -1, 0 | y | -1,-1 |
| j | 0, +1 | u | +1,-1 |
| k | 0, -1 | b | -1,+1 |
| l | +1, 0 | n | +1,+1 |

---

## 0.3 Eltérések és javítások jegyzéke

### C64-eltérések (platform)
| # | röviden | hol |
|---|---|---|
| E1 | 40×25 képernyő; a 80×22-es szint görgetett nézőablakban | [1.3](01_adatmodell_es_flagek.md#13-térkép-és-képernyő), [3.5](03_latoter_es_megjelenites.md#35-nézőablak-görgetés) |
| E2 | kétsoros üzenetsáv szótördeléssel (a 2. sor ideiglenesen a térkép fölé); az üzenetek ponttal zárulnak és egy szóközzel fűződnek össze (a listasor nem: a csomaglista és a `D` sora); a túl hosszú üzenet `--More--`-val lapozódik | [3.4](03_latoter_es_megjelenites.md#34-üzenetsor) |
| E3 | kétsoros státuszsor (23–24. sor), a mezők rögzített oszlopokban; nincs `@` parancs | [3.3](03_latoter_es_megjelenites.md#33-státuszsor) |
| E4 | C64 billentyűzet: mátrixolvasás, ESC = RUN/STOP vagy `←`, ismétlés | [4.2.0](04_jatekciklus_es_parancsok.md#420-billentyűzet) |
| E5 | címképernyő-menü a parancssor helyett; nincs terminálméret-ellenőrzés | [0.1](#01-indítás) |
| E6 | beállítások: menü a címképernyőn is (a játékban az `o`) + `rogue.cfg` a `ROGUEOPTS` helyett, csak a címképernyőről menthető; új `device` opció; `inven` alapértéke clear; nincs baud-függés | [4.2.5](04_jatekciklus_es_parancsok.md#425-rendszer) |
| E7 | mentés lemezre; nincs link-/jogosultság-ellenőrzés és szignálos mentés | [4.2.5](04_jatekciklus_es_parancsok.md#425-rendszer), [10.7](10_platform.md#107-lemezkezelés) |
| E8 | nincs ranglista: a játék vége után a címképernyő jön, így rövidebb a lemezes várakozás | [4.3](04_jatekciklus_es_parancsok.md#43-szintváltás-és-játék-vége) |
| E9 | nincs alshell (`!`), képernyő-újrarajzolás (`CTRL-r`), egy tárgy kiírása (`I`) és verziószám (`v`) | [4.2.5](04_jatekciklus_es_parancsok.md#425-rendszer) |
| E10 | fix méretű táblák (szörny, tárgy, név), betelt táblánál meghatározott viselkedés | [1.4](01_adatmodell_es_flagek.md#14-ábrázolás-c64-en) |
| E11 | 40 oszlopra tervezett képernyők: csomaglista, súgó (lapozva), sírkő, győzelem, észlelés-képernyők | [3.2](03_latoter_es_megjelenites.md#32-állapotok-hatása-a-kijelzésre), [4.2.6](04_jatekciklus_es_parancsok.md#426-tárgyválasztás-listák-és-tárgyparancsok), [4.3](04_jatekciklus_es_parancsok.md#43-szintváltás-és-játék-vége) |
| E12 | szöveghosszak: név, gyümölcs ≤ 15, elnevezés ≤ 20, fájlnév ≤ 16 karakter | [1.4](01_adatmodell_es_flagek.md#14-ábrázolás-c64-en) |
| E13 | seed a hardveres időzítőkből | [0.2](#02-alapprimitívek) |
| E14 | a játékban hatástalan mezők (`turn`, csapdalista, `F_DROPPED`, `ISREGEN`) elhagyhatók | [1.1](01_adatmodell_es_flagek.md#11-rekordok) |
| E15 | animációk (dobás, sugár) képkockában időzítve | [10.6](10_platform.md#106-időzítés) |
| E16 | a legmélyebb szint a 254., innen nincs lefelé út | [4.3](04_jatekciklus_es_parancsok.md#43-szintváltás-és-játék-vége) |
| E17 | a sírkövön nincs évszám (nincs valós idejű óra) | [4.3](04_jatekciklus_es_parancsok.md#43-szintváltás-és-játék-vége) |
| E18 | nincs `terse` opció: csak a normál üzenetek vannak, a dobás mindig animálódik | [4.2.5](04_jatekciklus_es_parancsok.md#425-rendszer) |
| E19 | tekercsfeliratok: legfeljebb 30 karakter, egy játékon belül egyediek, nem tárolódnak | [8.8](08_targyak.md#88-azonosítás-és-nevek) |
| E20 | `CTRL-P`: a kérdések nem számítanak utolsó üzenetnek, és az utolsó üzenet nem kerül a mentésbe | [3.4](03_latoter_es_megjelenites.md#34-üzenetsor) |
| E21 | nincs `seefloor` opció: sötét szobában a lámpafény (a 3×3 padlója) mindig látszik | [3.1](03_latoter_es_megjelenites.md#31-felderítés) |
| E22 | a nézőablak kézzel is görgethető (CRSR ⇔), a CLR/HOME a játékosra állítja | [3.5](03_latoter_es_megjelenites.md#35-nézőablak-görgetés) |
| E23 | a szoba aranya a tárgyon jelölve (ROOMGOLD), nem a szobarekordban; a szörny célja mindig tárgy vagy a játékos | [6.5](06_szornyek.md#65-célpont) |
| E24 | a tárgynév mindig kisbetűvel kezdődik, a listákban is, és az álnév zárójele előtt szóköz áll | [8.8](08_targyak.md#88-azonosítás-és-nevek) |
| E25 | új feliratok: szintváltáskor „descending...”, illetve „ascending...”; a halál és a győzelem előtt az üzenete `--More--`-val; a lemezműveletek alatt állapotjelzés | [4.3](04_jatekciklus_es_parancsok.md#43-szintváltás-és-játék-vége), [10.7](10_platform.md#107-lemezkezelés) |
| E26 | nincs `flush` és `tombstone` opció (a lassú terminál miatt voltak): a harc nem dobja el az előre leütött billentyűket, és halálkor mindig a sírkő jelenik meg | [4.2.5](04_jatekciklus_es_parancsok.md#425-rendszer), [4.3](04_jatekciklus_es_parancsok.md#43-szintváltás-és-játék-vége) |
| E27 | a mentés a beállítások közül csak a játékos nevét és a gyümölcs nevét tárolja; betöltés után a többi beállítás a mostani marad | [4.2.5](04_jatekciklus_es_parancsok.md#425-rendszer), [10.7](10_platform.md#107-lemezkezelés) |

### C64-javítások (az eredeti hibái)
| # | röviden | hol |
|---|---|---|
| J1 | a játékos ISRUN-ja csak alvás, ájulás és fagyás alatt hiányzik: a játék elején be van kapcsolva, az éhség-állapotváltás és a 0 körös ájulás nem veszi el (eredetileg a szörnyek a játékidő nagy részében +4-gyel találtak) | [5.4](05_jatekos.md#54-éhség) |
| J2 | a Wraith szintszívása tartós (eredetileg a következő XP visszaadta a szintet) | [6.7](06_szornyek.md#67-speciális-támadások-sikeres-találat-után-ha-nincs-iscanc) |
| J3 | `find_dest`: a foglaltság-ellenőrzés nem írja felül a vizsgált szörnyet | [6.5](06_szornyek.md#65-célpont) |
| J4 | a Venus flytrap találata nem írja át a típustáblát, így a később született flytrapok nem öröklik a fogás számát kockaként; a fogás bármilyen megszűnése nullázza a `flytrap_grip`-et | [6.7](06_szornyek.md#67-speciális-támadások-sikeres-találat-után-ha-nincs-iscanc) |
| J5 | see invisible: a bájital és a gyűrű hatása független egymástól | [4.1.1](04_jatekciklus_es_parancsok.md#411-időzített-hatások-fuse-ok), [8.2](08_targyak.md#82-bájitalok-q) |
| J6 | a sárkány lángja által sebzett szörny nem a játékos támadásaként számít | [7.6](07_harc.md#76-elemi-sugár-lightning--fire--cold-pálca-sárkánytűz) |
| J7 | kincses szobában nem kerül két tárgy egy mezőre | [2.8](02_szintgeneralas.md#28-tárgyak-put_things) |
| J8 | a „vanishes as it hits the ground” üzenet a tárgy saját nevét használja | [7.4](07_harc.md#74-hajítás-t) |
| J9 | a magic missile fegyver nélkül is sebez | [8.7](08_targyak.md#87-pálcákbotok-z) |
| J10 | a nyíl- és dartcsapdánál a viselt páncél és a védelem-gyűrű is számít | [7.5](07_harc.md#75-csapda-támadás-nyíldart) |
| J11 | a státuszsor Arm értéke a védelem-gyűrűt is tartalmazza | [3.3](03_latoter_es_megjelenites.md#33-státuszsor) |
| J12 | a dobott tárgy, a sugár és a lövedék nem repül át az álcázott Xerocon | [7.4](07_harc.md#74-hajítás-t) |
| J14 | a haste self ivása is időbe kerül | [8.2](08_targyak.md#82-bájitalok-q) |
| J15 | `f` szabálytalan átlós irányba nem visz el időt | [4.2.2](04_jatekciklus_es_parancsok.md#422-harc-és-célzás) |
| J16 | lépcső nem kerül rejtett csapdára (a lépcső a csapdák előtt kerül le) | [2.10](02_szintgeneralas.md#210-lépcső) |
| J17 | elírások javítása az üzenetekben és a tárgynevekben (az azonosított fegyver névelője) | [függelék](fuggelek_uzenetkatalogus.md), [8.8](08_targyak.md#88-azonosítás-és-nevek) |
| J18 | a labirintus kijáratának keresése mindig megáll (ideiglenes lehet: a labirintusok elhelyezésével együtt újragondoljuk) | [2.6](02_szintgeneralas.md#26-folyosók) |
| J19 | a szint berendezése mindig véget ér: a `find_floor` gyűjtve választ, a lépcső és a játékos az üres szobákba kerül, a titkos folyosó-mezők utánuk dőlnek el, a hely nélküli elhelyezés kimarad | [2.](02_szintgeneralas.md#2-szintgenerálás) |
| J20 | új szinten és betöltés után a `look` előző pozíciója a játékosé, így az `erase_lamp` nem töröl a régi szint helyén | [3.1](03_latoter_es_megjelenites.md#31-felderítés) |
| J21 | a kanyarkövetés csak a futás első lépése után fordít, így a fal felé indított futás nem szalad vissza | [4.2.1](04_jatekciklus_es_parancsok.md#421-mozgás) |
| J22 | a véletlenül lépő szörny nem lép az álcázott Xeroc mezőjére | [6.6](06_szornyek.md#66-mozgás) |
| J23 | az `f`-harc végén a célpont jelölése mindig törlődik | [4.2.2](04_jatekciklus_es_parancsok.md#422-harc-és-célzás) |
| J24 | a kamikaze csak az adott `F`-harcra szól, a következő `f` nem örökli | [4.2.2](04_jatekciklus_es_parancsok.md#422-harc-és-célzás) |
| J25 | a „you are being held” véget vet a futásnak, az ismétlésnek és az `f`-harcnak | [4.2.1](04_jatekciklus_es_parancsok.md#421-mozgás) |
| J26 | az amulett nem kap címkét (eredetileg kaphatott, de a neve sosem mutatta) | [4.2.6](04_jatekciklus_es_parancsok.md#426-tárgyválasztás-listák-és-tárgyparancsok) |
| J27 | az irány vagy a tárgy bekérésénél leütött ESC a számprefixes ismétlést is leállítja (eredetileg minden hátralévő ismétlésnél újra kérdezett) | [4.2.2](04_jatekciklus_es_parancsok.md#422-harc-és-célzás) |
| J28 | üres csomagnál is lekerül a felvett tárgy a padlóról (eredetileg a padlón is maradt, és a két lista összefonódott) | [8.9](08_targyak.md#89-csomag) |
| J29 | a `has_amulet` a csomagból adódik: az amulett eldobása és ellopása után sem marad igaz (eredetileg amulett nélkül is lehetett felfelé menni és nyerni) | [8.10](08_targyak.md#810-arany-amulett-étel) |
| J30 | az `a` ismétlés az előző parancs tárgyát kapja, amíg az a csomagban van (eredetileg csak egy kötegből elvett darab után, különben „you ran out” jött, a `w` és a `W` után is) | [4.2.6](04_jatekciklus_es_parancsok.md#426-tárgyválasztás-listák-és-tárgyparancsok) |
| J31 | a nimfa kötegből egy darabot lop: a köteg többi darabja a csomagban marad, az üzenet az ellopott darabot nevezi meg (eredetileg a csomagban maradt köteg rekordja felszabadult, és az üzenet a megmaradt darabszámot írta ki) | [6.7](06_szornyek.md#67-speciális-támadások-sikeres-találat-után-ha-nincs-iscanc) |
| J32 | a szörny tárgyfelvétele látható mezőn azonnal kirajzolódik, így a szörny továbblépése után nem tér vissza a tárgy jele (eredetileg világos szobában a felvett tárgy a helyén látszott, amíg a játékos oda nem ment) | [6.6](06_szornyek.md#66-mozgás) |
| J33 | a tárgy felé tartó szörny megtámadja az útjában álló játékost (eredetileg a tárgyat távolról felvette, és a játékos mezőjére lépett) | [6.6](06_szornyek.md#66-mozgás) |
| J34 | ha a nimfa a `W` üres körében ellopja a felveendő páncélt, az nem kerül fel (eredetileg az ellopott, felszabadított tárgy lett a viselt páncél) | [4.2.6](04_jatekciklus_es_parancsok.md#426-tárgyválasztás-listák-és-tárgyparancsok) |
| J35 | a poison és az extra healing a hallucináció időzítőjét is törli (eredetileg a régi időzítő egy újabb hallucinációt idő előtt megszüntethetett) | [4.1.1](04_jatekciklus_es_parancsok.md#411-időzített-hatások-fuse-ok), [8.2](08_targyak.md#82-bájitalok-q) |
| J36 | a raise level a legmagasabb szinten csak az üzenetet adja (eredetileg az XP 1 lett, és a játékos az 1. szintre esett) | [8.2](08_targyak.md#82-bájitalok-q) |
| J37 | a zavarodott véletlen lépés véget vet az `f`-harcnak (eredetileg a harc a régi irányba folytatódott, és végtelen ciklusba is kerülhetett) | [4.2.1](04_jatekciklus_es_parancsok.md#421-mozgás) |
| J38 | zavarodottan a véletlen irány az egész parancsra szól: az `f` arra harcol, amerre a célpontot kereste, az `m` arra lép (eredetileg az `f` a beütött irányba harcolt, és másik szörnyet is üthetett, az `m` a véletlen irányt figyelmen kívül hagyta) | [4.2.2](04_jatekciklus_es_parancsok.md#422-harc-és-célzás) |
| J39 | a magic mapping a látható szörny jelét nem írja felül, csak az emlékét frissíti (eredetileg a folyosón, ajtón, lépcsőn álló látható szörny eltűnt a képernyőről, amíg el nem lépett) | [8.3](08_targyak.md#83-tekercsek-r) |
| J40 | a lépcsőre teleportált játékos számára a lépcső látott (eredetileg csak a rálépés tette azzá, és hallucinálva a lépcső a továbblépés után véletlen jelet kapott) | [8.3](08_targyak.md#83-tekercsek-r) |
| J41 | a create monster nem tesz szörnyet az álcázott Xeroc mezőjére (eredetileg két szörny került egy mezőre, a tekercsnek álcázott Xeroc mezőjén pedig NULL-mutatót olvasott) | [8.3](08_targyak.md#83-tekercsek-r) |
| J42 | az add strength gyűrű nem változtatja a tárolt erőt, a harc és a státuszsor a gyűrűkkel együtt számolja (eredetileg a felhúzás és a levétel a `str`-t változtatta, és a 3..31 határon az erő elveszett vagy nőtt) | [5.6](05_jatekos.md#56-erő) |
| J43 | a `P` és az `R` elmaradó ágai („That's already in use”, „you already have a ring on each hand”, „you aren't wearing any rings”, ESC a kézkérdésnél) nem visznek időt, mint a `w`, a `W` és a `T` megfelelő ágai és a tárgy bekérésének ESC-je (eredetileg elvittek egy kört) | [4.2.6](04_jatekciklus_es_parancsok.md#426-tárgyválasztás-listák-és-tárgyparancsok) |
| J44 | a szörnyek köre közben megölt szörny a kör hátralévő részében nem cselekszik (eredetileg, ha a sárkány lángja épp a listában következő szörnyet ölte meg, a bejárás a felszabadított rekordon folytatódott, és a halott szörny még léphetett) | [1.4.1](01_adatmodell_es_flagek.md#141-táblák-és-listák) |
| J45 | egy mezőre legfeljebb egy csapda kerül (eredetileg a későbbi csapda a rejtett csapda mezőjére is kerülhetett, a típusa VAGY-olódott az előzőéhez, és eggyel kevesebb csapda lett) | [2.9](02_szintgeneralas.md#29-csapdák) |
| J46 | fogva tartva a rejtett csapda mezőjére sem lehet lépni, a csapda rejtve marad (eredetileg a fogva tartás vizsgálata ilyenkor elmaradt: a játékos átlépett rá, és ha eltávolodott a flytraptől, fogva maradt, de a flytrapet sem tudta megtámadni) | [4.2.1](04_jatekciklus_es_parancsok.md#421-mozgás) |
| J47 | a körönkénti fogyás sem viszi az ételt `STOMACH_SIZE` (2000) fölé (eredetileg amulettel és slow digestion gyűrűvel az étel határ nélkül nőhetett, és ilyenkor az evés 2000-re csökkentette; a C64 16 bites értékében túl is csordult volna) | [5.4](05_jatekos.md#54-éhség) |
| J48 | ha a játékos szobáján kívül nincs szabad mező, a vándorló szörny nem jön létre (eredetileg a helykeresés végtelen ciklusba került) | [6.2](06_szornyek.md#62-generálás) |
