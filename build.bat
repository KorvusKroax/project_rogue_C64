@echo off
rem A jatek forditasa: build\rogue.prg (a program tomorites nelkul), build\rogue_sfx.prg (a program, a szovegek es a $03D2-tol
rem kibontott resz egy onkibonto fajlban) es build\rogue.d64 (a kiadasi lemezkep: az onkibonto fajl rogue neven, a title, a death es a victory)
rem A fejlesztoi build ketfele, mert egyben nem fer el; a kozos parancsokon (F1, F3) kivul:
rem "build.bat dev monsters": a szornyek es a terkep parancsai (DEVMODE, DEV_MONSTER_TOOLS: F2, F4, F5, F6),
rem   build\rogue_dev_monsters.prg es build\rogue_dev_monsters.d64
rem "build.bat dev items": a targyak parancsa es kimutatasai (DEVMODE, DEV_ITEM_TOOLS: F7, a nevkeszlet es a targytabla csucsa),
rem   build\rogue_dev_items.prg es build\rogue_dev_items.d64
rem "build.bat dev monsters 12345": ugyanez rogzitett seeddel (DEV_SEED)
rem "build.bat test core": a src\dev\main_test_core.c tesztprogram (DEVMODE es TEST_PROGRAM, a fejlesztoi parancsok mindket
rem csoportjaval), build\test_core.prg es build\test_core.d64
rem "build.bat test robot": a robotprogram (src\dev\main_test_robot.c) kivetel, mert a tesztprogramok beallitasaval nem fer el: csak a
rem jatek es a robot van benne (DEVMODE es ROBOT_PROGRAM: a fejlesztoi parancsok, a mentes, a beallitasok es a sugo
rem nelkul), build\test_robot.prg es build\test_robot.d64
rem A vegen kiirja a szabad helyet a fo regioban es a ROM-ok alatt, es figyelmeztet, ha a dinamikus verembol kevesebb maradt a legnagyobb igenynel (STACK_NEED).
rem Barhonnan indithato, mert a sajat mappajaba (a projekt gyokerebe) lep.
rem (ebben a fajlban csak ASCII karakter legyen, mert a cmd az ekezeteket felreolvassa)

rem --- az eszkozok helye: masik gepen eleg itt atirni ---
set OSCAR64=C:\oscar64\bin\oscar64.exe
rem az Exomizer 3.1.2 (bitbucket.org/magli143/exomizer, zlib licenc): a kiadasi buildben a program es a szovegek egy onkibonto fajlba
set EXOMIZER=C:\exomizer\exomizer.exe
rem a VICE c1541-e: a kiadasi lemezkep
set C1541=C:\GTK3VICE-3.10-win64\bin\c1541.exe
set PYTHON=C:\Python312\python.exe

rem --- a karakterkeszlet: src\platform\charset_custom.c (sajat) vagy src\platform\charset_rom.c (gyari, a ROM-bol) ---
set CHARSET=src\platform\charset_rom.c

rem --- a cimkepernyo kepe (src\title_picture.h): ebbol a PNG-bol kesziti a pack_title_picture.py a build\title_picture.c-t ---
set TITLE_PICTURE=img\rogue_logo.png

rem --- a jatek forrasfajljai, a main.c nelkul (a tesztprogramoknak sajat main-juk van); a szovegek a src\texts.c helyett annak
rem tomoritett valtozatabol (build\texts.c, a compress_texts.py kesziti el), a cimkepernyo kepe tomoritve (build\title_picture.c) ---
set GAME_SOURCES=src\game.c build\texts.c src\state.c src\platform\platform.c src\platform\disk.c src\platform\screen.c src\platform\key.c src\platform\key_codes.c %CHARSET% src\map.c src\view.c src\message.c src\input.c src\status.c src\player.c src\explore.c src\move.c src\rooms.c src\corridors.c src\level.c src\rng.c src\num.c src\monsters.c src\chase.c src\combat.c src\items.c src\item_names.c src\pack.c src\equipment.c src\text_list.c src\discoveries.c src\timers.c src\potions.c src\scrolls.c src\detection.c src\sticks.c src\traps.c src\hunger.c src\death_screen.c src\sale.c src\save.c src\victory_screen.c src\title_screen.c src\title_picture.c build\title_picture.c src\options_menu.c src\options_file.c src\help.c src\identify.c

