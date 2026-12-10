# 8. Tárgyak

## 8.1 Generálás
```
new_item():
  if no_food > 3: type = FOOD
  else: roll = rnd(100):
     0..25 POTION, 26..61 SCROLL, 62..77 FOOD, 78..84 WEAPON, 85..91 ARMOR, 92..95 RING, 96..99 STICK
  if type == FOOD:
     no_food = 0
     which = (rnd(10) != 0) ? FOOD_RATION : FRUIT  // 90% / 10%
  else:
     which = pick_by_prob(TABLE[type])
  init per type (8.2..8.7)  // a darabszám 1, kivéve a kötegelt fegyvereket (8.4)
```
A `no_food` minden új szintnél nő (2), és csak étel *generálásakor* nullázódik; a kényszerített étel a `no_food > 3` utáni első tárgygenerálás (kincses szobában is).

A típusonkénti kezdőérték két részből áll: ami minden létrehozáskor jár (a kezdőfelszerelésnél is, [5.1](05_jatekos.md#51-kezdés)), és ami csak a véletlen generáláskor: a fegyver és a páncél átka és bónusza ([8.4](#84-fegyverek)–[8.5](#85-páncélok)). Gyűrű és pálca csak véletlen generálással jön létre.

## 8.2 Bájitalok (`q`)
| # | név | esély | érték | hatás |
| --- | --- | --- | --- | --- |
| 0 | confusion | 7 | 5 | ISHUH, spread(20); ha már zavarodott, az időzítőhöz adódik ([4.1.1](04_jatekciklus_es_parancsok.md#411-időzített-hatások-fuse-ok)) |
| 1 | hallucination | 8 | 5 | ISHALU, spread(850); ha már hallucinál, az időzítőhöz adódik |
| 2 | poison | 8 | 5 | ha nincs sustain strength: chg_str(-(rnd(3)+1)), „you feel very sick now”, és a hallucináció is megszűnik, az időzítőjével együtt (`come_down`, J35); sustain strength-tel: „you feel momentarily sick” |
| 3 | gain strength | 13 | 150 | chg_str(+1) |
| 4 | see invisible | 3 | 100 | CANSEE, spread(850) ([4.1.1](04_jatekciklus_es_parancsok.md#411-időzített-hatások-fuse-ok)) – az időzítő gyűrű mellett is elindul vagy meghosszabbodik (J5); a vakság is megszűnik; „this potion tastes like <fruit> juice” |
| 5 | healing | 13 | 130 | hpt += ROLL(lvl,4); ha > maxhp: maxhp++, hpt = maxhp; vakság le |
| 6 | monster detection | 6 | 130 | SEEMONST 20 kör; ha már fut, az időzítő nem változik |
| 7 | magic detection | 6 | 105 | ha a szint padlóján van tárgy (az arany is): a padló és a szörnyek csomagjainak mágikus tárgyai a mágia-képernyőn ([3.2](03_latoter_es_megjelenites.md#32-állapotok-hatása-a-kijelzésre)); üres padlónál semmi |
| 8 | raise level | 2 | 250 | exp = xp_next[lvl-1] + 1; szintlépés; a legmagasabb szinten csak az üzenet (J36) |
| 9 | extra healing | 5 | 200 | hpt += ROLL(lvl,8); ha > maxhp: (hpt > maxhp+lvl+1 ? maxhp+=2 : maxhp+=1); hpt = maxhp; vakság, hallucináció le, az időzítőjükkel együtt (J35) |
| 10 | haste self | 5 | 190 | ha már ISHASTE: a gyorsítás az időzítőjével együtt le (lassulás-üzenet sem jön), ájulás rnd(8) kör; különben ISHASTE rnd(4)+4. Az ivás – mint minden bájitalé – 1 körbe kerül (J14) |
| 11 | restore strength | 13 | 130 | str = str_max ([5.6](05_jatekos.md#56-erő)) |
| 12 | blindness | 5 | 5 | ISBLIND spread(850); ha már vak, az időzítőhöz adódik |
| 13 | levitation | 6 | 75 | ISLEVIT spread(30); ha már lebeg, az időzítőhöz adódik |

**Automatikus azonosítás iváskor:** azonosítódik: poison, gain strength, healing, extra healing, raise level, haste self, hallucination, blindness, levitation; confusion csak ha a játékos nem hallucinál; magic detection csak ha mutatott valamit. **Nem** azonosítódik: see invisible, monster detection, restore strength. Ha a típus ivás után sem ismert és nincs még elnevezve, a játék megkérdezi: „what do you want to call it?” (`call_it`); betelt névkészletnél a kérdés helyett „you have no room for more names. Remove a name from something first” ([1.4.1](01_adatmodell_es_flagek.md#141-táblák-és-listák)). A beviteli mező ugyanaz, mint a `c`-nél ([4.2.6](04_jatekciklus_es_parancsok.md#426-tárgyválasztás-listák-és-tárgyparancsok)): üresen indul, legfeljebb 20 karakter; üres beírásra vagy ESC-re a típus név nélkül marad. *Eredetileg* üres beírásra a név a játék közös munkapufferében (`prbuf`) épp ott lévő szöveg lett, a see invisible után például „this potion tastes like slime-mold juice”. Ha viszont ismert, a korábbi `c`-név törlődik (azonosító tekercsnél is). Ugyanez a tekercseknél.

**Az üzenetek sorrendje,** ha egy ivás több üzenetet ad: healing: a vakság megszűnésének üzenete, utána „you begin to feel better”; extra healing: a vakság, utána a hallucináció megszűnésének üzenete, végül „you begin to feel much better”; poison: „you feel very sick now”, utána a hallucináció megszűnésének üzenete; see invisible: „this potion tastes like <fruit> juice”, utána a vakság megszűnésének üzenete; raise level: „you suddenly feel much more skillful”, utána „welcome to level <n>”. A megszűnés üzenetei a [3.2](03_latoter_es_megjelenites.md#32-állapotok-hatása-a-kijelzésre) szerint (vakon a hallucináció megszűnése csendes).

> **C64-javítás (J14):** *eredetileg* a haste self ivása nem vitt el időt (a gyorsítás egy plusz akciót adott még ugyanabban a körben, mert az ivás „visszaadta” a saját akcióját). Most az ivás 1 kör, és a gyorsítás a következő körtől hat.

> **C64-javítás (J5):** a see invisible bájital iváskor mindig elindítja az időzítőt (ha már fut, spread(850)-nel meghosszabbítja), akkor is, ha a játékoson see invisible gyűrű van. *Eredetileg* ha már volt CANSEE, nem indult időzítő, így a gyűrű későbbi levételekor a bájital hatása is elveszett.

> **C64-javítás (J36):** a raise level a legmagasabb (21.) szinten csak az üzenetet adja, az `exp` nem változik. *Eredetileg* az `xp_next` végén álló 0 miatt az `exp` 1 lett, és mivel a szint az `exp`-ből újraszámolódott, a játékos az 1. szintre esett. A max. HP megmaradt, a szintek visszaszerzésekor pedig újra megkapta a HP-kockákat.

Nem megfelelő tárgyra a `q`, `r` és `e` is időbe kerül („yuk! Why would you want to drink that?”, „there is nothing on it to read”, „ugh, you would get ill if you ate that”). Ha a megivott, elolvasott vagy megevett tárgy a kézben volt, a kéz kiürül, akkor is, ha a kötegből marad ([4.2.6](04_jatekciklus_es_parancsok.md#426-tárgyválasztás-listák-és-tárgyparancsok)).

## 8.3 Tekercsek (`r`)
| # | név | esély | érték | hatás |
| --- | --- | --- | --- | --- |
| 0 | monster confusion | 7 | 140 | CANHUH; „your hands begin to glow red” |
| 1 | magic mapping | 4 | 150 | a térkép a SCREEN-re: falak, ajtók, folyosók, lépcső; a titkos ajtók ajtóvá, a titkos folyosók folyosóvá, a rejtett csapdák látható csapdává válnak (F_REAL; a rájuk esett tárgy alatt rejtve maradnak), a folyosó-mezők F_SEEN-t kapnak. A szobák padlója nem rajzolódik (a képernyőn maradó jel nem változik), a folyosón (F_PASS) fekvő tárgy helyére PASSAGE kerül. Szörnyes mezőn a szörny emléke (`oldch`) a térkép jele lesz; a képernyőre csak akkor kerül, ha a szörny nem látható és nincs szörnyérzékelés (J39) |
| 2 | hold monster | 2 | 180 | a játékos körüli 5×5-ben az ISRUN szörnyek: ISRUN le, ISHELD be; ha volt ilyen: „the monster(s) freeze(s)” és azonosítódik, különben „you feel a strange sense of loss” |
| 3 | sleep | 3 | 5 | játékos alszik rnd(5)+4 kör (ISRUN le) |
| 4 | enchant armor | 7 | 160 | viselt páncél: arm--, ISCURSED le; páncél nélkül nincs hatás és üzenet sem |
| 5 | identify potion | 10 | 80 | lásd lent |
| 6 | identify scroll | 10 | 80 | lásd lent |
| 7 | identify weapon | 6 | 80 | lásd lent |
| 8 | identify armor | 7 | 100 | lásd lent |
| 9 | identify ring, wand or staff | 10 | 115 | lásd lent |
| 10 | scare monster | 3 | 200 | olvasva: „you hear maniacal laughter in the distance”. Padlón: szörny nem lép rá, a játékos mezőjén sem, így az ott álló játékost közelharcban nem támadja meg ([6.6](06_szornyek.md#66-mozgás)); a zavarodott játékos sem lép rá ([4.2.1](04_jatekciklus_es_parancsok.md#421-mozgás)), és a create monster sem tesz rá szörnyet. Minden felvételkor ISFOUND jelet kap ([8.9](#89-csomag)), a kötegből lerakott darab is viszi; ha ezután letették, a következő felvételkor „the scroll turns to dust as you pick it up” |
| 11 | food detection | 2 | 60 | ételek helye külön képernyőn („Your nose tingles and you smell food”, utána `--More--`); ha nincs: „your nose tingles” |
| 12 | teleportation | 5 | 165 | teleport(); csak akkor azonosítódik, ha más szobába került |
| 13 | enchant weapon | 8 | 150 | kézben lévő fegyver: ISCURSED le; 50% hplus++, 50% dplus++; az üzenetben a fegyver típusneve áll (pl. „your mace glows blue for a moment”); üres kéznél és ha a kézben nem fegyver van: „you feel a strange sense of loss” |
| 14 | create monster | 4 | 75 | new_monster(level, INITIAL) egy véletlen szomszéd mezőre, a megfelelők közül egyenletesen választva: járható (step_ok: ajtó, lépcső, tárgy is lehet), nem áll rajta szörny (az álcázott Xeroc sem, J41), és nem scare monster tekercs; az átlós sarokvágást nem nézi. A szörny alszik és nem kap tárgyat; nincs hely (vagy tele a szörnytábla, [1.4.1](01_adatmodell_es_flagek.md#141-táblák-és-listák)): „you hear a faint cry of anguish in the distance” |
| 15 | remove curse | 7 | 105 | páncél, a kézben tartott tárgy, két gyűrű ISCURSED le |
| 16 | aggravate monsters | 3 | 20 | minden szörny a szinten: runto (ISRUN, ISHELD le); „you hear a high pitched humming noise” |
| 17 | protect armor | 2 | 250 | viselt páncél ISPROT; páncél nélkül „you feel a strange sense of loss” |

**Automatikus azonosítás olvasáskor:** mindig: magic mapping, sleep és az öt identify tekercs. Feltétellel: hold monster, ha fagyasztott; food detection, ha volt étel; teleportation, ha más szobába került. **Soha:** monster confusion, enchant armor, scare monster, enchant weapon, create monster, remove curse, aggravate monsters, protect armor.

**Az olvasás menete** (`r`, [4.2.6](04_jatekciklus_es_parancsok.md#426-tárgyválasztás-listák-és-tárgyparancsok)): egy darab elfogy (a kézben tartott tekercsnél a kéz kiürül), utána a hatás, az automatikus azonosítás, végül azonnal `look(TRUE)`, még a szörnyek lépése (AFTER fázis) előtt, így a szomszédos szörnyek felébredhetnek, és ugyanabban a körben már léphetnek; ha a típus ezután sem ismert és nincs neve, a névkérdés ([8.2](#82-bájitalok-q)).

**Azonosító tekercsek:** maga a tekercs azonosítódik („this scroll is an identify … scroll”). Üres csomagnál (ha az elolvasott volt az utolsó tárgy, akkor is): „you don't have anything in your pack to identify”. Ezután addig kérdez, amíg a típusnak megfelelő tárgyat nem választ: rossz típusra „you must identify a <potion | scroll | weapon | suit of armor | ring, wand or staff>”, ESC-re „you must identify something”. Az ESC itt nem vonja vissza az `r`-t (a tekercs már elfogyott, az `a` az olvasást ismétli), de a számprefixes ismétlés véget ér (J27). Csak akkor lép ki eredmény nélkül, ha a játékos `*`-ot nyom és a szűrt lista üres. A kérdés az `a` ismétlésnél is mindig elhangzik. A kiválasztott tárgy ISKNOW-t kap, bájital/tekercs/gyűrű/pálca esetén a típusa is ismertté válik (az esetleges `c`-név törlődik), majd megjelenik a tárgy neve.

```
teleport():
  new_pos = find_floor(null, player)  // bármely nem fantom szoba; lehet ugyanaz a szoba, akár ugyanaz a mező is
  a régi mezőre a játékos után maradó jel
  ha más szobába került: leave_room + enter_room, különben look()
     // a leave_room folyosóról és labirintusból indulva nem rajzol és nem ébreszt
  player.pos = new_pos; follow_view_window() (3.5)
  ha new_pos a lépcső: seen_stairs = true (J40)
  if ISHELD: ISHELD le; flytrap_grip = 0
  bear_trap (no_move) = 0; futás/ismétlés megszakad; billentyűpuffer ürítése
```
Az érkezés mezőjén fekvő tárgyat a teleport nem veszi fel, a csapdát nem oldja ki.

> **C64-javítás (J39):** a magic mapping a látható szörny mezőjére nem rajzol, csak a szörny emlékét (`oldch`) frissíti, így a szörny a helyén látszik. *Eredetileg* szörnyérzékelés nélkül a térkép jele a látható szörnyre is felkerült: a folyosón, ajtón vagy lépcsőn álló, látható szörny eltűnt a képernyőről, amíg el nem lépett.

> **C64-javítás (J40):** ha a teleport a lépcsőre teszi a játékost, a lépcső látottnak számít (`seen_stairs`), mint amikor rálép ([4.2.1](04_jatekciklus_es_parancsok.md#421-mozgás)). *Eredetileg* nem: hallucináció alatt a lépcső, amelyen a játékos állt, a továbblépés után véletlen tárgyjelet kapott, mint a még nem látott lépcső.

> **C64-javítás (J41):** a create monster a szörnyes mezőt (F_MONST) kizárja, így az álcázott Xerocét is. *Eredetileg* a mező képernyőjelét nézte, és a tárgynak álcázott Xeroc mezője megfelelőnek számított: az új szörny ugyanarra a mezőre került, a tekercsnek (`?`) álcázott Xeroc mezőjén pedig a nem létező tekercs altípusát olvasta (NULL-mutató).

## 8.4 Fegyverek
A fegyvertípusok:

| # | név | esély | érték | kézben | dobva | megjegyzés |
|---|---|---|---|---|---|---|
| 0 | mace | 11 | 8 | 2x4 | 1x3 | |
| 1 | long sword | 11 | 15 | 3x4 | 1x2 | |
| 2 | short bow | 12 | 15 | 1x1 | 1x1 | kilövő |
| 3 | arrow | 12 | 1 | 1x1 | 2x3 | count rnd(8)+8, ISMANY, ISMISL, launch = bow |
| 4 | dagger | 8 | 3 | 1x6 | 1x4 | count rnd(4)+2, ISMISL |
| 5 | two handed sword | 10 | 75 | 4x4 | 1x2 | |
| 6 | dart | 12 | 2 | 1x1 | 1x3 | count rnd(8)+8, ISMANY, ISMISL |
| 7 | shuriken | 12 | 5 | 1x2 | 2x4 | count rnd(8)+8, ISMANY, ISMISL |
| 8 | spear | 12 | 5 | 2x3 | 1x6 | ISMISL |

```
init_weapon(weapon):  // minden létrehozáskor (8.1)
  hplus = dplus = 0
  count = a táblából (megjegyzés oszlop), a többinél 1
  ISMANY tárgyaknál és a daggernél group = új azonosító (a dagger nem ISMANY, mégis kötegel)
     // 1 bájt: olyan 1..255 közötti érték, amely egyetlen meglévő tárgynál sincs használatban, így két köteg sosem ütközik;
     // ilyen mindig van, mert legfeljebb MAX_ITEMS − 1 másik tárgy létezik, és MAX_ITEMS ≤ 255 (1.4.1)

csak véletlen generáláskor (new_item), az init_weapon után:
  roll = rnd(100)
  if roll < 10:  weapon.ISCURSED; weapon.hplus -= rnd(3)+1  // 10%: átkozott, negatív bónusz
  else if roll < 15: weapon.hplus += rnd(3)+1               // 5%: pozitív bónusz
```

## 8.5 Páncélok
A páncéltípusok:

| # | név | esély | érték | védelem |
|---|---|---|---|---|
| 0 | leather armor | 20 | 20 | 8 |
| 1 | ring mail | 15 | 25 | 7 |
| 2 | studded leather armor | 15 | 20 | 7 |
| 3 | scale mail | 13 | 30 | 6 |
| 4 | chain mail | 12 | 75 | 5 |
| 5 | splint mail | 10 | 80 | 4 |
| 6 | banded mail | 10 | 90 | 4 |
| 7 | plate mail | 5 | 150 | 3 |

```
init_armor(armor):  // minden létrehozáskor (8.1)
  armor.arm = base                                     // base: a típus védelme a táblából

csak véletlen generáláskor (new_item), az init_armor után:
  roll = rnd(100)
  if roll < 20: armor.ISCURSED; armor.arm += rnd(3)+1  // 20%: átkozott, rosszabb
  else if roll < 28: armor.arm -= rnd(3)+1             // 8%: jobb
```
Átkozott páncél nem vehető le; remove curse után levehető, a rossz érték marad.

## 8.6 Gyűrűk (`P` fel, `R` le)
| # | név | esély | étel/kör | érték | hatás |
| --- | --- | --- | --- | --- | --- |
| 0 | protection | 9 | +1 | 400 | páncél −arm, mentődobás + |
| 1 | add strength | 9 | +1 | 400 | a harcban és a státuszsoron az erő + mod; a tárolt erőt nem változtatja ([5.6](05_jatekos.md#56-erő), J42) |
| 2 | sustain strength | 5 | +1 | 280 | véd méreg/kígyó erővesztés ellen |
| 3 | searching | 10 | −3 | 420 | minden körben search() |
| 4 | see invisible | 10 | −5 | 310 | CANSEE |
| 5 | adornment | 1 | 0 | 10 | – |
| 6 | aggravate monster | 10 | 0 | 10 | mindig átkozott; felhúzáskor aggravate; új szörnyek ISRUN |
| 7 | dexterity | 8 | −3 | 440 | találat + arm, ha van kézben tartott tárgy (bármi, nem csak fegyver); üres kézzel és dobásnál nem ([7.1](07_harc.md#71-közelharci-találat)) |
| 8 | increase damage | 8 | −3 | 400 | sebzés + arm, ha van kézben tartott tárgy (bármi, nem csak fegyver); üres kézzel és dobásnál nem ([7.1](07_harc.md#71-közelharci-találat)) |
| 9 | regeneration | 4 | +2 | 460 | +1 HP/kör |
| 10 | slow digestion | 9 | −2 | 240 | 50%: −1 fogyás |
| 11 | teleportation | 5 | 0 | 30 | mindig átkozott; körönként rnd(50)==0 → teleport() |
| 12 | stealth | 7 | +1 | 470 | nem ébreszt |
| 13 | maintain armor | 5 | +1 | 380 | véd Aquator ellen |

```
init_ring(ring):
  if ring.which in {protection, add strength, dexterity, increase damage}:
     ring.arm = rnd(3); if ring.arm == 0: ring.arm = -1; ring.ISCURSED  // mod: +1, +2, vagy −1 és átkozott
  if ring.which in {aggravate, teleportation}: ring.ISCURSED
```
Két kéz (bal/jobb). Átkozott nem vehető le. A körönkénti hatások (searching, teleportation, regeneration; [4.1](04_jatekciklus_es_parancsok.md#41-fő-játékciklus), [5.3](05_jatekos.md#53-hp-regeneráció)) kezenként hatnak, két egyforma gyűrű kétszer; az üres körben (`waste_time`) a searching és a teleportation nem hat. A gyűrű ezektől nem azonosítódik, a teleport sem azonosítja.

## 8.7 Pálcák/botok (`z`)
| # | név | esély | érték | hatás |
| --- | --- | --- | --- | --- |
| 0 | light | 12 | 250 | szobában (ajtón állva is, a világos szobában is): DARK le, a szoba kirajzolódik (`enter_room`), „the room is lit by a shimmering <blue> light”; folyosón „the corridor glows and then fades” |
| 1 | invisibility | 6 | 5 | első szörny a sugár útjában: ISINVIS |
| 2 | lightning | 3 | 330 | fire_bolt "bolt" |
| 3 | fire | 3 | 330 | fire_bolt "flame" |
| 4 | cold | 3 | 330 | fire_bolt "ice" |
| 5 | polymorph | 15 | 310 | első szörny: `new_monster` a 26 típus közül egyenletesen (a régi típus is lehet), teljesen új statokkal és flagekkel – ezért **elalszik** (nincs ISRUN); tárgyait megtartja; csak akkor azonosítódik, ha az új szörny látható |
| 6 | magic missile | 10 | 170 | lövedék `*` jellel, a dobott tárgy mozgásával ([7.4](07_harc.md#74-hajítás-t): falig, ajtóig, szörnyig, J12); ha szörnyet ér és az !save_throw_magic: dobott támadás +100 találattal (így mindig talál; az elkerülés a mentődobáson múlik), sebzés 1d4 + 1 + add_dam[str] + kézben lévő fegyver dplus (a fegyver hplus-a is hozzáadódik); kézben tartott fegyver nélkül 1d4 + 1 + add_dam[str] (J9). A találat üzenete „you hit <szörny>” (a lövedék nem fegyver; változatok nélkül, 7.7). Egyébként „the missile vanishes with a puff of smoke” (J17); ha a szörny állt ellen, nem ébred fel |
| 7 | haste monster | 10 | 5 | első szörny: runto (ISRUN, ISHELD le, dest újra, [6.4](06_szornyek.md#64-ébresztés)); ha ISSLOW: le, különben ISHASTE |
| 8 | slow monster | 11 | 350 | első szörny: runto; ha ISHASTE: le, különben ISSLOW, és a szörny a következő körben lép (`turn` be, [6.6](06_szornyek.md#66-mozgás)) |
| 9 | drain life | 9 | 300 | ha hpt < 2: „you are too weak to use it”, nincs töltésfogyás. Célpontok: szobában a szoba összes szörnye; folyosón az **egész összefüggő folyosórendszer** szörnyei és az ahhoz tartozó ajtókon állók ([1.4.7](01_adatmodell_es_flagek.md#147-kijáratok-és-folyosók)); ajtón állva a szoba és a folyosó is. Ha nincs célpont: „you have a tingling feeling” (a töltés fogy). Ha van: `hpt /= 2`; minden célpont `hpt / n`-t veszít (a *maradék* hp-ból számolva), aki túléli, runto |
| 10 | nothing | 1 | 5 | – |
| 11 | teleport away | 6 | 340 | első szörny: find_floor(null, monster), de nem a játékos mezője; ISRUN, dest = játékos |
| 12 | teleport to | 6 | 50 | első szörny: a játékos melletti mezőre a lövés irányában (ez mindig szabad, mert a sugár azon át haladt, vagy maga a szörny áll ott); ISRUN, dest = játékos |
| 13 | cancellation | 5 | 280 | első szörny: ISCANC, ISINVIS le, xeroc álca le |

```
init_stick(stick):
  stick.arm (charges) = (stick.which == light) ? rnd(10)+10 : rnd(5)+3
  // sebzés (nem tárolt; bot vagy pálca az anyagából, 8.8): bot közelharcban 2x3, pálca 1x1; dobva mindkettő 1x1

zap():
  dir = ask_direction()             // 4.2.2: minden pálcánál, a tárgy előtt; ESC: nincs idő
  stick = ask_item(STICK)
  if stick.arm == 0: "nothing happens"; return TIME  // a pálca nem tűnik el
  hatás; stick.arm--
  "első szörny az útban": a keresés a játékostól indul dir irányba, és a nem járható jelnél (kőzet, rejtett folyosó, fal)
                          vagy az első szörnyön áll meg; az ajtón átmegy (az eredeti step_ok szerint)
                          (a szörny a mező F_MONST flagje szerint, így az álcázott Xeroc is megállítja, J12)
  ha a célpont Venus flytrap (invisibility/polymorph/teleport away/to/cancellation): player.ISHELD le; flytrap_grip = 0 (J4)
```
- Nem pálcára: „you can't zap with that!” (nem visz időt).
- Azonosítódik: light (folyosón is), magic missile, lightning/fire/cold mindig; polymorph, ha az új szörny látható. Nem azonosítódik: invisibility, haste/slow monster, drain life, nothing, teleport away/to, cancellation.
- Az invisibility, polymorph és cancellation nem ébreszti fel a szörnyet. A teleport away/to ISRUN-t ad, de a Hold monster okozta ISHELD-et nem törli.
- A polymorph után a szörny a táblában a helyén marad. *Eredetileg* a láncolt listából kivéve a lista elejére, a legújabbak közé került, így a következő körökben elsőként cselekedett; a sorrend csak azt dönti el, ki lép előbb egy körön belül, a játékban gyakorlatilag nem érzékelhető.

> **C64-javítás (J9):** *eredetileg* kézben tartott fegyver nélkül a magic missile nem sebzett (a lövedéknek csak dobott sebzése volt, ami csak kilövő fegyverrel érvényes, a kézi sebzése pedig üres), csak felébresztette a szörnyet. Most fegyver nélkül a fegyver bónuszai maradnak el, a lövedék alapsebzése (1d4 + 1 + add_dam[str]) megmarad.

## 8.8 Azonosítás és nevek
Játék indulásakor minden típus kap egy véletlen, a játék végéig rögzített „álnevet”, ismétlés nélkül. Az álnevek listái:

| | lista |
|---|---|
| **Bájital színek** (27, ebből 14 kell) | amber, aquamarine, black, blue, brown, clear, crimson, cyan, ecru, gold, green, grey, magenta, orange, pink, plaid, purple, red, silver, tan, tangerine, topaz, turquoise, vermilion, violet, white, yellow |
| **Gyűrű kövek** (26, ebből 14 kell) – a kő értéke hozzáadódik a gyűrű értékéhez | agate 25, alexandrite 40, amethyst 50, carnelian 40, diamond 300, emerald 300, germanium 225, granite 5, garnet 50, jade 150, kryptonite 300, lapis lazuli 50, moonstone 50, obsidian 15, onyx 60, opal 200, pearl 220, peridot 63, ruby 350, sapphire 285, stibotantalite 200, tiger eye 50, topaz 60, turquoise 70, taaffeite 300, zircon 80 |
| **Pálca – fém** (22) | aluminum, beryllium, bone, brass, bronze, copper, electrum, gold, iron, lead, magnesium, mercury, nickel, pewter, platinum, steel, silver, silicon, tin, titanium, tungsten, zinc |
| **Bot – fa** (33) | avocado wood, balsa, bamboo, banyan, birch, cedar, cherry, cinnibar, cypress, dogwood, driftwood, ebony, elm, eucalyptus, fall, hemlock, holly, ironwood, kukui wood, mahogany, manzanita, maple, oaken, persimmon wood, pecan, pine, poplar, redwood, rosewood, spruce, teak, walnut, zebrawood |

A pálcaanyagok egy közös listát alkotnak: előbb a 22 fém, utána a 33 fa. Az index mutatja, hogy az adott pálcatípus pálca (fém) vagy bot (fa).

**Tekercsfelirat-szótagok** (146):
```
a ab ag aks ala an app arg arze ash bek bie bit bjor blu bot bu byt comp con cos cre dalf dan den do e eep el eng er ere erk esh evs fa fid fri fu gan gar glen gop gre ha hyd i ing ip ish it ite iv jo kho kli klis la lech mar me mi mic mik mon mung mur nej nelg nep ner nes nih nin o od ood org orn ox oxy pay ple plu po pot prok re rea rhov ri ro rog rok rol sa san sat sef seh shu ski sna sne snik sno so sol sri sta sun ta tab tem ther ti tox trol tue turs u ulk um un uni ur val viv vly vom wah wed werg wex whon wun xo y yot yu zant zeb zim zok zon zum
```

```
init_materials():  // pálcatípusonként egy anyag, ismétlés nélkül; index a közös anyaglistába
  for each stick type:
    loop:
      if rnd(2) == 0: index = rnd(22)          // fém: pálca (wand)
      else:           index = 22 + rnd(33)     // fa: bot (staff)
      if unused: anyag = index; break
  // bot (staff), ha index >= 22; ebből jön a név és a közelharci sebzés (8.7)

init_names():  // játék elején
  loop:
    scroll_title_seed = RN                       // 16 bit, a GameState-ben
    a 18 felirat egyszer előáll, mindegyik szövegéből egy 16 bites ujjlenyomat
    if nincs két egyforma ujjlenyomat: break     // szinte mindig elsőre
  // a szöveget kell vizsgálni, nem a szótagokat: két különböző szótagsor is adhat egyforma feliratot (o + od = ood);
  // ha két különböző felirat ujjlenyomata egyezik, az újrasorsolás fölösleges, de ártalmatlan

get_scroll_title(which):  // minden kiíráskor; saját álvéletlen-generátor, nem az RN
  állapot = scroll_title_seed XOR (which × 0x9E37)  // a szorzó páratlan, így altípusonként más kezdőállapot jön ki
  dobás(n): az állapot 16 bites xorshifttel (<< 7, >> 9, << 8) lép, az eredmény állapot mod n
            // a 0 állapot 0 marad: ekkor minden dobás 0, és a felirat „a a”, ez is érvényes
  rnd(3)+2 szó, mindegyik rnd(3)+1 szótagból a fenti szótagok közül
  ha a következő szótag a 30 karaktert túllépné (a szó első szótagja az előtte álló szóközzel együtt): a felirat itt véget ér
```
A feliratok nem tárolódnak, csak a `scroll_title_seed`; ugyanabból az értékből mindig ugyanaz a 18 felirat jön ki, így a mentés után is. A feliratgenerátor saját állapottal fut, ezért a kiírás nem hívja az RN-t ([10.9](10_platform.md#109-fejlesztői-build-és-determinizmus)). A színek és a kövek a táblájukba, az anyagok a közös anyaglistába mutató indexek.

> **C64-eltérés (E19):** a szótagok az eredetiéi (az eredeti listában a „nes” kétszer szerepel, itt egyszer, így 146). A felirat legfeljebb 30 karakter (az eredetiben 40); ha egy szótag nem fér el, az egész felirat véget ér, nem csak az adott szó, így üres szó és dupla szóköz nem keletkezik. A feliratok egy játékon belül mind különbözők (az eredeti ezt nem ellenőrizte), és nem tárolódnak.

**Tárgynevek** – a név mindig kisbetűvel kezdődik, a csomaglistában is („a) a blue potion”); üzenet elején a nagybetűt az üzenetsáv adja ([3.4](03_latoter_es_megjelenites.md#34-üzenetsor)):
| állapot | bájital / gyűrű / pálca | tekercs |
|---|---|---|
| ismert | `a potion of healing (blue)`, `2 potions of …`; gyűrűnél `a ring of protection [+1] (ruby)`; pálcánál `a wand of light [5 charges] (iron)` | `a scroll of identify potion` |
| elnevezett (`c`) | `a potion called <név> (blue)`, `2 potions called <név> (blue)`; gyűrűnél `a ring called <név> (ruby)`, pálcánál `a wand called <név> (iron)`; az azonosított tárgy modja és töltése itt is a név után áll, mint az ismert típusnál | `a scroll called <név>` |
| ismeretlen | `a blue potion`, `an amber potion`, `2 blue potions` | `a scroll titled 'zok bie'` |

Fegyver: `a mace`, `an arrow`, azonosítva `a +1,+1 mace`, `a +0,+0 arrow`, köteg: `25 +0,+0 arrows`; címkével (`c`) `a +1,+1 mace called <címke>`. Páncél: `ring mail`, azonosítva `+1 ring mail [protection 4]` (a szám `10 − arm`, az előjeles szám `alap − arm`); címkével `ring mail called <címke>`. Étel: `some food` / `3 rations of food`, gyümölcs (a `fruit` opció, [4.2.5](04_jatekciklus_es_parancsok.md#425-rendszer)) `a slime-mold` / `2 slime-molds`. Arany: `25 Gold pieces`. Amulett: `the Amulet of Yendor`. A használatban lévő tárgy neve után utótag áll: `(weapon in hand)`, `(being worn)`, `(on left hand)` / `(on right hand)`. A név része, így a listákban és az üzenetekben is látszik, kivéve a `)`, `]` és `=` üzenetét ([4.2.4](04_jatekciklus_es_parancsok.md#424-információ-mind-)). A `w` és a `W` üzenetében a név a felvétel előtt készül, a `T` és az `R` üzenetében a levétel után, így ezekben sincs utótag. A `P` üzenetében a felhúzás után, így abban van: „you are now wearing a ruby ring (on left hand) (f)”.

- **Névelő:** `an`, ha a névelő utáni első karakter magánhangzó (`a e i o u`), különben `a`. Az ismert és az elnevezett bájital, gyűrű és pálca, valamint a tekercs ezért mindig `a`-t kap, és az azonosított fegyver is, mert a bónusza előjellel kezdődik. A páncélnak nincs névelője.
- Fegyver/páncél bónusza, pálca töltése, gyűrű modja csak ISKNOW esetén látszik.

> **C64-javítás (J17):** *eredetileg* a fegyver névelője a fegyver nevéből jött, akkor is, ha előtte a bónusz állt: „An +0,+0 arrow”.

> **C64-eltérés (E24):** *eredetileg* a név a listákban és az üzenet elején nagybetűvel kezdődött („a) A blue potion”). Itt mindig kisbetűvel kezdődik: az üzenet elejét az üzenetsáv teszi nagybetűssé, a listasor a kisbetűs alakot mutatja. Az álnév zárójele előtt is szóköz áll („a potion of healing (blue)”); *eredetileg* szóköz nélkül következett („A potion of healing(blue)”).

**Mágikus tárgy** (magic detection, nymph): potion, scroll, stick, ring, amulet mindig; páncél ha ISPROT vagy módosított (`arm != base`); fegyver ha `hplus != 0 or dplus != 0`.

## 8.9 Csomag
```
pick_up(item):
  if GOLD: gold += item.arm; "you found %d gold pieces"; remove; return  // nem kerül a csomagba
  if item is scare monster and item.ISFOUND: "the scroll turns to dust as you pick it up"; remove; return
  // helyszámlálás: inpack = a csomag DARABSZÁMA, kivéve a csoportos (group) fegyvereket
  //   – 3 egyforma bájital 3 helyet foglal; egy 25-ös nyílköteg 1 helyet
  if inpack + 1 > MAX_PACK (23) (köteghez csatolásnál nem számít bele):
     "there's no room in your pack"; "you moved onto <név>"; return    // a tárgy a padlón marad
  merge:
    POTION/SCROLL/FOOD azonos which → count++
    fegyver azonos which és group → count += item.count
  else: új bejegyzés, item.packch = legkisebb szabad betű 'a'..'z'; a többi betű nem csúszik
        a csomag típus szerint rendezett: az új tárgy az utolsó azonos altípusú után kerül, ha nincs ilyen,
        az utolsó azonos típusú után, ha az sincs, a csomag végére
  item.ISFOUND = true
  "you now have <név> (<betű>)"         // köteghez csatolásnál a köteg neve és betűje
```
A felvett tárgy (az arany és a porrá váló scare monster is, és üres csomagnál is, J28) kikerül a padlón lévő tárgyak listájából, minden szörny, amelyik rá tartott, a játékost veszi célba ([6.5](06_szornyek.md#65-célpont)), és a mező jele visszaáll: `PASSAGE`, ha a mezőn F_PASS van (folyosó és labirintus), különben `FLOOR`. *Eredetileg* ezt a `roomin` döntötte el: folyosó-mezőn a folyosórendszer szobáját adja, amelyiknek ISGONE flagje van, ezért `PASSAGE`. Az F_PASS flag ugyanezt adja. Ha a csomag tele van, a tárgy és a jele a helyén marad.

> **C64-javítás (J28):** üres csomagnál is ugyanúgy megy a felvétel: a tárgy lekerül a padlóról. *Eredetileg* üres csomagnál a felvétel kihagyta a helyellenőrzést (`pack_room`), és vele a tárgy levételét a padlóról: a tárgy a padlón lévő tárgyak listájában maradt, a jele a térképen, és mivel a két lista ugyanazzal a mutatóval láncol, a csomag listája a padlón utána következő tárgyakkal folytatódott. Ez csak akkor jöhetett elő, ha a játékos mindent lerakott, mert tárgyakkal kezd.

Lerakás (`d`): csak ha a mező FLOOR vagy PASSAGE (különben „there is something there already”, a tárgyat nem is kérdezi, és nem visz időt); az Amulett is lerakható. Bájital-, tekercs- és ételkötegből egy darab kerül le, a köteg darabolódik; a fegyverköteg (nyíl, dart, shuriken, tőr) egészben kerül le. Ha a lerakás egy köteg darabolásával jár, és a tárgytábla teljesen tele van: „there's no room for that”, nem visz időt ([1.4.1](01_adatmodell_es_flagek.md#141-táblák-és-listák)). Használatban lévő tárgynál: átkozottra „you can't. It appears to be cursed” (időbe kerül, a tárgy marad); különben a lerakás előbb leveszi. A kézben tartott tárgynál a kéz kiürül, akkor is, ha a kötegből csak egy darab kerül le; a viselt páncél `waste_time`-mal kerül le ([4.2.3](04_jatekciklus_es_parancsok.md#423-tárgyak)); a gyűrű a levétel hatásával, mint az `R`-nél ([4.2.6](04_jatekciklus_es_parancsok.md#426-tárgyválasztás-listák-és-tárgyparancsok)). A tárgytábla ellenőrzése a levétel előtt történik, mint a dobásnál ([7.4](07_harc.md#74-hajítás-t)): ha a darabolásnak nincs helye, a tárgy használatban marad.

A csomag a tárgytábla rekordjainak láncolt listája ([1.4.1](01_adatmodell_es_flagek.md#141-táblák-és-listák)); a 23-as `MAX_PACK` korlát a darabszámra vonatkozik, nem a rekordokra. Felvételkor és összevonáskor a felvett rekord felszabadul, ha a köteghez csatolódott. A betűket nem tárolja külön tábla: a szabad betű a csomag tárgyainak betűiből adódik. *Eredetileg* a nem kötegelő, azonos altípusú tárgy (pl. egy második ring mail) az első ilyen után került, nem az utolsó után; a különbség csak a csomaglista sorrendjében látszik.

## 8.10 Arany, Amulett, Étel
- Arany: `arm` = mennyiség; nem foglal csomaghelyet. A szoba berendezésekor lerakott arany ROOMGOLD jelzőt kap ([2.7](02_szintgeneralas.md#27-arany-és-kezdő-szörnyek-szobánként-nem-fantom-szoba)), ezt őrzi a kapzsi szörny ([6.4](06_szornyek.md#64-ébresztés), E23).
- Amulett: `,`; az `AMULET_LEVEL` (26.) szinttől generálódik ([2.8](02_szintgeneralas.md#28-tárgyak-put_things)); amíg a játékos csomagjában van (`has_amulet`), felfelé lépcsőzés engedélyezett, és az éhség alapfogyása 0. Lerakható, eldobható, és a nimfa is ellophatja (mágikus tárgy). Ha elvész, a 26. mélységtől minden új szinten újra generálódik, amíg nincs a játékosnál.

  > **C64-javítás (J29):** a `has_amulet` nem külön jelző, hanem a csomagból adódik: igaz, ha a csomagban van amulett. *Eredetileg* jelző volt, amelyet a felvétel beállított és a lerakás törölt, de az eldobás és a nimfa lopása nem. Ilyenkor a játékos amulett nélkül is felmehetett a lépcsőn és nyerhetett, a mély szinteken pedig új amulett sem keletkezett. A lopással az amulett végleg elvész, így itt a lopás ára az, hogy a játékosnak a 26. mélységig vissza kell mennie egy újért.
- Étel: két fajta: food ration (90%) és gyümölcs (10%, alapnév „slime-mold”) Mindig 1 darab generálódik.
