#ifndef TESTS_H
#define TESTS_H

#include <stdbool.h>
#include <stdint.h>

// a struct Item miatt: nélküle a prototípusokban egy új, másik struktúratípus jönne létre, és mivel az Oscar64 túlterheli a
// függvényeket, a hívás rossz változatra mutatna („Cannot assign incompatible types”)
#include "../state.h"

void run_test_screens(void);        // a tesztképernyők menüje: mindegyik billentyűre indul, ESC-re vissza a menübe; nem tér vissza

// egy önteszt: az i. próbát futtatja, igaz = sikerült
// int, nem bool: az Oscar64 1.32.273 a függvénymutatón át hívott 8 bites visszatérési értéket rossz helyről olvassa
int test_RN(uint16_t i);
int test_rnd(uint16_t i);
int test_ROLL(uint16_t i);
int test_spread(uint16_t i);
int test_saturating_arithmetic(uint16_t i);
int test_format(uint16_t i);
int test_convert_text_to_number(uint16_t i);
int test_key_decode(uint16_t i);
int test_view_follow(uint16_t i);
int test_prepare_message_text(uint16_t i);
int test_text_list_rows(uint16_t i);            // a 40 oszlopos lista sorai: a hosszú tétel szóhatáron törik, a folytatósor behúzással; a szélesség legalább a lista végének szövege
int test_text_list_window_fit(uint16_t i);      // az overwrite ablakba fér-e: az üres oszlop és a lista végének sora is kell; a teli csomag hosszú nevekkel nem fér el
int test_window_restore(uint16_t i);            // az ideiglenes ablak bezárása után a képernyő bájtra azonos a megnyitás előttivel (a megnyitás az üzenetsávot törli)
int test_list_row_not_joined(uint16_t i);       // a tárgylista-sor után a kérdés új sávban kezdődik, és a listasor sem fűződik az előző üzenethez; más üzenetek összefűződnek
int test_cleared_last_message(uint16_t i);      // új játéknál (clear_last_message) a CTRL-P üres sávot hoz, az üzenet és a listasor után is
int test_prompt_input_space(uint16_t i);        // a kérdés csak akkor fűződik az előző üzenethez, ha a beviteli mezője is elfér mögötte
int test_message_chars_fitting_row(uint16_t i);
int test_message_chars_fitting_bar(uint16_t i);
int test_map_flags(uint16_t i);
int test_seed(uint16_t i);                      // a seed bájtjai az időzítőből, a raszter-sorból és a jiffy óra alsó bájtjából, a jiffy óra másik két bájtjával XOR-olva (10.6)
int test_copy_text(uint16_t i);                 // a szöveg és a táblaelem a lezáró nullával, legfeljebb max_length karakter, a lezáró nullára mutat; a táblaelem címe; a játék szövegeivel is; a $01 és a megszakítás tiltása a hívás után ugyanaz, mint előtte
int test_copy_text_pairs(uint16_t i);           // egy hosszú, párkódot tartalmazó játékszöveg minden hosszal kimásolva a teljes másolat eleje, pontosan a megadott hosszon vágva (egy pár közepén is), a lezáró nulla után a puffer érintetlen; a teljes másolatban nincs párkód
int test_raster_interrupt(uint16_t i);          // játék közben $01 = $35 (KERNAL ki), egy nem létező fájl megnyitása és lezárása után is; a STOP-jelző $FF; a raszter-IRQ kilapozott és belapozott KERNAL mellett is megtartja az A, X és Y regisztert, és a jiffy óra egyet lép
int test_nmi_during_copy(uint16_t i);          // a RAM-beli NMI-vektor ugyanoda mutat, mint a $0318; a CIA2 időzítőjének NMI-je a kilapozott ROM melletti másolás közben visszatér, és a másolás hibátlan
int test_disk_file(uint16_t i);                 // SEQ fájl a játék lemezén: a hiányzó fájl „62, FILE NOT FOUND”, írás egy blokknál hosszabban, a meglévő fájl írása „63, FILE EXISTS” és nem rontja el, visszaolvasás a fájl végéig, a név a könyvtárban PETSCII-ben, törlés; utána $01 = $35
int test_disk_pending_delete(uint16_t i);       // a két részben végzett törlés: a hiányzó fájlé sem hiba, a meglévő fájl törlődik, közben a hibacsatorna nyitva, a KERNAL kilapozva; a befejezetlen törlést a SEQ fájl megnyitása előbb befejezi
int test_disk_device_not_present(uint16_t i);   // hiányzó egységnél a megnyitás, a lezárás és a törlés (a két részben végzett is) hamis, „device not present”, és nem marad nyitott fájl; utána $01 = $35, és a raszter-IRQ fut
int test_diagonal_step(uint16_t i);
int test_neighbor_visibility(uint16_t i);
int test_careful_run(uint16_t i);
int test_passage_turn(uint16_t i);
int test_blind_run(uint16_t i);                 // a vakon indított óvatos futás ajtó mellett sem áll meg, a látás visszatérte után sem; vakon nincs kanyarkövetés
int test_stairs_seen_by_step(uint16_t i);       // a lépcsőre lépve a játékos látta a lépcsőt (seen_stairs)
int test_search(uint16_t i);                    // a titkos ajtó, a rejtett csapda (a típusa marad) és a titkos folyosó előkerül; a rejtett csapdára esett tárgy alatt a csapda nem, a látható és a már megtalált mező sem változik
int test_search_penalty(uint16_t i);            // hallucinálva és vakon a keresés nehezebb: a titkos ajtó esélye 400 próbából 1/5, 1/8, 1/7, 1/10, a rejtett csapdáé 1/2, hallucinálva 1/5 szerint, rögzített maggal
int test_monster_types(uint16_t i);
int test_monster_table(uint16_t i);
int test_monster_order(uint16_t i);
int test_monster_generation(uint16_t i);
int test_monster_tiles(uint16_t i);
int test_monster_visibility(uint16_t i);
int test_tile_visibility(uint16_t i);           // a mező látszik-e (cansee): világos szobában az egész szoba, sötétben és folyosón a szomszédos, folyosón átlósan sarkon át nem
int test_blind_view(uint16_t i);                // vakon semmi nem látszik: a szobába lépés és a look_around nem rajzol (az ébresztés lefut), a lámpafény és kilépéskor a padló marad; a látás visszatértekor szobában a szoba kirajzolódik, folyosón nem
int test_monster_detection_view(uint16_t i);    // szörnyérzékeléskor minden szörny kirajzolódik, a nem látott inverzen, a végén eltűnik; belépéskor inverzen, kilépéskor inverzen marad; a look_around a láthatatlant kihagyja, nem ébreszti
int test_hallucination_view(uint16_t i);        // hallucinálva a körülnézés és a kör eleji újrasorsolás véletlen jelei (a látott lépcső marad), a vége a valódi jelekkel (vakon csendben); a dobások és a látott térkép nem függenek a nézőablaktól
int test_monster_waking(uint16_t i);            // az aljas, az alvó, a kapzsi szörny ébredése, lebegve és belépéskor; a kényszerített ébresztés; stealth gyűrűvel az aljas nem ébred, a kapzsi igen; aggravate monster gyűrűvel az új szörny ébren születik
int test_medusa_gaze(uint16_t i);               // a Medusa pillantása egyszeri esély, a sikeres mentődobás után sem próbálkozik újra; világos szobában messziről, sötétben és folyosón csak a szomszédból; vakon, hallucinálva és kikapcsolva nem; a nem látott neve "something"
int test_monster_chase(uint16_t i);
int test_monster_destination(uint16_t i);       // a célpont: a szoba tárgya, ha a játékos nincs a szobában és nem látja a szörnyet; a carry 0 típusé és a foglalt tárgy nem; J3
int test_greedy_monster(uint16_t i);            // az ébredő ork a szoba aranyára megy, ráül, nem veszi fel; ha a játékos felveszi, őt üldözi; más szörny felveheti, és a jelző törlődik; tárgy célpontnál arany nélküli szobában a játékos a célpont
int test_destination_taken(uint16_t i);          // ha a célpont tárgyat egy másik szörny vagy a játékos (az aranyat is) felveszi, a rá tartó szörnyek célpontja a játékos lesz, a más tárgyra tartóké marad
int test_monster_pickup(uint16_t i);            // a szörny felveszi a célpont tárgyat, a mező padló; ha a játékos látja, a tárgy jele nem tér vissza (J32), ha nem, az emlék marad; az útjában álló játékost megtámadja (J33)
int test_strength_bonuses(uint16_t i);
int test_monster_names(uint16_t i);
int test_player_hit_rate(uint16_t i);
int test_monster_hit_rate(uint16_t i);
int test_move_attack(uint16_t i);
int test_monster_attack(uint16_t i);
int test_fight_diagonal(uint16_t i);
int test_fight_detected_target(uint16_t i);     // a nem látott szörny ellen nem indul f-harc („I see no monster there”, idő nélkül), szörnyérzékeléssel igen
int test_command_state_reset(uint16_t i);       // új játékhoz (reset_command_state) a kamikaze f-harc és a futás leáll, a célpont jelölése törlődik
int test_fight_hit_limit(uint16_t i);
int test_fight_other_attack(uint16_t i);
int test_fight_target_moves(uint16_t i);
int test_monster_kill(uint16_t i);
int test_monster_drops(uint16_t i);             // a megölt szörny tárgyai a körüli 3×3 üres mezőire esnek (a játékosé nem), a láthatók kirajzolódnak; szörny alá esve az alatta lévő jel a tárgyé; hely nélkül a tárgy elvész
int test_monster_removal(uint16_t i);
int test_fight_target_death(uint16_t i);
int test_experience_levels(uint16_t i);
int test_ice_monster(uint16_t i);
int test_vampire(uint16_t i);
int test_wraith(uint16_t i);
int test_rattlesnake(uint16_t i);               // a marás erőcsökkenésének aránya két szinten, a legnagyobb erő nem változik; sustain strength gyűrűvel nincs erőcsökkenés, és „a bite momentarily weakens you”
int test_strength_change(uint16_t i);           // az erő a határok között, a legnagyobb erő csak nő; az add strength gyűrű a tárolt erőt nem változtatja, a gyűrűkkel számolt is a határok között (J42)
int test_flytrap(uint16_t i);
int test_flytrap_hold(uint16_t i);
int test_xeroc_reveal(uint16_t i);
int test_confused_steps(uint16_t i);            // zavarodottan a lépések 80%-a véletlen, a 3×3 mezői egyforma eséllyel; a helyben maradás nem visz időt, és a futás véget ér
int test_confused_monsters(uint16_t i);         // a zavarodott véletlen lépés szörnyre és kőzetbe nem lép, a körülzárt játékos helyben marad idő nélkül; az álcázott xerocot megtámadja
int test_confused_fight(uint16_t i);            // zavarodottan az f-harc a véletlen lépésnél véget ér, az ellépőnél is (J37)
int test_aquator(uint16_t i);                   // a rozsda a viselt páncélt eggyel rontja, a határig; a védettet, a bőrpáncélt nem, maintain armor gyűrűvel sem, a kikapcsolt Aquator sem; páncél nélkül nincs hatása
int test_nymph(uint16_t i);                     // a nimfa egy használaton kívüli mágikus tárgyat lop, kötegből egy darabot (J31), az amulettet is, és eltűnik a tárgyaival; ha nincs mit, marad, a felhúzott gyűrűt sem lopja el
int test_leprechaun(uint16_t i);                // a leprechaun aranyat lop (pénz nélkül is), és eltűnik a tárgyaival; a megölt leprechaun aranya leesik
int test_lit_room_drops(uint16_t i);            // világos szobában a megölt szörny tárgyai a játékostól két mezőre esve is azonnal kirajzolódnak
int test_vanishing_monster_turn(uint16_t i);    // a lopás után eltűnő gyorsított nimfának nincs második lépése, a többi szörny egyszer lép, a TILE_MONSTER bitek rendben; a nimfa a tábla végén és elején
int test_player_death(uint16_t i);
int test_wielded_damage(uint16_t i);            // a kézben tartott tárgy sebzése az erő bónuszával: üres kéz 1x4, bot 2x3, pálca 1x1, más tárgy 0x0; a nem fegyver tárgy rekordja nem bónusz
int test_ring_bonuses(uint16_t i);              // a dexterity és az increase damage gyűrű bármilyen kézben tartott tárggyal hat, üres kézzel nem; a protection gyűrű a mágia elleni mentődobást könnyíti
int test_thrown_damage(uint16_t i);             // a dobott tárgy sebzése: íjjal kilőtt nyíl 2x3 az íj bónuszaival, íj nélkül 1x1, tőr 1x4, bot 2x3, pálca 1x1, bájital 0x0; a gyűrűk nem hatnak
int test_throw_landing(uint16_t i);             // a kötegből egy darab repül, címke nélkül, a kőzet és az ajtó előtt esik le; a kéz kiürül; ha nincs helye, elvész a saját szavával (J8); az átkozott használt tárgy és a betelt tárgytábla
int test_throw_attack(uint16_t i);              // a szörnyön megáll a tárgy, felébreszti; találatnál elfogy, hibánál mellé esik; a fegyver és a nem fegyver üzenete
int test_throw_xeroc(uint16_t i);               // az álcázott xeroc megállítja a tőrt (J12), az első dobás leleplezi, és a dobás eltalálhatja
int test_throw_monster_confusion(uint16_t i);   // a monster confusion után az első dobott találat összezavarja a szörnyet, a közelharc üzeneteivel; a második már nem; vakon a „confused” üzenet elmarad
int test_throw_animation(uint16_t i);           // a repülés mezőnként 2 képkockát vár, utána a sor a látott térkép; vakon, a nézőablakon kívül, az üzenetsáv alatt és jump_to_run_end melletti futás közben nem vár
int test_player_armor(uint16_t i);              // a védelem a viselt páncélé, levéve a BASE_ARMOR; a státuszsorban a kezdő páncéllal Arm:4, levéve Arm:0; a protection gyűrűk modja levonódik, a státuszsorban is (J11), más modos gyűrűé nem; az Str az add strength gyűrűvel együtt, a legnagyobb erő nélküle (J42)
int test_item_chances(uint16_t i);
int test_levels_without_food(uint16_t i);
int test_item_table(uint16_t i);                // a tárgytábla betelik, utána nincs hely; felszabadítás után újra van
int test_item_lists(uint16_t i);                // tárgylista: beszúrás az üres listába, az elejére, a végére, a közepére; törlés az elejéről, a közepéről, a végéről
int test_item_initial_values(uint16_t i);       // minden típus kezdőértéke érvényes, a véletlen rész nélkül és vele is
int test_item_groups(uint16_t i);               // kötegekkel teli tárgytáblában is mind különböző a kötegazonosító
int test_item_name_lists(uint16_t i);           // a nevek és az álnevek listái: minden elem kisbetűvel kezdődik, és egy listán belül mind különböző
int test_item_pseudonyms(uint16_t i);           // új játéknál minden típus ismeretlen, az álnevek a lista tartományában, ismétlés nélkül; pálca és bot is van
int test_scroll_titles(uint16_t i);             // az i. seeddel indult játék tekercsfeliratai érvényesek és mind különbözők, az előállításuk nem hívja az RN-t
int test_item_names(uint16_t i);                // kézzel összerakott tárgyak neve betűre a 8.8 példái szerint, az elnevezett típusok és a címkék `called` alakjával, és a használatban lévő tárgy utótagjával is
int test_longest_item_name(uint16_t i);         // a leghosszabb név (20 karakteres típusnévvel, kézben tartott bot) betűre egyezik, és semmilyen név nem hosszabb az ITEM_NAME_LENGTH_MAX-nál, a 20 karakteres típusnévvel, címkével és utótaggal sem
int test_discovery_list(uint16_t i);            // a `D` listája: az ismert és az elnevezett típusok egyszer, a semmi sor, a `*` elválasztói, hívásonként új sorrend, az RN érintetlen
int test_name_pool(uint16_t i);                 // a névkészlet MAX_NAMES nevet tárol, utána betelt; a felszabadított hely újra foglalható, az átnevezés helyben marad; a fejlesztői mód foglaltsági üzenete
int test_label_freed_with_item(uint16_t i);     // az új tárgynak nincs címkéje; a tárgy felszabadítása a címkéjét is felszabadítja, a szintváltáskor a padlón maradtét is
int test_label_merge(uint16_t i);               // a címke nélküli köteg átveszi a beolvadó tárgy címkéjét, a címkés kötegé marad, és a beolvadóé felszabadul
int test_pack_nameable_list(uint16_t i);        // a `c` listájából az étel és az amulett kimarad; ha nincs más, „you don't have anything appropriate”
int test_ask_pack_item(uint16_t i);             // a tárgy kérdése: a nézőablak billentyűi nem válaszok, a hibás betűre „not a valid item”, és újra a kérdés
int test_name_item(uint16_t i);                 // a `c` menete leütésekkel: üres mező, átnevezés elírással, ESC, törlés, üres sáv, azonosított típus, címke, hosszkorlát, étel és amulett, betelt névkészlet
int test_pack_slots(uint16_t i);                // a csomag helyei darabszám szerint, a kötegelt fegyver egy hely; betelt csomagba csak a meglévő köteghez csatolt fegyver fér
int test_pack_letters(uint16_t i);              // egy tárgy kivétele után a többi betűje marad, az új tárgy a legkisebb szabad betűt kapja
int test_pack_order(uint16_t i);                // a csomag típus szerint rendezett: az új tárgy az azonos altípusúak, különben az azonos típusúak után kerül
int test_pickup_by_step(uint16_t i);            // futva a tárgyra lépve felveszi, a futás megáll, és a mező újra folyosó; az `m` a padlón hagyja; a `,` felveszi, és a mező újra padló
int test_pickup_gold(uint16_t i);               // az arany a pénzhez adódik, nem kerül a csomagba, és a rekordja felszabadul
int test_pickup_full_pack(uint16_t i);          // betelt csomagnál a tárgy a jelével együtt a padlón marad, és a --More-- alatt a játékos már az új mezőn látszik
int test_pickup_levitating(uint16_t i);         // lebegve a tárgyra lépés (az `m` is) nem veszi fel a tárgyat, és nem ad üzenetet; a futás megáll
int test_drop_stack_piece(uint16_t i);          // a bájitalkötegből egy darab kerül le új rekordként, a köteg a csomagban marad; a nyílköteg egészben
int test_drop_full_table(uint16_t i);           // betelt tárgytáblánál a köteg darabolása elmarad, és semmi nem változik; egy egész tárgy lerakható
int test_amulet_carried(uint16_t i);            // az amulett felvéve a játékosnál van, lerakva nincs (a csomagból adódik, J29)
int test_wield_item(uint16_t i);                // a `w`: a `*` lista csak fegyver; páncélra és használt tárgyra elmarad; bármi más kézbe vehető; az átkozott a kézben marad; üres kör nincs
int test_wear_armor(uint16_t i);                // a `W`: a `*` lista csak páncél; nem páncélra üres kör nélkül; a páncél egy üres kör után kerül fel, azonosítva; második nem; halálnál elmarad
int test_wear_stolen_armor(uint16_t i);         // a `W` üres körében a nimfa ellopja a felveendő páncélt: az nem kerül fel (J34)
int test_take_off_armor(uint16_t i);            // a `T`: páncél nélkül nem visz időt; az átkozott rajta marad üres kör nélkül; egy üres kör után lekerül; halálnál elmarad
int test_put_on_ring(uint16_t i);               // a `P`: a `*` lista csak gyűrű; a nem gyűrű időbe kerül; két szabad kéznél a kézkérdés (rossz billentyűre újra, nagybetű is jó), ESC-re, használt gyűrűre és két gyűrűnél nem visz időt (J43); egy szabad kéznél nincs kérdés; a név utótagja (on left hand) / (on right hand); az aggravate monster gyűrű felébreszti a szörnyeket; üres kör nélkül
int test_take_off_ring(uint16_t i);             // az `R`: gyűrű nélkül és a kézkérdés ESC-jére nem visz időt (J43); egy gyűrűnél nincs kérdés, a név utótag nélkül; az átkozott a kézen marad, időbe kerül; üres kör nélkül; az add strength gyűrű felhúzása és levétele a 31-es és a 3-as határon is pontosan visszaállítja az erőt (J42)
int test_starting_equipment(uint16_t i);        // az i. seeddel: a kezdő csomag betűi és sorrendje, a típusok, a bónuszok, az azonosítás, a nyilak száma; a páncél viselve, a buzogány kézben
int test_report_items_in_use(uint16_t i);       // a `)` és a `]`: „you are wielding nothing” / „wearing nothing”; különben a betű és a név, utótag nélkül; a `=` kezenként egy üzenet, üres kéznél „nothing on left/right hand”
int test_drop_item_in_use(uint16_t i);          // a `d` a használt tárggyal: az átkozott marad; a kéz kiürül, egy darabnál is; hely nélkül a köteg a kézben marad; a felhúzott gyűrű lekerül a kézről, az átkozott marad; a páncél üres körrel; halálnál elmarad
int test_timer_expiry(uint16_t i);              // a bájitalok időzítői körönként egyet lépnek, az üres körben is; az egy körben lejárók üzenetei a TIMER_ sorrendben; vakon a hallucináció csendben ér véget; a see invisible és a monster detection vége üzenet nélkül; hallucinálva a hallucinált szövegek
int test_quaff_item(uint16_t i);                // a `q`: a `*` lista csak bájital; a nem bájital marad; kötegből egy darab fogy, a kéz kiürül; az utolsó darab rekordja felszabadul
int test_potion_messages(uint16_t i);           // mind a 14 bájital üzenetei a leírt sorrendben, futó vaksággal, hallucinációval (a hallucinált szövegekkel), gyorsítással is, és amit a bájital megszüntet, annak az időzítője 0; a szörnyérzékelés üzenete csak nem látott szörny nélkül; a poison sustain strength gyűrűvel csak „you feel momentarily sick”
int test_hallucination_stairs(uint16_t i);      // a hallucináció kezdetén a lépcső látott, ha a jele a képernyőn van, a játékos rajta áll, látható ébren lévő szörny áll rajta, vagy szörnyérzékeléssel a szörny alatti emlék lépcső; futó hallucinációnál nem dől el újra
int test_see_invisible(uint16_t i);             // a see invisible után a szomszédos phantom látszik és kirajzolódik, a hatás végén a helyére az alatta lévő jel kerül; futó hatásnál és hallucinálva a bájital nem rajzol; see invisible gyűrűvel a phantom látszik, a bájital nem rajzol, és a hatás vége sem törli; a gyűrű felhúzása kirajzolja, a levétele törli, futó bájitalnál egyik sem (J5)
int test_magic_screen(uint16_t i);              // a mágia-képernyő csak a jelet tartalmazó felet mutatja (--More--, szóközre tovább): a padló mágikus tárgya vagy a mágikus tárgyat vivő szörny; mindkét félben jelnél két --More--
int test_magic_detection(uint16_t i);           // a magic detection csak tárgyas padlónál mutat: a padló vagy egy szörny csomagjának mágikus tárgya; ekkor azonosítódik, és a típus neve felszabadul, különben „strange feeling”
int test_potion_identification(uint16_t i);     // iváskor mely típusok azonosítódnak (a confusion hallucinálva nem), a többinél a kérdés: ESC-re és üres beírásra nincs név, a beírt név a típusé, az elnevezett nem kérdez; az azonosított típus neve felszabadul; betelt névkészletnél az üzenet
int test_potion_durations(uint16_t i);          // ismételt iváskor az idő összeadódik, a monster detectioné nem változik; a poison és az extra healing a hallucináció időzítőjét is törli (J35); gyorsítva újra megitatva ájulás, utána nincs lassulás-üzenet
int test_potion_values(uint16_t i);             // az i. seeddel: a poison, a gain strength és a restore strength ereje; a healing és az extra healing HP-ja és max. HP-ja a dobás szerint; a raise level, a 21. szinten csak az üzenet (J36)
int test_read_item(uint16_t i);                 // az `r`: a `*` lista csak tekercs; a nem tekercs marad; kötegből egy darab fogy, a kéz kiürül; az utolsó darab rekordja felszabadul
int test_read_look(uint16_t i);                 // olvasás után a szomszédos szörny azonnal a képernyőn van (look_around)
int test_scroll_identification(uint16_t i);     // olvasáskor mely típusok azonosítódnak, a többinél a kérdés; az azonosított típus neve felszabadul
int test_scroll_messages(uint16_t i);           // a monster confusion, a sleep (az alvás ideje), a scare monster, a remove curse (hallucinálva is) és az aggravate monsters üzenete és hatása
int test_hold_monster(uint16_t i);              // a hold monster a négyzetben az ébren lévő szörnyeket állítja meg, az egy és a több szörny üzenetével; ha nincs ilyen, „strange sense of loss”, és nem azonosítódik
int test_enchant_scrolls(uint16_t i);           // enchant armor, protect armor, enchant weapon (páncél, fegyver nélkül is), remove curse (a felhúzott gyűrűkön is, a csomagban lévőn nem): a bónuszok, az átok és a védelem, az üzenetek
int test_magic_mapping(uint16_t i);             // a magic mapping a falat, az ajtót és a lépcsőt rajzolja, a padlót és a szoba tárgyát nem; a titkos ajtó ajtó, a titkos folyosó folyosó, a rejtett csapda látható csapda lesz (a látható szörny alatt is, a tárgy alatt nem); a folyosó mezői látottak, a tárgy és a nem látott szörny helyén is folyosójel; a látható és az érzékelt szörny jele marad, az emléke frissül (J39)
int test_identify_scrolls(uint16_t i);          // az identify tekercs maga azonosítódik; üres csomagnál nincs kérdés; ESC-re és rossz fajtára újra kérdez; a bájital, a fegyver és a pálca azonosítva, a típus neve felszabadul, utána a tárgy neve; üres `*` listánál nincs azonosítás; a köteg maradéka is választható
int test_scare_monster_pickup(uint16_t i);      // a scare monster tekercs első felvétele rendben (ITEM_FOUND), a lerakott (a kötegből lerakott darab is) újra felvéve porrá válik, betelt csomagnál is
int test_scare_monster_floor(uint16_t i);       // a scare monster tekercsre a szörny nem lép rá (zavarodottan sem), a rajta álló játékost nem támadja meg; a zavarodott játékos sem lép rá
int test_scare_monster_destination(uint16_t i); // a scare monster tekercs nem lehet a tárgygyűjtő szörny célpontja
int test_teleport(uint16_t i);                  // a teleport a játékost a szoba egyetlen járható mezőjére viszi, más szobába kerülve azonosítódik, ugyanoda nem; a nézőablak követi, a lépcső látott (J40), a fogás, a medvecsapda, a futás és a billentyűpuffer kiürül; a folyosóról indulva a folyosó szörnye nem ébred
int test_create_monster(uint16_t i);            // a create monster csak járható, szörny és scare monster tekercs nélküli szomszédos mezőre tesz szörnyet (ajtó, lépcső, tárgy is lehet), mindegyikre előbb-utóbb; alszik, tárgya nincs; hely nélkül és betelt táblánál „faint cry”
int test_food_detection(uint16_t i);            // a food detection csak a padló ételére azonosítódik, és ekkor az étel-képernyő megjelenik; különben „your nose tingles”
int test_hallucinated_colors(uint16_t i);       // hallucinálva az üzenetek színe véletlen bájitalszín
int test_monster_confusion_hit(uint16_t i);     // a monster confusion után az első találat összezavarja a szörnyet, a két üzenettel; vakon csak az elsővel; ha a szörny meghal, a második elmarad
int test_zap_item(uint16_t i);                  // a `z`: a `*` lista csak pálca; nem pálcára „you can't zap with that!”, nem visz időt, a tárgy marad; üres pálcánál „nothing happens”, időbe kerül, a töltés 0 marad és a pálca is; különben a töltés eggyel fogy; a nothing pálca nem azonosítódik
int test_light_stick(uint16_t i);               // a light pálca: sötét szobában a szoba világos lesz és kirajzolódik, ajtón állva is; világos szobában is az üzenet; folyosón „the corridor glows and then fades”; mindig azonosítódik
int test_stick_monster_path(uint16_t i);        // az első szörnyig ható pálca a szoba távoli szörnyéig ér, az ajtón át a folyosóig is, a falon nem megy át; az álcázott xeroc megállítja (J12), mögé nem ér el
int test_stick_monster_effects(uint16_t i);     // invisibility, cancellation, polymorph (a helye, a jel alatta, a csomag marad, elalszik, látható új szörnynél azonosítódik), haste és slow monster (a sebesség, felébred, a fogva tartás megszűnik, a slow után a következő körben lép), teleport away (a szoba másik mezőjére, fut, a fogva tartás marad) és teleport to (a játékos mellé)
int test_magic_missile(uint16_t i);             // a magic missile mindig azonosítódik; szörny nélkül és az ellenálló szörnynél „the missile vanishes with a puff of smoke”, a szörny nem sebződik, nem ébred fel, a futás folytatódik; találatnál „you hit”, a szörny felébred, a futás megáll; a sebzés kézben tartott fegyver nélkül 1d4 + 1 + az erő bónusza (J9), fegyverrel a fegyver bónuszával több
int test_bolt_bounce(uint16_t i);               // a visszapattant villám a mindig ellenálló játékost elkerüli, és a 6. lépésben eléri a mögötte álló szörnyet (a pattanás nem lépés), a 7.-ben nem; az elkerülő szörny felébred; az üzenetek; a villám azonosítódik
int test_bolt_player(uint16_t i);               // a játékos visszapattant sugara: „you are hit by the ice” 6d6 sebzéssel, vagy „the ice whizzes by you”; a saját sugara is ölhet, a halál oka a sugár
int test_bolt_monster(uint16_t i);              // a sugár a szörnyet eltalálja (6d6 és az erő bónusza, „the bolt hits the kestrel”) vagy elkerüli, mindkettő felébreszti; monster confusion után a találat összezavarja; a tűz a sárkányról visszapattan, sebzés nélkül
int test_drain_life(uint16_t i);                // a drain life: túl gyengén „too weak”, a töltés nem fogy; célpont nélkül „tingling feeling”; szobában a szoba (az ajtón álló is), folyosón az egész folyosórendszer és az ajtóin állók, ajtón állva a szoba és a folyosó szörnyei veszítenek a játékos megfelezett HP-jából egyenlő részt, és felébrednek, más folyosóé nem; a meghalt célpont XP-t ad, „defeated” csak a látható után
int test_dragon_flame(uint16_t i);              // a sárkány lángja előbb a játékost célozza, a sorában álló szörnyet a falról visszapattanva éri el; az általa megölt szörnyért nincs XP (J6), a halál üzenete véletlenszerűen „dies” vagy „is burnt to a crisp”; a játékos halálának oka a sárkány
int test_dragon_round(uint16_t i);              // a szörnyek körében a gyorsított sárkány lángja megöl egy még nem cselekedett szörnyet: a sárkány a második lépését is megteszi, a többi szörny pontosan egyet lép (J44), a futás megáll, nincs XP; a kör végén az acting_monster NULL
int test_stick_flytrap(uint16_t i);             // a Venus flytrap a haste és a slow monster után is fogva tartja a játékost, a többi pálca után elengedi (J4)
int test_trap_reveal(uint16_t i);               // a rejtett csapda a lépésnél felfedődik és elsül, elhagyva a jele látszik; a szörny alatt rejtve marad, a lépés a szörnyet támadja; fogva tartva egyikre sem léphet, a rejtett rejtve marad (J46)
int test_trap_levitation(uint16_t i);           // lebegve egyik csapda sem sül el: a játékos a csapdára lép, a futás folytatódik, nincs üzenet és hatás; a rejtett csapda rejtve marad
int test_trap_effects(uint16_t i);              // a csapóajtó új szintet kér, a finish_trapdoor_fall egyszer teljesíti (a következő szint, az üzenet); az altatógáz, a medvecsapda (a lépések, a szörny megtámadása is, csak a számlálót csökkentik), a teleport (a csapda jele marad), a rozsda (páncél nélkül csak az üzenet) és a rejtélyes csapda; mindegyik után a futás véget ér, a billentyű elvész
int test_arrow_trap(uint16_t i);                // a nyílcsapda 1d6-ot sebez, vagy egy nyílvessző (+0,+0, azonosítatlan) a játékos mellé esik; betelt tárgytáblánál csak az üzenet; a halál oka a nyíl
int test_dart_trap(uint16_t i);                 // a dartcsapda 1d4-et sebez, és a mentődobástól függően az erő eggyel csökken, sustain strength gyűrűvel soha; a halál oka a dart, ekkor az erő marad
int test_trap_armor(uint16_t i);                // a nyíl- és a dartcsapda találati aránya páncél nélkül és plate mailben a képletből várt (J10): a páncél ritkábban engedi a találatot
int test_trap_identify(uint16_t i);             // a ^ parancs: a látható csapda neve típusonként, a rajta álló szörny nem takarja el; rejtett csapdánál (az rejtve marad), csapda nélkül és a térképen kívül „no trap there”; hallucinálva mindig egy csapda neve, véletlenszerűen
int test_trap_search(uint16_t i);               // a keresés: a rejtett csapda előkerül, a típusa marad, „you found <a csapda neve>”, típusonként, és a futás véget ér; addig nincs üzenet; hallucinálva mindig egy csapda neve, véletlenszerűen
int test_hunger_new_game(uint16_t i);           // új játéknál az étel HUNGERTIME, az éhség-állapot rendben
int test_hunger_limits(uint16_t i);             // körönként egy egység fogy; a 300 alá fogyva Hungry, a 150 alá Weak, az üzenetükkel, hallucinálva a hallucinált változattal; köztük nincs üzenet, 0-nál is Weak; az éhség nem teszi cselekvésképtelenné a játékost (J1)
int test_hunger_stomach(uint16_t i);            // a fogyás után legfeljebb STOMACH_SIZE marad (J47)
int test_hunger_rings(uint16_t i);              // a +1-es gyűrűk egy egységet fogyasztanak (a moduk nem számít), a 0-s gyűrű semmit, az amulett egyet visszaad; a see invisible gyűrű 1 / 5, a slow digestion 1 / 2 eséllyel egy egységet fogyaszt, illetve visszaad; két slow digestion gyűrűvel és az amulettel az étel nő, de legfeljebb STOMACH_SIZE (J47); 0-nál a gyűrűk és az amulett nem számít
int test_hunger_interrupt(uint16_t i);          // az éhség-állapot változása megszakítja a futást és az f-harcot (a célpont jelölése is törlődik), a változatlan állapot nem
int test_hunger_faint(uint16_t i);              // 0-nál a cselekvőképes játékos 1 / FAINT_CHANCE_DIVISOR körüli eséllyel elájul FAINT_TURNS_MIN.. körre, Faint, az üzenetével, hallucinálva a hallucinált változattal; az étel akkor is egy egységgel fogy; ájultan nem ájul el újra; csak az első ájulás szakítja meg a futást
int test_starvation(uint16_t i);                // a -STARVATION_TIME-ról még egy egység fogy, mélyebbről éhhalál (a halál oka starvation), utána nincs ájulás
int test_hunger_turn(uint16_t i);               // az üres kör (waste_time) is fogyaszt; az éhhalállal a kör véget ér, az időzítők már nem lépnek
int test_eat_item(uint16_t i);                  // a `*` lista csak az ételeket mutatja; a nem étel nem fogy el, az étel sem változik; a kötegből egy darab fogy, a kéz akkor is kiürül, ha a kötegből marad; az utolsó darab után a tárgy kikerül
int test_eat_food(uint16_t i);                  // az evés után az étel EAT_FOOD_MIN.. EAT_FOOD_RANGE-dzsel több, 0 alól 0-ról indulva, legfeljebb STOMACH_SIZE; az éhség-állapot rendben
int test_eat_taste(uint16_t i);                 // a gyümölcs dicsérete (a fruit opció nevével), az ételadag rossz íze +1 XP-vel és jó íze XP nélkül, hallucinálva a hallucinált változattal (a gyümölcsé ugyanaz); a rossz íz után jöhet a szintlépés
int test_regeneration_slow(uint16_t i);         // FAST_REGENERATION_LEVEL alatt 21 − 2 · szint körönként 1 HP (1. és 7. szint), közben a csendes körök száma nő, a gyógyuláskor 0; teli HP-nál a HP nem nő, a számláló ugyanúgy 0 lesz
int test_regeneration_fast(uint16_t i);         // FAST_REGENERATION_LEVEL-től 3 körönként 1..szint − 7 HP (10. szinten 1 és 3 is előfordul), a legalacsonyabb gyors szinten mindig 1
int test_regeneration_rings(uint16_t i);        // a regeneration gyűrű kezenként minden körben 1 HP, az alap-regeneráció mellette elmarad; legfeljebb a max. HP-ig
// a flush opció (4.2.5): kikapcsolva a szörny támadása után a leütés megmarad, bekapcsolva elvész, de az f-harcban nem; a megölt
// célpont után is elvész
int test_battle_flush(uint16_t i);
int test_regeneration_reset(uint16_t i);        // a csendes körök száma új játéknál, a szörny és a játékos támadásánál 0; az üres kör is regenerál
int test_wander_start(uint16_t i);              // az indított vándorló-időzítő spread(WANDER_TIME) tartományában (a két széle is előfordul), a dobások számlálója 0
int test_wander_countdown(uint16_t i);          // a futó időzítő körönként egyet lép, az üres körben is; lejárta után WANDER_CHECK_INTERVAL körönként egy dobás: vándorló nélkül az időzítő 0 marad, vándorlóval újraindul és egyet lép
int test_wander_frequency(uint16_t i);          // WANDER_TEST_TURNS kör alatt kb. 94 körönként jön vándorló
int test_wander_full(uint16_t i);               // betelt szörnytáblánál nem jön vándorló, az időzítő a dobás után ugyanúgy újraindul
int test_wander_monster(uint16_t i);            // a vándorló egy szoba belsejében, ébren, tárgy nélkül, a vándorló sorrend típusával (két mélységen); szörnyérzékelés nélkül nem rajzolódik ki
int test_wander_detection(uint16_t i);          // szörnyérzékeléssel a nem látott vándorló inverzen kirajzolódik, hallucinálva véletlen betűvel
int test_wander_player_room(uint16_t i);       // a játékos szobájában (az ajtaján állva is) nem jön vándorló, a többi szobában igen; folyosón állva mindegyikben
int test_wander_maze(uint16_t i);              // folyosón vagy labirintusban állva a játékos folyosórendszeréhez tartozó labirintusban nem jön vándorló, a többi szobában és labirintusban igen
int test_wander_no_space(uint16_t i);          // ha a játékos területén kívül nincs szoba, nem jön vándorló, és az időzítő ugyanúgy újraindul (J48)
int test_ring_searching(uint16_t i);           // a searching gyűrű körönként keres, két gyűrűvel kezenként; az üres körben nem; a gyűrű nem azonosítódik
int test_ring_teleportation(uint16_t i);       // a teleportation gyűrű körönként 1/50 eséllyel teleportál, két gyűrűvel kezenként; az üres körben nem; a gyűrű nem azonosítódik