rem --- a fejlesztoi build fajljai; a tesztprogramokba is bekerulnek ---
set DEV_SOURCES=src\dev\dev.c src\dev\dev_commands.c src\dev\start_screen.c src\dev\checks.c

rem --- a tesztek; mindegyik tesztprogram az egeszet kapja, a nem hivott reszeket az Oscar64 kihagyja ---
set TEST_SOURCES=src\dev\test_runner.c src\dev\test_rng.c src\dev\test_num.c src\dev\test_key.c src\dev\test_view.c src\dev\test_message.c src\dev\test_map.c src\dev\test_explore.c src\dev\test_chase.c src\dev\test_level.c src\dev\test_monsters.c src\dev\test_combat.c src\dev\test_items.c src\dev\test_item_names.c src\dev\test_pack.c src\dev\test_equipment.c src\dev\test_text_list.c src\dev\test_screens.c src\dev\test_platform.c src\dev\test_timers.c src\dev\test_potions.c src\dev\test_scrolls.c src\dev\test_sticks.c src\dev\test_traps.c src\dev\test_hunger.c src\dev\test_endings.c src\dev\test_save.c

rem --- a dinamikus verem legnagyobb igenye bajtban: a listak visszahivasai (show_text_list es draw_list_entries 3-3 bajt),
rem a tesztprogramokban a tesztfuttato is (run_test_table 4 bajt), a robotprogramban nem; ha ennel kevesebb marad, a forditas figyelmeztet ---
set STACK_NEED=6
if /i "%~1"=="test" set STACK_NEED=10

rem --- kiadasi, fejlesztoi vagy teszt build ---
set NAME=rogue
set DEFS=
set SOURCES=src\main.c %GAME_SOURCES%
set IS_RELEASE=1
set DEV_TOOLS=
if /i "%~2"=="monsters" set DEV_TOOLS=-dDEV_MONSTER_TOOLS
if /i "%~2"=="items" set DEV_TOOLS=-dDEV_ITEM_TOOLS
if /i "%~1"=="dev" (
    set IS_RELEASE=
    set NAME=rogue_dev_%~2
    set DEFS=-dDEVMODE %DEV_TOOLS%
    set SOURCES=src\main.c %GAME_SOURCES% %DEV_SOURCES%
)
rem "build.bat dev monsters 12345": fejlesztoi build rogzitett seeddel
if /i "%~1"=="dev" if not "%~3"=="" set DEFS=%DEFS% -dDEV_SEED=%~3UL
if /i "%~1"=="test" (
    set IS_RELEASE=
    set NAME=test_%~2
    set DEFS=-dDEVMODE -dTEST_PROGRAM -dDEV_MONSTER_TOOLS -dDEV_ITEM_TOOLS
    set SOURCES=src\dev\main_test_%~2.c %GAME_SOURCES% %DEV_SOURCES% %TEST_SOURCES%
)
rem a robotprogram a tesztek kozul csak a tesztprogram elejet es veget hivja (test_runner.c), a tesztfuttatot nem
if /i "%~1"=="test" if /i "%~2"=="robot" (
    set DEFS=-dDEVMODE -dROBOT_PROGRAM
    set SOURCES=src\dev\main_test_robot.c %GAME_SOURCES% %DEV_SOURCES% src\dev\robot.c src\dev\test_runner.c
    set STACK_NEED=6
)

pushd "%~dp0"

if /i "%~1"=="dev" if not defined DEV_TOOLS (
    echo HIBA: a fejlesztoi build fajtaja "monsters" vagy "items" lehet ^(pl. "build.bat dev monsters"^), nem "%~2"
    goto fail_no_message
)
if /i "%~1"=="test" if not exist "src\dev\main_test_%~2.c" (
    echo HIBA: nincs ilyen tesztprogram: "%~2" ^(src\dev\main_test_%~2.c^)
    goto fail_no_message
)

