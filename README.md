# project_rogue_C64

A *Rogue: Exploring the Dungeons of Doom* 5.4.4-es változatának újraírása **Commodore 64-re**.

**Játékosoknak:** a játék letölthető az itch.io-ról: [korvuskroax.itch.io/rogue-c64](https://korvuskroax.itch.io/rogue-c64); a használati útmutató angolul a [docs/manual.md](docs/manual.md)-ben van: a játék indítása és a töltés ideje, a címképernyő menüje, a billentyűk és a parancsok, a beállítások, a mentés és a betöltés, és az eltérések az eredetitől. Ez a README a fejlesztésről szól: a fordításról, a tesztekről és az eszközökről.

<img src="release/itch_io/cover.png" alt="Rogue for C64: borítókép" width="630">

## Build

### A játék fordítása és indítása

Szükséges: **Oscar64** (`C:\oscar64`), **Python 3** (`C:\Python312`, a szövegek és a címképernyő képének tömörítéséhez és az indítókód ellenőrzéséhez), **Exomizer** 3.1.2 (`C:\exomizer`, [bitbucket.org/magli143/exomizer](https://bitbucket.org/magli143/exomizer), a kiadási build tömörítéséhez) és **VICE** (`C:\GTK3VICE-3.10-win64`; a `c1541`-ével készül a kiadási lemezkép). Ha máshol vannak, a `build.bat` (`OSCAR64`, `PYTHON`, `EXOMIZER`, `C1541`), a `run.bat` és a `test.bat` (`VICE`) elején kell átírni az utat.

| parancs | mit csinál |
|---|---|
| `build.bat` | lefordítja a játékot: `build\rogue.prg` (a program tömörítés nélkül), `build\rogue_sfx.prg` (a program és a szövegek egy önkibontó fájlban) és `build\rogue.d64` (a kiadási lemezkép) |
| `run.bat` | lefordítja, majd elindítja VICE-ban a lemezképről (autostart) |
| `build.bat dev monsters` | a fejlesztői build a szörnyek és a térkép parancsaival: `build\rogue_dev_monsters.prg` és `build\rogue_dev_monsters.d64` ([Fejlesztői build](#fejlesztői-build)) |
| `build.bat dev items` | a fejlesztői build a tárgyak parancsával és kimutatásaival: `build\rogue_dev_items.prg` és `build\rogue_dev_items.d64` |
| `build.bat dev monsters 12345` | a fejlesztői build rögzített seeddel (itt 12345); az `items`-szel ugyanígy |
| `run.bat dev monsters`, `run.bat dev items 12345` | ugyanez, és elindítja VICE-ban |
| `run.bat full`, `run.bat dev monsters full` | bármelyik `run.bat` teljes képernyőn |
| `test.bat` | lefordítja az összes tesztprogramot, és a nem interaktívakat lefuttatja ([Tesztprogramok](#tesztprogramok)) |
| `test.bat core`, `test.bat core monsters` | csak a felsorolt tesztprogramokat; az interaktívat (`screens`) megnyitja VICE-ban |
| `test.bat skip level` | mindet, a felsoroltakat csak lefordítja |
| `test.bat help` | a használat és a tesztprogramok nevei |
| `build.bat test core` | csak lefordít egy tesztprogramot: `build\test_core.prg` és `build\test_core.d64` |

Mindegyik bárhonnan indítható (PowerShellben `.\build.bat`, `.\run.bat`, `.\test.bat`). A C64-en (vagy VICE-ban a lemezkép csatolása után) kézzel: `LOAD"ROGUE",8` vagy `LOAD"ROGUE",8,1`, majd `RUN`. A játékot csak VICE-ban próbáltuk ki, valódi gépen nem: 1541-es, 1571-es és 1581-es meghajtó-emulációval, a 8–11. egységről ([spec 10.1](docs/spec/10_platform.md#101-célgép)).

**A lemezkép tartalma:**

| fájl | tartalom |
|---|---|
| `rogue` | a játék, BASIC-indítósorral; a kiadásban a szövegekkel, a KERNAL alatti kóddal és a `$03D2`-es régió kódjával (a beállítások menüje) együtt, egy önkibontó fájlban (a `build\rogue_sfx.prg`), amely induláskor kb. 7 s alatt bomlik ki, közben a 24. sorban „loading...” látszik ([10.2](docs/spec/10_platform.md#102-memória)) |
| `texts` | csak a fejlesztői build és a tesztprogramok lemezén: a játék szövegei tömörítve és a tábláik, valamint a KERNAL alatti kód (a szintgenerálás); a játék induláskor tölti be a ROM-ok alatti RAM-ba, közben a 24. sorban „loading...” látszik ([10.2](docs/spec/10_platform.md#102-memória)) |
| `death` | a képernyőmodul halál-fájlja: a sírkő; a játék a halál után tölti be a játékállapot-blokk helyére ([10.10](docs/spec/10_platform.md#1010-képernyőmodul)) |
| `victory` | a képernyőmodul győzelmi fájlja: a győzelmi képernyő, a csomag eladása és az eladási lista; a játék a győzelem után tölti be a játékállapot-blokk térképrétegeinek helyére ([10.10](docs/spec/10_platform.md#1010-képernyőmodul)) |
| `title` | a képernyőmodul címképernyő-fájlja: a címképernyő a képpel és a menüvel, a név bekérése, az új játék előkészítése és a beállításfájl írása; induláskor és a játék vége után töltődik be a térképrétegek helyére, a címképernyő képe mögé ([10.10](docs/spec/10_platform.md#1010-képernyőmodul)) |

A `texts`-et és a képernyőmodul fájljait a fordító ugyanabban a menetben írja ki, mint a játékot, a lemezképre és a `build` mappába is (`build\texts.prg`, `build\death.prg`, `build\victory.prg`, `build\title.prg`); ezeket minden build felülírja, a tesztprogramoké is. A kiadási buildben a fordító a `$03D2`-es régiót is külön fájlba írja (`build\low_memory.prg`, lent). A `build.bat` ezután a `build\rogue.prg`-t, a `build\texts.prg`-t, a `build\low_memory.prg`-t és a kibontás feliratát (`build\decrunch_caption.prg`, ezt a `build.bat` írja) az Exomizerrel egy önkibontó fájlba tömöríti (`build\rogue_sfx.prg`, a kiírása a `build\exomizer.log`-ban), és a lemezképet a `c1541`-gyel újra elkészíti: rajta az önkibontó fájl `rogue` néven, a `title`, a `death` és a `victory` ([10.2](docs/spec/10_platform.md#102-memória)). Az Exomizer kiírásából a `build.bat` azt is ellenőrzi, hogy a tömörített adat nem lóg-e a kibontó táblájába (`$0334–$03CF`), és nem éri-e el a felirat helyét; ha igen, hibával leáll, és a `src/platform/platform.c` `DECRUNCH_SAFETY_OFFSET`-jét kell növelni. A kiadási `build\rogue.prg` önmagában nem indítható, mert a szövegeket nem tölti be, és a `$03D2`-es régió sincs benne. A lemeznek játék közben bent kell lennie: ha a `title` (a fejlesztői buildben és a tesztprogramokban már a `texts`) nem tölthető be, „insert the game disk and press space” jelenik meg, és szóközre a játék újrapróbálja.

A szövegek forrása a `src/texts.c` és a `src/texts.h`, ezeket kell szerkeszteni. A `build.bat` fordítás előtt a `compress_texts.py`-jal elkészíti a `src/texts.c` tömörített változatát (`build\texts.c`), és a játékba ez fordul. Csak akkor készül újra, ha a `src/texts.c` vagy a program újabb nála. A program bájtpár-kódolással tömörít: a leggyakoribb szomszédos bájtpárok a 128–255 kódokat kapják, egymás után, így egy pár tagja egy korábbi pár is lehet (legfeljebb 5 mélységig), és a játék kiolvasáskor bontja ki őket. Ezért a szövegekben csak 128 alatti bájt lehet. A program hibával leáll, ha a `src/texts.c`-ben valamit nem ismer fel, vagy ha egy szövegben 128 feletti bájt van. A kiírt fájlt visszaolvasva és visszabontva ellenőrzi, a végén kiírja a méretet, pl. `Szovegek tomoritve: 9905 -> 5769 bajt, es a parok tablaja 256 bajt (128 par)` ([1.4.4](docs/spec/01_adatmodell_es_flagek.md#144-szövegek)).

A címképernyő képe az `img/rogue_logo.png` (320 képpont széles, a magassága 8 többszöröse, most 72, a háttér fekete, a rajz egy másik színnel; a játékban világosszürke), ezt kell szerkeszteni. A `build.bat` a fordítás előtt a `pack_title_picture.py`-jal a VIC cellasorrendjébe alakítja és tömöríti (`build\title_picture.c`), és a `title`-be ez fordul. Csak akkor készül újra, ha a kép vagy a szkript újabb nála. A szkript hibával leáll, ha a kép mérete nem jó, egynél több nem fekete színe van, vagy az utolsó képpontsora nem üres (ott vált a VIC a szöveges képernyőre); a tömörítést visszabontva ellenőrzi, és kiírja a méretet, pl. `Cimkep tomoritve: 2880 -> 1220 bajt`. A kép a képernyő 1. sorától kezdődik; ha a magassága változik, a sorai számát a `src/title_picture.h`-ban (`TITLE_PICTURE_ROW_COUNT`) is át kell írni, különben a fordítás hibával leáll. A formátum, a kép helye a memóriában és a megjelenítése: [10.10](docs/spec/10_platform.md#1010-képernyőmodul), A címképernyő képe.

Minden build egészében méretre fordul, az ismétlődő kódrészek alprogramba kiemelésével (`-Os -Oo`, `build.bat`). A játék 2026-12-04 óta, mert különben nem fér el; addig csak a nem időkritikus fájlok fordultak így, fájlonként (`#pragma optimize(size, outline)`), a térkép elérői (`map`), a szintgenerálás és a szövegek `-O2`-vel. A fejlesztői build 2026-11-29 óta fordul méretre. A tesztprogramok is így fordulnak, hogy ugyanazt a kódot teszteljék és mérjék, ami a játékba kerül. Az ára a mostani `-O2`-höz képest: a kör kb. 25–40%-kal, a szintgenerálás kb. 20–25%-kal lassabb. A leglassabb szint 193 képkocka (2026-12-17 óta az RN táblák nélkül szoroz, [10.5](docs/spec/10_platform.md#105-aritmetika)), a keret 200 ([10.8](docs/spec/10_platform.md#108-erőforrás-keretek)). Méretre fordítva az Oscar64 hibás kódot fordít, ha egy függvény a saját paraméterének címét adja át ([Oscar64-hibák](#oscar64-hibák-és-megkerülésük), 15.), ezért ilyenkor a paramétert előbb helyi változóba kell másolni; ez minden fájlra, a tesztekre is vonatkozik. A hely terve és a mért ár: [10.8](docs/spec/10_platform.md#108-erőforrás-keretek).

A szintgenerálás (a `rooms.c`, a `corridors.c`, és a `level.c`-ből a `generate_level` és a `new_level`), a súgó (`help.c`) és a felfedezések listája (`discoveries.c`, csak a mentéssel együtt, a fejlesztői buildben nem) a KERNAL alatti RAM-ban fut; a kiadásban a programmal együtt bomlik ki, a fejlesztői buildben és a tesztprogramokban a `texts` fájlból töltődik be ([10.2](docs/spec/10_platform.md#102-memória)). Ide a `src/platform/code_under_kernal.h` beemelése után a `#pragma code(code_under_kernal)` és a `#pragma code(code)` sor közötti függvények kerülnek. Csak olyan kód lehet itt, amely lemezművelet közben nem fut, és lemezműveletet sem hív, közvetve sem, mert közben a KERNAL be van lapozva.

A kiadásban a `$03D2–$07FF` RAM-ban is van kód, egy saját régióban (`low_memory`, a `src/platform/platform.c`-ben): a beállítások menüje (`options_menu.c`), az `input.c` két ritkán futó bekérése (`input_option_text`, `ask_yes_or_no`), mert a fő régióban nem fértek el, és 2026-12-22 óta a súgó két sora a nézőablak billentyűiről (`help.c`), tömörítetlenül, mert a szövegek közé nem fért el; a szövegek táblájában (`text_help_descriptions`) a nevükkel szerepelnek, ezt a `compress_texts.py` a többsoros táblákban is elfogadja. A régiót a fordító külön fájlba írja (`build\low_memory.prg`), és a kibontás tölti a helyére (fent). Ide a `src/platform/low_memory.h` beemelése után a `#pragma code(LOW_MEMORY_CODE)` / `#pragma data(LOW_MEMORY_DATA)` / `#pragma bss(LOW_MEMORY_BSS)` és a `#pragma code(code)` / `#pragma data(data)` / `#pragma bss(bss)` sor közötti függvények kerülnek. A fejlesztői buildben és a tesztprogramokban a régió nincs: ott a makrók a fő régió szakaszai, a menü pedig a tesztprogramokban a KERNAL alatt van (`options_menu.c`). A régió eleje a kibontó táblájának vége és a biztonsági távolság (`DECRUNCH_SAFETY_OFFSET`) után van, a vége a BASIC-indítósor előtt ([10.2](docs/spec/10_platform.md#102-memória)).

A képernyőmodul fájljai (`death`, `victory`, `title`) a játékállapot-blokk helyére töltődnek, a fordító külön fájlként írja ki őket a lemezre, a régiójuk nevével ([10.10](docs/spec/10_platform.md#1010-képernyőmodul)). Egy fájl kódja, adatai és kezdőérték nélküli változói a `src/platform/screen_module.h` beemelése után a `#pragma code(death_code)` / `#pragma data(death_data)` / `#pragma bss(death_bss)` és a `#pragma code(code)` / `#pragma data(data)` / `#pragma bss(bss)` sor közé kerülnek (`src/death_screen.c`), a régió a `src/platform/platform.c`-ben van. A függvények helyi változói a fő régió veremkeretébe kerülnek, ezért a nagyobb pufferek a fájl `_bss` szakaszában vannak. A modul a játék függvényeit és változóit közvetlenül használja, a játékállapot-blokkot (`game`) viszont nem, mert a betöltés felülírja; a betöltés után a játék sem rajzolhat belőle (térkép, státuszsor, az üzenetsáv törlése). A blokk induláskor nem nullázódik: új játék előtt a `prepare_new_game` nullázza a térképrétegek előtti részt (a térképrétegeket az első szint generálása tölti ki), a fejlesztői build indulásakor és a tesztprogramokban a `reset_game_state` az egészet. Az új játék előkészítése (`prepare_new_game` és amit csak az hív) a játékban a `title`-ben van, a fejlesztői buildben és a tesztprogramokban a fő régióban: ezt a `#pragma code(NEW_GAME_CODE)` / `#pragma data(NEW_GAME_DATA)` sor dönti el (`src/platform/screen_module.h`).

A `build.bat` a végén kiírja a szabad helyet a fő régióban és a ROM-ok alatt, a kiadásban a `$03D2`-es régióban is; a ROM-ok alattit a `.map` két régiósorából számolja (a régió mérete és a foglalt méret különbsége): a `texts` régióéból (`$D000–$DFFF`, csak szöveg kerülhet ide) és az `under_kernal` régióéból (`$E000–$FFF9`, kód és szöveg), és az utóbbit külön is kiírja. Emellett a dinamikus vermet is ellenőrzi, és figyelmeztet, ha abból kevesebb használható, mint a legnagyobb igény. A használható rész a `.map` STACK sora, 2 bájttal kevesebb, mert a verem ennyivel a sor vége előtt indul. A legnagyobb igény a játékban és a fejlesztői buildben 6 bájt (a listák visszahívásai, `show_text_list` és `draw_list_entries` 3–3 bájt), a tesztprogramokban 10 (a tesztfuttató, `run_test_table` még 4 bájt). A figyelmeztetés nem hiba, a fordítás elkészül.

A csak induláskor futó kód (a platform és a képernyő beállítása, a karakterkészlet, a fejlesztői buildben és a tesztprogramokban a szövegek betöltése) a játékállapot-blokk címén van, és a kiadásban az első címképernyő képe, illetve az első játék előkészítése felülírja ([10.2](docs/spec/10_platform.md#102-memória)). Ide csak az kerülhet, ami a `src/platform/startup_code.h` szabályainak megfelel. Minden fordítás után a `build.bat` a `check_startup_code.py`-jal ellenőrzi a `.asm` és a `.map` alapján, hogy a szakaszba csak a `main` (a tesztprogramokban az `init_test_program`) hív, és csak függvény elejére; ha más kód hív vagy ugrik bele (pl. egy `-Oo` által kiemelt közös kódrészbe), a fordítás hibával áll le. 2026-12-04-én a játékban 66, a fejlesztői buildben 100 (`monsters`), illetve 38 (`items`) bájt használható ([10.2](docs/spec/10_platform.md#102-memória)).

### Fejlesztői build

A `dev` paraméterrel a fordító a `DEVMODE` makróval fordít ([M00-04](https://github.com/KorvusKroax/project_rogue_C64/issues/4), [10.9](docs/spec/10_platform.md#109-fejlesztői-build-és-determinizmus)). A fejlesztői build 2026-12-04 óta kétféle, mert egyben már nem fér el; a fajtáját a második paraméter adja:
- **`build.bat dev monsters`** (`DEV_MONSTER_TOOLS`): a szörnyek és a térkép parancsai (F2 szörny létrehozása, F4 minden szörny üldöz, F5 teljes térkép, F6 lassítás). Ebben nincs `Q` (kilépés), mert nem fér el.
- **`build.bat dev items`** (`DEV_ITEM_TOOLS`): a tárgyak parancsa (F7 tárgy létrehozása, a tárgytábla csúcsértékével) és a névkészlet foglaltsága.

A közös parancsok (F1 új szint, F3 az `inven` opció) mindkettőben megvannak; a másik fajta parancsának F-billentyűje nem csinál semmit. Beállítások menüje a fejlesztői buildben nincs: az `o` a futás két opcióját váltja körbe (`dev_toggle_run_options`, `src/dev/dev_commands.c`). A játékfájlokban a csak az egyik fajtában létező hívások (pl. a névkészlet kimutatása a `game.c`-ben, a teljes térkép a `view.c`-ben) a makrójuk alatt vannak. A tesztprogramok mindkét makróval fordulnak. A fejlesztői build a játék, és mellette csak ennyi; a kiadási buildbe ezekből semmi nem kerül:
- **`DEV_CHECK(feltétel, "üzenet")`** (`src/dev/dev.h`): hamis feltételnél kiírja az üzenetet és a forrásbeli helyet (fájl:sor), majd a program megáll; a képernyő és a memória marad, így a VICE monitorában megnézhető. A kiadási buildben nincs ilyen makró, ezért játékfájlban csak `#ifdef DEVMODE` alatt használható. Jelenleg csak a `map.c` térképírás-ellenőrzése használja, ideiglenesen, és mivel a fejlesztői buildben és a robotprogramban nincs rá hely, csak a tesztprogramokban (`#ifdef TEST_PROGRAM`).
- **Seed:** induláskor kiíródik; az `S` billentyűvel kézzel megadható, vagy a harmadik paraméterrel (`build.bat dev monsters 12345`) fordításkor rögzíthető, így egy hiba ugyanazzal a seeddel újra előidézhető. RETURN-re indul a játék.
- **Fejlesztői parancsok** játék közben, az F-billentyűkön (`src/dev/dev_commands.c`; a kiadási buildben az F-billentyűk nem adnak kódot), pl. új szint, ugrás mélységre, szörny és tárgy létrehozása, teljes térkép. A lista, és hogy melyik melyik fajtában van: [10.9](docs/spec/10_platform.md#109-fejlesztői-build-és-determinizmus). Egyik sem visz el időt.

A fejlesztői buildben és a tesztprogramokban a pálcák kódjának a sugár (`fire_bolt`) utáni része (`sticks.c`: a drain life, a szörnyre ható pálcák és az elsütés) a KERNAL alatt van, mert a fő régióban nem fér el; a fájl eleje a sugárral a fő régióban marad, hogy a ROM-ok alatt a szövegeknek is jusson hely. Ugyanígy az evés (`hunger.c`: `eat_food`) is a KERNAL alatt van. A fordító vermének keretei itt nagyobbak, ezért a verem 576 bájt (`platform.c`).

Az öntesztek és a tesztképernyők nem a fejlesztői buildben vannak, hanem külön tesztprogramokban ([M05-05](https://github.com/KorvusKroax/project_rogue_C64/issues/55)), így a fejlesztői build memóriáját nem terhelik.

### Tesztprogramok

Minden tesztprogramnak saját belépési pontja és teszttáblája van (`src/dev/main_test_<név>.c`), és a `DEVMODE`, valamint a `TEST_PROGRAM` makróval fordul (a robotprogram kivétel, a táblázat alatt); az utóbbi alatt azok az ellenőrzések vannak, amelyekre a fejlesztői buildben nincs hely (most a térképírásé). A forráslista mindegyiknél a teljes játék és az összes tesztfájl (`build.bat`, `TEST_SOURCES`), de az Oscar64 csak azt fordítja bele, amit a program hív. Új tesztfájlt a `TEST_SOURCES`-ba kell felvenni; új tesztprogramhoz elég egy új `main_test_<név>.c`, a `test.bat` magától megtalálja. Ahol a tesztek üzenetet adó játékkódot futtatnak (pl. szörnytámadás), a program a sáv alatt kezdi a kiírást, és kikapcsolja a `--More--` várakozását (`set_message_more_wait(false)`, csak a `DEVMODE` fordításban létezik), mert a tesztben nincs, aki szóközt nyomjon. A billentyűre váró játékkódnak (pl. a `c` beviteli mezője) a teszt a `set_test_keys` leütéseit adja; az előre leütött billentyűt (pl. a teleport ürítéséhez) a `put_key_into_buffer` teszi a billentyűpufferbe; ezek is csak a `DEVMODE` fordításban léteznek. A tesztprogramok a fejlesztői buildhez hasonlóan induláskor betöltik a szövegeiket és a KERNAL alatti kódjukat a lemezképükről (ha egyiket sem használják, a fájljuk üres, és nincs mit betölteni), ezért a `.d64`-ről kell indítani őket; a `test.bat` is így teszi.

| név | mit tesztel | szabad hely (2026-12-21) |
|---|---|---|
| `combat` | az erő harci táblái; a szörny neve az üzenetekben (a nem látotté szörnyérzékeléssel is a valódi; hallucinálva a képernyőn látott betű szerint, az inverz is betű, más jelnél véletlen); a játékos és a szörny találati aránya 20 000 csapásból, rögzített maggal, a képletből számolthoz képest (±1%), a szörnyé a cselekvésképtelen játékos ellen is (+4), és a sebzés tartománya; a kézben tartott tárgy sebzése az erő bónuszával: üres kéz, bot és pálca (az anyaguk szerint), más tárgy, amelynek a rekordja nem számít bónusznak; a szörnyre lépő játékos támad, a szomszédos ébren lévő szörny támad; az `f`-harc szabálytalan átlónál nem indul, és véget ér a HP-határnál (kamikazénál nem), más szörny támadására, a célpont elmozdulásakor és halálakor; a nem látott szörny ellen nem indul („I see no monster there”), szörnyérzékeléssel igen; a szörny halála: kikerül a táblából, a játékos megkapja az XP-jét (16 777 215-nél telítődik); a szintlépés küszöbei és HP-ja; a különleges támadások: az Ice monster fagyasztása és a fagyhalál (a kikapcsolt Ice monster nem fagyaszt), a Vampire szívása és az aránya, a Wraith szintszívása (J2), a Rattlesnake marása (a mérgezés elleni mentődobás aránya két szinten, az erőcsökkenés), az erő határai és a legnagyobb erő, a Venus flytrap szorítása (a fogás és a mellé ütés sebzése, a kikapcsolt flytrap, a halála elengedi a játékost, a mellé ütés is ölhet); fogva tartva csak a flytrapra lehet lépni, a többi lépés időbe kerül, és véget vet a futásnak és az `f`-harcnak (J25); az álcázott xeroc megtámadása csak leleplezi, a saját támadása is leleplezi, vakon egyik sem, hallucinálva „heavy! That's a nasty critter!”, és a jele véletlen betű; zavarodottan a lépések kb. 80%-a véletlen (a 3×3 mezői egyforma eséllyel), a helyben maradás nem visz időt, és véget vet a futásnak, a véletlen lépés szörnyre és kőzetbe nem lép, az álcázott xerocot megtámadja, és az `f`-harc a véletlen lépésnél véget ér, az ellépőnél is (J37); a játékos halála (utána a szörnyek nem lépnek, az f-harc véget ér) és az új játék kezdőértékei; a játékos védelme a viselt páncélé, páncél nélkül az alapérték, és ezt mutatja a státuszsor Arm értéke; a gyűrűk: a dexterity és az increase damage bármilyen kézben tartott tárggyal (bájitallal is) a modjával növeli a találati arányt és a sebzést, üres kézzel nem; a protection gyűrű modja a védelemből levonódik (a státuszsor Arm értékében is, J11), más modos gyűrűé nem, és a mágia elleni mentődobás aránya a modjával nő; maintain armor gyűrűvel nincs rozsda; sustain strength gyűrűvel a Rattlesnake marása nem csökkenti az erőt, és „a bite momentarily weakens you”; az add strength gyűrű a tárolt erőt nem változtatja, a gyűrűkkel számolt erő is a határok között marad, a státuszsor Str értéke a gyűrűvel együtt, a legnagyobb erő nélküle (J42); új játékhoz a kamikaze f-harc és a futás leáll | 4 744 bájt |
| `core` | RNG, számok és szövegből szám, billentyűkódok, nézőablak-követés, üzenetsáv-tördelés, a 40 oszlopos lista sorai és az *overwrite* ablakba férése, a képernyő visszaállása az ideiglenes ablak után, a listasor (a betű nélküli is) nem fűződik össze más üzenettel, és a CTRL-P változatlanul hozza vissza, új játéknál pedig üres sávot hoz, a beviteli mezős kérdés csak akkor fűződik az előző üzenethez, ha a mező is elfér mögötte, térképflagek; a státuszsor mezői mindkét sorban a 0., 11., 22. és 34. oszlopban, a hosszabb érték egy szóközzel utána tolja a következőt, és a sor 40 karakternél levágódik; a seed bájtjai (az időzítő, a raszter-sor és a jiffy óra alsó bájtja, a jiffy óra másik két bájtjával XOR-olva); a szövegek kiolvasása (a játék szövegeivel, a ROM-ok alól is, egy lap végén kezdődő táblából is; a `$01` és a megszakítás tiltása a hívás után ugyanaz), és a CIA2 NMI-je a kilapozott ROM melletti másolás közben visszatér; a párkódok kibontása: egy hosszú játékszöveg minden hosszal kimásolva a teljes másolat eleje, pontosan a megadott hosszon vágva (egy pár közepén is), a szövegben van egymásba ágyazott párkód, a másolatban nincs párkód; a raszter-IRQ: a RAM-beli `$FFFE` a regisztereket mentő belépésre mutat, játék közben és egy sikertelen fájlmegnyitás után `$01 = $35`, a `$91` értéke `$FF`, egy IRQ alatt a regiszterek megmaradnak, és a jiffy óra egyet lép, kilapozott és bekapcsolt KERNAL mellett is; a lemezréteg: SEQ fájl a játék lemezén (a hiányzó fájl „62, FILE NOT FOUND”, írás egy blokknál hosszabban, a meglévő fájl írása „63, FILE EXISTS” és megmarad, visszaolvasás a fájl végéig, a név a könyvtárban PETSCII-ben, törlés), a háttérbeli törlés (a hiányzó fájlé sem hiba, közben a parancscsatorna nyitva és a KERNAL kilapozva, a meglévő fájl törlődik, a következő SEQ-megnyitás a függő törlést előbb befejezi), a hiányzó egységnél (9-es) a megnyitás, a lezárás és a törlés (a háttérbeli is) „device not present”, utána `$01 = $35`, és a raszter-IRQ fut | 17 848 bájt |
| `endings` | a játék vége: halálkor az arany 10%-ának levonása; a képernyőmodul `death` fájlja a lemezről a játékállapot-blokk helyére töltődik, és a hívása után a `$01`, a raszter-IRQ és a fő régió változói a játékbeliek; a sírkő minden halálokra (a 8. sortól, a név, az arany és a halálok középre igazítva, üres sorok nélkül egymás alatt, a névelő); a halál: a kör üzenete után „You die...” (a CTRL-P ezt hozza vissza), a `--More--` csak szóközre megy tovább, utána a `death` betöltése és a sírkő; az 1. szinten a `<` amulettel győzelem; a győzelem: a kör üzenete után „You climb out into the daylight...” (a CTRL-P ezt hozza vissza), a `--More--` csak szóközre megy tovább, utána a `victory` betöltése, a győzelmi képernyő szóközre, és az eladási lista; a `victory` fájl a térképrétegek helyére töltődik, a térkép előtti rész és a fő régió változói megmaradnak; a győzelmi képernyő; a tárgyak értéke típusonként (az ismeretlen fele, a negatív 0) és az azonosításuk; az eladási lista sorai (az utolsó oldalon nem vár, a 24. sor üres); a kilépés kérdése (csak `y`-ra) és sora; az új játék előkészítése bármilyen előző tartalom után ugyanazt adja a térkép előtti részben, és a térképrétegeket nem írja; a `title` fájl a térképrétegek helyére töltődik, utána a 24. sorban „loading...”, a címképernyő sorai (a szöveges képernyőn a 0–11. sor üres), a címképernyő képe (a kibontott kép ellenőrzőösszege, a színmátrix, a megszakításvektor, és raszter-mintavétellel a kép sorában bitképmód, a menü sorában szöveges mód), minden menüválasztás után a kép elrejtése (a vektor, a `$D018` és a VIC-bank a régi), a menü választásai (más leütésre, az `S`-re sincs választás, a nagybetű is jó, a `?` a teljes súgó után újra a menü), az új játék névbekérése (RETURN-re a név marad, a beírt név a helyére kerül, a beírtat letörölve a név marad, ESC után újra a menü, a hosszú név 15 betűnél megáll), a játék vége utáni várakozás (a pufferben váró leütés elvész, a 24. sorban „--Press space to continue--”, csak szóközre lép tovább); a beállítások menüje: a sorok értékei, a választós sorok betűi (kis- és nagybetűvel, más betű nem állít), a `-` az első soron marad, máshol és az üres mezőben az előző sorra lép, ESC-re a menü véget ér és a mező értéke marad, a fájlnévbe a `:` nem írható be, a device csak 8..11 lehet, a gyümölcs neve, a menü után nincs várakozás, a 24. sor üres, és a menü megkülönbözteti az ESC-es és az utolsó sor utáni véget; a játékban az `o`: a menü, a megváltozott beállítás, ESC-re és az utolsó sor után is várakozás nélkül visszaáll a játék képernyője; a súgó: egy billentyűre a sora (az irányos, a CTRL-os és az ESC jele is), a futás összerakott sorai, az ismeretlen billentyű, utána nincs várakozás, a teljes súgó két oldala, ESC-re kilépés, a címképernyőn a teljes súgó után nincs várakozás, a játék `?` parancsa után a teljes súgóból a képernyő visszaáll, egy billentyű sora a sávban marad, a nézőablak billentyűire a következő leütésre vár; a jel magyarázata (`/`): mind a 18 ismert jel leírása, a nagybetűre (a két szélén is) a szörny neve, a szomszédos jelre, a kisbetűre, a `$`-ra és a vezérlőkódra „unknown character” (`^M`), ESC-re üres sáv, a nézőablak billentyűire a következő leütésre vár; a modul betöltése után két soros üzenet után a sáv törlése és egy új üzenet nem rajzolja vissza a térképet | 10 888 bájt (2026-12-22) |
| `equipment` | a `w`: a `*` lista csak fegyver, páncélra és használt tárgyra elmarad, bármi más kézbe vehető, az átkozott tárgy a kézben marad; a `W`: a `*` lista csak páncél, nem páncélra üres kör nélkül, a páncél egy üres kör (a szörny egyet lép) után kerül fel, azonosítva, a második nem; a `T`: páncél nélkül nem visz időt, az átkozott rajta marad, egy üres kör után lekerül; a `d` a használatban lévő tárggyal: az átkozott marad, a kéz kiürül, egy darabnál is, a darabolás helye nélkül a köteg a kézben marad, a páncél üres körrel kerül le; a halál az üres körben véget vet a parancsnak; a lerakás (a tesztjei a `test_pack.c`-ben vannak, de itt futnak, mert az üres kör a sárkánytűzzel együtt behúzza a szörnyek körét, és az `items` programba már nem férne): bájitalkötegből egy darab új rekordként, a nyílköteg egészben, betelt tárgytáblánál a köteg darabolása elmarad; az amulett felvéve a játékosnál van, lerakva nincs; a kezdőfelszerelés 100 seeddel: betűk, sorrend, bónuszok, azonosítás, a nyilak száma, a viselt páncél és a kézben tartott buzogány; a `)`, a `]` és az `=`: üres kéznél, páncél és gyűrű nélkül „nothing”, különben a betű és a név, utótag nélkül; az `=` kezenként egy üzenet („on left hand”, „on right hand”); a `P`: a `*` lista csak gyűrű, a nem gyűrű időbe kerül, két szabad kéznél a kézkérdés (rossz billentyűre újra, a nagybetű is jó), egy szabad kéznél nincs kérdés, a felhúzott gyűrű neve után „(on left hand)”, illetve „(on right hand)”, a levett gyűrűé után nincs utótag, a kézkérdés ESC-je, a használt gyűrű és a két foglalt kéz nem visz időt (J43), az aggravate monster gyűrű felébreszti a szörnyeket; az `R`: gyűrű nélkül és a kézkérdés ESC-jére nem visz időt (J43), egy gyűrűnél nincs kérdés, az átkozott a kézen marad; a `P` és az `R` üres kör nélkül; a `d` a felhúzott gyűrűt leveszi a kézről, az átkozottat nem; az add strength gyűrű felhúzása és levétele a 31-es és a 3-as határon is pontosan visszaállítja az erőt, a legnagyobbat nem emeli (J42); a dobás (`t`; a tesztjei a `test_combat.c`-ben vannak, de itt futnak, mert a `combat` program betelt): az íjjal kilőtt nyíl 2x3 az íj bónuszaival, íj nélkül 1x1, a tőr 1x4, a bot 2x3, a pálca 1x1, a bájital 0x0, a dexterity és az increase damage gyűrű nem hat; kötegből egy darab repül, címke nélkül, a kézben tartott kötegből dobva is kiürül a kéz; a kőzet és az ajtó előtt esik le, és ha nincs helye, elvész a saját szavával (a bájital, a tőr és a pálca, J8); az átkozott használt tárgy nem dobható (a kör eltelik), betelt tárgytáblánál a köteg nem darabolható (nem visz időt); a szörnyön megáll és felébreszti, a futást (és az ismétlést) megállítja, találatnál elfogy, hibánál mellé esik, a fegyver és a nem fegyver üzenetével; a tárgynak álcázott xeroc is megállítja (J12), az első dobás leleplezi, és a dobás ettől még eltalálhatja; a monster confusion után az első dobott találat összezavarja a szörnyet a közelharc üzeneteivel, a második már nem, vakon a „confused” üzenet elmarad, a denevérre dobott bájitalnál a három üzenet egyszerre látszik; a repülés mezőnként 2 képkockát vár, utána a sor a látott térképet mutatja, vakon, a nézőablakon kívül, az üzenetsáv alatt és `jump_to_run_end` melletti futás közben pedig nem vár | 3 400 bájt |
| `explore` | átlós lépés, a szomszédos mezők láthatósága, futás (a vakon indított óvatos futás ajtó mellett sem áll meg, a látás visszatérte után sem; vakon nincs kanyarkövetés; szörnyérzékeléssel az óvatos futás a láthatatlan szörny mellett megáll, a hátsó oldalon is; az óvatos futás az első lépés után a lépés előtt áll meg, időt nem visz, az indulóhely melletti lépcső nem számít, és a lépés után elé került szörnyet nem támadja meg), a lépcsőre lépve a lépcső látottnak számít, keresés (a titkos ajtó, a rejtett csapda és a titkos folyosó előkerül, a csapda típusa marad, a rejtett csapdára esett tárgy alatt a csapda nem kerül elő; hallucinálva és vakon nehezebb: a titkos ajtó esélye 400 próbából 1/5, 1/8, 1/7, mindkettővel 1/10, a rejtett csapdáé 1/2, hallucinálva 1/5 szerint) | 18 472 bájt |
| `hunger` | új játéknál a kezdő étel; körönként egy egység fogy, az üres körben is; a 300 alá fogyva Hungry, a 150 alá Weak, az üzenetükkel, hallucinálva a hallucinált változattal, köztük nincs üzenet, 0-nál is Weak, és az éhségtől a játékos nem lesz cselekvésképtelen (J1); a fogyás után legfeljebb 2000 marad (J47); a gyűrűk és az amulett: a +1-es gyűrű egy egységet fogyaszt (a modja nem számít), a 0-s semmit, az amulett egyet visszaad, 500 körből a see invisible gyűrű kb. 1/5, a slow digestion kb. 1/2 eséllyel fogyaszt, illetve visszaad egy egységet, két slow digestion gyűrűvel és az amulettel az étel nő, de 2000 fölé nem (J47), 0-nál a gyűrűk és az amulett nem számít; az éhség-állapot változása megszakítja a futást és az `f`-harcot, a változatlan állapot nem; 0-nál 1000 körből az ájulások aránya kb. 1/5, 4–11 kör, Faint, az üzenetével, hallucinálva is, ájultan nem ájul el újra, csak az első ájulás szakítja meg a futást; 20 maggal: −850-ről még egy egység fogy, mélyebbről éhhalál (starvation), utána nincs ájulás; az éhhalállal a kör véget ér, az időzítők már nem lépnek; az `e`: a `*` lista csak étel, a nem étel a csomagban marad, és az étel sem változik, kötegből egy darab fogy, és a kéz akkor is kiürül, az utolsó darab után a tárgy kikerül; 20 maggal: az evés után az étel 1100..1499-cel több, 0 alól 0-ról indulva, legfeljebb 2000, az éhség-állapot rendben; a gyümölcs dicsérete XP nélkül, az ételadag rossz íze +1 XP-vel, a jó íze XP nélkül, hallucinálva a hallucinált változattal (a gyümölcsé ugyanaz), a rossz íz után a szintlépés üzenete; a regeneráció: 8. szint alatt 21 − 2 · szint körönként 1 HP, 8. szinttől 3 körönként 1..szint − 7 HP, teli HP-nál a számláló ugyanúgy nullázódik; a regeneration gyűrű kezenként minden körben 1 HP, mellette nincs alap-regeneráció; a számláló új játéknál, a szörny és a játékos támadásánál nullázódik; az üres kör is regenerál; a vándorló szörny: az indított időzítő 67..73 kör, a dobások számlálója 0; a futó időzítő körönként egyet lép, az üres körben is, lejárta után 4 körönként egy dobás, vándorló nélkül az időzítő 0 marad, vándorlóval újraindul, és még abban a körben egyet lép; 9400 körből kb. 94 körönként egy vándorló; betelt szörnytáblánál nem jön vándorló, az időzítő ugyanúgy újraindul; a vándorló egy szoba belsejében, ébren, tárgy nélkül, a vándorló sorrend típusával (két mélységen), szörnyérzékelés nélkül nem rajzolódik ki, szörnyérzékeléssel a nem látott inverzen, hallucinálva véletlen betűvel; a játékos szobájában (az ajtaján állva is) nem jön vándorló, folyosón állva bármelyik szobában jöhet; folyosón vagy labirintusban állva a játékos folyosórendszeréhez tartozó labirintusban nem jön, a többiben igen; ha a játékos területén kívül nincs szoba, nem jön vándorló, és az időzítő ugyanúgy újraindul (J48); a gyűrűk körönkénti hatásai: a searching gyűrű 500 körből kb. 1/5 arányban hozza elő a rejtett ajtót, két gyűrűvel kb. 9/25 arányban, a teleportation gyűrű 2000 körből kb. 50 körönként teleportál, két gyűrűvel kb. kétszer olyan gyakran; az üres körben egyik sem hat, és a gyűrű nem azonosítódik; evéskor a gyümölcs neve a `fruit` opcióé | 5 912 bájt |
| `items` | a tárgytípusok és -altípusok esélytáblái a 0..99 dobásokkal; az étel nélküli szintek után kényszerített étel (`no_food`); a tárgytábla betelése (utána nincs hely, és a véletlen tárgy nem dob) és felszabadítása, közben a foglaltság számlálója; a tárgylisták (beszúrás, törlés); a kezdőértékek és a kötegazonosítók; a nevek és az álnevek listái, az álnevek kiosztása, a tekercsfeliratok; a tárgynevek a spec példái szerint (a gyümölcsé a `fruit` opció nevével, magánhangzó előtt „an”), az elnevezett típusok és a címkék `called` alakjával, és a kézben tartott tárgy és a viselt páncél utótagjával is, és a leghosszabb név 20 karakteres típusnévvel, címkével és utótaggal; a csomag helyei, betűi és rendezése; a felvétel: rálépve (a futás megáll) és `,`-vel, az `m` a padlón hagyja, az arany a pénzhez adódik, betelt csomagnál a tárgy a padlón marad, és a --More-- alatt a játékos már az új mezőn látszik, lebegve a rálépés (az `m` is) nem veszi fel, és nem ír üzenetet; a névkészlet: betelés, felszabadítás, átnevezés, új játéknál üres, a fejlesztői mód foglaltsági üzenete; a címke a tárggyal felszabadul, a kötegbe olvadó tárgyét a címke nélküli köteg átveszi; a `c` listájából az étel és az amulett kimarad; a tárgy kérdése: a nézőablak billentyűi nem válaszok, a hibás betűre „not a valid item”, és újra a kérdés; a `c` menete leütésekkel: üres mezőre nincs név, átnevezés elírás javításával, ESC, törlés, RETURN után üres sáv, azonosított típus, fegyvercímke, a 20 karakteres korlát, étel és amulett, betelt névkészlet; a `D` listája: az ismert és az elnevezett típusok egyszer, a „semmi” sor, a `*` elválasztói, hívásonként új sorrend, az RN érintetlen | 5 016 bájt |
| `level` | 1000 véletlen szint rögzített magokkal, az 1., 10., 26. és 40. mélységen: a padlón lévő tárgyak (a mezőjükön a jelük, egy mezőn legfeljebb egy, a tárgytábla foglalt helyei éppen ezek), az arany (szobánként legfeljebb egy, a mennyisége a mélység szerinti tartományban), az amulett (a 26. mélységtől pontosan egy, alatta egy sem), a kincses szoba szörnyei, és az étel nélküli szintek számlálója szintenként eggyel nő, 255-nél megáll, étel után 0; utána mélységenként a sötét szobák és labirintusok aránya és a leglassabb generálás ideje; 10 maggal az amulettes szintek: a legmélyebb elért szint fölött nincs arany és tárgy, a legmélyebb elért szinten van, de újabb amulett nincs | 20 912 bájt |
| `monsters` | szörnytípusok, szörnytábla, generálás, a szörnyek mezőflagje, láthatósága (láthatatlan-látással a láthatatlané is, belépéskor kirajzolódik), ébresztése (lebegő játékosra az aljas szörny nem ébred, a kapzsi igen) és üldözése; vakon semmi nem látszik: a szobába lépés és a körülnézés nem rajzol, de az ébresztés lefut, a lámpafény és kilépéskor a padló marad, a lépő szörny nem rajzolódik ki, és az emléke a képernyő jele; a látás visszatértekor szobában a szoba kirajzolódik, folyosón nem; szörnyérzékeléskor minden szörny kirajzolódik, a nem látott inverzen, a hatás végén eltűnik, belépéskor is inverzen rajzolódik, kilépéskor inverzen marad, a körülnézés a láthatatlan szörny mezőjét kihagyja, és nem ébreszti fel; hallucinálva a körülnézés és a kör eleji újrasorsolás véletlen jeleket ad (a szörny betűt, a tárgy és a még nem látott lépcső tárgyjelet, az álcázott xeroc tárgyjelet, szörnyérzékeléssel a nem látott szörny inverz betűt; időt nem vivő akció után a szomszédos tárgy valódi jellel), a hallucináció végén a valódi jelek jönnek vissza (vakon csendben), és a dobások és a látott térkép nem függenek a nézőablaktól; a Medusa pillantása: egyszeri esély, a sikeres mentődobás után sem próbálkozik újra, világos szobában messziről, sötét szobában és folyosón csak a szomszédból néz, vakon, hallucinálva és kikapcsolva nem, a nem látott neve „something”; stealth gyűrűvel az aljas szörny nem ébred, a kapzsi igen; aggravate monster gyűrűvel az új szörny ébren születik, és a játékost üldözi | 6 384 bájt |
| `potions` | a bájitalok időzítői: körönként egyet lépnek, az üres körben is; az egy körben lejárók üzenetei a sorrendjükben (confusion, hallucination, see invisible, blindness, levitation, haste self, monster detection); vakon a hallucináció üzenet nélkül ér véget, akkor is, ha a vakság ugyanabban a körben jár le; a see invisible és a monster detection vége nem ad üzenetet; hallucinálva a lejáratok és a bájitalok hallucinált szövegváltozatai, a „normal feeling” is; a `q`: a `*` lista csak bájital, a nem bájital a csomagban marad, kötegből egy darab fogy, és a kéz akkor is kiürül, az utolsó darab rekordja felszabadul, és a kézben tartott utolsó darab után is üres a kéz; a bájitalok üzenetei a leírt sorrendben, futó vaksággal, hallucinációval és gyorsítással is, és amit a bájital megszüntet, annak az időzítője 0; a szörnyérzékelés üzenete csak akkor, ha nincs nem látott szörny, a nem látott szörny inverzen rajzolódik ki, és a hatás végén eltűnik; a see invisible után a szomszédos phantom látszik és kirajzolódik, a hatás végén a helyére az alatta lévő jel kerül, futó hatásnál és hallucinálva a bájital nem rajzol; a hallucináció kezdetén a lépcső látott, ha a jele a képernyőn van, a játékos rajta áll, látható ébren lévő szörny áll rajta, vagy szörnyérzékeléssel a szörny alatti emlék lépcső, futó hallucinációnál ez nem dől el újra; a magic detection csak tárgyas padlónál mutat valamit (a padló vagy egy szörny csomagjának mágikus tárgyát), ekkor azonosítódik, és a típus neve felszabadul, különben „strange feeling”; iváskor mely típusok azonosítódnak (a confusion hallucinálva nem), és az azonosított típus neve felszabadul; a többinél a „what do you want to call it?”: ESC-re és üres beírásra nincs név, a beírt név a típusé, az elnevezett típus nem kérdez, betelt névkészletnél a kérdés helyett az üzenet; ismételt iváskor az idő összeadódik, a monster detectioné nem változik; a poison és az extra healing a hallucináció időzítőjét is törli (J35); gyorsítva újra megitatva ájulás, utána nincs lassulás-üzenet; 50 seeddel: a poison, a gain strength és a restore strength hatása az erőre, a healing és az extra healing HP-ja és max. HP-ja a dobás szerint, a raise level, a 21. szinten csak az üzenet (J36); a mágia-képernyő csak a jelet tartalmazó felet mutatja (félenként egy --More--): a padló mágikus tárgya vagy a mágikus tárgyat vivő szörny; sustain strength gyűrűvel a poison csak „you feel momentarily sick”, az erő és a hallucináció marad; see invisible gyűrűvel a phantom bájital nélkül is látszik, a megivott bájital nem rajzol, és a hatása végén a phantom marad (J5); a see invisible gyűrű felhúzása kirajzolja a phantomot, a levétele törli, futó bájitalnál egyik sem (J5) | 7 920 bájt |
| `robot` | a játék egy robottal, 50 játékon át, minden kör után az invariánsokkal (a táblázat alatt) | 64 bájt |
| `saves` | nem teszttábla: a szélsőséges állapotok mentései a kiadási build kézi ellenőrzéséhez (a táblázat alatt): a 254. szint, tele csomag, betelt tárgy- és szörnytábla, minden kézben átkozott tárgy, egyszerre vak, hallucináló, zavarodott és lebegő játékos, az 1. szint amulettel a lépcsőn; mentés előtt az invariánsok (`src/dev/checks.c`) | 18 328 bájt |
| `scrolls` | az `r`: a `*` lista csak tekercs, a nem tekercs a csomagban marad, kötegből egy darab fogy, és a kéz akkor is kiürül, az utolsó darab rekordja felszabadul, és a kézben tartott utolsó darab után is üres a kéz; olvasás után a szomszédos szörny azonnal a képernyőn van; olvasáskor mely típusok azonosítódnak, a többinél a kérdés, és az azonosított típus neve felszabadul; a monster confusion, a sleep (az alvás ideje), a scare monster, a remove curse (hallucinálva is) és az aggravate monsters üzenete és hatása; a hold monster csak a négyzetben álló ébren lévő szörnyeket állítja meg, az egy és a több szörny üzenetével, és csak ekkor azonosítódik; az enchant armor, a protect armor és az enchant weapon a viselt páncélon és a kézben tartott fegyveren, nélkülük is, a remove curse a páncél, a kézben tartott tárgy és a két felhúzott gyűrű átkát leveszi, a csomagban lévő gyűrűét nem; a magic mapping a falat, az ajtót és a lépcsőt rajzolja, a padlót és a szobában fekvő tárgyat nem, a titkos ajtóból ajtó, a titkos folyosóból folyosó, a rejtett csapdából látható csapda lesz (a látható szörny alatt is, a tárgy alatt nem), a folyosó mezői látottak, és a folyosón fekvő tárgy és a nem látott szörny helyén is folyosójel áll, a látható és az érzékelt szörny jele marad, csak az emléke frissül (J39); a teleport a szoba egyetlen járható mezőjére visz, más szobába kerülve azonosítódik, ugyanoda nem, a nézőablak követi, a lépcsőre érkezve a lépcső látott (J40), a fogás, a medvecsapda és a futás véget ér, az előre leütött billentyű elvész, a folyosóról indulva a folyosó szörnye nem ébred fel; az identify tekercs maga azonosítódik, üres csomagnál nem kérdez, ESC-re és rossz fajtára újra kérdez, a bájitalt, a fegyvert és a pálcát azonosítja (a típus neve felszabadul), utána kiírja a nevét, üres `*` listánál nem azonosít, és a kötegből elolvasott tekercs maradéka is választható; a scare monster tekercs első felvétele rendben, a lerakott (a kötegből lerakott darab is) újra felvéve porrá válik, betelt csomagnál is; a szörny nem lép rá, zavarodottan sem, a rajta álló játékost nem támadja meg, a zavarodott játékos sem lép rá, és a tárgygyűjtő szörny nem választja célpontnak; a create monster csak járható, szörny és scare monster tekercs nélküli szomszédos mezőre tesz szörnyet (ajtóra, lépcsőre, tárgyra is), 100 olvasásból mindegyikre, a szörnynek nincs tárgya, és csak az aljas vagy kapzsi ébred fel; hely nélkül és betelt szörnytáblánál „faint cry”; a food detection csak a padló ételére azonosítódik, és az étel-képernyő megjelenik; hallucinálva a színek véletlen bájitalszínek; a monster confusion után az első találat összezavarja a szörnyet, a két üzenettel, vakon csak az elsővel, és ha a szörny meghal, a második elmarad | 3 952 bájt |
| `save` | a mentés (`S`) és a betöltés a játék lemezén: ESC az első kérdésnél, rossz billentyű után (a CTRL-P utána „Please answer Y or N.”) és a fájlnév bekérésénél, ilyenkor nincs fájl, és a `file` beállítás nem változik; `N`, üres fájlnév után újra a kérdés, a beírt névből a `: , * ? = @` kimarad, a név a `file` beállításba kerül, utána az állapotjelzés törlődik, `$01 = $35`, és a raszter-IRQ fut; a fájl a 10.7 szerint (az azonosító, a formátumverzió, a kibontott hossz, visszafejtve és kibontva a játékos neve és a gyümölcs neve egy blokkban, és a játékállapot-blokk bájtjai, az összeg, utána vége), és a futásokkal teli állapot fájlja a kibontott hossz tizedénél rövidebb; a létező fájlnál rossz billentyű, `n`-re vissza az első kérdéshez, illetve a felülírás kérdésénél ESC: nincs mentés, a fájl megmarad, `Y`, `Y`-ra felülíródik; a hiányzó egységnél (9-es) „Disk error: device not present.”, a játékállapot változatlan, és a játék folytatható, utána `$01 = $35`, és a raszter-IRQ fut; a szörnyek mezőflagje (`TILE_MONSTER`) minden mezőn törölve, majd a szörnytáblából újraépítve ugyanaz; a betöltés ESC-re és a hiányzó fájlnál („Disk error: 62, FILE NOT FOUND.”) elmarad, a beállítások nem változnak; ESC után nem vár, és a 24. sor üres; a hibák után csak szóközre megy tovább, és utána is a 24. sorban „--Press space to continue--”; mentés, majd egy másik állapot és más beállítások után a betöltés: a játékállapot-blokk bájtra a mentés előtti, a beállítások közül a név és a gyümölcs neve a mentett, a többi a betöltés előtti, a következő dobások ugyanazok, a fájl eltűnik, a sávban „File name: savetest.”, a blokkon kívül a játék vége törölve, a futás leállt, és a CTRL-P ezt az üzenetet hozza vissza, nem a betöltés előttit, utána `$01 = $35`, és a raszter-IRQ fut, a betöltés befejezése az első parancs előtt a leütést a parancsnak hagyja; ha a mentésfájl nem törölhető (a törlés a hiányzó egységen), az első leütés után a betöltés utólag elmarad: a játék a mentés utáni módon véget ér, a sávban „File name: savetest. Disk error: device not present.”, a leütés elvész, és szóközre megy tovább (a 24. sorban „--Press space to continue--”); az egy bájtjában megváltoztatott és a csonka fájl: „Sorry, saved game is out of date.”, a fájl megmarad; a halott játékos mentése: „"He's dead, Jim".”, a fájl törlődik; a betöltés a hiányzó egységnél „Disk error: device not present.”, a beállítások nem változnak; a beállításfájl (`rogue.cfg`): a mentés kérdése a 24. sorban, a fölötte lévő sorok (a menü) maradnak, rossz billentyű után `y`-ra mentés, utána üres sáv, a 24. sorban „saving...”, a beolvasás visszahozza a mentett beállításokat, `n`-re és ESC-re nincs mentés, és a 24. sorban a kérdés marad, a hibás fájl (ismeretlen verzió, rövidebb, hosszabb, le nem zárt név, rossz `inven` vagy device) és a hiányzó fájl figyelmen kívül marad | 5 336 bájt |
| `screens` | interaktív tesztképernyők, menüből: karakterkészlet (`C`), billentyűzet (`K`), üzenetsáv és nézőablak (`M`), státuszsor (`S`); mindegyikből ESC-re vissza a menübe | 30 176 bájt |
| `sticks` | a `z`: a `*` lista csak pálca, a nem pálca nem visz időt és a csomagban marad („you can't zap with that!”), az üres pálca időbe kerül, a töltése 0 marad, és a pálca is megmarad („nothing happens”), különben a töltés eggyel fogy; a nothing pálca nem azonosítódik; a light pálca mindig azonosítódik: sötét szobában a szoba világos lesz és kirajzolódik, ajtón állva is, világos szobában is jön az üzenet, folyosón „the corridor glows and then fades”, és a szoba sötét marad; az első szörnyig ható pálca a szoba távoli szörnyéig ér, az ajtón át a folyosóig is, a falon nem megy át, az álcázott xeroc megállítja (J12), és mögé nem ér el; az invisibility láthatatlanná teszi a szörnyet (a helyén a padló látszik), a cancellation kikapcsolja, a láthatatlanságát és a xeroc álcáját leveszi; a polymorph után a helye, az alatta lévő jel és a csomagja marad, elalszik, és csak látható új szörnynél azonosítódik; a haste és a slow monster a sebességet váltja, felébreszti a szörnyet, és megszünteti a fogva tartását, a slow után a következő körben lép; a teleport away a szoba másik mezőjére viszi (a játékosét kihagyja), a teleport to a játékos mellé, a lövés irányába, és mindkettő után fut, a fogva tartása marad; a Venus flytrap a haste és a slow monster után is fogva tartja a játékost, a többi pálca után elengedi (J4); a magic missile mindig azonosítódik, szörny nélkül és a mindig ellenálló szörnynél „the missile vanishes with a puff of smoke” (a szörny nem sebződik, nem ébred fel, a futás folytatódik), találatnál „you hit”, a szörny felébred, a futás megáll, a sebzés rögzített maggal 100 lövésből kézben tartott fegyver nélkül éppen 3..6 (1d4 + 1 + az erő bónusza, J9), +2-es fegyverrel 5..8; a villám a falról visszapattan, a mindig ellenálló játékost elkerüli, és a 6. lépésben eléri a mögötte álló szörnyet (a pattanás nem lépés), a 7.-ben nem, az elkerülő szörny felébred, a villám azonosítódik; a játékos saját, visszapattant sugara 6d6-tal sebez („you are hit by the ice”) vagy elkerüli („the ice whizzes by you”), és ölhet is, a halál oka a sugár; a szörnyet a sugár eltalálja (6d6 és az erő bónusza, „the bolt hits the kestrel”, a futás megáll) vagy elkerüli (a futás folytatódik), mindkettő felébreszti, a játékost érő saját sugár után a futás folytatódik, monster confusion után a találat összezavarja („your hands stop glowing red”, „the kestrel appears confused”, vakon csak az első); a tűz a sárkányról sebzés nélkül visszapattan; a drain life túl gyengén „you are too weak to use it” (a töltés nem fogy), célpont nélkül „you have a tingling feeling”, különben a játékos HP-ja megfeleződik, és a célpontok egyenlő részt veszítenek belőle, és felébrednek: szobában a szoba szörnyei (az ajtón állók is), folyosón az egész folyosórendszeréi és az ajtóin állók, ajtón állva a szobáé és a folyosóé is, egy másik folyosórendszeré soha; a meghalt célpont XP-t ad, „you have defeated” csak a látható után; a sárkány lángja előbb a játékost célozza, a sorában álló szörnyet a falról visszapattanva éri el, az általa megölt szörnyért nincs XP (J6), a halál üzenete véletlenszerűen „<szörny> dies” vagy „<szörny> is burnt to a crisp” (mindkettő előjön), a játékos halálának oka a sárkány; a szörnyek körében a gyorsított sárkány lángja megöl egy még nem cselekedett szörnyet: a sárkány a második lépését is megteszi, a többi szörny pontosan egyet lép (J44), a futás megáll, nincs XP, a kör végén nincs soron lévő szörny | 10 592 bájt |
| `traps` | a rejtett csapda a lépésnél felfedődik és elsül, elhagyva a jele látszik; a szörny alatt rejtve marad, a lépés a szörnyet támadja; fogva tartva sem a látható, sem a rejtett csapdára nem lehet lépni, a rejtett rejtve marad (J46); lebegve egyik csapda sem sül el, a futás folytatódik, nincs üzenet, és a rejtett csapda rejtve marad; a csapóajtó új szintet kér, és a játékciklus a következő szintre viszi a játékost („you fell into a trap!”, a generálás előtt törölt képernyőn a „descending...” felirattal); a `>` és a `<`: a szint generálása előtt a teljes képernyő törlődik, a státuszsor is, a legalsó sorban „descending...”, illetve „ascending...”, felfelé az üzenet is; az altatógáz, a medvecsapda (a lépések, a szörny megtámadása is, csak a számlálót csökkentik), a teleport (a csapda jele marad), a rozsda (páncél nélkül csak az üzenet) és a rejtélyes csapda; minden csapda után a futás véget ér, és az előre leütött billentyű elvész; a nyílcsapda 1d6-ot sebez, vagy egy nyílvessző (+0,+0, azonosítatlan) a játékos mellé esik, betelt tárgytáblánál csak az üzenet, a halál oka a nyíl; a dartcsapda 1d4-et sebez, és a mentődobástól függően az erő eggyel csökken, sustain strength gyűrűvel soha, a halál oka a dart, ekkor az erő marad; a nyíl- és a dartcsapda találati aránya 2 000 elsütésből, rögzített maggal, páncél nélkül és plate mailben a képletből számolthoz képest (±3%), a páncél ritkábban engedi a találatot (J10); a `^` parancs: a látható csapda neve típusonként, a rajta álló szörny nem takarja el, rejtett csapdánál (az rejtve marad), csapda nélkül és a térképen kívül „you have found no trap there”, hallucinálva mindig egy csapda neve, véletlenszerűen; a keresés: a megtalált csapda neve típusonként („you found a beartrap”), addig nincs üzenet, a megtaláláskor a futás véget ér, hallucinálva mindig egy csapda neve, véletlenszerűen | 13 256 bájt |
| `turns` | 100 generált szinten (a `level` magjaival és mélységeivel) körök a játékos lépésével, előbb 5, aztán minden szörny üldöz: a lépéseik után is érvényesek a szörnymezők; utána mélységenként egy kör ideje; a szintek függetlenek, az időzítők (pl. a Medusa pillantásától a zavarodottság) minden szint elején nullázódnak | 14 472 bájt |

A **robotprogram** (`robot`, [M11-02](https://github.com/KorvusKroax/project_rogue_C64/issues/46)) nem teszttáblát futtat: a játékot egy robot játssza, és minden kör után ellenőrzi a játékállapot invariánsait; a viselkedése, a játékai és az invariánsok: [10.9](docs/spec/10_platform.md#109-fejlesztői-build-és-determinizmus). A tesztprogramok beállításával nem férne el, ezért a `build.bat` a `robot` nevű programot külön fordítja, a `DEVMODE` és a `ROBOT_PROGRAM` makróval, és csak a játékot, a fejlesztői build fájljait, a robotot (`src/dev/robot.c`) és a tesztprogram elejét és végét (`src/dev/test_runner.c`) kapja; a `TEST_PROGRAM` nélkül a mentés, a beállítások és a súgó kimarad, és nincs térképírás-ellenőrzés sem. A játékfájlokban három hívás tartozik hozzá, mind `#ifdef ROBOT_PROGRAM` alatt: a `wait_for_key` a robottól kéri a leütést (`src/platform/key.c`; a billentyűismétlés jelzőjéből tudja, hogy a játék parancsot olvas), a `continue_game` minden kör után hívja a `finish_robot_turn`-t (`src/game.c`: a körök számlálása és az invariánsok), és a fejlesztői parancsok kimaradnak (`src/game.c`). A státuszsor rajzolása `#ifndef ROBOT_PROGRAM` alatt kimarad a robotprogramból, mert nem férne el, és a robot nem olvassa a képernyőt (`src/status.c`; a `core` tesztprogram ellenőrzi). Az invariánsok igaz/hamis függvények a `src/dev/checks.c`-ben; a `level` és más tesztprogramok is ezeket használják. A futás warp módban kb. 12 perc, 10–11 milliárd ciklus (2026-12-10), a `test.bat` ciklushatára 12 milliárd; ha a robot vagy a játék lassul, a játékok számát (`ROBOT_GAME_COUNT`, `src/dev/main_test_robot.c`) vagy a határt (`CYCLE_LIMIT`, `test.bat`) kell állítani.

A **mentésíró program** (`saves`, [M11-03](https://github.com/KorvusKroax/project_rogue_C64/issues/47)) a `build\test_saves.d64`-re írja a mentéseit (`level254`, `fullpack`, `fulltables`, `cursed`, `effects`, `amulet`; mindegyik leírása: [10.9](docs/spec/10_platform.md#109-fejlesztői-build-és-determinizmus)). A `build.bat` minden fordításnál új lemezképet ír, ezért a mentések csak a `test.bat saves` (vagy a teljes `test.bat`) futása után vannak rajta. A kiadási buildben a lemezkép a 9-es egységre kerül (VICE-ben pl. `-drive9type 1541 -9 build\test_saves.d64`), a címképernyő beállításaiban `device` = 9, utána `R`, a `file` kérdésére `n` és a mentés neve. A betöltés törli a mentést; ha újra kell, a `test.bat saves` újra megírja, vagy a lemezkép másolatát érdemes csatolni.

A táblázat a fő régió szabad helyét mutatja. Összehasonlításul (2026-12-19): a játék (`build.bat`) 56, a fejlesztői build 160 (`build.bat dev monsters`), illetve 208 (`build.bat dev items`) bájt szabad helyet hagy a fő régióban, a ROM-ok alatt 31, illetve 724 és 724 bájtot; a játékban a `$03D2`-es régióban 117 bájt szabad. A pontos érték minden fordítás végén kiíródik.

A `test.bat` a nem interaktív programokat VICE-ben futtatja, warp módban, a saját VICE-beállításaid nélkül (`-default`); a VICE ablaka magától bezárul. Az ablak helyét egy `vice_window.ini` adhatja meg a projekt gyökerében: ha létezik, a VICE a `-default` után betölti (`-addconfig`). A `[C64SC]` szakaszában a `Window0Xpos`, `Window0Ypos`, `Window0Width` és `Window0Height` sor áll, például a saját `%APPDATA%\vice\vice.ini`-dből másolva; gépenként más, ezért nincs a gitben. A tesztprogram a végén a $D7FF címre írja az eredményt (90 = minden teszt sikerült, 91 = valamelyik nem), és a VICE a `-debugcart` kapcsoló miatt ezzel a kilépési kóddal lép ki; valódi C64-en ez a cím egy nem használt SID-regiszter tükre, az írás hatástalan. A két kód azért ritka érték, mert a kézzel bezárt VICE 0-val, a ciklushatáron leálló 1-gyel lép ki: minden más kód azt jelenti, hogy a program nem ért véget (lefagyott, pl. egy `DEV_CHECK` megállította, vagy a VICE-t bezárták), és a `test.bat` ezt külön üzenettel, a kilépési kóddal jelzi. Ha a VICE képernyőjén néhány másodperc után sincs semmi (a program első kiírása a „loading...”), a VICE indulása akadt el, a program el sem indult. Programonként kiíródik a szabad hely és az eredmény, a végén pedig a hibás programok listája (`[forditas]`: nem fordult le, `[teszt]`: valamelyik teszt nem sikerült, vagy a program nem ért véget), ilyenkor a `test.bat` kilépési kódja 1. Ha a `build.bat` valamelyik programnál a dinamikus veremre figyelmeztetett, a végén azok is felsorolódnak, de ez nem hiba. A kilépéskori képernyő `build\test_<név>.png`, a VICE naplója `build\test_<név>.log`: hiba esetén ezekből látszik, melyik teszt nem sikerült.

Egy tesztprogram kézzel is elindítható, pl. a `build\test_level.d64` VICE-ba húzásával: az eredmény a képernyőn marad (`OK`, `1000/1000`, hibánál `FAIL AT <sorszám>`, alul `Done`). A hosszú tesztek **Alt+W**-vel gyorsíthatók (warp mód), és ESC-re leállnak; ilyenkor az addigi próbákból jön az eredmény.

### A két fordító összevetése

A `compare.bat` a szintgeneráló fájlokat (`rooms`, `corridors`, `map`, `rng`, `level`, `state`) változtatás nélkül, egy kis keretprogrammal (`src/dev/compare.c`) mindkét fordítóval, `-O2` és `-Os` mellett is lefordítja: `build\compare_<fordító>-<beállítás>.prg` (pl. `build\compare_llvm-mos-Os.prg`). Mindegyik mellé az üres keretprogram is lefordul (`src/dev/compare_empty.c`, a szintgenerálás helyett csonkokkal), és a két méret különbsége, a szintgenerálás kódja és állandó adata kiíródik. Ehhez az Oscar64 mellett az **llvm-mos** is kell (`C:\llvm-mos`); ha máshol van, a `compare.bat` elején (`LLVM_MOS`) kell átírni az utat. A PRG-k VICE-ben futnak (pl. a fájlt az ablakra húzva): 100 szintet generálnak, és mélységenként kiírják a generálás átlagos és leglassabb idejét képkockában, valamint a szintek összesített ellenőrzőösszegét, amelynek minden változatnál egyeznie kell. Az eredmények: [Eszközlánc](#eszközlánc), a háttér: [M03-05](https://github.com/KorvusKroax/project_rogue_C64/issues/54).

Projektszerkezet:
```
src/          a játék forrása
build/        a fordítás kimenete (nincs a repóban)
build.bat     fordítás
run.bat       fordítás + indítás VICE-ban
test.bat      a tesztprogramok fordítása és futtatása
compare.bat   a két fordító összevetése a szintgenerálón
compress_texts.py  a szövegek tömörítése (a build.bat hívja)
pack_title_picture.py  a címképernyő képének tömörítése (a build.bat hívja)
img/          a címképernyő képe (rogue_logo.png, a build bemenete)
```

### Magyar billentyűzet a VICE-ban

A játék a C64 billentyűzetét olvassa, ezért azt kapja, amit a VICE billentyűkiosztása a C64-re küld. Magyar PC-billentyűzeten a VICE gyári kiosztása három jelet rosszul fordít:

| jel | a PC-n | a gyári kiosztással | következmény |
|---|---|---|---|
| `/` | Shift+6 | SHIFT + `/` megy át, vagyis `?` | a `/` parancs helyett a súgó (`?`) jön |
| `=` | Shift+7 | SHIFT + `=` megy át, ennek nincs kódja | az `=` parancs nem érhető el |
| `\|` | AltGr+W | a `£` megy át SHIFT nélkül, vagyis `\` | a `\|` nem gépelhető be |

Ez a VICE beállításán múlik, nem a játékon, ezért a repó nem ad saját kiosztást: így mindenki megtarthatja a saját VICE-beállításait. A pozicionális kiosztásra váltás nem segít, mert a VICE ott is a jel nevét nézi, és a `/` ugyanúgy `?` marad.

**A javítás** három sor a kiosztásfájlban:

1. Másold a `C:\GTK3VICE-3.10-win64\C64\gtk3_sym.vkm` fájlt egy saját helyre, és írd át benne ezt a három sort:

   | eredeti | új |
   |---|---|
   | `slash 6 7 0` | `slash 6 7 16` |
   | `equal 6 5 0` | `equal 6 5 16` |
   | `bar 6 0 8` | `bar 6 0 1` |

   Egy sor felépítése: `jel oszlop sor jelző`. A `16` azt jelenti, hogy a PC-s SHIFT nem jut át a C64-re, ezért a `/` és az `=` SHIFT nélkül érkezik. Az `1` azt jelenti, hogy a VICE hozzáad egy C64-es SHIFT-et, így a `|` a SHIFT + `£` lesz.

2. Zárd be a VICE-t, és a `%APPDATA%\vice\vice.ini` fájl `[C64SC]` szakaszába írd be vagy írd át ezt a két sort:

   ```
   KeymapIndex=2
   KeymapUserSymFile="C:\saját\út\sajat.vkm"
   ```

   Az útnak teljesnek kell lennie, visszaperrel: perjellel a VICE nem találja meg a fájlt. A többi beállításod érintetlen marad.

Egyszerűbb, de kevésbé tartós megoldás a három sort közvetlenül a `gtk3_sym.vkm`-ben átírni: ekkor a `vice.ini`-hez nem kell nyúlni, viszont a VICE újratelepítése visszaállítja a fájlt.

**Ellenőrzés:** `test.bat screens`, majd a menüben `K` (`Keyboard matrix`). A `Last press` sorban a Shift+6 47-et, a Shift+7 61-et, az AltGr+W 124-et, a Shift+, (`?`) 63-at kell mutasson. SHIFT alatt ez a képernyő szándékosan nem olvas, ezért a szám a SHIFT felengedése után frissül.

### Eszközlánc

**Oscar64 1.32.273** (`C:\oscar64\bin\oscar64.exe`), C99. Döntés: [M00-01](https://github.com/KorvusKroax/project_rogue_C64/issues/1), megerősítve a valódi szintgenerálón: [M03-05](https://github.com/KorvusKroax/project_rogue_C64/issues/54). Az Oscar64 marad, mert az llvm-mos kódja nem kisebb, hanem 1,7–3,3-szor nagyobb, és az Oscar64-gyel a leglassabb szint is csak 44 képkocka (kb. 0,9 s) a 3 másodperces keretből ([Összevetés a szintgenerálón](#összevetés-a-szintgenerálón)).

A két jelölt (Oscar64 és llvm-mos) ugyanazzal a próbaprogrammal lett kipróbálva: RN/rnd, szobarajzolás a videomemóriába, assemblyben írt RN-rutin C-ből hívva, több forrásfájlos fordítás, a BASIC ROM kilapozása és az `$A000–$BFFF` RAM használata. Mindkettő ugyanazt az RN-sorozatot adta. Az Oscar64 mellett szólt:
- kifejezetten C64-re készült, a C64-es teendőkre saját könyvtára van (pl. `conio.h`, `c64/memmap.h`);
- az assembly közvetlenül a C-fájlban, egyszerű szintaxissal írható (`__asm { … }`);
- egyetlen futtatható fájl, a beépített emulátorával (`-e`) VICE nélkül is gyorsan kipróbálható a program;
- várhatóan kisebb kódot ad, ami a játék méreténél a legfontosabb szempont.

A tartalék az **llvm-mos**. A választás visszafordítható marad, mert a játéklogika szabványos C, fordítóspecifikus dolog csak a platformfájlokba kerül. A kódméret és a sebesség ellenőrzése az M03 végén, a valódi szintgenerálón történt ([M03-05](https://github.com/KorvusKroax/project_rogue_C64/issues/54)), lásd lent.

#### Összevetés a szintgenerálón

Fordítók: **Oscar64 1.32.273** és **llvm-mos** (clang 24.0.0git, `cd91455`). A mérés a `compare.bat`-tal készült ([A két fordító összevetése](#a-két-fordító-összevetése)): a szintgeneráló fájlok változtatás nélkül, 100 szint a szint-önteszt magjaival (`seed = 1 + i`, az 1., 10., 26. és 40. mélység váltakozva). Az idő a CIA2 két összeláncolt időzítőjével, ciklusban mérve, tiltott CIA1-megszakítással, képkockára átszámolva (PAL: 19 656 ciklus). A méret a keretprogram mérete mínusz az üres keretprogramé, vagyis a szintgenerálás kódja és állandó adata.

| beállítás | méret | átlagos idő | leglassabb |
|---|---|---|---|
| Oscar64 `-O2` | **3 814 bájt** | **21,2 képkocka** | **44,2 képkocka** |
| Oscar64 `-Os` | 3 455 bájt | 30,5 képkocka | 57,5 képkocka |
| llvm-mos `-O2` | 12 406 bájt | 31,1 képkocka | 60,0 képkocka |
| llvm-mos `-Os` | 6 600 bájt | 34,7 képkocka | 67,4 képkocka |

Mélységenként (átlag / leglassabb, képkocka):

| mélység | Oscar64 `-O2` | Oscar64 `-Os` | llvm-mos `-O2` | llvm-mos `-Os` |
|---|---|---|---|---|
| 1 | 10,88 / 12,80 | 14,47 / 17,04 | 18,92 / 22,21 | 21,69 / 25,02 |
| 10 | 24,33 / 42,63 | 35,51 / 56,04 | 34,79 / 59,17 | 38,53 / 64,43 |
| 26 | 26,86 / 39,32 | 38,29 / 51,41 | 38,09 / 55,95 | 42,07 / 60,71 |
| 40 | 22,78 / 44,17 | 33,66 / 57,46 | 32,76 / 60,01 | 36,11 / 67,42 |

- Mind a négy változat ugyanazt a 100 szintet adja (összesített ellenőrzőösszeg: `765E36E1`), és mind bőven belül van a 3 másodperces (150 képkockás) kereten ([10.8](docs/spec/10_platform.md#108-erőforrás-keretek)).
- Az Oscar64 mindkét szempontból jobb: már a `-Os` beállítása is kisebb és gyorsabb kódot ad, mint az llvm-mos bármelyike. Az llvm-mos kódja 1,7-szer (`-Os`; `-Oz`-vel 6 309 bájt) vagy 3,3-szor (`-O2`) akkora. Ha ez az arány a teljes játékra is áll, az akkor becsült 28–34 KB kód llvm-mos-szal 48–58 KB lenne, és nem férne el a 46 976 bájtos fő régióban (a 2026-11-27-i becslés szerint a kód ennél is nagyobb lesz, [10.8](docs/spec/10_platform.md#108-erőforrás-keretek)).
- Az Oscar64-en belül a `-Os` 10%-kal kisebb, de kb. 40%-kal lassabb kódot ad, mint az `-O2`.
- Az llvm-mos `-O2` a gyári zero page-kerettel (`-mlto-zp=110`) nem linkelhető (`relocation R_MOS_ADDR8 out of range`), 61 bájtig igen; a `compare.bat` 32-t ad meg.
- A fordítási idő a keretprogramon mindkettőnél 1 másodperc alatti.

**A váltás költsége.** A játéklogika változás nélkül fordul, Oscar64-specifikus rész csak a `src/platform/` alatt, a `build.bat`-ban, a `src/texts.c` elején (a szövegek szakaszának pragmái) és a KERNAL alá kerülő kód körül (`src/rooms.c`, `src/corridors.c`, `src/level.c`: `#pragma code(code_under_kernal)` és `#pragma code(code)`) van:

| Oscar64 | llvm-mos |
|---|---|
| `#pragma region(main, …)`, `#pragma heapsize(0)` | saját linkerszkript: RAM `$0880–$BFFF`, a verem a `$C000` alatt |
| `__asm raster_interrupt_handler { … }`, `__asm { sei }` | külön `.s` fájl vagy modulszintű `asm` (GNU szintaxis), `SEI()` / `CLI()` |
| `__interrupt`, `__forceinline` | `__attribute__((interrupt))`, `__attribute__((always_inline))` |
| `<c64/vic.h>`, `<c64/cia.h>`, `<c64/memmap.h>` (`vic.`, `cia1.`, `mmap_set`, `vic_setmode`) | `<c64.h>` (`VIC.`, `CIA1.`), a `$01`, `$D018`, `$DD00` közvetlen írása |
| `-d64=` | `c1541` a VICE-ből |
| `#pragma section(texts, …)`, `#pragma region(texts, …)`, `#pragma overlay(texts, 1)`: a szövegek a `$D000`-s régióban, külön fájlként a lemezen | a linkerszkriptben külön szakasz, a fájl kiírása külön lépésben |
| `#pragma section(code_under_kernal, 0)`, `#pragma region(under_kernal, …)`, `#pragma code(…)`: kód a `$E000`-s régióban, a szövegekkel egy fájlban | a linkerszkriptben külön szakasz, a függvényeken `__attribute__((section(…)))` |
| `<c64/kernalio.h>` (`krnio_`) | a KERNAL-hívások (`cbm_k_*`) |
| beépített emulátor (`-e`) | nincs |

Ez kb. 250 sornyi platformkód és egy linkerszkript. A szövegek a ROM-ok alá és a képernyőmodul mindkét fordítóval külön memóriatérképet kíván, ez nem a váltás költsége.

#### Oscar64-hibák és megkerülésük

Az Oscar64 1.32.273 eddig talált hibái. A csendes hibák a veszélyesebbek: ezek futáskor rossz eredményt adnak, hibaüzenet nélkül.

**1. Függvénymutatón át hívott függvény 8 bites visszatérési értéke** – futáskor, csendben; VICE-ben ellenőrizve. A hívó rossz helyről olvassa az eredményt, és egy korábbi értéket kap (a hibás teszt sikeresnek látszott). `-O0`-n is; közvetlen hívásnál és egyelemű táblánál nem jön elő.
```c
// rossz: bool vagy uint8_t visszatérés mutatón át
typedef bool (*TestFunction)(uint16_t i);
bool test_RN(uint16_t i);
if (tests[t](i)) { … }              // régi értéket olvas

// jó: int visszatérés
typedef int (*TestFunction)(uint16_t i);
int test_RN(uint16_t i);
```
Hol: `src/dev/tests.h`. Bejelentve: [#468](https://github.com/drmortalwombat/oscar64/issues/468); javítva a fő ágban, a következő kiadásban várható.

**2. Struct-tag inline asm-ben, és a globális változó asm után** – futáskor, csendben; VICE-ben ellenőrizve. Két külön hiba:
- A `változó.tag` forma asm-ben nem dokumentált, a fordító mégis szó nélkül elfogadja, és a tag eltolását elhagyja. A dokumentált forma a `Típus::tag` ([oscar64.md, Inline Assembler](https://github.com/drmortalwombat/oscar64/blob/main/oscar64.md#inline-assembler)), de ez csak C++ fájlban fordul; C-ben fordítási hiba. Bejelentve: [#471](https://github.com/drmortalwombat/oscar64/issues/471); a fő ágban a `változó.tag` forma már támogatott, a következő kiadásban várható.
- Az optimalizáló nem tudja, hogy az asm írt a globális változóba. Ezt a kiadás után a fő ágban javították ([#392](https://github.com/drmortalwombat/oscar64/issues/392), [#413](https://github.com/drmortalwombat/oscar64/issues/413)), az 1.32.273-ban még benne van.
```c
// rossz
__asm { lda game.seed + 2 }         // a game + 2 címét olvassa, nem a seed 2. bájtját
rn_asm();                           // asm-ben írja a game.seed-et
uint32_t s = game.seed;             // a hívás előtti, gyorsítótárazott értéket adhatja

// C++ fájlban jó: a tag eltolása Típus::tag formában (C-ben nem fordul)
__asm { lda game + GameState::seed + 2 }

// jó: a game-et érintő kód C-ben, így a második hiba sem érinti
uint8_t *seed = (uint8_t *)&game.seed;
seed[2] = …;
```
Hol: `src/rng.c` (az RN C-ben gyorsabb is lett: a táblás változat kb. 870 ciklus az asm-es 1062 helyett; 2026-12-17 óta táblák nélkül, eltolással és összeadással szoroz, [10.5](docs/spec/10_platform.md#105-aritmetika)).

**3. Típuskényszerítés zárójeles makró előtt** – fordításkor, hibaüzenettel („Array expected”, „Struct expected”). A fordító a kényszerítést a `[ ]` vagy a `.` előtt alkalmazza.
```c
#define JIFFY_CLOCK  ((volatile uint8_t *)0x00a0)

// rossz
uint32_t t = (uint32_t)JIFFY_CLOCK[0];
(void)cia1.icr;

// jó: az operandus zárójelben
uint32_t t = (uint32_t)(JIFFY_CLOCK[0]);
(void)(cia1.icr);
```
Hol: `src/platform/platform.c`. Bejelentve: [#469](https://github.com/drmortalwombat/oscar64/issues/469); javítva a fő ágban, a következő kiadásban várható.

**4. Inline-olt hívás tömbindexként összetett értékadásban** – fordításkor, a fordító összeomlik (`-O2`, „Addressing Error”, kilépési kód 30). Csak akkor jön elő, ha a függvényt hívják és a fordító inline-olja, ezért egy még nem hívott modulban rejtve maradhat; a forrásban kell keresni.
```c
// rossz
game.rooms[choose_random_room()].flags |= ROOM_PHANTOM;

// jó: a hívás eredménye előbb helyi változóba
uint8_t room_index = choose_random_room();
game.rooms[room_index].flags |= ROOM_PHANTOM;
```
Hol: `src/rooms.c`. Bejelentve: [#470](https://github.com/drmortalwombat/oscar64/issues/470); javítva a fő ágban, a következő kiadásban várható.

**5. Rövid ciklusú függvény egymás után, más-más állandó argumentummal** – futáskor, csendben; a tesztképernyőn látszott, de nincs feljegyezve, hogy VICE-ben vagy az `-e` emulátorban. `-O2`-n az előző hívás eredményét adja vissza, ha a ciklus 3–4 lépéses (pl. 2×2-es szobarácsnál); 8–9 lépésnél helyes. A `__noinline` és a `#pragma unroll(0)` nem segít.
```c
// rossz
static uint8_t count_rooms_with_flag(uint8_t flag)
{
    uint8_t count = 0;
    for (uint8_t i = 0; i < ROOM_COUNT; i++) {      // ROOM_COUNT = 4
        if (game.rooms[i].flags & flag) count++;
    }
    return count;
}
uint8_t phantom_count = count_rooms_with_flag(ROOM_PHANTOM);
uint8_t dark_count = count_rooms_with_flag(ROOM_DARK);   // a phantom_count értékét kaphatja

// jó: egy menetben, több számlálóval
for (uint8_t i = 0; i < ROOM_COUNT; i++) {
    uint8_t flags = game.rooms[i].flags;
    if (flags & ROOM_PHANTOM) phantom_count++;
    if (flags & ROOM_DARK) dark_count++;
}
```
Hol: `src/dev/test_screens.c`.

**6. `uint8_t` számlálós ciklus több `printf`-fel** – futáskor, csendben; eddig csak az `-e` emulátorban jött elő, VICE-ben nincs ellenőrizve. `-O2`-n kimarad egy lépés; `-O0`-n, `uint16_t` számlálóval vagy kevesebb `printf`-fel helyes.
```c
// rossz: 3 helyett 2-szer fut
for (uint8_t d = 1; d < 40; d += 13) {
    printf("%d", d); printf("%d", d); printf("%d", d);
}

// jó
for (uint16_t d = 1; d < 40; d += 13) { … }
```
A játék nem használ `printf`-et; próbaprogramban számít.

**7. Feltételes kifejezésláncot visszaadó függvény inline-olva egy ciklusba** – futáskor, csendben; VICE-ben és a generált kódban ellenőrizve. `-O2`-n a ciklusba inline-olt függvény egyes ágai rossz értéket adnak: az elsőből kimaradt a `'0'` hozzáadása, a második a hívó egy másik változóját (a sor számát) adta vissza a maradék helyett; a harmadik ág helyes volt. A függvény saját, nem inline-olt kódja helyes. Az, hogy előjön-e, a fordító inline-olási döntésén múlik: a fejlesztői build tesztprogramokra bontása után jelent meg.
```c
// rossz: a 22×80-as ciklusba inline-olva az első két sor hibás
static uint8_t view_pattern(uint8_t x, uint8_t y)
{
    if (y == MAP_TOP_ROW) return '0' + x / 10;          // x / 10 lett
    if (y == MAP_TOP_ROW + 1) return '0' + x % 10;      // y lett
    return x % 10 == 0 ? '|' : 'a' + x / 10;
}

// jó
static __noinline uint8_t view_pattern(uint8_t x, uint8_t y) { … }
```
Hol: `src/dev/test_screens.c`.

**8. Előző hívás eredményét továbbadó „proxy” és egy inline-olt hívó** – futáskor, csendben, memóriakorrupcióval; VICE-ben és a generált kódban ellenőrizve. Ha egy függvényt (itt `prepare_monster_name`) több helyről is egy előző hívás eredményével hívnak meg, a fordító `@proxy` változatot készít, amely a paramétert (P4) az ACCU-ból tölti be. Egy inline-olt hívóban (`attack_monster` a `move_player`-ben) ezután a paraméter feltöltése a proxyra marad, de az inline-olt kód már előtte használja a P4-et: a `start_monster_running` a szörny helyett egy véletlen címre írt. A játék buildjében nem jött elő, csak a `combat` tesztprogramban, mert ott a teszt adta a második ilyen hívóhelyet; hogy előjön-e, a teljes program hívásain múlik.
```c
// rossz: két hívóhely adja tovább egy hívás eredményét, így proxy keletkezik
struct Monster *monster = put_combat_scene();
prepare_monster_name(monster);
… prepare_monster_name(put_combat_monster(…)) …

// jó: a rekord címe a táblából
put_combat_scene();
prepare_monster_name(&game.monsters[0]);
```
Hol: `src/dev/test_combat.c`; ugyanez a `monsters` tesztprogramban is előjött (`src/dev/test_chase.c`, `src/dev/test_explore.c`): a beágyazott `start_monster_running` a `choose_monster_destination@proxy` hívása előtt írta a szörny flagjeit, ezért a szörny nem indult el. 2026-11-28-án a játékkódban is előjött, minden buildben, inline-olt hívó nélkül: az `enter_room` (`src/explore.c`) a `get_monster` eredményébe (`monster->character_below = …`) az `is_monster_visible@proxy` hívása előtt írt, a P2 regiszteren át, amelyben ekkor még a mező sora állt; a beírás véletlen címre ment, és a `monsters` és a `turns` tesztprogram összeomlott. Megkerülés: a láthatóság lekérdezése a beírás előtt, így a proxy hívása megelőzi a mutató használatát. A generált kódban (`build/<név>.asm`) a `@proxy` nevű függvényeket és az előttük használt paraméterregisztereket érdemes megnézni, ha egy érték lehetetlennek látszik: a hiba jele, hogy a hívó egy `@proxy` hívása előtt, az előző `JSR` óta mutatóként (`(Pn),y`) használ egy regisztert, amelyet csak a proxy tölt be.

**9. Az optimalizáló nem jut a végére egy függvénynek** – fordításkor, figyelmeztetéssel: `warning 2007: Optimizer locked in infinite loop 'is_something_interesting_beside'`, előtte lépésenként 11 `Oops 7`, `Oops 8`, `Oops 9` sor. Az optimalizáló lépései addig ismétlődnek, amíg változtatnak a kódon: az `Oops N` azt jelzi, hogy az N. lépés 190-nél többször ismétlődött, a 200. körnél pedig a fordító abbahagyja ezt a lépést, figyelmeztet, és a következővel folytatja. A félbehagyott lépés csak az optimalizálást hagyja abba; a figyelmeztetéses buildben is minden teszt átment, köztük az óvatos futásé, amely ezt a függvényt ellenőrzi. Csak a `combat` tesztprogramban jött elő, amikor egy teszt a `take_run_step`-et hívta, és vele az `is_something_interesting_beside` is a programba került; a játékban és a fejlesztői buildben, ahol a függvény a `take_run_step`-be olvad, nem. Hogy előjön-e, a teljes program hívásain múlik.
```c
// rossz: a combat tesztprogramban
start_running(-1, 0, false);
take_run_step();

// jó: a futás lépése a move_player, a teszt így is ugyanazt ellenőrzi
start_running(-1, 0, false);
move_player(-1, 0);
```
Hol: `src/dev/test_combat.c`. Ismert: [#415](https://github.com/drmortalwombat/oscar64/issues/415) ugyanezt a jelenséget írja le; javítva a fő ágban (db75ffa: egy lépés egy `LDY`/`STY` pár miatt oda-vissza mozgatta ugyanazt a kódot), a következő kiadásban várható. Hogy nálunk ugyanez az ok, az csak a javított fordítóval derül ki.

**10. Közvetlen hívás 8 bites eredménye rossz helyről olvasva** – futáskor, csendben, memóriakorrupcióval; VICE-ben (pillanatképből kiolvasva) és a generált kódban ellenőrizve. Az Oscar64 egyes függvényeknél szándékosan az A regiszterben adja vissza a 8 bites eredményt, és ilyenkor a hívó is onnan veszi (pl. `find_monster_at` után `TAX`). A `create_gold` a fejlesztői buildben a sikeres ágon az A-ban tért vissza (`LDA T2; RTS`), a két hívója viszont az ACCU-ból olvasott (`JSR create_gold; LDA ACCU+0`), ahol éppen a `get_item` által visszaadott rekordcím alsó bájtja volt. Ez az „index” (pl. 203) a `put_item_on_floor`-ba került, amely a tárgytáblán túl, a térképre írt: a térképen idegen jelek jelentek meg (`;`, üres és inverz jelek), a padlólista és a foglaltság elromlott. A kiadási játékban és a tesztprogramokban a függvény a hívóba olvadt, és ott helyes kód lett belőle, ezért az öntesztek nem vették észre. Egyetlen `return`-nel ugyanígy fordult; a szétbontás segített.
```c
// rossz: a fejlesztői buildben az eredményt a hívó rossz helyről olvassa
uint8_t create_gold(void)
{
    uint8_t index = create_item(ITEM_TYPE_GOLD, 0);
    if (index == NO_ITEM) return NO_ITEM;
    uint16_t amount = rnd(…) + GOLD_AMOUNT_MIN;
    get_item(index)->properties.gold_amount = amount;
    return index;
}

// jó: a 8 bites eredményt a create_item adja, a mennyiséget egy void függvény írja
uint8_t gold_index = create_item(ITEM_TYPE_GOLD, 0);
if (gold_index != NO_ITEM) {
    set_random_gold_amount(gold_index);
    put_item_on_floor(gold_index, x, y);
}
```
Hol: `src/items.c`, `src/level.c`, `src/dev/dev_commands.c`. Hogy előjön-e, a fordító beillesztési döntésén múlik. Ellenőrzés: a `build/<név>.asm` fájlokban azok a 8 bites függvények, amelyek `LDA …` / `RTS` párral térnek vissza, és a hívójuk a `JSR` után az `ACCU + 0`-t olvassa.

**11. Mutatón át módosított változóról a hívás előtt készült másolat** – futáskor, csendben; VICE-ben és a generált kódban ellenőrizve (`-O2`). Ha egy helyi változóról másolat készül, utána a változó címét egy függvény kapja, és az a mutatón át módosítja, a fordító a másolat helyett a változó hívás utáni értékét használja: a kettőt egynek veszi, és nem számol azzal, hogy a hívás megváltoztatta. A listában így a sor kirajzolása a szöveg vége utáni szemetet kapta.
```c
// rossz: a row helyett a továbbléptetett text megy át
const char *row = text;
uint8_t length = take_entry_row(&text, is_continuation);   // a *text-et a következő sorra lépteti
draw_list_row(left, text_column, y, row, length);

// jó: a függvény nem írja a hívó változóját, a léptetés a hívóban történik
uint8_t length = calculate_entry_row_length(text, is_continuation);
draw_list_row(left, text_column, y, text, length);
text = skip_break_space(text + length);
```
Hol: `src/text_list.c`. Nincs bejelentve.

**12. Állandóval közvetlenül és függvénymutatón át is hívott függvény paramétere** – futáskor, csendben, végtelen ciklussal; VICE-ben (pillanatképből kiolvasva) és a generált kódban ellenőrizve. A `get_pack_list_entry(index)`-et a `show_pack_list` egyszer közvetlenül hívta 0-val (üres-e a lista), utána a címét a `show_text_list` kapta, amely függvénymutatón át 0, 1, 2… indexszel hívja. A fordító a közvetlen hívás állandóját beépítette a függvénybe: a lefordított kód a paramétert nem olvasta, és az `index--` ág is kimaradt. Így minden indexre az első sort adta, a lista hossza sosem ért véget, és az `i` két tárgytól lefagyott. A játékban és a fejlesztői buildben fordult így, a tesztprogramokban helyesen, ezért az öntesztek nem vették észre. A csak mutatón át hívott `get_discovery_entry` helyes.
```c
// rossz: a mutatón át érkező index elvész
if (get_pack_list_entry(0) == NULL) { … }
show_text_list(get_pack_list_entry);

// jó: a függvényt csak a mutató hívja
if (!has_pack_list_entry()) { … }
show_text_list(get_pack_list_entry);
```
Hol: `src/pack.c`. Nincs bejelentve.

**13. Üres overlay-szakasz fájlja** – fordításkor, csendben. Ha egy overlayként kiírt szakaszba (`#pragma overlay`) semmi nem kerül, a fordító akkor is ír egy fájlt a lemezképre, de az 255 bájt, nullákkal és egy záró bájttal, betöltési cím nélkül. Azokban a tesztprogramokban jön elő, amelyek egyetlen szöveget sem használnak (pl. `explore`): ott a `texts` szakasz üres, és a betöltés ezt a fájlt hibásnak találta, ezért a program az „insert the game disk and press space”-nél állt meg. Ha a szakasz üres, de a KERNAL alatti kód nem, a fájl a kóddal, a `$E000`-s betöltési címmel kezdődik.
```c
// jó: üres szövegszakasznál a nullás betöltési cím azt jelenti, hogy nincs mit betölteni
uint16_t texts_size = texts_end - texts_start;
if (texts_size == 0) {
    is_loaded = load_address == 0;
    is_start_valid = load_address >= UNDER_KERNAL_REGION_START && load_address < UNDER_KERNAL_REGION_END;
}
```
Hol: `src/platform/platform.c` (`load_texts`, 2026-12-15 óta csak a fejlesztői buildben és a tesztprogramokban). Nincs bejelentve.

**14. A 8 bites eredményt a függvény kilépő kódja felülírja** – futáskor, csendben; VICE-ben és a generált kódban ellenőrizve. Az `execute_wear_command` (bool) egy korábbi ágon `return false`-szal lépett ki, a végén pedig a beillesztett `wear_armor` eredményét adta vissza (`return wear_armor(index);`). A fordító az eredményt az A regiszterbe töltötte (`LDA #$01`), de a kilépő kód a mentett regisztereket az A-n át állította vissza (`LDA $bf23,x`), és az ACCU-ba semmit nem írt. A hívó az ACCU-ból olvasott, ahol a bekért tárgy indexe maradt, így a játék az idő nélküli választ is időt vivőnek vette: a `W` ismétlésére a „you are already wearing some” után a szomszédos kígyó támadott. Az `execute_drop_command` ugyanígy fordult. Az ugyanilyen alakú `execute_wield_command` helyes lett (ott a kilépő kód `STA ACCU + 0`-val kezdődik), tehát a fordító döntésén múlik. A tesztprogramok a parancsok belső függvényeit közvetlenül hívják, ezért az öntesztek nem vették észre.
```c
// rossz: a wear_armor eredménye elvész
uint8_t index = get_command_item(…);
if (index == NO_ITEM) return false;
return wear_armor(index);

// jó: egy kifejezésben
uint8_t index = get_command_item(…);
return index != NO_ITEM && wear_armor(index);
```
Hol: `src/game.c` (`execute_drop_command`, `execute_wear_command`). Ellenőrzés: a `build/<név>.asm` fájlokban a 8 bites függvények azon kilépő blokkjai, amelyek a `@stack`-ből állítják vissza a regisztereket, és nem `STA ACCU + 0`-val kezdődnek. Ha egy ág közvetlenül előttük az A-ba tölti az eredményt, az elvész. Nincs bejelentve.

**15. A címével átadott, közben megváltozott paraméter a hívóban elavult értékkel** – futáskor, csendben; csak méretre fordítva (`-Os` vagy `#pragma optimize(size)`); VICE-ben és a generált kódban ellenőrizve, a forrás `-Os`-sel fordított másolatán. Ha egy függvény a saját paraméterének címét adja át, és a hívott függvény ezen át megváltoztatja, a hívó a következő hívás argumentumait a zero page paraméterregisztereiből számolja tovább (pl. `DEC P8`), mintha azokban még az előző hívás argumentumai lennének. A `test_passage_turn` két egymás utáni `is_test_turn` hívása így a második hívásnak (0, −1) helyett (−1, 0)-t adott át, egy utána következő `put_int(2, 0)` pedig −16777214-et írt ki. `-O2`-n a segédfüggvény a hívóba olvad, a paraméterei a keretben vannak, és helyes.
```c
// rossz méretre fordítva: a step_x és a step_y regiszterét a find_passage_turn átírja,
// a hívó a következő hívás argumentumait mégis a régi értékből számolja
static bool is_test_turn(int8_t step_x, int8_t step_y, int8_t expected_x, int8_t expected_y)
{
    if (!find_passage_turn(BASE_X + 2, BASE_Y + 2, &step_x, &step_y)) return false;
    return step_x == expected_x && step_y == expected_y;
}

// jó: a paraméter helyi változóba másolva, annak a címe megy át
int8_t turn_x = step_x;
int8_t turn_y = step_y;
if (!find_passage_turn(BASE_X + 2, BASE_Y + 2, &turn_x, &turn_y)) return false;
```
Hol: a forrás `-Os`-sel fordított másolatán jött elő (`src/dev/test_explore.c`); a teszt 2026-12-04 óta a fenti „jó” alakot használja. 2026-12-04 óta minden build, a tesztprogramok is, egészében méretre fordul ([A játék fordítása és indítása](#a-játék-fordítása-és-indítása)), ezért egyik fájl egyik függvénye sem adja át a saját paraméterének címét; ha ilyen hívás kell, a paramétert előbb helyi változóba kell másolni. Nincs bejelentve.

**16. Kódszakasz határszimbólumai** – fordításkor, csendben; a generált kódban és a tesztprogramokban ellenőrizve. A `#pragma section(név, 0, kezdet, vég)` a kezdő- és a végszimbólumot csak adatszakaszhoz (pl. `texts`) tölti ki; kódszakasznál (`code_under_kernal`, a függvények a `#pragma code`-dal kerülnek bele) a két szimbólum nem kap címet: nincs a `.map`-ben és a `.lbl`-ben, és a fordító a két címet egyenlőnek veszi, a rájuk épülő ágat ki is hagyja. Ugyanez történik, ha a szimbólumok definíciója a pragma előtt áll, mint a `texts.c`-ben. A betöltés így a KERNAL alatti kódot nem számolta a fájlhoz: a játékban ez nem látszott, mert ott a szövegek közrefogják a kódot, de a 11 tesztprogramból 8 az „insert the game disk and press space”-nél állt meg vagy elszállt. Rokon csapda: két külön szimbólum címét a fordító eleve különbözőnek veszi, ezért az üres `texts` szakasz `texts_section_end == texts_section_start` összehasonlítása fordításkor hamis lesz; a különbségüket viszont futáskor számolja.
```c
// rossz: a két cím a fordító szerint egyenlő
if ((char *)&code_under_kernal_end != (char *)&code_under_kernal_start) { … }

// rossz: üres szakasznál is hamis
if (texts_end == texts_start) { … }

// jó: a fájl végéig olvas, legfeljebb a régió végéig; az üres szakaszt a különbség mutatja
uint16_t remaining = (char *)UNDER_KERNAL_REGION_END - destination;
uint16_t texts_size = texts_end - texts_start;
```
Hol: `src/platform/platform.c` (`load_texts`, 2026-12-15 óta csak a fejlesztői buildben és a tesztprogramokban). Nincs bejelentve.

**17. Paraméterregiszter egy közbülső hívás előtt betöltve** – futáskor, csendben; VICE-ben (az `endings` tesztprogram képernyőjén) és a generált kódban ellenőrizve, `-Os -Oo`-val, a képernyőmodul (`victory`) kódjában. A fordító egy későbbi hívás (`format_int`) argumentumát már egy korábbi hívás (`format_item_name`) előtt betöltötte a zero page paraméterregiszterébe (P2/P3), és a korábbi hívás után onnan adta át, pedig a `format_item_name` ezeket a regisztereket felülírja (közvetlenül és a saját hívásain át is). Az eladási listában így az érték helyén szemét (55180) állt, az arany összege viszont jó volt, mert azt az eladás számolja. Hogy mitől függ (a modul régiójától, az `-Oo` kiemelt kódrészeitől vagy mástól), nincs kiderítve, és a meglévő ellenőrző szkriptek (`scan_returns`, `scan_param_address`, `scan_proxy`) nem jelzik.
```c
// rossz: a worth a format_item_name hívása előtt a format_int paraméterregiszterébe kerül
uint32_t worth = gold_before_sale;
if (index < sold_item_count) {
    worth = item_worths[index];
    name = format_item_name(item);
}
row += format_int(row, worth, WORTH_WIDTH);

// jó: az értéket a format_item_name hívása után olvassa
if (index < sold_item_count) {
    name = format_item_name(item);
}
uint32_t worth = index < sold_item_count ? item_worths[index] : gold_before_sale;
row += format_int(row, worth, WORTH_WIDTH);
```
Hol: `src/sale.c` (`get_sale_list_entry`). Nincs bejelentve.

**18. Mutatótábla eleme egy lap végén kezdődő táblából** – futáskor, csendben; VICE-ben (a játékban és a `core` tesztprogramban) és a generált kódban ellenőrizve, `-Os -Oo`-val. A `table[index]` olvasásánál (`const char *const *table`, `uint8_t index`) a fordító a tábla címének alsó bájtját az Y regiszterbe teszi, a `2 * index`-et a zero page-mutatóhoz adja, és a mutató felső bájtját `INY` után olvassa. Ha a tábla `$xxFF`-en kezdődik, az Y `$00`-ra fordul át, és a felső bájt 256 bájttal lejjebbről jön. A játékban a harci üzenetek egy része (a szörny hibázásai, `text_monster_misses`, `$F0FF`) olvashatatlan betűsor lett, és a gyűrűk kőnevei (`text_ring_stones`, `$DAFF`) is ilyen táblában voltak. A hibás alak csak akkor fordul, ha a fordító nem ismeri az index tartományát: ha minden hívás kis állandóval megy, az Y-ba a `2 * index` kerül, és a hiba nem jön elő.
```c
// rossz: a tábla címének alsó bájtja kerül az Y-ba
const char *text = table[index];

// jó: az elem címe egész számként; az Y-ba a páros 2 * index kerül, az INY nem fordul át
const char *const *entry = (const char *const *)((uint16_t)table + 2 * index);
const char *text = *entry;
```
Hol: `src/platform/platform.c` (`get_text_from_table`, `copy_text_from_table`); a teszt a `core` program `PLATFORM-COPY TEXT` tesztjében, egy `$xxFF`-re igazított táblával és `volatile` indexszel. A hibás alak jele a generált kódban: `LDY Pn` (egy mutató alsó bájtja), utána `LDA (Tn),y`, `INY`, `LDA (Tn),y`. Nincs bejelentve.

**Tárgytalan platformcsapdák.** Ezek nem fordítóhibák voltak, és a BASIC-be visszatérés elhagyásával megszűntek ([10.1](docs/spec/10_platform.md#101-célgép)):
```c
// a BASIC ROM visszalapozása után a $B000 fölötti C-verem helyén ROM látszott
platform_exit();
put_text("bye");                    // összeomlott

// a fordító zero page-e felülírja a BASIC szövegverem-mutatóit ($16–$18)
return 0;                           // a BASIC-ben néhány parancs után ?FORMULA TOO COMPLEX
```

## Dokumentáció

- [docs/manual.md](docs/manual.md) – a használati útmutató a játékosoknak, angolul.
- [docs/release_notes_v1.0.md](docs/release_notes_v1.0.md) – a v1.0 kiadási megjegyzése (a GitHub Release leírása), angolul.
- [docs/spec/](docs/spec/) – a C64-es változat specifikációja: a Rogue 5.4.4 minden szabálya, képlete, táblája és üzenete, a C64 képernyőjére, billentyűzetére, memóriájára és lemezkezelésére átdolgozva. A platform miatti eltérések (E1–E25) és az eredeti hibáinak javításai (J1–J48) jegyzéke: [0.3](docs/spec/00_attekintes.md#03-eltérések-és-javítások-jegyzéke); a hardverközeli részletek: [10. Platform](docs/spec/10_platform.md).
- [Mérföldkövek](https://github.com/KorvusKroax/project_rogue_C64/milestones) és [issue-k](https://github.com/KorvusKroax/project_rogue_C64/issues) – a megvalósítás mérföldkövenként (M0–M12), issue-nként tartalommal és „Kész, ha” feltételekkel (áttekintés lent).

## Forrás és licenc

A játék a *Rogue: Exploring the Dungeons of Doom* 5.4.4-es változatának (Michael Toy, Ken Arnold és Glenn Wichman) újraírása; a szabályok, a képletek, a táblák és az üzenetek az eredeti forrásból valók (mi a [Davidslv/rogue](https://github.com/Davidslv/rogue) tárolóban lévő példányát használtuk). A kód teljes egészében új, de az eredetiből származik, ezért az eredeti BSD-stílusú licence alatt terjeszthető, és a saját kód is ugyanezekkel a feltételekkel: a [LICENSE](LICENSE) elején a saját kód közleménye, utána az eredeti Rogue 5.4.4 közleménye és feltételei szó szerint. Az eredeti forrás további két közleménye (Nicholas J. Kisseberth: `state.c`, `mdport.c`; David Burren: `xcrypt.c`) nem szerepel benne, mert ezekből semmi nem került át: az eredeti mentésformátuma, PC-s platformrétege és titkosítása helyett a C64-es változatnak saját van (a `src/state.c` is saját kód, a játékállapoté).

## Mérföldkövek és issue-k

Az issue-k GitHubon vannak, mindegyikben: „Függ” (előfeltételek), „Spec” (a vonatkozó fejezetek), „Tartalom” és „Kész, ha” (elfogadási feltételek). Az M4-től kezdve minden mérföldkő végén a program elindul, és az addig kész rész kipróbálható. A belső ellenőrzések a fejlesztői buildben (M00-04), az öntesztek a tesztprogramokban futnak (M05-05).

| mérföldkő | issue-k |
|---|---|
| **M0 – Eszközlánc és platformalap** | [M00-01](https://github.com/KorvusKroax/project_rogue_C64/issues/1) eszközlánc kiválasztása · [M00-02](https://github.com/KorvusKroax/project_rogue_C64/issues/2) build és indítás · [M00-03](https://github.com/KorvusKroax/project_rogue_C64/issues/3) memóriatérkép, platformréteg · [M00-04](https://github.com/KorvusKroax/project_rogue_C64/issues/4) fejlesztői build |
| **M1 – Alapok** | [M01-01](https://github.com/KorvusKroax/project_rogue_C64/issues/5) RNG, aritmetika |
| **M2 – Képernyő és bevitel** | [M02-01](https://github.com/KorvusKroax/project_rogue_C64/issues/9) karakterkészlet · [M02-02](https://github.com/KorvusKroax/project_rogue_C64/issues/10) billentyűzet · [M02-03](https://github.com/KorvusKroax/project_rogue_C64/issues/11) nézőablak · [M02-04](https://github.com/KorvusKroax/project_rogue_C64/issues/12) üzenetsáv · [M02-05](https://github.com/KorvusKroax/project_rogue_C64/issues/13) státuszsor |
| **M3 – Szintgenerálás** | [M03-01](https://github.com/KorvusKroax/project_rogue_C64/issues/14) szobák, labirintus · [M03-02](https://github.com/KorvusKroax/project_rogue_C64/issues/15) folyosók · [M03-03](https://github.com/KorvusKroax/project_rogue_C64/issues/16) elhelyezés · [M03-04](https://github.com/KorvusKroax/project_rogue_C64/issues/17) fejlesztői mód · [M03-05](https://github.com/KorvusKroax/project_rogue_C64/issues/54) eszközlánc-ellenőrzés |
| **M4 – Mozgás, látótér, futás** | [M04-01](https://github.com/KorvusKroax/project_rogue_C64/issues/18) főciklus · [M04-02](https://github.com/KorvusKroax/project_rogue_C64/issues/19) mozgás, látótér · [M04-03](https://github.com/KorvusKroax/project_rogue_C64/issues/20) futás · [M04-04](https://github.com/KorvusKroax/project_rogue_C64/issues/21) keresés, lépcső, ismétlés |
| **M5 – Szörnyek és harc** | [M05-01](https://github.com/KorvusKroax/project_rogue_C64/issues/22) generálás · [M05-02](https://github.com/KorvusKroax/project_rogue_C64/issues/23) ébresztés, mozgás · [M05-03](https://github.com/KorvusKroax/project_rogue_C64/issues/24) közelharc · [M05-04](https://github.com/KorvusKroax/project_rogue_C64/issues/25) speciális támadások · [M05-05](https://github.com/KorvusKroax/project_rogue_C64/issues/55) tesztprogramok |
| **M6 – Tárgyak és csomag** | [M06-01](https://github.com/KorvusKroax/project_rogue_C64/issues/26) generálás · [M06-02](https://github.com/KorvusKroax/project_rogue_C64/issues/27) fegyverek, nevek · [M06-03](https://github.com/KorvusKroax/project_rogue_C64/issues/28) csomag, listák · [M06-04](https://github.com/KorvusKroax/project_rogue_C64/issues/29) felszerelés · [M06-05](https://github.com/KorvusKroax/project_rogue_C64/issues/30) szörnyek és tárgyak · [M06-06](https://github.com/KorvusKroax/project_rogue_C64/issues/56) szövegek a ROM-ok alatt · [M06-07](https://github.com/KorvusKroax/project_rogue_C64/issues/57) hely a fejlesztői buildben |
| **M7 – Bájitalok és tekercsek** | [M07-01](https://github.com/KorvusKroax/project_rogue_C64/issues/31) bájitalok, időzítők · [M07-02](https://github.com/KorvusKroax/project_rogue_C64/issues/32) kijelzési hatások · [M07-03](https://github.com/KorvusKroax/project_rogue_C64/issues/33) tekercsek · [M07-05](https://github.com/KorvusKroax/project_rogue_C64/issues/58) hely a játékban és a fejlesztői buildben · [M07-06](https://github.com/KorvusKroax/project_rogue_C64/issues/59) szövegtömörítés · [M07-07](https://github.com/KorvusKroax/project_rogue_C64/issues/60) kód a KERNAL alatt |
| **M8 – Gyűrűk, pálcák, hajítás** | [M08-01](https://github.com/KorvusKroax/project_rogue_C64/issues/34) gyűrűk · [M08-02](https://github.com/KorvusKroax/project_rogue_C64/issues/35) hajítás · [M08-03](https://github.com/KorvusKroax/project_rogue_C64/issues/36) pálcák, sugarak · [M08-04](https://github.com/KorvusKroax/project_rogue_C64/issues/61) hely az M9 előtt |
| **M9 – Csapdák, éhség, vándorlók** | [M09-01](https://github.com/KorvusKroax/project_rogue_C64/issues/37) csapdák · [M09-02](https://github.com/KorvusKroax/project_rogue_C64/issues/38) éhség · [M09-03](https://github.com/KorvusKroax/project_rogue_C64/issues/39) regeneráció, vándorlók |
| **M10 – Játék vége, lemezkezelés, címképernyő** | [M10-01](https://github.com/KorvusKroax/project_rogue_C64/issues/40) játék vége · [M10-03](https://github.com/KorvusKroax/project_rogue_C64/issues/42) ranglista · [M10-04](https://github.com/KorvusKroax/project_rogue_C64/issues/43) mentés, betöltés · [M10-05](https://github.com/KorvusKroax/project_rogue_C64/issues/44) címképernyő, új játék · [M10-06](https://github.com/KorvusKroax/project_rogue_C64/issues/62) beállítások, súgó |
| **M11 – Véglegesítés** | [M11-01](https://github.com/KorvusKroax/project_rogue_C64/issues/45) szövegek, képernyők · [M11-02](https://github.com/KorvusKroax/project_rogue_C64/issues/46) robot, invariánsok · [M11-03](https://github.com/KorvusKroax/project_rogue_C64/issues/47) végigjátszás · [M11-04](https://github.com/KorvusKroax/project_rogue_C64/issues/48) súgó, erőforrások, kiadás |
| **M12 – Opcionális kiegészítések** | [M12-01](https://github.com/KorvusKroax/project_rogue_C64/issues/49) színek · [M12-02](https://github.com/KorvusKroax/project_rogue_C64/issues/50) hangok · [M12-03](https://github.com/KorvusKroax/project_rogue_C64/issues/51) botkormány · [M12-04](https://github.com/KorvusKroax/project_rogue_C64/issues/52) gyorsabb mentés · [M12-05](https://github.com/KorvusKroax/project_rogue_C64/issues/63) kézi végigjátszás, NTSC · [M12-06](https://github.com/KorvusKroax/project_rogue_C64/issues/64) jel magyarázata |

## A javítások (J1–J48) helye
| javítás | issue |
|---|---|
| J1 a játékos ISRUN-ja | [M05-04](https://github.com/KorvusKroax/project_rogue_C64/issues/25), [M09-02](https://github.com/KorvusKroax/project_rogue_C64/issues/38) |
| J2 Wraith | [M05-04](https://github.com/KorvusKroax/project_rogue_C64/issues/25) |
| J3 `find_dest` | [M06-05](https://github.com/KorvusKroax/project_rogue_C64/issues/30) |
| J4 flytrap | [M05-04](https://github.com/KorvusKroax/project_rogue_C64/issues/25), [M08-03](https://github.com/KorvusKroax/project_rogue_C64/issues/36) |
| J5 see invisible | [M07-01](https://github.com/KorvusKroax/project_rogue_C64/issues/31), [M08-01](https://github.com/KorvusKroax/project_rogue_C64/issues/34) |
| J6 sárkányláng | [M08-03](https://github.com/KorvusKroax/project_rogue_C64/issues/36) |
| J7 kincses szoba | [M06-01](https://github.com/KorvusKroax/project_rogue_C64/issues/26) |
| J8 „vanishes” üzenet | [M08-02](https://github.com/KorvusKroax/project_rogue_C64/issues/35) |
| J9 magic missile | [M08-03](https://github.com/KorvusKroax/project_rogue_C64/issues/36) |
| J10 csapda és páncél | [M09-01](https://github.com/KorvusKroax/project_rogue_C64/issues/37) |
| J11 státuszsor Arm | [M02-05](https://github.com/KorvusKroax/project_rogue_C64/issues/13), [M06-04](https://github.com/KorvusKroax/project_rogue_C64/issues/29), [M08-01](https://github.com/KorvusKroax/project_rogue_C64/issues/34) |
| J12 Xeroc és repülés | [M08-02](https://github.com/KorvusKroax/project_rogue_C64/issues/35), [M08-03](https://github.com/KorvusKroax/project_rogue_C64/issues/36) |
| J14 haste self | [M07-01](https://github.com/KorvusKroax/project_rogue_C64/issues/31) |
| J15 `f` átlósan | [M05-03](https://github.com/KorvusKroax/project_rogue_C64/issues/24) |
| J16 lépcső csapdán | [M03-03](https://github.com/KorvusKroax/project_rogue_C64/issues/16), [M09-01](https://github.com/KorvusKroax/project_rogue_C64/issues/37) |
| J17 elírások | [M05-04](https://github.com/KorvusKroax/project_rogue_C64/issues/25), [M06-02](https://github.com/KorvusKroax/project_rogue_C64/issues/27), [M09-01](https://github.com/KorvusKroax/project_rogue_C64/issues/37), [M11-01](https://github.com/KorvusKroax/project_rogue_C64/issues/45) |
| J18 labirintus kijárata | [M03-02](https://github.com/KorvusKroax/project_rogue_C64/issues/15) |
| J19 a szint berendezése mindig véget ér | [M03-03](https://github.com/KorvusKroax/project_rogue_C64/issues/16), [M05-01](https://github.com/KorvusKroax/project_rogue_C64/issues/22), [M06-01](https://github.com/KorvusKroax/project_rogue_C64/issues/26), [M09-01](https://github.com/KorvusKroax/project_rogue_C64/issues/37) |
| J20 a lámpafény törlése új szinten | [M04-02](https://github.com/KorvusKroax/project_rogue_C64/issues/19), [M10-04](https://github.com/KorvusKroax/project_rogue_C64/issues/43) |
| J21 a kanyarkövetés az indulásnál | [M04-03](https://github.com/KorvusKroax/project_rogue_C64/issues/20) |
| J22 véletlen lépés és Xeroc | [M05-02](https://github.com/KorvusKroax/project_rogue_C64/issues/23) |
| J23 az `f` célpontjának jelölése | [M05-03](https://github.com/KorvusKroax/project_rogue_C64/issues/24) |
| J24 a kamikaze csak egy harcra szól | [M05-03](https://github.com/KorvusKroax/project_rogue_C64/issues/24) |
| J25 fogva tartás és futás | [M05-04](https://github.com/KorvusKroax/project_rogue_C64/issues/25) |
| J26 az amulett címkéje | [M06-03](https://github.com/KorvusKroax/project_rogue_C64/issues/28) |
| J27 ESC és a számprefixes ismétlés | [M06-03](https://github.com/KorvusKroax/project_rogue_C64/issues/28) |
| J28 felvétel üres csomagba | [M06-03](https://github.com/KorvusKroax/project_rogue_C64/issues/28) |
| J29 az amulett a csomagból adódik | [M06-03](https://github.com/KorvusKroax/project_rogue_C64/issues/28) |
| J30 az `a` tárgya, amíg a csomagban van | [M06-04](https://github.com/KorvusKroax/project_rogue_C64/issues/29) |
| J31 a nimfa és a köteg | [M06-05](https://github.com/KorvusKroax/project_rogue_C64/issues/30) |
| J32 a szörny tárgyfelvétele látható mezőn | [M06-05](https://github.com/KorvusKroax/project_rogue_C64/issues/30) |
| J33 a tárgy felé tartó szörny útjában a játékos | [M06-05](https://github.com/KorvusKroax/project_rogue_C64/issues/30) |
| J34 a `W` üres körében ellopott páncél | [M06-05](https://github.com/KorvusKroax/project_rogue_C64/issues/30) |
| J35 a hallucináció időzítője | [M07-01](https://github.com/KorvusKroax/project_rogue_C64/issues/31) |
| J36 raise level a legmagasabb szinten | [M07-01](https://github.com/KorvusKroax/project_rogue_C64/issues/31) |
| J37 a zavarodott lépés és az `f`-harc | [M07-01](https://github.com/KorvusKroax/project_rogue_C64/issues/31) |
| J38 a zavarodott irány az egész parancsra szól | [M07-01](https://github.com/KorvusKroax/project_rogue_C64/issues/31) |
| J39 a térképezés és a látható szörny | [M07-03](https://github.com/KorvusKroax/project_rogue_C64/issues/33) |
| J40 teleport a lépcsőre | [M07-03](https://github.com/KorvusKroax/project_rogue_C64/issues/33) |
| J41 create monster és az álcázott Xeroc | [M07-03](https://github.com/KorvusKroax/project_rogue_C64/issues/33) |
| J42 az add strength gyűrű és az erő határa | [M08-01](https://github.com/KorvusKroax/project_rogue_C64/issues/34) |
| J43 a `P` és az `R` elmaradó ágai nem visznek időt | [M08-01](https://github.com/KorvusKroax/project_rogue_C64/issues/34) |
| J44 a szörnyek köre közben megölt szörny nem cselekszik | [M08-03](https://github.com/KorvusKroax/project_rogue_C64/issues/36) |
| J45 két csapda egy mezőn | [M09-01](https://github.com/KorvusKroax/project_rogue_C64/issues/37) |
| J46 fogva tartás és rejtett csapda | [M09-01](https://github.com/KorvusKroax/project_rogue_C64/issues/37) |
| J47 az étel felső határa a körönkénti fogyásnál is | [M09-02](https://github.com/KorvusKroax/project_rogue_C64/issues/38) |
| J48 vándorló szörny a játékos szobáján kívüli hely nélkül | [M09-03](https://github.com/KorvusKroax/project_rogue_C64/issues/39) |