#define SCROLL_TITLE_TEST_SEED_COUNT  200       // ennyi seeddel indul új játék a tekercsfeliratok tesztjében
#define STARTING_EQUIPMENT_TEST_SEED_COUNT  100 // ennyi seeddel készül a kezdőfelszerelés a tesztjében (a nyilak száma véletlen)

struct Item;

bool is_item_type_and_subtype_valid(uint8_t type, uint8_t which);   // a véletlen tárgy típusa és altípusa érvényes (test_items.c)
bool are_item_initial_values_valid(const struct Item *item);        // a tárgy kezdőértékei a típusa szerint érvényesek (test_items.c)
uint8_t get_tested_subtype_count(uint8_t type);                     // a típus altípusainak száma; az aranynak és az amulettnek egy van, which = 0 (test_items.c)
bool is_item_list(uint8_t list_first, const uint8_t *expected, uint8_t count);  // a lista elemei sorban éppen az expected első count eleme, utána vége (test_items.c)
// a hand kézre egy új which altípusú gyűrű kerül modifier moddal, a csomagba nem; a clear_item_table leveszi; a tárgy indexe
// (test_equipment.c)
uint8_t put_test_ring(uint8_t hand, uint8_t which, int8_t modifier);
bool does_message_bar_start_with(const char *text);     // az üzenetsáv első sora ezzel a szöveggel kezdődik (test_text_list.c)
bool is_message_bar_empty(void);                        // az üzenetsáv első sora üres (test_text_list.c)
// az üzenetsáv sorai a záró szóközök nélkül, a sortörésnél szóközzel összefűzve éppen ez a szöveg; a sor, amelyben véget ér, utána üres,
// a következő sorokat nem nézi (test_text_list.c)
bool is_message_bar_text(const char *text);
// a tesztprogram kiírásának mentése és visszaállítása, ha a teszt a térképet a képernyőre rajzolja (pl. show_map_changes)
// (test_text_list.c)
void save_test_program_screen(void);
void restore_test_program_screen(void);