if not exist build mkdir build

rem a szovegek tomoritese; csak akkor keszul el ujra, ha a src\texts.c vagy a program ujabb a build\texts.c-nel
"%PYTHON%" compress_texts.py src\texts.c build\texts.c
if errorlevel 1 goto fail

rem a cimkepernyo kepenek tomoritese; csak akkor keszul el ujra, ha a kep vagy a program ujabb a build\title_picture.c-nel
"%PYTHON%" pack_title_picture.py %TITLE_PICTURE% build\title_picture.c
if errorlevel 1 goto fail

rem minden build meretre fordul (-Os), az ismetlodo kodreszek alprogramba kiemelesevel (-Oo), kulonben a jatek nem ferne el; a
rem tesztprogramok is, hogy ugyanazt a kodot teszteljek es merjek, mint ami a jatekba kerul
set OPT=-Os -Oo
"%OSCAR64%" %OPT% %DEFS% "-o=build\%NAME%.prg" "-d64=build\%NAME%.d64" %SOURCES%
if errorlevel 1 goto fail

rem az indito kodot (src\platform\startup_code.h) az elso cimkepernyo kepe es az elso jatek elokeszitese felulirja: csak indulaskor
rem futo kod hivhat bele
"%PYTHON%" check_startup_code.py build\%NAME%.asm build\%NAME%.map
if errorlevel 1 goto fail_no_message

for /f "tokens=1,3" %%a in ('findstr /c:"HEAP, heap" build\%NAME%.map') do set /a FREE=0x%%b-0x%%a
echo Szabad hely a fo regioban: %FREE% bajt

rem a ROM-ok alatti szabad hely: a .map regiosoraiban (pl. "d000 - e000 : d1f0, 01f0, texts": a regio kezdete es vege, a foglalt
rem resz vege es merete) a regio merete es a foglalt meret kulonbsege, a texts ($D000-$DFFF) es az under_kernal ($E000-$FFF9)
rem regioban (src\platform\platform.c); a foglalt resz veget nem hasznalja, mert ures regional 0000; kod csak az under_kernal
rem regioba kerulhet, a texts regio szabad resze csak szovegnek jo
set TEXTS_FREE=
set UNDER_KERNAL_FREE=
for /f "tokens=1,3,6 delims=, " %%a in ('findstr /r /c:": [0-9a-f]*, [0-9a-f]*, texts" build\%NAME%.map') do set /a TEXTS_FREE=0x%%b-0x%%a-0x%%c
for /f "tokens=1,3,6 delims=, " %%a in ('findstr /r /c:": [0-9a-f]*, [0-9a-f]*, under_kernal" build\%NAME%.map') do set /a UNDER_KERNAL_FREE=0x%%b-0x%%a-0x%%c
if not defined TEXTS_FREE goto rom_free_unknown
if not defined UNDER_KERNAL_FREE goto rom_free_unknown
set /a ROM_FREE=TEXTS_FREE+UNDER_KERNAL_FREE
echo Szabad hely a ROM-ok alatt: %ROM_FREE% bajt, ebbol a KERNAL alatt ^(kodnak is^): %UNDER_KERNAL_FREE% bajt
goto rom_free_done
:rom_free_unknown
echo FIGYELMEZTETES: a ROM-ok alatti szabad hely nem szamolhato ^(nincs texts vagy under_kernal regiosor a build\%NAME%.map-ben^)
:rom_free_done

rem a kiadasban a $0400 korul kezdodo low_memory regio (src\platform\platform.c) szabad helye, a .map regiosorabol, mint fent
if not defined IS_RELEASE goto low_memory_free_done
set LOW_MEMORY_FREE=
set LOW_MEMORY_START=
for /f "tokens=1,3,6 delims=, " %%a in ('findstr /r /c:": [0-9a-f]*, [0-9a-f]*, low_memory" build\%NAME%.map') do (
    set LOW_MEMORY_START=%%a
    set /a LOW_MEMORY_FREE=0x%%b-0x%%a-0x%%c
)
if not defined LOW_MEMORY_FREE (
    echo FIGYELMEZTETES: a low_memory regio szabad helye nem szamolhato ^(nincs low_memory regiosor a build\%NAME%.map-ben^)
    goto low_memory_free_done
)
echo Szabad hely a $%LOW_MEMORY_START%-tol: %LOW_MEMORY_FREE% bajt
:low_memory_free_done

