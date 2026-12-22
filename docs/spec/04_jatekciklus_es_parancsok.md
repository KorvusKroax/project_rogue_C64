# 4. Játékciklus és parancsok

## 4.1 Fő játékciklus

```
új játék (0.1):
  init_identification_tables()  // 8.8
  init_player()                 // 5.1
  level = 1; new_level()
  loop: command()               // a játék végéig (halál, győzelem, kilépés, mentés), utána címképernyő

command():  // egy kör
  // BEFORE fázis
  wander_daemon()                // 6.2 (swander, rollwand): a vándorló időzítője és dobása
  if ISHALU: hallucination_redraw()
  actions = (player ISHASTE) ? 2 : 1
  repeat actions:
    look(wakeup=true)            // látótér frissítés + szomszédok ébresztése (3.1, 6.4)
    update_status(); draw()
    if turns_unable_to_act > 0:  // alszik / ájult / fagyott
       next_command = '.'        // pihenésnek számít; a futás, az ismétlés és az 'f'-harc szünetel, ébredés után folytatódik
       if --turns_unable_to_act == 0: player.ISRUN = true; "you can move again"
    else:
       next_command = futás/ismétlés/to_death esetén az előző, különben get_command()
    took_time = execute(next_command)
    if not took_time: actions++  // ingyenes parancs: nem fogy az akció
    ha a lépés tárgyra vitt: pick_up
  // AFTER fázis
  move_monsters()                // 6.6 (runners)
  player_regen()                 // 5.3 (doctor)
  hunger()                       // 5.4 (stomach)
  AFTER-időzítők ketyegése (4.1.1)
  for hand in LEFT, RIGHT:       // gyűrűk (8.6)
    if searching gyűrű: search()
    else if teleportation gyűrű and rnd(50) == 0: teleport()
```
A `waste_time()` ([4.2.3](#423-tárgyak)) a BEFORE és AFTER fázis démonjait/időzítőit futtatja le még egyszer, játékos-akció nélkül.

A démonok és időzítők az eredetiben egy általános démon/fuse-listában vannak. C64-en elég egy rögzített sorrendű hívássor és időzítőnként egy számláló (`GameState.timers`). Az időzítők az AFTER fázisban ketyegnek; ha több is lejár, a 4.1.1 táblázat sorrendjében futnak le. A vándorló szörny időzítője (`wander_timer`) a démonjának része, a BEFORE fázisban fogy; az eredeti két, különböző fázisban ketyegő időzítőjével azonos ütemben ([6.2](06_szornyek.md#62-generálás)) (az eredetiben a démonlista-helyek sorrendje döntött, ami csak az üzenetek sorrendjét befolyásolta).

### 4.1.1 Időzített hatások (fuse-ok)
| hatás | időtartam | lejáratkor |
|---|---|---|
| confusion | spread(20) (összeadódik) | ISHUH le, „you feel less confused now” |
| hallucination | spread(850) (összeadódik) | ISHALU le, a látható tárgyak és szörnyek visszarajzolása, „Everything looks SO boring now.”; vakon csak a flag törlődik (`come_down`, [3.2](03_latoter_es_megjelenites.md#32-állapotok-hatása-a-kijelzésre)) |
| see invisible (bájital) | spread(850) (összeadódik) | a bájital-forrás megszűnik; a CANSEE csak akkor kapcsol ki, ha nincs see invisible gyűrű a kézen (J5) |
| blindness | spread(850) (összeadódik) | ISBLIND le, képernyő frissítés, „the veil of darkness lifts” (`sight`, [3.2](03_latoter_es_megjelenites.md#32-állapotok-hatása-a-kijelzésre)) |
| levitation | spread(30) (összeadódik) | ISLEVIT le, „you float gently to the ground” |
| haste self | rnd(4)+4 | ISHASTE le, „you feel yourself slowing down” |
| monster detection | 20; ha már fut, nem változik | SEEMONST le, inverz szörnyek eltűnnek |
| sleep (tekercs) | rnd(5)+4 | ISRUN vissza |
| sleeping gas | 5 | ISRUN vissza |
| bear trap | 3 | – |
| ájulás (haste ütközés) | rnd(8); 0 körnél nincs ájulás, az ISRUN megmarad (J1) | ISRUN vissza |
| ájulás (éhség) | rnd(8)+4 | ISRUN vissza |
| fagyás (Ice monster) | rnd(2)+2 összeadódik | ISRUN vissza |

A lejárati üzenetek hallucinált változatai a [függelékben](fuggelek_uzenetkatalogus.md#éhség-és-lejáró-hatások) vannak.

A bájitalok hét időzítője (a táblázat első hét sora) az AFTER fázisban ketyeg: ha a hatás a játékos akciójában indul, az időzítő ugyanannak a körnek az AFTER fázisában már egyet lép, és ahol 0-ra ér, ott ér véget a hatás. A sorrend a hallucinált szövegváltozatot is eldönti: ha a hallucináció ugyanabban a körben jár le, a confusion még hallucinálva ér véget („you feel less trippy now”), a vakság és a lebegés már nem. A többi sor nem időzítő: az alvás, az ájulás és a fagyás a `turns_unable_to_act` számlálóban van, amely akciónként fogy ([4.1](#41-fő-játékciklus)), a medvecsapda lépésenként ([4.2.1](#421-mozgás)). A vándorló szörny időzítőjét a [6.2](06_szornyek.md#62-generálás) írja le.

Az ISHUH, ISHALU, ISBLIND, ISLEVIT, ISHASTE és SEEMONST pontosan akkor áll fenn, amikor az időzítője fut ([1.2.1](01_adatmodell_es_flagek.md#121-játékos)). Ami a hatást idő előtt megszünteti, az időzítőt is nullázza: a hallucinációt a poison és az extra healing (J35), a vakságot a healing, az extra healing és a see invisible, a gyorsítást a gyorsítás-ájulás ([8.2](08_targyak.md#82-bájitalok-q)). A monster detection újabb ivása az eredetiben új fuse-t indított, de a korábbi járt le előbb, így a hatás nem hosszabbodott; ezt adja, hogy a futó időzítő nem változik.

> **C64-javítás (J35):** a poison és az extra healing a hallucinációval együtt az időzítőjét is törli. *Eredetileg* a `come_down` csak a flaget törölte, a fuse a listán maradt. Ha a játékos a régi lejárat előtt újra hallucinációs bájitalt ivott, az új hatás új fuse-t kapott, de a régi járt le előbb, és az új hallucinációt idő előtt megszüntette.

> **C64-javítás (J5):** a see invisible bájital és a see invisible gyűrű két független forrás; a CANSEE akkor áll fenn, ha legalább az egyik él. *Eredetileg* az időzítő lejárta a gyűrű ellenére is levette a CANSEE-t; ha iváskor már volt CANSEE (pl. gyűrűtől), nem indult időzítő; a gyűrű levétele pedig a bájital hátralévő hatását is megszüntette.

---

## 4.2 Parancsok

`*` = nem visz el időt. Minden más 1 kör (ha sikeres). Ismeretlen billentyű: „illegal command”.

### 4.2.0 Billentyűzet

> **C64-eltérés (E4):** a parancsok ugyanazok a karakterek, mint az eredetiben, de a C64 billentyűzetén előállítva. A billentyűzetet a program maga olvassa a mátrixból ([10.4](10_platform.md#104-billentyűzet)), nem a KERNAL, mert a KERNAL egyszerre csak egy billentyűt követ: gyors gépelésnél leütések vesznek el, és a nyomva tartott billentyű másodszor is leütésnek számíthat. A C= + betű a KERNAL-lal grafikus karaktert adna, nem CTRL-kódot, a SHIFT + C= pedig karakterkészletet váltana.

| logikai billentyű | C64 |
|---|---|
| `a`–`z` | betűbillentyű |
| `A`–`Z` | SHIFT (vagy SHIFT LOCK) + betű |
| `CTRL-a`–`CTRL-z` | CTRL + betű vagy C= + betű |
| `0`–`9` | számbillentyű (számprefix) |
| `.` `,` `/` `:` `;` `=` `*` `@` `+` `-` | a saját billentyűjük |
| `>` `<` `?` | SHIFT + `.` / `,` / `/` |
| `!` `"` `#` `$` `%` `&` `'` `(` `)` | SHIFT + `1`–`9` |
| `[` `]` | SHIFT + `:` / `;` |
| `\` `\|` | `£` / SHIFT + `£` |
| `^` | `↑` |
| ESC | RUN/STOP vagy `←` |
| RETURN, szóköz | RETURN, SPACE |
| törlés (bevitelben) | INST/DEL |

- **Kódok:** a betűk és az írásjelek ASCII-kódot adnak, az ESC 27, a RETURN 13, a törlés 127, a CTRL + betű 1..26. A RETURN nem 10 és a törlés nem 8, mert ezek a `CTRL-j` és a `CTRL-h` kódjai (óvatos futás). A `CTRL-m` kódja a RETURN-nel azonos, ilyen parancs nincs.
- **Módosítók:** az ESC, a RETURN, a szóköz és a törlés SHIFT-tel (SHIFT LOCK mellett is) ugyanazt adja. A C= minden tekintetben azonos a CTRL-lel: CTRL + SHIFT + betű a CTRL-kódot adja, CTRL + nem betű nem ad kódot. A táblázatban nem szereplő SHIFT-kombináció nem ad kódot.
- A CRSR ⇔ (SHIFT-tel is) és a CLR/HOME a nézőablakot görgeti, illetve a játékosra állítja ([3.5](03_latoter_es_megjelenites.md#35-nézőablak-görgetés)); a kódjuk a PETSCII-é (jobbra 29, balra 157), a HOME-é a CLR-é (147), mert a 19 a `CTRL-s` kódja. A súgó, a jel magyarázata és a tárgybetű kérdése ([4.2.6](#426-tárgyválasztás-listák-és-tárgyparancsok)) nem veszi őket válasznak: a kérdés marad, és a következő leütésre vár. A függőleges kurzorbillentyű, a SHIFT + CLR/HOME, az F-billentyűk és a RESTORE nem csinál semmit (a RESTORE által kiváltott NMI nem szakítja meg a programot). A fejlesztői buildben az F-billentyűk a fejlesztői parancsok ([10.9](10_platform.md#109-fejlesztői-build-és-determinizmus)).
- **Ismétlés:** a parancsra váró állapotban egy nyomva tartott billentyű 16 képkocka után ismétel, utána 4 képkockánként. Az ismételt kód csak üres pufferbe kerül, így felengedés után nem fut tovább a parancs. A kérdéseknél (`--More--`, igen/nem, irány, tárgybetű, menük) csak új leütés számít.
- **Előre leütött billentyűk:** legfeljebb 8 várakozik egy pufferben. A „billentyűpuffer ürítése” (teleport, csapda) ezt üríti; a harc nem, mert a `flush` opció nincs meg (E26, [4.2.5](#425-rendszer)).
- A beviteli mezőkben a fenti táblázat billentyűi gépelhetők.

### 4.2.1 Mozgás
| parancs | leírás |
|---|---|
| h j k l y u b n | lépés; szörnyre lépés = támadás; tárgyra lépve automatikus felvétel |
| m + irány | lépés felvétel nélkül („moved onto …”); számprefixszel az irányt egyszer kérdezi, és minden lépés felvétel nélküli |
| SHIFT + irány | futás (lásd lent) |
| CTRL + irány | óvatos futás: ezen felül ajtó mellett, elágazásnál és bármi érdekes mellett is megáll (lásd lent); ha vakon indul, végig ugyanaz, mint a SHIFT, akkor is, ha közben visszatér a látás |
| `>` * | lefelé lépcsőn (ha a lépcsőn áll és nem lebeg) |
| `<` * | felfelé lépcsőn (ha a lépcsőn áll, nem lebeg, és `has_amulet`) |

**Mozgás szabályai:**
```
move(dir):
  if bear_trap > 0: bear_trap--; "you are still stuck in the bear trap"; uses turn
  if ISHUH and rnd(5) != 0:
     target = rndmove(player); 'f'-harc vége (J37)                     // 6.6: ha a véletlen cél nem járható (fal, kő, szabálytalan átló,
     if target == player.pos: no time; futás vége; return              //  szörny, scare monster tekercs), helyben marad
  else: target = player.pos + dir                                      // target: a mező, ahová lépni akar
  if target a pályán kívül (0. sor, 23. sor, oszlop < 0 vagy ≥ 80): mint falnál (lent)
  átlós lépés tilos, ha bármelyik ortogonális szomszéd fal/kő (sarokvágás tilalom) – ajtón átlósan sem lehet ki/be lépni; no time
  if ISHELD and target-en nem a flytrap jele áll:                    // rejtett csapdánál is: az rejtve marad (J46)
     "you are being held"; futás, ismétlés, 'f'-harc vége (J25); uses turn
  if target rejtett csapda, nincs rajta szörny, és !ISLEVIT: felfedődik (TRAP, F_REAL be)   // szörny alatt rejtve marad
  if monster at target: attack(target)
  else if target walkable (FLOOR, DOOR, PASSAGE, STAIRS, TRAP, tárgy):
     draw_tile(player.pos, floor_at())                               // 3.1
     if target DOOR and a régi mező F_PASS: enter_room(target)       // folyosóról ajtón át be (3.1, 6.4)
     else if target F_PASS and a régi mező DOOR: leave_room(target)  // ajtóról folyosóra ki (3.1, 6.4)
     else if target F_PASS: player.room = room(target)               // folyosón és labirintusban: a folyosórendszer
     player.pos = target; follow_view_window() (3.5)
     if STAIRS: seen_stairs = true                                   // 3.2
     if TRAP: trigger (9)
     if item and not 'm' and not ISLEVIT: pick_up
  else: no time
```
A zavarodott véletlen lépés soha nem támad szörnyre (a szörny jele nem járható), és Scare monster tekercsre sem lép. A „pálya széle” a logikai 80×22-es térkép széle, nem a nézőablaké.

> **C64-javítás (J37):** a zavarodott véletlen lépés mindig véget vet az `f`-harcnak. *Eredetileg* csak akkor, ha a játékost helyben hagyta. Ha elvitte, a harc az új helyről a régi irányba folytatódott: a játékos továbblépett, vagy egy másik szörnyet támadott meg. Rendszerint a célpont követő lépése leállította (a célpont elmozdult), de ha a célpont nem mozdult el (például a Hold monster tekercs megdermesztette), és a zavarodottság elmúltával a harc iránya falba ütközött, a program végtelen ciklusba került: a falba ütköző lépés nem vitt időt, és az `f`-harcot semmi nem állította le.

A szobaváltás a célmezőből számol. *Eredetileg* folyosójelre lépve a játékos szobája a régi pozícióból számolódott újra; ez ugyanazt adja, mert F_PASS mezőn (a labirintusban is) mindig a folyosóhálózat jön ki ([1.4.7](01_adatmodell_es_flagek.md#147-kijáratok-és-folyosók)).

> **C64-javítás (J25):** a „you are being held” véget vet a futásnak, az ismétlésnek és az `f`-harcnak. *Eredetileg* ezek tovább ismétlődtek. Rendszerint a flytrap következő támadása leállította őket, de ha a flytrap nem támadott (a Hold monster tekercs megdermesztette, vagy a játékos egy rejtett csapdára lépve eltávolodott tőle), a futás minden lépése csak „you are being held” volt, amíg más le nem állította (például egy másik szörny támadása vagy éhség-állapotváltás). Az `f`-harcot a célpont támadása sem állította le: a játékos egyetlen ütés nélkül harcolt a HP-határig, kamikazénál a haláláig.

> **C64-javítás (J46):** fogva tartva a rejtett csapda mezőjére sem lehet lépni: „you are being held”, és a csapda rejtve marad. *Eredetileg* a fogva tartás vizsgálata a rejtett csapda vizsgálatának `else` ágában állt, így a rejtett csapda mezőjére a fogva tartott játékos is átlépett: lebegve a csapda rejtve maradt, különben felfedődött és elsült. A fogás ettől nem szűnt meg: ha a lépés eltávolította a flytraptől, a játékos minden további lépésére „you are being held” jött, és a flytrapet sem tudta megtámadni, amíg a flytrap halála, a teleport, egy új szint vagy egy rá ható pálca el nem engedte.

**Futás:** a futás ugyanazt a lépést ismétli minden akcióban, amíg valami le nem állítja. A SHIFT vagy CTRL + irány leütése maga nem visz időt, a futás minden lépése egy akció; ha már az első lépés falba ütközik, a futás időt sem visz. Futás közben nincs billentyűolvasás: az előre leütött billentyűk a pufferben várnak, és a futás után hajtódnak végre.

*Mindkét futást megállítja:*
- fal, kő vagy a pálya széle (kivéve a kanyarkövetést, lent), szabálytalan átlós lépés;
- ajtóra lépés, lépcsőre, tárgyra vagy szörnyre lépés (szörnynél harc indul);
- csapdára lépés, teleport;
- fogva tartás: „you are being held” (J25);
- ha egy szörny megtámadja a játékost, vagy a sárkány tüzet okád;
- éhség-állapotváltás ([5.4](05_jatekos.md#54-éhség));
- ha a keresés (searching gyűrű) talál valamit;
- confusion-nál, ha a véletlen irány helyben hagyná.

*Kanyarkövetés (`follow_passages` opció, alapból KI):* ha a játékos F_PASS mezőn áll (folyosón vagy labirintusban), a futás falba ütközne, és a két derékszögű oldalirány közül pontosan az egyikben lehet továbbmenni, a futás befordul. Továbbmenni ajtóra vagy nem rejtett (F_REAL) folyosó-mezőre lehet; a térkép első és utolsó sora, oszlopa felé nem. Csak ortogonális futásnál, az első lépés után, vakságban nem. Befordulás után, ha a játékos mezője még nem F_SEEN, megkapja az F_SEEN-t, és `jump_to_run_end` mellett a képernyő egyszer frissül ([3.5](03_latoter_es_megjelenites.md#35-nézőablak-görgetés)), így ugrásos futásnál a kanyarok első bejárásakor is látszik az út.

> **C64-javítás (J21):** a kanyarkövetés csak az első lépés után fordít, így a futás mindig a leütött irányba indul; ha az falba megy, a futás azonnal véget ér, és nem visz időt. *Eredetileg* már az induláskor is befordult: zsákutca végén vagy kanyarban a fal felé indított futás az egyetlen nyitott irányba, akár visszafelé szaladt.

*CTRL-futás (`door_stop`) – az első lépés után minden lépés előtt, a szörnyek lépése után megnézi a 3×3 környezet látható mezőit (a `look` rálátási szabálya szerint, [3.1](03_latoter_es_megjelenites.md#31-felderítés)), a futás irányával ellentétes oldalt kihagyva (ortogonális futásnál a hátsó oszlopot vagy sort, átlósnál a hátsó félsík három mezőjét):*
- ajtó a játékos mellett ortogonálisan (elöl vagy oldalt) → megáll;
- a játékos ortogonális szomszédjai közül (elöl és oldalt) egynél több folyosó-mező (elágazás) → megáll;
- bármi más, ami nem padló, fal vagy üres (tárgy, lépcső, szörny, csapda), átlósan is → megáll; az ajtó és a folyosó-mező átlósan nem számít;
- szörnyérzékeléssel (SEEMONST) a láthatatlan szörny mezője, a hátsó oldalon is → megáll ([3.1](03_latoter_es_megjelenites.md#31-felderítés));
- az első lépés után kezd ellenőrizni (az indulóhelyet nem nézi);
- ha megáll, a lépés elmarad, és nem visz időt: így a két lépés között elé lépő szörny előtt is megáll, és nem támadja meg (az eredetiben a `look` minden akció elején fut).

*A SHIFT-futást egy szörny megjelenése önmagában nem állítja meg*, csak a támadása.

### 4.2.2 Harc és célzás
| parancs | leírás |
|---|---|
| f + irány | harc a célponttal, amíg: valaki meg nem hal, a célpont elmozdul, más szörny támad, a játékos fogva tartva nem léphet oda (J25), zavarodottan véletlen lépést tesz (J37, [4.2.1](#421-mozgás)), vagy `hpt <= max_hit_this_fight`. Csak látott (vagy SEEMONST-tal érzékelt) szörnyre, különben „I see no monster there” (nincs idő). Szabálytalan átlós célnál semmi nem történik, és nem telik idő (J15). Nincsenek hit/miss üzenetek. A harc végén, bármi okozza, a célpont jelölése (ISTARGET) törlődik (J23). |
| SHIFT-f + irány | ugyanez, HP-ellenőrzés nélkül („kamikaze”); a kamikaze csak erre a harcra szól, minden `f` és `F` újra eldönti (J24) |
| t + irány | hajítás ([7.4](07_harc.md#74-hajítás-t)) |
| z + irány | pálca/bot használata ([8.7](08_targyak.md#87-pálcákbotok-z)) |

**Irány bekérése** (`get_dir`; az `f`, `F`, `t`, `z`, `^` és `m` parancsnál): „which direction?”. Csak az irány betűje (kis- vagy nagybetű) és az ESC számít, más billentyűre a kérdés marad. ESC-re a parancs elmarad, nem visz időt, az utolsó parancs az előző marad ([4.2.5](#425-rendszer)), és a számprefixes ismétlés is véget ér (J27). Az `a` ismétlésnél nem kérdez újra, hanem a tárolt irányt használja. ISHUH alatt 20% eséllyel véletlen irány, ismétlésnél is: a parancs erre hat (J38), de a tárolt irány a bekért marad, így az `a` ismétlés és az `m` számprefixes ismétlése azt kapja.

> **C64-javítás (J27):** az irány vagy a tárgy bekérésénél ([4.2.6](#426-tárgyválasztás-listák-és-tárgyparancsok)) leütött ESC a számprefixes ismétlést is leállítja. *Eredetileg* a szám megmaradt, és a parancs minden hátralévő ismétlésnél újra kérdezett: az `5m` után ötször kellett ESC-et nyomni.

> **C64-javítás (J38):** zavarodottan a véletlen irány az egész parancsra szól: az `f` abban az irányban keresi a célpontot, és arra is harcol, az `m` arra lép. *Eredetileg* az `f` a véletlen irányban kereste és jelölte meg a célpontot, de a harc a beütött irányba indult: ha ott egy másik szörny állt, azt ütötte, ha szabad mező volt, a játékos arra lépett. Az `m` a véletlen irányt figyelmen kívül hagyta.

> **C64-javítás (J15):** *eredetileg* a szabálytalan átlós irányba indított `f` nem csinált semmit, de a kör elment.

> **C64-javítás (J23):** az `f`-harc végén, bármi okozza, a célpont jelölése (ISTARGET) törlődik. *Eredetileg* csak a célpont elmozdulása vagy halála törölte, így a HP-határ miatt leállt harc után a szörny jelölve maradt, és egy későbbi, másik szörny elleni `f`-harcot a támadása nem szakította meg.

> **C64-javítás (J24):** a kamikaze csak az adott harcra szól: minden `f` és `F` újra eldönti. *Eredetileg* a jelzőt (`kamikaze`) csak más szörny támadása vagy a célpont halála törölte, így ha egy `F`-harc a célpont elmozdulása vagy éhség-állapotváltás miatt ért véget, vagy az `F` iránykérdése ESC-vel elmaradt, a következő `f` is kamikaze lett, és nem állt le a HP-határnál.

### 4.2.3 Tárgyak
| parancs | leírás |
|---|---|
| `,` | felvétel (lebegve nem); időbe kerül, üres mezőn és lebegve is |
| d | lerakás – csak üres FLOOR vagy PASSAGE mezőre; használatban lévő átkozottat nem, a többit előbb leveszi. Bájital-, tekercs- és ételkötegből egy darab kerül le, a fegyverköteg (nyíl, dart, shuriken, tőr) egészben ([8.9](08_targyak.md#89-csomag)) |
| q | bájital ivás |
| r | tekercs olvasás |
| e | evés |
| w | fegyver kézbe (átkozott tárgyat a kézből nem lehet cserélni). Bármilyen nem-páncél tárgy kézbe vehető (bájital, étel …), csak a páncélt utasítja el ([4.2.6](#426-tárgyválasztás-listák-és-tárgyparancsok)) |
| SHIFT-w | páncél felvétele – 2 kör (`waste_time`); a páncél ezzel azonosítódik (ISKNOW) ([4.2.6](#426-tárgyválasztás-listák-és-tárgyparancsok)) |
| SHIFT-t | páncél levétele – 2 kör (`waste_time`); átkozottat nem ([4.2.6](#426-tárgyválasztás-listák-és-tárgyparancsok)) |
| SHIFT-p | gyűrű felhúzása (melyik kézre kérdez, ha mindkettő szabad) |
| SHIFT-r | gyűrű levétele (átkozottat nem) |
| c * | tárgytípus elnevezése (bájital, tekercs, gyűrű, pálca) |

**Időveszteség (`waste_time`):** a parancs saját köre előtt még egy teljes „üres” kör lefut, amelyben a játékos nem cselekszik, de minden más igen: a szörnyek lépnek és támadnak, fogy az étel, regenerál a HP, ketyegnek az időzítők (a [4.1](#41-fő-játékciklus) BEFORE és AFTER fázisa). A gyűrűhatások (searching, teleportation) ebben az üres körben **nem** futnak le. Ha a játékos az üres körben meghal, a parancs ott véget ér. A páncél felvétele és levétele így összesen 2 körbe kerül. Ugyanez történik, ha a viselt páncélt más parancs veszi le automatikusan, mert lerakod (`d`) vagy eldobod (`t`).
```
waste_time():
  BEFORE-démonok (vándorló-szörny időzítő és dobás, hallucináció)
  AFTER-démonok (szörnymozgás, regeneráció, éhség); AFTER-időzítők
```

### 4.2.4 Információ (mind *)
| parancs | leírás |
|---|---|
| i | teljes csomag listája ([4.2.6](#426-tárgyválasztás-listák-és-tárgyparancsok)) |
| `)` `]` `=` | kézben lévő fegyver / viselt páncél / gyűrűk, a név utótag nélkül ([8.8](08_targyak.md#88-azonosítás-és-nevek)); „you are wielding nothing” / „wearing nothing” |
| SHIFT-d | felfedezett típusok listája ([4.2.6](#426-tárgyválasztás-listák-és-tárgyparancsok)) |
| `/` | jel magyarázata ([4.2.6](#426-tárgyválasztás-listák-és-tárgyparancsok)) |
| `^` + irány | csapda azonosítása a szomszéd mezőn („You have found <csapda>”), rejtettnél vagy ha nincs: „You have found no trap there”. ISHUH-nál 20% eséllyel más irány (mint minden irányos parancsnál, `get_dir`); ISHALU alatt véletlen csapdanév |
| CTRL-p | utolsó üzenet |
| `?` | súgó ([4.2.6](#426-tárgyválasztás-listák-és-tárgyparancsok)); a címképernyőről is |

### 4.2.5 Rendszer
| parancs | leírás |
|---|---|
| `.` | pihenés 1 kör |
| s | keresés ([9.2](09_csapdak.md#92-keresés-s-searching-gyűrű)) |
| a | utolsó parancs ismétlése, ugyanazzal az iránnyal és tárggyal, újrakérdezés nélkül; ha az irány vagy a tárgy bekérése ESC-vel elmaradt, az előző parancsé; „you haven't typed a command yet” |
| szám + parancs | ismétlés ≤ 255-ször. Megmarad: `.` `a` `s` `t` `q` `r` `z` `m`, a mozgások (kis- és nagybetű, CTRL); minden másnál a szám elvész. Futásnál a szám a futások száma: futás közben nem fogy, és egy futás végén a következő ugyanabba az irányba indul (`5H` ötször fut). Megszakítja (a futással azonos esetek): a játékos támadása, ha szörnyhöz ér (közelharc, dobott tárgy; a varázslövedék és a sugár csak akkor, ha a szörny nem áll ellen, [8.7](08_targyak.md#87-pálcákbotok-z), [7.6](07_harc.md#76-elemi-sugár-lightning--fire--cold-pálca-sárkánytűz)), szörnytámadás, sárkánytűz, éhség-állapotváltás, „you are being held” (J25), csapda, teleport, sikeres keresés, illegális parancs; ezen felül az irány vagy a tárgy bekérésénél leütött ESC (J27) |
| ESC * | megszakít |
| o * | a beállítások menüje (lásd lent, a beállításoknál) |
| SHIFT-s * | mentés (lásd lent); sikeres mentés után vissza a címképernyőre |
| SHIFT-q * | kilépés: „really quit?” – `y`-ra „You quit with <n> gold pieces”, pontszám = arany (levonás nélkül) |
| szóköz * | nem csinál semmit |
| CRSR ⇔, SHIFT + CRSR ⇔, CLR/HOME * | a nézőablak görgetése jobbra, illetve balra, és a játékosra állítása ([3.5](03_latoter_es_megjelenites.md#35-nézőablak-görgetés)); az `a` nem ismétli |

> **C64-eltérés (E9):** az eredeti `!` (alshell indítása) és `CTRL-r` (a terminál képernyőjének újrarajzolása) nincs. Nincs `I` (egy tárgy kiírása) és `v` (verziószám) sem, mert a csomaglista és a címképernyő ugyanezt megmutatja. Mind a négy billentyű „illegal command”.

**Beállítások:**

> **C64-eltérés (E6):** a `ROGUEOPTS` környezeti változó helyett a beállítások a címképernyőről is elérhetők (`O`), és onnan a lemezre menthetők (`rogue.cfg`). Játék közben az `o` ugyanezt a menüt nyitja meg, mint az eredetiben; onnan nincs mentés (lásd lent). Új opció a `device`. Az `inven` alapértéke *clear*; a baudsebességtől függő alapértékek elmaradnak. A menü sorai az eredeti idézőjeles opciónév (pl. `("jump")`, a `ROGUEOPTS` kulcsa) nélkül állnak, mert ilyen változó nincs, és így a sor a bekérés jeleivel együtt is elfér 40 oszlopon. Ugyanezért két sor neve rövidebb az eredetinél: „Show position only at end of run” helyett „Jump to end of run”, „Follow turnings in passageways” helyett „Follow corridors” (a leghosszabb eredeti sor bekéréskor 48 karakter lenne). A szöveges mezőben leütött ESC után a régi érték marad; az eredetiben a már beírt szöveg lett az érték. A menü végén nincs „--Press space to continue--”: a játékban az utolsó sor után és ESC-re is rögtön visszaáll a játék képernyője, a címképernyőn ESC-re a mentés kérdése is elmarad (lent); az eredeti a menü végén mindig szóközre várt.

> **C64-eltérés (E26):** nincs `flush` („Flush typeahead during battle”) és `tombstone` („Print out tombstone when killed”) opció. Az eredetiben a lassú terminál miatt voltak: ott sok leütés gyűlhetett fel, amíg a képernyő utolérte a játékot, és a sírkő kirajzolása is sokáig tartott. Nálunk egy kör átlagosan kb. 3 képkocka, az ismételt kód csak üres pufferbe kerül ([4.2.0](#420-billentyűzet)), és a képernyőírás gyors. A játék úgy működik, mint az eredeti a két alapértékkel: a harc nem üríti a billentyűpuffert (*flush* ki), és halálkor mindig a sírkő jelenik meg (*tombstone* be). Egy korábbi változat `rogue.cfg`-jében a két opció bitje 1 is lehet; ezt semmi nem nézi.

| opció | alapérték | sor a menüben | jelentés |
|---|---|---|---|
| jump_to_run_end (eredetileg jump) | ki | Jump to end of run | futás és számprefixes ismétlés közben nem rajzol minden lépést, csak a végén ([3.5](03_latoter_es_megjelenites.md#35-nézőablak-görgetés)) |
| follow_passages (eredetileg passgo) | ki | Follow corridors | futásnál a folyosó kanyarjait követi ([4.2.1](#421-mozgás)) |
| inven | clear | Inventory style | csomaglista: overwrite (a térkép fölé), slow (soronként az üzenetsávban), clear (külön képernyő) |
| name | a megadott név (0.1) | Name | a sírkövön; ≤ 15 karakter |
| fruit | slime-mold | Fruit | a gyümölcs neve; ≤ 15 karakter |
| file | rogue.sav | Save file | a mentésfájl neve; ≤ 16 karakter |
| device | 8 (ha a program más egységről töltődött be, az) | Disk device | a lemezegység száma, 8..11 |

- A menü egy teljes képernyő, a 0. sortól soronként `<sor a menüben>: <érték>` (logikai: True/False, inven: Overwrite / Slow / Clear). A kurzor sorról sorra lép, a bekért sor értékének első betűje inverz: logikai opciónál `t`/`f` állít, inven-nél `o`/`s`/`c` (nagybetűvel is; más billentyű nem csinál semmit), és bekéréskor az érték után „(T or F)”, illetve „(O, S, or C)” áll. A szöveges opció és a device mezőben szerkeszthető ([3.4](03_latoter_es_megjelenites.md#34-üzenetsor) bevitel, mint a névbekérésnél: a mezőben a mostani érték, az első leütés letörli, üres RETURN-re az érték marad); a fájlnévbe a [10.7](10_platform.md#107-lemezkezelés) tiltott jelei nem írhatók be. A device mezője legfeljebb 2 jegyű, és csak a 8..11 fogadható el; más szám vagy szöveg után a régi érték marad. RETURN megtartja/elfogadja és a következőre lép, `-` az előzőre lép vissza (a mezőben csak üres mezőn, első leütésként vagy miután mindent kitöröltek; az első soron marad), ESC befejezi (a mezőben az érték nem változik). Az utolsó sor után és ESC-re a menü véget ér: a játékban várakozás nélkül visszaáll a játék képernyője (lent), a címképernyőn az utolsó sor után a 24. sorban a mentés kérdése jön, ESC-re kérdés nélkül a címképernyő (lent). A menü nem visz időt.
- A címképernyőről indított menü az utolsó sor után nem törli a képernyőt: a menü alatt, a 24. sorban „save options to disk? ” – `y`-ra a kérdés helyén „saving...” (állapotjelzés, [10.7](10_platform.md#107-lemezkezelés)), és a `rogue.cfg` fájl (az opciók és a név) a játék saját egységére íródik, arra, amelyről a játék betöltődött, nem a `device` egységre, mert ott a játék lemeze bizonyosan bent van; utána rögtön a címképernyő jön. `n`-re és ESC-re nincs mentés (a nagybetű is jó); más billentyű nem csinál semmit, mint a menü választós soraiban. Lemezhiba esetén a képernyő törlődik, mert az üzenet a menü első sorának helyére kerülne, utána „disk error: <kód>,<szöveg>”, a 24. sorban „--Press space to continue--”, és szóközre a címképernyő jön. A menüben leütött ESC után a kérdés elmarad, és rögtön a címképernyő jön; a menüben addig megváltoztatott beállítások a memóriában érvényesek maradnak.
- Játék közben az `o` ugyanezt a menüt nyitja meg (a súgóban a sora „set options (not saved to disk)”, [4.2.6](#426-tárgyválasztás-listák-és-tárgyparancsok)); az utolsó sor után és ESC-re várakozás nélkül visszaáll a játék képernyője (térkép, státuszsor, üres üzenetsáv), mint a súgó után ([4.2.6](#426-tárgyválasztás-listák-és-tárgyparancsok)). A megváltozott beállítás rögtön érvényes (pl. a következő csomaglista már az új `inven` móddal jelenik meg). Nem visz időt. A mentés kérdése elmarad: a `rogue.cfg`-be nem íródik (az csak a címképernyő menüjéből menthető), és a játék mentésébe is csak a név és a gyümölcs neve kerül (E27, lent). A fejlesztői buildben, ahol menü nincs, az `o` a futás két opcióját váltja körbe ([10.9](10_platform.md#109-fejlesztői-build-és-determinizmus)).
- A `rogue.cfg` induláskor betöltődik, szintén a játék saját egységéről ([0.1](00_attekintes.md#01-indítás)); hiányzó, hibás vagy ismeretlen verziójú fájlnál az alapértékek maradnak ([10.7](10_platform.md#107-lemezkezelés)). A név is csak a beállításokkal együtt kerül a fájlba, a címképernyő névbekérése után nem.

**Mentésfájl:**

> **C64-eltérés (E7):** a mentés lemezre kerül; a szimbolikus link-, a jogosultság- (0400), a képernyőméret-ellenőrzés és a szignálra (SIGHUP) történő automatikus mentés elmarad. A betöltés a címképernyőről indul, és a fájlnevet úgy kérdezi, mint a mentés („restore file (<file>)? ”); az eredetiben a parancssorból jött. Mentéskor a lemezhiba után a játék folytatódik (az eredetiben a megnyitás hibája után újra a „file name: ” jött), és az eredeti „Yes”, illetve felülíráskor „file name: <név>” sora helyett a „saving...” állapotjelzés látszik. A betöltés utáni törlés a háttérben fut: a hibája (pl. írásvédett lemez) élő játékosnál csak a játék képernyője után, az első leütésre derül ki, és akkor a betöltés utólag elmarad; az eredetiben a törlés hibája a játék előtt leállította a betöltést.

> **C64-eltérés (E27):** a mentés a beállítások közül csak a játékos nevét és a gyümölcs nevét tárolja, mert ezek a karakterhez tartoznak: a nevet új játéknál a játék bekéri, és a sírkövön az áll, a gyümölcs pedig a csomagban lévő gyümölcs neve. Betöltés után ez a kettő jön vissza, a `file` opció a betöltött fájl neve lesz, a többi beállítás (a `rogue.cfg`-ből vagy a címképernyőn beállított) marad. *Eredetileg* a mentés minden beállítást tárolt, és betöltés után a `ROGUEOPTS` újra érvényesült: amit felsorolt (a nevet is), az felülírta a mentettet. Nálunk a beállításokat a `rogue.cfg` tárolja, így a mentésben fölöslegesek; a cfg neve viszont nem írja felül a mentettet, mert a cfg mindig tartalmaz nevet, így a karakter neve mindig elveszne.

```
save_game():   // SHIFT-s
  "save file (<file>)? "                // y: a file opció neve; n: "file name: " bekérése; más: "please answer Y or N"
     ESC a kérdésnél vagy a fájlnév bekérésekor: a mentés elmarad, a játék folytatódik
     üres fájlnévre újra a "file name: "; a fájlnévbe a 10.7 tiltott jelei nem írhatók be
     a nagybetűs Y és N is jó (a betöltés kérdésénél is)
  ha a fájl már létezik a lemezen: "File exists. Do you wish to overwrite it?"
     y: a régi fájl törlése; n: vissza a "save file (<file>)? " kérdéshez; ESC: a mentés elmarad; más: "please answer Y or N"
  a használt név a file opcióba kerül (a betöltésnél is)
  kiírás: fejléc + a két név (a játékosé és a gyümölcsé) és az állapotblokk (10.7); közben a 0. sorban "saving..." (állapotjelzés, 10.7),
     utána a sor törlődik
  lemezhiba: "disk error: <kód>,<szöveg>"; a játék folytatódik (a félig írt fájl törlődik)
  siker: a képernyő törlése, a title betöltése (a 24. sorban "loading...", 10.10), utána várakozás nélkül a címképernyő

restore_game():   // címképernyő, R
  "restore file (<file>)? "             // y: a file opció neve; n: "file name: " bekérése; más: "please answer Y or N"
     ESC a kérdésnél vagy a fájlnév bekérésekor: vissza a címképernyőre (lent, a hibák után)
  a 24. sorban "restoring..." (állapotjelzés, 10.7); a hibát jelző "--Press space to continue--", illetve a játék képernyője váltja fel
  megnyitás; lemezhiba (pl. 62, FILE NOT FOUND): "disk error: <kód>,<szöveg>", vissza a címképernyőre
  fejléc ellenőrzése; ha nem ennek a verziónak a mentése, vagy rövidebb a vártnál: "Sorry, saved game is out of date.", vissza
  a két név és az állapotblokk beolvasása; a két név csak sikeres beolvasás után kerül a beállításokba, a többi beállítás a mostani
     marad (E27)
  a fájl neve a file opcióba kerül; az F_MONST flagek újraépítése a szörnytáblából (1.4.5)
  a fájl törlésének elindítása                  // a "halott"-ellenőrzés ELŐTT, mint az eredetiben; a meghajtó a háttérben töröl (10.7)
  ha hpt <= 0: a törlés eredményének kiolvasása (megvárja a meghajtót)
     siker: "\"He's dead, Jim\""; lemezhiba (pl. írásvédett lemez): "disk error: <kód>,<szöveg>"; vissza a címképernyőre
  a hibák után (ESC után nem) az üzenet a sávban marad, a 24. sorban "--Press space to continue--", szóközre a képernyő törlődik; ESC
  után is, várakozás nélkül; utána a title újratöltése (a 24. sorban "loading...", 10.10), és a címképernyő jön; a --More-- nem jó,
  mert az a státuszsort is kirajzolná a talán érvénytelen állapotból
  a blokkon kívüli változók alaphelyzetbe: a parancsállapot, az utolsó üzenet (CTRL-P), a játék végének jelzői
  center_view_window(), teljes újrarajzolás, forget_previous_position() (3.1, J20); "file name: <fájl>"; a főciklus folytatódik
  az első parancs előtt (finish_restore): az első leütés után a törlés eredményének kiolvasása; a leütés a parancsé marad
     lemezhiba (pl. írásvédett lemez): a leütés elvész, "disk error: <kód>,<szöveg>", a 24. sorban "--Press space to continue--",
     szóközre a játék véget ér, mint a mentés után: a képernyő törlése, a title újratöltése ("loading..."), a címképernyő (az
     eredetiben is elmarad)
```
- Tartalom: a teljes perzisztens játékállapot ([1.4.5](01_adatmodell_es_flagek.md#145-térképrétegek)): minden globális változó és flag, az opciók, a tárgytípusok neve/ismertsége/elnevezése, a szintek számlálói (`level`, `max_level`, `no_food`, `food_left`, `gold`, `flytrap_grip`, `seed` …), a térképrétegek, a szobák, a folyosórendszerek és az ajtótábla ([1.4.7](01_adatmodell_es_flagek.md#147-kijáratok-és-folyosók)), a szörny- és tárgytáblák a listákkal, a futó időzítők. A formátumot a [10.7](10_platform.md#107-lemezkezelés) írja le.
- A bájtok XOR-ral el vannak rejtve (egyszerű elrejtés, nem biztonsági titkosítás), [10.7](10_platform.md#107-lemezkezelés).
- A betöltés után a fájl törlődik, így ugyanonnan nem lehet újrakezdeni (a lemez másolásától ez nem véd).

### 4.2.6 Tárgyválasztás, listák és tárgyparancsok

**Tárgy bekérése (`get_item(cél, típus)`):**
```
if pack üres: "you aren't carrying anything"; return null      // hogy időbe kerül-e, az a parancson múlik; a d-nél igen
if 'a' ismétlés: return az előző parancs tárgya, ha még a csomagban van (J30);
                 különben "you ran out", return null (mint az üres csomag)
loop:
  "which object do you want to <cél>? (* for list): "
  CRSR ⇔, CLR/HOME → nem válasz, a kérdés marad (4.2.0)
  ESC → "" (törlés), return null, nem visz időt; a számprefixes ismétlés is véget ér (J27, 4.2.2)
  '*' → a csomag szűrt listája (inventory, a típusnak megfelelők), utána újra kérdez;
        ha nincs megfelelő: "you don't have anything appropriate", return null (nem visz időt)
  betű → ha nincs ilyen: "'<x>' is not a valid item", újra; különben return a tárgy
```
A típus csak a `*` listát szűri – bármelyik betű elfogadott; a hibás típust maga a parancs utasítja el.

> **C64-javítás (J30):** az `a` ismétlés az előző parancs tárgyát kapja, amíg az a csomagban van: a `w` ismétlésére így „That's already in use”, a `W` ismétlésére „you are already wearing some…” jön, az elmaradt lerakásé ugyanazt a tárgyat próbálja újra. *Eredetileg* csak akkor kapta meg, ha az előző parancs egy kötegből elvett egy darabot; minden más esetben „you ran out” jött, akkor is, ha a tárgy még megvolt (a `w`, a `W`, az elnevezés és az elmaradt lerakás után).

**Listák 40 oszlopon** (csomaglista, `*` lista, `D`, győzelmi eladási lista):

> **C64-eltérés (E11):** a listák sorai 40 karakterre tördelődnek, a hosszú listák lapozódnak.

- Egy tétel: `<betű>) <név>` ([8.8](08_targyak.md#88-azonosítás-és-nevek)). Ha 40 karakternél hosszabb, szóhatáron törik, a folytatósor 3 szóközzel beljebb kezdődik.
- Megjelenítés az `inven` opció szerint:
  - *clear* – külön teljes képernyő, a 0. sortól. Ha a sorok nem férnek el a 0..23. sorban, a 24. sorban „--Press space to continue--”, és szóközre a lista új oldalon folytatódik. Az utolsó oldalon is a 24. sorban áll.
  - *overwrite* – a térkép fölé, a képernyő jobb felső sarkába, keret nélkül: egy üres terület, amely eltakarja alatta a térképet, a sorok benne balról egy üres oszloppal kezdődnek, az utolsó sora a „--Press space to continue--”. Szélessége a leghosszabb sor (legalább a „--Press space to continue--” hossza) + 1, magassága a sorok száma + 1. Ha így nem férne el a képernyőn (40 oszlop, 0..24. sor), *clear* módban jelenik meg. Bezáráskor a képernyő visszaáll ([3.5](03_latoter_es_megjelenites.md#35-nézőablak-görgetés)).
  - *slow* – tételenként egy üzenet az üzenetsávban: az első lecseréli a sáv szövegét, a többi előtt `--More--` (a listasorok nem fűződnek össze). Ennél a `--More--`-nál ESC-re a lista véget ér, és az üzenetsáv törlődik.
- A lista végén *clear* és *overwrite* módban „--Press space to continue--”, és szóközre vár. Egyetlen tétel minden módban üzenetként jelenik meg, akkor is, ha a neve két sorra törne. A listasorhoz nem fűződik semmi ([3.4](03_latoter_es_megjelenites.md#34-üzenetsor)): ha a `*` lista utolsó tétele a sávban maradt (egy tétel, *slow* mód), a kérdés `--More--` után, a sáv elején jelenik meg. Az *overwrite* és a *clear* mód ideiglenes ablak ([3.5](03_latoter_es_megjelenites.md#35-nézőablak-görgetés)): a megnyitása törli az üzenetsávot, és bezárás után a sáv üres marad. Üres csomag: „you are empty handed”. Az `i` nem visz időt.

**Fegyver kézbe (`w`):** bármilyen tárgy kézbe vehető, ami nem páncél, így a kézben tartott tárgy nem mindig fegyver; a közelharc sebzését ez adja ([7.1](07_harc.md#71-közelharci-találat)). A `*` lista csak a fegyvereket mutatja. Ha a kézben tartott tárgy átkozott, a tárgyat sem kérdezi: „you can't. It appears to be cursed” (időbe kerül). Ha a tárgy bekérése elmarad (üres csomag, „you ran out”, ESC, nincs megfelelő tárgy), nem visz időt. Páncélra: „you can't wield armor” (nincs idő). Használatban lévő tárgyra, a kézben tartottra is: „That's already in use” (nincs idő). Siker: „you are now wielding <név> (<betű>)”.

**Ivás (`q`):** a `*` lista csak a bájitalokat mutatja. Ha a bekérés üres csomag vagy „you ran out” miatt marad el, a kör elmegy; ESC-re és ha nincs megfelelő tárgy, nem. Nem bájitalra: „yuk! Why would you want to drink that?” (időbe kerül, a tárgy marad). Különben egy darab elfogy (kötegből egy darab, az utolsó darab kikerül a csomagból), és utána jön a hatás ([8.2](08_targyak.md#82-bájitalok-q)); az ivás mindig 1 kör, a haste self-é is (J14).

**Olvasás (`r`):** a `*` lista csak a tekercseket mutatja. Ha a bekérés üres csomag vagy „you ran out” miatt marad el, a kör elmegy; ESC-re és ha nincs megfelelő tárgy, nem. Nem tekercsre: „there is nothing on it to read” (időbe kerül, a tárgy marad). Különben egy darab elfogy, és utána jön a hatás ([8.3](08_targyak.md#83-tekercsek-r)); az olvasás 1 kör. Az azonosító tekercs saját tárgykérdésének ESC-je nem vonja vissza az olvasást ([8.3](08_targyak.md#83-tekercsek-r)).

**Evés (`e`):** a `*` lista csak az ételeket mutatja. Ha a bekérés üres csomag vagy „you ran out” miatt marad el, a kör elmegy; ESC-re és ha nincs megfelelő tárgy, nem. Nem ételre: „ugh, you would get ill if you ate that” (időbe kerül, a tárgy marad). Különben egy darab elfogy, és utána jön a hatás ([5.4](05_jatekos.md#54-éhség)); az evés 1 kör.

**Kiürülő kéz:** ha a kézben tartott tárgyból iszik, olvas vagy eszik (`q`, `r`, `e`), a kéz kiürül, akkor is, ha a kötegből marad. Ugyanígy, ha lerakja (`d`, [8.9](08_targyak.md#89-csomag)) vagy eldobja (`t`, [7.4](07_harc.md#74-hajítás-t)). Más módon a kézben tartott tárgy nem hagyja el a csomagot: a nimfa csak használaton kívüli tárgyat lop ([6.7](06_szornyek.md#67-speciális-támadások-sikeres-találat-után-ha-nincs-iscanc)).

**Páncél fel (`W`):** előbb a tárgyat kérdezi; a `*` lista csak a páncélokat mutatja. Ha a bekérés üres csomag vagy „you ran out” miatt marad el, a kör elmegy; ESC-re és ha nincs megfelelő tárgy, nem. Ha már van rajta páncél: „you are already wearing some. You'll have to take it off first” (nincs idő). Nem páncélra: „you can't wear that” (időbe kerül). Siker: `waste_time` ([4.2.3](#423-tárgyak)), a páncél azonosítódik (ISKNOW), „you are now wearing <név>”; ez összesen 2 kör. Az üres körben a páncél még nincs használatban, így a nimfa ellophatja ([6.7](06_szornyek.md#67-speciális-támadások-sikeres-találat-után-ha-nincs-iscanc)): ekkor nem kerül fel, és a parancs véget ér (J34).

> **C64-javítás (J34):** ha a nimfa a `W` üres körében ellopja a felveendő páncélt, az nem kerül fel. *Eredetileg* a `wear` az üres kör után nem nézte meg, megvan-e még a páncél: az ellopott, már felszabadított tárgyat azonosította, kiírta a nevét, és viselt páncélnak állította be.

**Páncél le (`T`):** ha nincs rajta páncél: „you aren't wearing any armor” (nincs idő). Átkozottra: „you can't. It appears to be cursed” (időbe kerül). Siker: `waste_time`, „you used to be wearing <betű>) <név>”; ez is 2 kör.

**Gyűrű fel (`P`):** előbb a tárgyat kérdezi; a `*` lista csak a gyűrűket mutatja. Ha a bekérés üres csomag vagy „you ran out” miatt marad el, a kör elmegy; ESC-re és ha nincs megfelelő tárgy, nem. Nem gyűrűre: „it would be difficult to wrap that around a finger” (időbe kerül); használt tárgyra: „That's already in use” (nincs idő, J43); ha mindkét kéz szabad: „left hand or right hand? ” (`l`/`r`; ESC kilép, nem visz időt, J43), különben a szabad kézre; két gyűrűnél: „you already have a ring on each hand” (nincs idő, J43). Siker: 1 kör. Felhúzáskor: see invisible → CANSEE (a láthatatlan szörnyek kirajzolódnak); aggravate monster → aggravate ([6.4](06_szornyek.md#64-ébresztés)). Üzenet: „you are now wearing <név> (<betű>)”.

**Gyűrű le (`R`):** nincs gyűrű: „you aren't wearing any rings” (nincs idő, J43); két gyűrűnél kérdezi a kezet (ESC kilép, nem visz időt, J43). Átkozott: „you can't. It appears to be cursed” (időbe kerül). Siker: 1 kör. Levételkor: see invisible → a gyűrű-forrás megszűnik, a CANSEE csak akkor kapcsol ki, ha a see invisible bájital időzítője sem fut (J5). Üzenet: „was wearing <név>(<betű>)”.

> **C64-javítás (J43):** a `P` „That's already in use” és „you already have a ring on each hand”, valamint az `R` „you aren't wearing any rings” ága nem visz időt, mint a `w`, a `W` és a `T` megfelelő ága; a kézkérdésnél leütött ESC sem, mint a tárgy bekérésénél. *Eredetileg* a `ring_on` és a `ring_off` egyik ágon sem jelezte, hogy a parancs elmaradt, így ezek is elvittek egy kört, és közben a szörnyek léptek.

**Elnevezés (`c`):** választható bármi, kivéve ételt és az amulettet („you can't call that anything”, J26); a `*` lista ezeket nem is mutatja. Bájital/tekercs/gyűrű/pálca: a *típus* kap nevet (ha már azonosított: „that has already been identified”); fegyver és páncél: az adott tárgy saját címkét kap. Ha már volt név: „Was called "<név>"”; majd „what do you want to call it? ”. A beviteli mező üres, legfeljebb 20 karakter. Üres mezőn RETURN: a név törlődik, a helye felszabadul, és ha volt név, „you remove the name”; ESC-re a régi név marad. *Eredetileg* a mező alapértéke a régi név, ha az nem volt, az azonosítatlan név (szín, felirat, kő, anyag) volt: üres mezőn RETURN-re ez lett a név, így egy még el nem nevezett típus a saját színét, feliratát stb. kapta névként, és nevet törölni nem lehetett. A nevek egy közös, 32 helyes készletben vannak ([1.4.1](01_adatmodell_es_flagek.md#141-táblák-és-listák)): ha a készlet betelt, és a tárgynak vagy a típusnak még nincs neve, a kérdés helyett „you have no room for more names. Remove a name from something first” jelenik meg (nem visz időt).

> **C64-javítás (J26):** az amulett nem kap címkét. *Eredetileg* kaphatott, ha a játékos a betűjét beírta (a `*` lista az eredetiben is kihagyta), de a neve mindig „The Amulet of Yendor” maradt, így a címke sehol nem látszott, csak helyet foglalt.

**Felfedezések (`D`):** „for what type of object do you want a list? (* for all)” – `!` `?` `=` `/` vagy `*` (ESC kilép; más billentyűre: „Please type one of !?=/ (ESCAPE to quit)”, és újra a kérdés). Az ismert vagy elnevezett típusok listája minden hívásnál **véletlen sorrendben** (különben egy elnevezett, de nem azonosított típus helye elárulná, melyik az), a tárgynév-formátummal ([8.8](08_targyak.md#88-azonosítás-és-nevek)), egy darabra, mod és töltés nélkül; `*`-nál a négy lista üres sorral elválasztva (az oldal elején az üres sor elmarad, *slow* módban mind). Ha nincs semmi: „Haven't discovered anything about any potions” (scrolls / rings / sticks). A sorok listasorok ([3.4](03_latoter_es_megjelenites.md#34-üzenetsor)): nem fűződnek össze, és nem kapnak pontot.
A keverés saját álvéletlen-generátorral készül, mint a tekercsfelirat ([8.8](08_targyak.md#88-azonosítás-és-nevek)), nem az RN-nel: a `D` nem visz időt, és így a dobássorozatot sem változtatja meg ([10.9](10_platform.md#109-fejlesztői-build-és-determinizmus)). Az állapota az első híváskor az RN állapotából indul (az RN-t ez sem hívja), utána hívásról hívásra megy tovább, és nem kerül a mentésbe. *Eredetileg* az RN keverte.

**Jel magyarázata (`/`):** „what do you want identified? ” → „'<jel>': <leírás>” (ESC-re az üzenetsáv törlődik, nincs válasz). A `<jel>` helyén a nem kiírható billentyű `^` + nagybetűként (pl. `'^M'`), a törlés `^?`-ként jelenik meg, mint az „illegal command”-ban. Nagybetű → a szörny neve. Ismert jelek: `|` `-` wall of a room, `*` gold, `%` a staircase, `+` door, `.` room floor, `@` you, `#` passage, `^` trap, `!` potion, `?` scroll, `:` food, `)` weapon, ` ` solid rock, `]` armor, `,` the Amulet of Yendor, `=` ring, `/` wand or staff. Minden más (a `$` is): „unknown character”.

**Súgó (`?`):** „character you want help for (* for all): ” – egy billentyűre az ahhoz tartozó sor („<jel>	<leírás>”, ismeretlenre „unknown character '<x>'”); `*`-ra a teljes lista egy oszlopban, oldalanként.

Játék közben az egy billentyűs válasz az üzenetsávban marad, mint egy üzenet, és nem visz időt; a teljes lista után a játék képernyője visszaáll (térkép, státuszsor). A súgó a címképernyőről (`?`) is hívható ([10.10](10_platform.md#1010-képernyőmodul)): ott kérdés nélkül rögtön a teljes lista jön, és az utolsó oldal szóköze után vagy ESC-re rögtön újra a címképernyő.

> **C64-eltérés (E11):** a súgó egy oszlopban, oldalanként 23 sorral jelenik meg (0..22. sor), a 24. sorban „--Press space to continue--” (ESC: kilépés). Így mind a 46 sor látható, két oldalon (az eredeti 80×24-es kétoszlopos elrendezésben az utolsó három nem fért ki). A `!` (alshell), a `@` (státusz) és a `^R` (újrarajzolás) sora kimarad, az ESC sora `STOP` jellel szerepel. A futás két sora után két új, jel nélküli sor a nézőablak billentyűié (CRSR ⇔, CLR/HOME, [3.5](03_latoter_es_megjelenites.md#35-nézőablak-görgetés)); az egy billentyűs súgóban nincs soruk, mert a kérdés nem veszi őket válasznak ([4.2.0](#420-billentyűzet)). Az `o` sora „examine/set options” helyett „set options (not saved to disk)”, mert játék közben a beállítások nem menthetők a lemezre (E6, [4.2.5](#425-rendszer)), és a hosszabb szöveg a 8. oszloptól nem fért volna el.

Sorformátum: a jel (CTRL-es billentyűnél `^` + betű), utána a leírás tabulátorral kezdve (8-as tabpozíciók; irányos parancsnál a jel után `<dir>` áll a tab előtt; a két „run” sornak és a nézőablak két sorának nincs jele). A sor a kiíráskor áll össze: a jel és a leírás külön szövegként tárolódik, a tabulálást kitöltő szóközöket a kiírás teszi hozzá. A `*` lista 46 sora:
```
?       prints help
/       identify object
h       left
j       down
k       up
l       right
y       up & left
u       up & right
b       down & left
n       down & right
        <SHIFT><dir>: run that way
        <CTRL><dir>: run till adjacent
        <CRSR>: scroll (SHIFT: left)
        <HOME>: view back to you
f<dir>  fight till death or near death
t<dir>  throw something
m<dir>  move onto without picking up
z<dir>  zap a wand in a direction
^<dir>  identify trap type
s       search for trap/secret door
>       go down a staircase
<       go up a staircase
.       rest for a turn
--- 2. oldal ---
,       pick something up
i       inventory
q       quaff potion
r       read scroll
e       eat food
w       wield a weapon
W       wear armor
T       take armor off
P       put on ring
R       remove ring
d       drop object
c       call object
a       repeat last command
)       print current weapon
]       print current armor
=       print current rings
D       recall what's been discovered
o       set options (not saved to disk)
^P      repeat last message
STOP    cancel command
S       save game
Q       quit
F<dir>  fight till either of you dies
```
Az egyes irányok nagybetűs és CTRL-os változatainak („run left”, „run left until adjacent”, …) saját súgósora is van az egy billentyűs súgóban, de a `*` listában nem szerepelnek. Ezek a sorok nem tárolódnak, kiíráskor állnak össze: „run ” + az irány leírása a `h`…`n` sorából, CTRL-nál még „ until adjacent”.

**Felvétel részletei:** lebegve semmi nem vehető fel. Rálépéskor csendben nem történik semmi (az `m`-nél a „moved onto” üzenet sem jön), a `,` parancsra „You can't. You're floating off the ground!”, ha a mezőn tárgy van; üres mezőn lebegve is „there is nothing here to pick up”. Arany: „you found <n> gold pieces”, és a szoba aranya 0 lesz (a kapzsi szörnyek ettől a játékos felé fordulnak). `m` irány: „you moved onto <név>”. `,` üres mezőn: „there is nothing here to pick up”.

---

## 4.3 Szintváltás és játék vége

```
// mindkét parancs * – nem visz el időt
descend():  // '>'
  if ISLEVIT: "you can't. You're floating off the ground!"; return
  if not on STAIRS or level == 254: "I see no way down"; return   // a 254. a legmélyebb szint (E16)
  level++; new_level()
ascend():  // '<'
  if ISLEVIT: "you can't. You're floating off the ground!"; return
  if not on STAIRS: "I see no way up"; return
  if !has_amulet: "your way is magically blocked"; return
  level--; if level == 0: win()
  else: new_level(); "you feel a wrenching sensation in your gut"
```

**Szintváltás** (`>`, `<` és a csapóajtó, [9.1](09_csapdak.md#91-rálépés)): a szint generálása előtt a teljes képernyő azonnal törlődik, a státuszsor is, mint az eredetiben (`clear()` a `new_level` elején); a generálás alatt a 24. sorban „descending...” (`>`, csapóajtó), illetve „ascending...” (`<`) látszik, amíg a státuszsor újra ki nem rajzolódik. Az üzenetsáv addigi szövege (pl. a kör üzenetei a csapóajtó előtt) a sávban marad, és a következő üzenettel (pl. „you fell into a trap!”) együtt rajzolódik ki újra. Az új játék első szintjén nincs felirat: ott a „Hello <név>, just a moment while I dig the dungeon...” üzenet látszik az üzenetsávban ([0.1](00_attekintes.md#01-indítás)), és amikor a játékos megkapja az irányítást, a sáv üres.

> **C64-eltérés (E25):** az eredetiben nincs felirat a szintváltásnál, és a halál, illetve a győzelem után a képernyő azonnal törlődik, és a sírkő, illetve a győzelmi képernyő jön (lent). A C64-en a szint generálása legfeljebb kb. 4 másodperc ([10.8](10_platform.md#108-erőforrás-keretek)), a képernyőmodul betöltése 4–7 másodperc ([10.10](10_platform.md#1010-képernyőmodul)), és közben a képernyő nem változna, ezért szintváltáskor felirat, a játék végén előbb az üzenete látszik, `--More--`-val, a betöltés alatt pedig a „loading...” állapotjelzés ([10.7](10_platform.md#107-lemezkezelés)). Így a játékos a kör üzeneteit is elolvashatja, mielőtt a képernyő törlődik.

> **C64-eltérés (E16):** a mélység 8 bites, a legmélyebb szint a 254. Innen nincs lefelé út: a lépcsőn a `>` „I see no way down”, és csapóajtó sem keletkezik ([2.9](02_szintgeneralas.md#29-csapdák)). A lépcső megvan, mert amulettel ezen lehet felfelé indulni. A korlát azért nem 255, mert a kincses szoba szörnyei egy szinttel mélyebb szint szerint jönnek létre ([2.8](02_szintgeneralas.md#28-tárgyak-put_things)), és ennek is el kell férnie 8 biten. Az eredetiben a mélységnek nem volt felső korlátja.

**Halál:** a játékos elveszíti az aranya 10%-át (`gold -= gold/10`), pontszám = a maradék arany.

A halál pillanatában a kör addigi térképváltozásai és a státuszsor kirajzolódnak, és a kör üzenetei után (vagy egyedül, ha a sáv üres) „You die...” jelenik meg (E25, fent). A billentyűpuffer kiürül, így az előre leütött billentyűk nem lépnek át a `--More--`-n; a `--More--` után szóközre a képernyő törlődik, és a 24. sorban „loading...” mellett betöltődik a képernyőmodul `death` fájlja. A sírkövet és a győzelmi képernyőt a képernyőmodul jeleníti meg ([10.10](10_platform.md#1010-képernyőmodul)).

> **C64-eltérés (E11, E17):** a sírkő a 40 oszlopos képernyőre 9 oszloppal balra tolva jelenik meg, és nincs rajta évszám, mert a C64-nek nincs valós idejű órája: a 18. sor üres marad.

- *Sírkő:* mindig, mint az eredetiben a `tombstone` opció alapértékével (E26, [4.2.5](#425-rendszer)), 13 sor a képernyő 8. sorától, a talaj a 20. sorban; a szövegsorok a 19. oszlop körül középre igazítva (kezdőoszlop = `19 − (hossz + 1) / 2`), üres sor nélkül egymás alatt:
```
              __________
             /          \
            /    REST    \
           /      IN      \
          /     PEACE      \
         /                  \
         |      <név>       |        ← 14. sor
         |    <arany> Au    |        ← 15. sor
         |   killed by a    |        ← 16. sor; „an” magánhangzónál, éhhalál/fagyásnál nincs névelő
         |    <halálok>     |        ← 17. sor
         |                  |        ← 18. sor (az eredetiben az évszám)
        *|     *  *  *      | *
________)/\\_//(\/(/\)/\//\/|_)_______
```
- Halálokok: szörny → a szörny neve; `arrow`, `bolt`, `dart` (névelővel), `hypothermia` (Ice monster), `starvation` (névelő nélkül).

**Kilépés** (`Q`): „really quit?” az üzenetsávban; csak `y`-ra lép ki, minden más billentyűre (ESC-re és `Y`-ra is) a sáv törlődik, és nem telik idő. Kilépéskor a játék azonnal véget ér (a kör hátralévő része elmarad), a képernyő törlődik, és az utolsó előtti sorban „You quit with <n> gold pieces”; pontszám = arany, levonás nélkül.

**Győzelem:** az 1. szintről az amulettel felfelé lépve, mint a halálnál, a kör üzenetei után „You climb out into the daylight...” és `--More--` jön, a billentyűpuffer ürítésével (E25, fent); szóközre a képernyő törlődik, és a 24. sorban „loading...” mellett betöltődik a `victory`. Utána a képernyőmodul győzelmi képernyője ([függelék](fuggelek_uzenetkatalogus.md#mentés-kilépés-indítás-vége)), szóközre az eladás: a csomag minden tárgya eladásra kerül; pontszám = arany + a tárgyak értéke. A tárgy értékét az eladás előtti ismerete adja, utána a tárgy és a típusa azonosítódik, így egy későbbi, azonos típusú tárgy már ismertként kel el. Az eladási lista a „Worth  Item” fejléc után soronként `<betű>) <érték, 5 jegyre igazítva>  <név>` (a név az azonosítás utáni), végül „<n>  Gold Pieces” az eladás előtti arannyal; tördelés és lapozás a 40 oszlopos listák szerint ([4.2.6](#426-tárgyválasztás-listák-és-tárgyparancsok)). Az utolsó oldalon a 24. sor üres marad, és a lista nem vár: ott a `title` betöltésének „loading...” felirata, utána a „--Press space to continue--” jelenik meg (lent, a játék vége után).

| tárgy | érték |
|---|---|
| étel | 2 × darab |
| fegyver | alapérték × (3 × (hplus + dplus) + darab) |
| páncél | alapérték + 100 × (9 − arm) + 10 × (alap védelem − arm) |
| tekercs, bájital | alapérték × darab; ha a típus nem volt ismert, a fele |
| gyűrű | alapérték (+ a kő értéke, [8.8](08_targyak.md#88-azonosítás-és-nevek)); protection / add strength / dexterity / increase damage: + 100 × mod, ha mod > 0, különben összesen 10; ha nem volt azonosítva, a fele |
| pálca/bot | alapérték + 20 × töltés; ha nem volt azonosítva, a fele |
| Amulett | 1000 |

A negatív érték 0-nak számít.

> **C64-eltérés (E11):** az eladási listában a név után nincs a használat utótagja („(weapon in hand)”, „(being worn)”, „(on left hand)”, „(on right hand)”). Az eladott tárgynál ennek nincs jelentősége, és nélküle a sorok ritkábban törnek 40 oszlopon (pl. „b)   335  +1 ring mail [protection 4]” egy sorban elfér).

**A játék vége után:**

> **C64-eltérés (E8):** ranglista nincs. Az eredeti a játék végén beolvasta, frissítette és kiírta a legjobb tíz játék listáját (a `rogue -s` kapcsolóra is kiírta); 1541-gyel ez a játék vége utáni lemezes várakozásnak kb. a fele volt, ezért elmaradt ([10.10](10_platform.md#1010-képernyőmodul)).

Halál, kilépés és győzelem után a képernyőmodul `title` fájlja töltődik be; közben a sírkő, a kilépés sora vagy az eladási lista látszik, a 24. sorban „loading...” ([10.7](10_platform.md#107-lemezkezelés)). A betöltés után a közben leütött billentyűk elvesznek, a 24. sorban a felirat helyén „--Press space to continue--”, és szóközre jön a címképernyő ([10.10](10_platform.md#1010-képernyőmodul)).

> **C64-eltérés (E11):** az eredeti „[Press return to continue]” (a terminálról egy sort olvasott, ezért RETURN-re várt) helyett „--Press space to continue--”, szóközre, mint a többi teljes képernyős várakozás. Az eredetiben az eladási lista után rögtön ez a kérdés jött; itt a lista utolsó oldala nem vár külön, hogy a `title` betöltése alatt a játékos a listát olvassa, és ne kelljen kétszer továbblépnie.