// a játék vége (test_endings.c)
// a death fájl a lemezről a játékállapot-blokk helyére töltődik, a képernyője kirajzolódik, és a hívás után a $01, a raszter-IRQ és a
// fő régió változói a játékbeliek; utána a játékállapot érvénytelen, a következő tesztnek nulláznia kell (reset_game_state)
int test_gold_after_death(uint16_t i);  // halálkor az arany 10%-a elvész, lefelé kerekítve
int test_death_module(uint16_t i);
// a sírkő a halálokok mindegyikére: a név (15 karakteres is), az arany és a halálok középre igazítva, a név fölött egy, alatta két, az
// arany alatt egy üres sor, a névelő (a, an, nincs)
#define TOMBSTONE_CASE_COUNT  8
int test_tombstone(uint16_t i);
// sírkő nélkül a „Killed by…” sor a 22. sorban, ha nem fér el, szóhatáron a 23. sorban folytatódik
#define KILLED_BY_CASE_COUNT  6
int test_killed_by_line(uint16_t i);
int test_win_at_first_level(uint16_t i);        // az 1. szinten a `<` amulett nélkül nem győzelem, amulettel az, és a szint nem változik
// a „really quit?” után ESC-re, `n`-re és `Y`-ra nincs kilépés, `y`-ra van; utána üres képernyő, az utolsó előtti sorban a kilépés
// sora az arannyal, levonás nélkül
int test_quit(uint16_t i);
// a ranglistához átadott adatok: halálnál a levonás utáni arany, az aktuális szint és a halálok, amulettel a „killed with Amulet” ok;
// kilépésnél az arany levonás nélkül és az aktuális szint (amulettel is quit); győzelemnél az arany és a legmélyebb szint
int test_game_result(uint16_t i);
// a képernyőmodul betöltése utáni állapot: két soros üzenet után a message_forget_bar a képernyőt nem változtatja, utána a sáv
// törlése és egy új üzenet a látott térkép első sorát nem rajzolja vissza
int test_forget_message_bar(uint16_t i);
// az új játék előkészítése bármilyen előző tartalom után ugyanazt adja a térkép előtti részben, a térképrétegeket és ami utánuk van,
// nem írja (ott fut a title); az 1. szint, a kezdő hp, a kezdőfelszerelés 5 tárgya, nincs szörny, padlótárgy, arany és halál
int test_new_game_preparation(uint16_t i);
// a victory fájl a lemezről a térképrétegek helyére töltődik: a térkép előtti rész és a fő régió változói megmaradnak; a győzelmi
// képernyő 19 inverz sora, a többi sima, az utolsóban a szöveg vége; a hívás után a $01 és a raszter-IRQ a játékbeliek; a
// következő tesztek a modult használják, a térképet nem írhatják
int test_victory_module(uint16_t i);
// az eladás típusonként (4.3): a tárgy értéke az aranyhoz adódik, az ismeretlen tekercs, bájital, gyűrű és pálca a felét éri, a
// negatív érték 0; utána a tárgy és a típusa azonosított
#define ITEM_WORTH_CASE_COUNT  16
int test_item_worth(uint16_t i);
int test_sale_list(uint16_t i);                 // az eladási lista: a fejléc, tárgyanként a betű, az érték és az azonosított név (a kézben tartott fegyveré is utótag nélkül), végül az eladás előtti arany; a 24. sor üres (nem vár)
// a title fájl a lemezről a térképrétegek helyére töltődik; a címképernyő sorai a helyükön; más leütésre nincs választás, az `R` a
// betöltést, az `n` a név bekérése után (RETURN) az új játékot választja (kis- és nagybetűvel is), utána üres a képernyő; a `?` a
// súgó után újra a címképernyőt adja; az `S` a ranglista (sérült fájlnál az üzenet és két szóköz) után szintén; a hívás után a $01,
// a raszter-IRQ és a fő régió változói a játékbeliek
int test_title_menu(uint16_t i);
// a súgó (4.2.6): egy billentyűre a sora (az irányos, a CTRL-os és az ESC jele is), a futás összerakott sorai, ismeretlenre
// „Unknown character”, és nem vár; a teljes súgó első oldala ESC-re, a második szóközre, az utolsó szóközre vége; a játék `?`
// parancsa után a teljes súgóból a képernyő visszaáll, egy billentyű sora a sávban marad; a nézőablak billentyűire a következő
// leütésre vár
int test_help(uint16_t i);
// a jel magyarázata (`/`, 4.2.6): mind a 18 ismert jel leírása, a nagybetűre (a két szélén is) a szörny neve, a szomszédos jelre, a
// kisbetűre, a `$`-ra és a vezérlőkódra „unknown character” (a vezérlőkód ^ + betűként); ESC-re üres sáv; a nézőablak billentyűire
// a következő leütésre vár
int test_identify_symbol(uint16_t i);
// a ranglista beszúrása (4.3), szabályonként egy eset: üres listára; a 0 soha; csökkenő sorrend; a 3 bájtos pontszám; az
// ugyanannyi pontosak mögé; nem tele listán a legkisebb is; tele listán a legkisebbnél kisebb és a vele egyenlő nem, a nagyobb igen,
// az utolsó kiesik; a név legalább ugyanannyi pontos nem-győztese mellé nem (mindhárom nem-győztes ok); ha az új jobb, a név régi
// bejegyzése esik ki, tele listán is; győzelmek korlátlanul, a név nem-győztese megmarad, a név győzelme nem számít; pontos
// névegyezés; az eredmény az új bejegyzés indexe
#define SCORE_INSERTION_CASE_COUNT  17
int test_score_insertion(uint16_t i);
// a ranglista kiírása: a fejléc, a 3 soros bejegyzés kiemelve (az első sora a 0. oszloptól, a folytatósorai a behúzás után inverzek,
// a sor többi része normál), a 2 soros, a pontosan 40 karakteres, a halálok névelővel, „an”-nal és névelő nélkül, a 24. sorban
// TEXT_PRESS_SPACE; 10 db 3 soros bejegyzés két oldalon: a 8. nem törik ketté, a második oldal a 0. sortól, a kiemelés ott is
int test_score_list(uint16_t i);
// a ranglista a játék vége után: fájl nélkül a bejegyzés kiemelve, a fájl létrejön; meglévő fájlnál az új a régi mögé, a fájl
// visszaíródik; a 0 pontszám nem kerül fel, a fájl nem íródik; a SCORE_MAX fölötti pontszám SCORE_MAX; sérült fájlnál az üzenet,
// utána szóközre a lista a bejegyzéssel, és a fájl nem íródik vissza
int test_scores_after_game(uint16_t i);
// a beállítások menüje (4.2.5): a sorok értékei, a betűk és a mezők, a `-` és az ESC, a fájlnév tiltott jele, a device tartománya
int test_options_menu(uint16_t i);
// a címképernyő új játékánál a név bekérése (a title betöltve): RETURN-re a név marad, a beírt név a helyére kerül, a beírtat
// letörölve a név marad, ESC után újra a menü és a név nem változik, a hosszú névből PLAYER_NAME_LENGTH_MAX betű; utána üres a képernyő
int test_title_name(uint16_t i);
// a játék vége utáni várakozás (a title betöltve): a pufferben váró leütés elvész, a 24. sorban TEXT_PRESS_SPACE, más leütésre nem
// lép tovább, szóközre igen
int test_title_after_game(uint16_t i);