rem a dinamikus verem: a .map STACK sora; a verem 2 bajttal a sor vege elott indul, ezert ennyivel kevesebb hasznalhato;
rem a STACK_WARNING-ot a test.bat gyujti ossze
set STACK_WARNING=
set STACK_LEFT=
for /f "tokens=1,3" %%a in ('findstr /c:": STACK, stack" build\%NAME%.map') do set /a STACK_LEFT=0x%%b-0x%%a-2
if not defined STACK_LEFT (
    set STACK_WARNING=1
    echo FIGYELMEZTETES: a build\%NAME%.map fajlban nincs STACK sor, a dinamikus verem nem ellenorizheto
    goto stack_checked
)
if %STACK_LEFT% LSS %STACK_NEED% (
    set STACK_WARNING=1
    echo FIGYELMEZTETES: a dinamikus verembol csak %STACK_LEFT% bajt hasznalhato, a legnagyobb igeny %STACK_NEED% bajt; a verem merete: src\platform\platform.c, stacksize
)
:stack_checked

rem a kiadasi build: a program, a szovegek (texts) es a low_memory regio ($03D2-$07FF, src\platform\platform.c) egy onkibonto
rem fajlba; a kibontas alatt minden ROM es az I/O is ki van lapozva, igy a $D000-$DFFF ala is kibonthat (a LOAD oda nem tud irni);
rem -n: a kibontas kepernyoeffektje nelkul, mert az a $DBE7-re, a szovegek koze irna; -s: a kibontas elejen, meg a ROM-ok es az I/O
rem kilapozasa elott a kibontas felirata (DECRUNCH_CAPTION); az Oscar64 lemezkepen a texts is rajta van, ezert a c1541 uj
rem lemezkepet formaz, ugyanazzal a nevvel es azonositoval, es a fajlokat az Oscar64 sorrendjeben irja ra
rem a kibontas a tomoritett adatot a kibontott resz ele (a $03D0-tol) masolja, igy az a KERNAL kepernyojet ($0400) is elfoglalja: a
rem felirat ezert a VIC 2. bankjaban, a $BC00-s kepernyon van, a tomoritett adat folott (a build ellenorzi); a VIC ott is a
rem karakter-ROM-ot latja ($9800, a kisbetus keszlet); a kibontas a felirat helyere a decrunch_caption fajlt bontja ki, amely
rem ugyanezt tartalmazza, a kepernyo tobbi reszere a jatekallapot-blokk nullait, ezeket a fekete szin takarja
rem a kibontas felirata a jatek allapotjelzese: fekete keret es hatter ($D020, $D021), fekete szinmemoria (sajat ciklussal, a KERNAL
rem nelkul, igy az Exomizer desfx-e is vissza tudja bontani), a 2. bank ($DD00, a soros busz bitjei maradnak), a $BC00-s kepernyo es
rem a kisbetus keszlet ($D018), es a 24. sor elejen vilagosszurke "loading..." (kepernyokodok, CAPTION_CODES, 10 darab); az Y-t nem
rem valtoztatja; a jatek a screen_init-ben ugyanilyen szinekkel kapcsol at a sajat kepernyojere, csak utana tolti a szinmemoriat, es
rem rogton kiirja a sajat feliratat, igy a felirat a cimkepernyoig megmarad; a bekapcsolt kepernyo miatt a kibontas kb. 0,4 s-mal
rem hosszabb, mert a VIC elveszi a processzortol a ciklusokat
set CAPTION_CODES=12,15,1,4,9,14,7,46,46,46
set CAPTION_ADDRESS=bfc0
set DECRUNCH_CAPTION=lda #0 sta $d020 sta $d021 ldx #0 color_loop: sta $d800,x sta $d900,x sta $da00,x sta $dae8,x inx bne color_loop lda $dd00 and #$fc ora #$01 sta $dd00 lda #$f6 sta $d018 ldx #9 caption_loop: lda #15 sta $dbc0,x lda caption_text,x sta $%CAPTION_ADDRESS%,x dex bpl caption_loop jmp caption_end caption_text: .BYTE(%CAPTION_CODES%) caption_end:
if not defined IS_RELEASE (
    echo Kesz: build\%NAME%.prg, build\%NAME%.d64
    goto done
)
"%PYTHON%" -I -c "open(r'build\decrunch_caption.prg', 'wb').write(bytes([0x%CAPTION_ADDRESS:~2,2%, 0x%CAPTION_ADDRESS:~0,2%, %CAPTION_CODES%]))"
if errorlevel 1 goto fail_disk_image
"%EXOMIZER%" sfx sys -n -s "%DECRUNCH_CAPTION%" -o build\%NAME%_sfx.prg build\%NAME%.prg build\texts.prg build\low_memory.prg build\decrunch_caption.prg > build\exomizer.log 2>&1
if errorlevel 1 (
    type build\exomizer.log
    goto fail_disk_image
)

