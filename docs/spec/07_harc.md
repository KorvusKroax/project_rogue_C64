# 7. Harc

## 7.1 Közelharci találat
```
attack(attacker, defender, weapon /*közelharcban a kézben tartott tárgy; null = üres kéz*/, thrown):
  hit_bonus = (weapon ? weapon.hplus : 0) + str_plus[attacker.str]   // szörnynél 0
            + (player, weapon kézben, !thrown ? sum(dexterity rings.arm) : 0)
  if !defender.ISRUN: hit_bonus += 4                 // alvó/fogva tartott szörny – és alvó, ájult, fagyott játékos is (1.2.1, J1)
  required = (20 - attacker.lvl) - defender_armor    // ennyit kell legalább dobni a találathoz; 16 bites előjeles
  did_hit = false
  for each segment in damage_string:
    if rnd(20) + hit_bonus >= required:
       dmg = ROLL(segment) + (weapon ? weapon.dplus : 0) + add_dam[attacker.str]
             + (player, weapon kézben, !thrown ? sum(increase damage rings.arm) : 0)
       defender.hpt -= max(dmg, 0)
       did_hit = true
  // a szegmensek után, támadásonként egyszer
  if !did_hit:
     if a Venus flytrap támad: hpt -= flytrap_grip; if hpt <= 0: halál   // ISCANC mellett is (6.7); a max_hit_this_fight-ba nem számít
     miss-üzenet (7.7); return
  hit-üzenet (7.7)
  játékos támad: CANHUH; if defender.hpt <= 0: kill_monster (6.8)
  szörny támad:  if hpt <= 0: halál; különben a speciális támadás (6.7, ha nincs ISCANC)
```
- A regen-számláló ([5.3](05_jatekos.md#53-hp-regeneráció)) minden harci forduló elején nullázódik, és a számprefixes ismétlés is megszakad ([4.2.5](04_jatekciklus_es_parancsok.md#425-rendszer)), akár a játékos, akár a szörny támad, találattól függetlenül.
- Védő páncél: játékosnál `player_armor()` ([5.5](05_jatekos.md#55-effektív-páncél-védekezéskor)), szörnynél `monster.arm`.
- Játékos támad: a szörny azonnal ISRUN-t kap és ISHELD-je törlődik (ezért a +4 gyakorlatilag nem érvényesül).
- Játékos támad: az erő a gyűrűkkel együtt számolt `player_str()` ([5.6](05_jatekos.md#56-erő), J42); a dobásnál és a varázslövedéknél is.
- Szörny támad: `weapon = null`, `str = 10` → `str_plus = 0`, `add_dam = 0`.
- A játékos közelharcának sebzés-stringje a kézben tartott tárgyé ([4.2.6](04_jatekciklus_es_parancsok.md#426-tárgyválasztás-listák-és-tárgyparancsok)): fegyvernél a típus kézi sebzése ([8.4](08_targyak.md#84-fegyverek)), botnál 2x3, pálcánál 1x1 ([8.7](08_targyak.md#87-pálcákbotok-z)), minden más tárgynál 0x0, így a találat csak a bónuszokat sebzi (16-os erőnél `add_dam` = 1). Üres kézzel `player.dmg` ("1x4"); szörnynél `monster.dmg` szegmensenként.
- A `hplus` és a `dplus` csak fegyvernél számít, minden más tárgynál 0; a tárgyrekordban a helyükön más adat áll ([1.4.6](01_adatmodell_es_flagek.md#146-tárgyrekord)).
- CANHUH: sikeres játékos-ütésnél (közelharc vagy dobott tárgy, [7.4](#74-hajítás-t); a játékos sugara is, [7.6](#76-elemi-sugár-lightning--fire--cold-pálca-sárkánytűz)) a szörny ISHUH-t kap, CANHUH törlődik, „your hands stop glowing <red>”; utána, ha a szörny nem halt meg és a játékos nem vak, „<szörny> appears confused” ([7.7](#77-harci-üzenetek)).
- Xeroc leleplezés ([6.7](06_szornyek.md#67-speciális-támadások-sikeres-találat-után-ha-nincs-iscanc)): ha a játékos nem vak, a játékos közelharci támadása csak leleplezi (sebzés nincs, a kör eltelik), a xeroc támadása pedig üzenet nélkül leplezi le, és normálisan lefut.

## 7.2 Fight (`f`) leállása
Lásd [4.2.2](04_jatekciklus_es_parancsok.md#422-harc-és-célzás): célpont halála/eltűnése/elmozdulása, más szörny támadása, vagy (nem kamikaze) `hpt <= max_hit_this_fight` (az eddigi legnagyobb egyszeri sebzés ebben a harcban).

## 7.3 Mentődobások
```
save_magic(who):  rnd(20)+1 >= 17 - who.lvl/2 - (player ? sum(protection rings.arm) : 0)
save_poison():    rnd(20)+1 >= 14 - player.lvl/2
```

## 7.4 Hajítás (`t`)
```
throw():
  dir = ask_direction()                                                  // ESC: nincs idő
  if ISHUH and rnd(5) == 0: dir = random of 8 (nem (0,0))
  chosen = ask_item("which object do you want to throw? (* for list)")   // * lista csak fegyver; bármit elfogad; ESC: nincs idő
  if chosen.count > 1 and nincs szabad tárgyhely: "there's no room for that"; return NO TIME  // 1.4.1; a levétel előtt
  if chosen in use:
     if chosen.ISCURSED: "you can't. It appears to be cursed"; return TIME
     unequip(chosen)                                                     // fegyver le; páncél le (waste_time, 4.2.3); gyűrű le hatással együtt
  missile = (chosen.count > 1) ? split_one(chosen) : remove_from_pack(chosen)  // köteg: csak egy darab repül
  pos = player.pos                                                       // a tárgy aktuális helye repülés közben
  loop:
    next = pos + dir
    if not walkable(next) or next is DOOR or monster at next: break  // nem járható: kőzet, fal; "monster at": a mező F_MONST flagje (J12)
    pos = next; animate(pos)                                             // lent: Animáció
  // a tárgy a megállító mezőn (kőzet, fal, ajtó vagy szörny) áll meg, a drop_near onnan keres helyet
  if monster at next:
     a számprefixes ismétlés megszakad (4.2.5), a regen-számláló nullázódik (5.3)
     monster.ISRUN = true; monster.ISHELD = false           // a támadás előtt, ezért az alvó szörnyre sem jár a +4 (7.1)
     if xeroc álcázott és a játékos nem vak: leleplezés (6.7), "wait! That's a xeroc!"   // hallucinálva "heavy! That's a nasty critter!"; a dobás ettől még lefut
     if throw_attack(missile, monster):
        "the <fegyvertípus> hits <szörny>"                  // nem fegyvernél "you hit <szörny>"; változatok nélkül (7.7)
        CANHUH (7.1); if monster.hpt <= 0: kill_monster (6.8)
        a missile elfogy (a címkéje felszabadul, 1.4.1); return TIME
     "the <fegyvertípus> misses <szörny>"                   // nem fegyvernél "you missed <szörny>"
  drop_near(missile, next)
  return TIME

throw_attack(missile, monster):
  if missile is arrow and cur_weapon is its launcher (bow):
       dice = missile.hurldmg (2x3); hit_bonus = missile.hplus + bow.hplus; dmg_bonus = missile.dplus + bow.dplus
  else if missile is arrow: dice = missile.damage (1x1); hit_bonus = missile.hplus; dmg_bonus = missile.dplus
  else if missile is weapon: dice = missile.hurldmg; hit_bonus = missile.hplus; dmg_bonus = missile.dplus
  else: dice = a kézi sebzése (7.1): bot 2x3, pálca 1x1, minden más 0x0; hit_bonus = dmg_bonus = 0
  roll = rnd(20) + hit_bonus + str_plus[str]
  hit if roll >= (20 - player.lvl) - monster.arm
  dmg = ROLL(dice) + dmg_bonus + add_dam[str]  // gyűrűk (dex/dmg) NEM számítanak; levonás: max(dmg, 0)

drop_near(item, center):
  free_cells = center 3×3 környezetéből azok a mezők, amelyek MAP-karaktere FLOOR vagy PASSAGE
               (tehát nincs rajta tárgy), a játékos mezője kivételével
               // a szörny mezője is lehet: a tárgy a szörny alá kerül, és a szörny elmozdulásakor látszik
  if free_cells: item.pos = free_cells[rnd(len(free_cells))] else "the <név> vanishes as it hits the ground"
  // <név>: fegyvernél a fegyvertípus neve (pl. "dagger"), más tárgynál a kategória neve
  //        ("potion", "scroll", "food", "armor", "ring", "wand"/"staff", "amulet") (J8)
```
- A nem fegyver tárgy dobva is a kézi sebzésével sebez: a tárgyaknak nincs kilövőjük, így a dobás nem a dobott sebzést (`hurldmg`) használja, hanem a kézit, mint az eredetiben.
- **Animáció:** a repülő tárgy jele (a kategória jele, [8.1](08_targyak.md#81-generálás)) lépésenként közvetlenül a videomemóriába kerül, a SCREEN réteg nem változik; a következő lépés előtt a mező a SCREEN-ből áll vissza. Előtte a függő változások (pl. a páncél levételének üres köre alatt) a `show_map_changes`-szel kikerülnek a képernyőre. Csak az a lépés rajzolódik és vár ([10.6](10_platform.md#106-időzítés)), amelynek mezője látható (vakon egyik sem), a nézőablakban van ([3.5](03_latoter_es_megjelenites.md#35-nézőablak-görgetés)), és nem az üzenetsáv által takart sorban ([3.4](03_latoter_es_megjelenites.md#34-üzenetsor)). Számprefixes ismétlés alatt `jump_to_run_end` mellett nincs animáció, mert a térkép sem frissül.

> **C64-javítás (J12):** a repülés a mező F_MONST flagjét nézi ([1.4.5](01_adatmodell_es_flagek.md#145-térképrétegek)), ezért az álcázott Xeroc megállítja a dobott tárgyat, és a dobás eltalálhatja („wait! That's a xeroc!”, utána a normál dobott támadás). Ugyanez igaz a varázslövedékre és az „első szörnyig” haladó pálcákra ([8.7](08_targyak.md#87-pálcákbotok-z)). *Eredetileg* a repülés a képernyőjelet nézte: a tárgynak álcázott Xeroc jele járható volt, ezért a dobott tárgy, a lövedék és a pálca hatása áthaladt rajta.

> **C64-javítás (J8):** *eredetileg* a „vanishes” üzenet nevét mindig a fegyvertáblából vette (`weap_info[item.which]`), így pl. egy eldobott bájital (which = 3) „the arrow vanishes …” üzenetet adott.

## 7.5 Csapda-támadás (nyíl/dart)
```
trap_hit(eff_lvl): rnd(20) + 1 >= (20 - eff_lvl) - player_armor()   // 5.5: viselt páncél + védelem-gyűrű (J10)
arrow: trap_hit(player.lvl - 1) → hpt -= ROLL(1,6) "oh no! An arrow shot you" (halál: "an arrow killed you")
       különben: egy +0,+0-s, azonosítatlan nyílvessző a játékos köré esik (drop_near(arrow, player.pos), 7.4), üzenet nélkül;
                 "an arrow shoots past you"
                 // ha nincs helye, csendben elvész; ha betelt a tárgytábla (1.4.1), nem jön létre, az üzenet akkor is megjelenik
dart:  trap_hit(player.lvl + 1) → hpt -= ROLL(1,4); if !sustain and !save_poison(): chg_str(-1)
       "a small dart just hit you in the shoulder"
       különben "a small dart whizzes by your ear and vanishes"
```

**Eltérés az eredetitől (a nyílvessző helye):** a csapda a lépés után sül el, a játékos már a csapdán áll, ezért a nyílvessző az ő mezője köré esik. *Eredetileg* a csapda még a lépés előtt sült el, így a nyílvessző a játékos előző mezője köré esett (arra a mezőre és a csapdára nem).

> **C64-javítás (J10):** a csapda találati dobása a játékos tényleges páncélja ellen megy. *Eredetileg* a védekező érték mindig a játékos alap 10-es páncélja volt (`pstats.s_arm`), a viselt páncél és a védelem-gyűrű nem számított.

## 7.6 Elemi sugár (lightning / fire / cold pálca, sárkánytűz)
```
fire_bolt(origin, dir, name /* "bolt" | "flame" | "ice" */):
  pos = origin; steps = 0                                      // pos: a sugár feje; steps: megtett lépések (max. 6)
  can_hit_hero = (origin != player)                            // a játékos saját sugara először csak szörnyet érhet
  changed = false; used = false                                // used: a sugár már eltalált valakit
  while steps < 6 and !used:
    pos += dir
    if MAP[pos] is WALL/ROCK or (DOOR and pos != player.pos):  // visszapattanás
       if !changed: can_hit_hero = !can_hit_hero
       changed = false
       dir = -dir                                              // teljes megfordulás (mindkét tengely), átlósnál is
       "the <name> bounces"                                    // pos a falon marad, a következő pos += dir visszahozza;
       continue                                                // a pattanás NEM számít a 6 lépésbe
    steps++
    if !can_hit_hero and monster at pos:
       can_hit_hero = true; changed = !changed
       if !save_throw_magic(monster):
          used = true
          if name == "flame" and monster is 'D': "the flame bounces off the dragon" (nincs sebzés)
          else: hit_monster(dobott fegyverként: 6x6 sebzés, +100 találat)  // így mindig talál (az elkerülés a mentődobás); J6: kié a támadás
       else:
          if origin == player: runto(monster)
          "the <name> whizzes past <monster>"
    else if can_hit_hero and pos == player.pos:
       can_hit_hero = false; changed = !changed
       if !save_magic(): hpt -= ROLL(6,6); used = true; "you are hit by the <name>"
            halál: death(origin == player ? "bolt" : a kilövő szörny)
       else: "the <name> whizzes by you"
    rajz: '-' '|' '/' '\' az iránytól függően
  a sugár útját visszarajzolja az eredeti mezőkre
```
A sugár egy körben legfeljebb egyszer hat valakire, utána a „cél” felváltva szörny/játékos. A játékos sugara csak visszapattanás után találhatja el a játékost; a sárkányé először a játékost.
- A pattanás a képernyőjel alapján történik: ' ' (kő, rejtett folyosó), `|`, `-` és ajtó.
- A **játékos** sugara a szörnyet a játékos dobott támadásaként éri (`fight`): a szörny felébred (runto), az álcázott xeroc lelepleződik ([7.1](#71-közelharci-találat)), a játékos erő-bónusza számít, a CANHUH hatás elsül, a szörny halálakor a játékos kapja az XP-t. Üzenet: „the <bolt|flame|ice> hits <szörny>”. A számprefixes ismétlést csak ez a lefutott találat szakítja meg ([4.2.5](04_jatekciklus_es_parancsok.md#425-rendszer)); ha a szörny ellenáll („whizzes past”), vagy a visszapattant sugár a játékost éri, az ismétlés folytatódik.
- A **sárkány** (vagy bármely szörny) sugara egy szörnyet erő-bónusz nélkül (`str_plus`/`add_dam` = 0, mint a szörnyek támadásainál, [7.1](#71-közelharci-találat)) talál. A szörny ugyanúgy felébred (runto), és az álcázott xeroc lelepleződik, mint a játékos sugaránál; a CANHUH viszont nem sül el. Ha a szörny meghal, senki nem kap XP-t, és szintlépés-ellenőrzés sincs; a „you have defeated” helyett véletlenszerűen „<szörny> dies” vagy „<szörny> is burnt to a crisp” jelenik meg (a név a 7.7 szerint), a tárgyak leesése a szokásos ([6.8](06_szornyek.md#68-szörny-halála)). Szörnyet a játékoson kívül csak a sárkány lángja ölhet meg, ezért a szöveg mindig a lángra illik.
- **Animáció:** előtte a függő változások (a játékos lépése, a már lépett szörnyek) a `show_map_changes`-szel kikerülnek a képernyőre, mert a sárkánytűz a szörnyek körében, a játékos lépése után jön. A sugár jelei közvetlenül a videomemóriába kerülnek, a SCREEN réteg nem változik; a hatások (sebzés, halál, leeső tárgyak) a szokásos módon a SCREEN-be íródnak, és a végén a sugár útja a SCREEN-ből áll vissza, így már a hatások utáni állapotot mutatja. Az időzítés a [10.6](10_platform.md#106-időzítés) szerint; a nézőablakon kívüli és az üzenetsáv által takart lépések nem rajzolódnak, `jump_to_run_end` melletti ismétléskor nincs animáció ([3.5](03_latoter_es_megjelenites.md#35-nézőablak-görgetés)).

> **C64-javítás (J6):** *eredetileg* minden szörnyet érő sugár a játékos támadásaként futott le, akkor is, ha a sárkány visszapattant lángja talált el egy másik szörnyet: ilyenkor is a játékos erő-bónusza számított, a CANHUH elsült, a játékos kapta az XP-t, és „you have defeated <szörny>” jelent meg.

## 7.7 Harci üzenetek
```
név(monster):  // set_mname
  if !see_monst(monster) and !SEEMONST: return "something"
  if ISHALU: típus = a SCREEN-en a szörny mezőjén álló nagybetű (az inverz is betű);
             ha ott nem nagybetű áll (pl. az álcázott xeroc tárgyjele): véletlen típus
             return "the " + típus.name
  return "the " + monster.name

hit(támadó, célpont):  // támadó/célpont: null = "you"
  if to_death: nincs üzenet  // 'f'-harc közben csend
  verb = h_names[rnd(4) + (támadó == null ? 0 : 4)]
  üzenet: Támadó(nagybetűvel) + verb + célpont
miss(...): ugyanígy m_names-szel

h_names = [" scored an excellent hit on ", " hit ", " have injured ", " swing and hit ",  // you …
           " scored an excellent hit on ", " hit ", " has injured ", " swings and hits "]  // a szörny …
m_names = [" miss", " swing and miss", " barely miss", " don't hit",  // you …
           " misses", " swings and misses", " barely misses", " doesn't hit"]  // a szörny …
```
Példák: „You swing and hit the orc”, „The orc barely misses you”.

- **Dobott tárgy:** találat: „the <fegyver> hits <szörny>” (nem fegyvernél „you hit <szörny>”); mellé: „the <fegyver> misses <szörny>” / „you missed <szörny>”.
- **Xeroc leleplezése:** „wait! That's a xeroc!” (hallucinálva: „heavy! That's a nasty critter!”), csak a játékos támadásakor; a xeroc támadása üzenet nélkül leplezi le.
- **Monster confusion:** sikeres ütés után „your hands stop glowing <red>” (hallucinálva véletlen szín), majd „<szörny> appears confused”, ha a szörny nem halt meg és a játékos nem vak.
- **Halál:** „you have defeated <szörny>”.
- Az Ice monster találata nem ír „hits you”-t, csak „you are frozen by ” + név(m), pl. „you are frozen by the ice monster” (J17; az eredetiben „by the the ice monster” volt, [6.7](06_szornyek.md#67-speciális-támadások-sikeres-találat-után-ha-nincs-iscanc)). A hibázása sem ír üzenetet, és ISCANC mellett a találata sem, mert a fagyasztás elmarad.