// a mentés (test_save.c), a játék lemezén, a teszt fájlnevével
// az első kérdésnél ESC-re, rossz billentyű után ESC-re (utána a CTRL-P „Please answer Y or N.”) és a fájlnév ESC-ére nincs mentés,
// a fájl nem jön létre, a file opció nem változik
int test_save_escape(uint16_t i);
// „N”, üres fájlnév után újra a kérdés, a beírt névből a tiltott jelek kimaradnak; a mentés sikerül, a név a file opcióba kerül, az
// állapotjelzés utána törlődik, utána $01 = $35, és a raszter-IRQ fut; a fájl a 10.7 szerint (fejléc, a visszafejtett és kibontott
// beállításblokk és játékállapot-blokk, összeg, vége), és a futásokkal teli állapot fájlja a kibontott hossz tizedénél rövidebb
int test_save_new_file(uint16_t i);
// a létező fájlnál rossz billentyű, `n` után újra az első kérdés, ott ESC, illetve a felülírás kérdésénél ESC: nincs mentés, a fájl
// megmarad; `Y`, `Y`-ra felülíródik az új állapottal; utána a fájl törölhető
int test_save_overwrite(uint16_t i);
// a hiányzó egységnél (9-es) nincs mentés, „Disk error: device not present.”, a játék folytatható: a játékállapot-blokk bájtra
// változatlan, és a játék nem ért véget; utána $01 = $35, és a raszter-IRQ fut
int test_save_device_not_present(uint16_t i);
// a TILE_MONSTER bit minden mezőn törölve, majd a szörnytáblából újraépítve a térkép flagrétege bájtra ugyanaz
int test_rebuild_monster_tile_flags(uint16_t i);
// a betöltés az első kérdésnél ESC-re és a hiányzó fájlnál („Disk error: 62, FILE NOT FOUND.”) elmarad, a beállítások nem változnak;
// ESC után nem vár, a hiba után csak szóközre megy tovább, és utána a 24. sor üres; a többi hibás betöltés is így vár
int test_restore_escape_and_missing(uint16_t i);
// mentés, majd egy másik állapot után a betöltés: a játékállapot-blokk bájtra a mentés előtti, a beállítások a mentettek (a file
// opció a fájl neve), a következő dobások ugyanazok, a fájl eltűnik a lemezről, a sávban „File name: savetest.”; a blokkon kívüli
// állapot alaphelyzetben: a játék vége (győzelem, mentés, halál) törölve, a futás leállt, a CTRL-P a „File name: savetest.”-et hozza
// vissza, nem a betöltés előtti üzenetet; az első parancs előtt (finish_restore) a törlés sikerült, a parancs leütése megmarad, a
// második hívás nem vár; utána $01 = $35, és a raszter-IRQ fut
int test_restore(uint16_t i);
// az egy bájtjában megváltoztatott és a csonka mentésfájl betöltése „Sorry, saved game is out of date.” üzenettel elmarad, a
// beállítások nem változnak, a fájl megmarad
int test_restore_out_of_date(uint16_t i);
// a halott játékos mentése betöltéskor „"He's dead, Jim".”, a betöltés elmarad, a fájl törlődik
int test_restore_dead_player(uint16_t i);
// ha a betöltés után a mentésfájl nem törölhető (itt: hiányzó egység), az első parancs előtt „Disk error: device not present.” a
// fájlnév után, a parancs leütése elvész, szóközre megy tovább, utána a 24. sor üres, és a játék véget ér, mint a mentés után;
// utána $01 = $35, és a raszter-IRQ fut
int test_restore_delete_failed(uint16_t i);
// a hiányzó egységnél (9-es) nincs betöltés, „Disk error: device not present.”, a beállítások nem változnak; utána $01 = $35, és a
// raszter-IRQ fut
int test_restore_device_not_present(uint16_t i);
// a beállításfájl a játék egységén: rossz billentyű után `y`-ra mentés, utána üres sáv, és a beolvasás visszahozza a mentett
// beállításokat; `n`-re és ESC-re nincs mentés; utána a KERNAL ki van lapozva, és a raszter-IRQ fut
int test_options_file(uint16_t i);
// a beolvasás: a hibátlan fájl beállításai bekerülnek; ismeretlen verziónál, rövidebb és hosszabb fájlnál, nullával le nem zárt
// névnél, rossz inven-nél és device-nál és hiányzó fájlnál a beállítások nem változnak
#define OPTIONS_FILE_INVALID_CASE_COUNT  8
int test_options_file_invalid(uint16_t i);
// a ranglista fájlja a device egységén, 10, 1 és 0 bejegyzéssel: az írás a régi fájlt felülírja, a fájl bájtjai a 10.7 szerint
// (verzió, szám, bejegyzésenként a pontszám alacsony bájttal előbb, a név, az ok, a szint, a halálok, utána vége); a beolvasás
// visszahozza a bejegyzéseket; mindkettő után üres a sáv, a KERNAL ki van lapozva, és a raszter-IRQ fut
#define SCORE_FILE_CASE_COUNT  3
int test_score_file(uint16_t i);
// a sérült ranglistafájl (10.7): a hibátlan beolvasódik, üzenet nélkül; ismeretlen verziónál, 10-nél több bejegyzésnél, a jelzettnél
// rövidebb és üres fájlnál, nullával le nem zárt névnél, ismeretlen oknál és halálok-kódnál (a kódok és a betűk között, a 'Z' után)
// üres lista és „Score file is damaged.”; utána a KERNAL ki van lapozva, és a raszter-IRQ fut
#define SCORE_FILE_DAMAGED_CASE_COUNT  9
int test_score_file_damaged(uint16_t i);
// a hiányzó ranglistafájl: üres lista üzenet nélkül, az írás létrehozza; a kikapcsolt egységnél (9-es) üres lista, az olvasás és az
// írás is „Disk error: device not present.”, utána a platform fut, és a meglévő fájl megmarad
int test_score_file_missing_and_no_device(uint16_t i);