rem a tomoritett adat a kibontas elott (az Exomizer kiirasaban a "Crunched data" sora: kezdete es vege) nem loghat bele a kibontas
rem tablajaba (a "Decrunch table" soranak vege), es nem erheti el a feliratot; ha a tablaba loghat, a platform.c
rem DECRUNCH_SAFETY_OFFSET-je kicsi
set CRUNCHED_START=
set CRUNCHED_END=
set DECRUNCH_TABLE_END=
for /f "tokens=3,4 delims=|$ " %%a in ('findstr /c:"Crunched data  " build\exomizer.log') do (
    set CRUNCHED_START=%%a
    set CRUNCHED_END=%%b
)
for /f "tokens=4 delims=|$ " %%a in ('findstr /c:"Decrunch table" build\exomizer.log') do set DECRUNCH_TABLE_END=%%a
if not defined CRUNCHED_START goto layout_unknown
if not defined DECRUNCH_TABLE_END goto layout_unknown
set /a TABLE_GAP=0x%CRUNCHED_START%-0x%DECRUNCH_TABLE_END%
set /a CAPTION_GAP=0x%CAPTION_ADDRESS%-0x%CRUNCHED_END%
if %TABLE_GAP% LSS 0 (
    echo HIBA: a tomoritett adat ^($%CRUNCHED_START%-tol^) belelog a kibontas tablajaba ^($%DECRUNCH_TABLE_END%-ig^): a src\platform\platform.c DECRUNCH_SAFETY_OFFSET-jet kell novelni ^(build\exomizer.log^)
    goto fail_disk_image
)
if %CAPTION_GAP% LSS 0 (
    echo HIBA: a tomoritett adat ^($%CRUNCHED_END%-ig^) eleri a kibontas feliratat ^($%CAPTION_ADDRESS%^) ^(build\exomizer.log^)
    goto fail_disk_image
)
goto layout_checked
:layout_unknown
echo HIBA: a build\exomizer.log-ban nincs "Crunched data" vagy "Decrunch table" sor, a kibontas elrendezese nem ellenorizheto
goto fail_disk_image
:layout_checked
del build\%NAME%.d64
"%C1541%" -format "rogue,cn" d64 build\%NAME%.d64 -write build\%NAME%_sfx.prg rogue -write build\death.prg death -write build\victory.prg victory -write build\title.prg title >nul 2>&1
if errorlevel 1 goto fail_disk_image
echo Kesz: build\%NAME%.prg, build\%NAME%_sfx.prg, build\%NAME%.d64
:done
popd
exit /b 0

:fail_disk_image
echo HIBA: a kiadasi lemezkep nem keszult el
goto fail_no_message
:fail
echo HIBA: a forditas nem sikerult
:fail_no_message
popd
exit /b 1