// szint-önteszt: hosszú, VICE-ben warp módban
#define LEVEL_TEST_LEVEL_COUNT  1000            // ennyi véletlen szint, rögzített magokkal
#define LEVEL_TEST_DEPTH_COUNT  4               // ennyi mélységen, felváltva (test_level.c)

#define LEVEL_MOVE_TEST_LEVEL_COUNT  100        // ennyi szinten lépnek a szörnyek, ugyanazokkal a magokkal, mint a generálás tesztjében

int test_level_generation(uint16_t i);          // az i. szint generálása és ellenőrzése: szobák, labirintusok, összekötés, tárgyak, a szörnyek kezdő tárgyai, csapdák
int test_level_monster_moves(uint16_t i);       // az i. szinten körök a játékos lépésével, előbb 5, aztán minden szörny üldöz (a tárgygyűjtők a szobájuk tárgyait is felveszik): a lépéseik után is érvényesek a szörnymezők és a tárgylisták; közben a kör idejét méri
#define LEVEL_AMULET_TEST_LEVEL_COUNT  10       // ennyi maggal, magonként két szint
int test_level_amulet_loot(uint16_t i);         // amulettel a legmélyebb elért szint fölött üres a padló, a legmélyebb elért szinten van arany vagy tárgy, de újabb amulett nincs
#define LEVEL_TRAP_TEST_LEVEL_COUNT  10         // ennyi szint a legmélyebb mélységen
int test_level_traps(uint16_t i);               // a legmélyebb szinten csapóajtó nélküli csapdák; a csapda helykeresése rejtett csapdát nem ad (J45): ha egy kivételével minden padló rejtett csapda, azt az egyet adja, ha az is, semmit
bool show_level_room_ratios(void);              // mélységenként a sötét szobák és a labirintusok várt és kapott száma, a test_level_generation után; igaz, ha mind a tűrésen belül (leállított futásnál nem ítél, igazat ad)
bool show_level_generation_times(void);         // mélységenként a leglassabb szintgenerálás képkockában, a test_level_generation után; igaz, ha mind a 3 másodperces kereten belül
void show_level_turn_times(void);               // mélységenként egy kör ideje a képkocka százalékában, a test_level_monster_moves után

#endif
