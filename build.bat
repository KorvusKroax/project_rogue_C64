@echo off
rem A jatek forditasa: build\rogue.prg es build\rogue.d64
rem "build.bat dev": fejlesztoi build (DEVMODE), build\rogue_dev.prg es build\rogue_dev.d64
rem "build.bat dev 12345": ugyanez rogzitett seeddel (DEV_SEED)
rem "build.bat test core": a src\dev\main_test_core.c tesztprogram (DEVMODE es TEST_PROGRAM), build\test_core.prg es build\test_core.d64
rem A vegen kiirja a szabad helyet a fo regioban es a ROM-ok alatt, es figyelmeztet, ha a dinamikus verembol kevesebb maradt a legnagyobb igenynel (STACK_NEED).
rem Barhonnan indithato, mert a sajat mappajaba (a projekt gyokerebe) lep.
rem (ebben a fajlban csak ASCII karakter legyen, mert a cmd az ekezeteket felreolvassa)

rem --- az eszkozok helye: masik gepen eleg itt atirni ---
set OSCAR64=C:\oscar64\bin\oscar64.exe
set PYTHON=C:\Python312\python.exe

rem --- a karakterkeszlet: src\platform\charset_custom.c (sajat) vagy src\platform\charset_rom.c (gyari, a ROM-bol) ---
set CHARSET=src\platform\charset_rom.c

rem --- a jatek forrasfajljai, a main.c nelkul (a tesztprogramoknak sajat main-juk van); a szovegek a src\texts.c helyett annak
rem tomoritett valtozatabol (build\texts.c, a compress_texts.py kesziti el) ---
set GAME_SOURCES=src\game.c build\texts.c src\state.c src\platform\platform.c src\platform\disk.c src\platform\screen.c src\platform\key.c src\platform\key_codes.c %CHARSET% src\map.c src\view.c src\message.c src\input.c src\status.c src\player.c src\explore.c src\move.c src\rooms.c src\corridors.c src\level.c src\rng.c src\num.c src\monsters.c src\chase.c src\combat.c src\items.c src\item_names.c src\pack.c src\equipment.c src\text_list.c src\discoveries.c src\timers.c src\potions.c src\scrolls.c src\detection.c

rem --- a fejlesztoi build fajljai; a tesztprogramokba is bekerulnek ---
set DEV_SOURCES=src\dev\dev.c src\dev\dev_commands.c src\dev\start_screen.c src\dev\checks.c

rem --- a tesztek; mindegyik tesztprogram az egeszet kapja, a nem hivott reszeket az Oscar64 kihagyja ---
set TEST_SOURCES=src\dev\test_runner.c src\dev\test_rng.c src\dev\test_num.c src\dev\test_key.c src\dev\test_view.c src\dev\test_message.c src\dev\test_map.c src\dev\test_explore.c src\dev\test_chase.c src\dev\test_level.c src\dev\test_monsters.c src\dev\test_combat.c src\dev\test_items.c src\dev\test_item_names.c src\dev\test_pack.c src\dev\test_equipment.c src\dev\test_text_list.c src\dev\test_screens.c src\dev\test_platform.c src\dev\test_timers.c src\dev\test_potions.c src\dev\test_scrolls.c

rem --- a dinamikus verem legnagyobb igenye bajtban: a listak visszahivasai (show_text_list es draw_list_entries 3-3 bajt),
rem a tesztprogramokban a tesztfuttato is (run_test_table 4 bajt); ha ennel kevesebb marad, a forditas figyelmeztet ---
set STACK_NEED=6
if /i "%~1"=="test" set STACK_NEED=10

rem --- kiadasi, fejlesztoi vagy teszt build ---
set NAME=rogue
set DEFS=
set SOURCES=src\main.c %GAME_SOURCES%
if /i "%~1"=="dev" (
    set NAME=rogue_dev
    set DEFS=-dDEVMODE
    set SOURCES=src\main.c %GAME_SOURCES% %DEV_SOURCES%
)
rem "build.bat dev 12345": fejlesztoi build rogzitett seeddel
if /i "%~1"=="dev" if not "%~2"=="" set DEFS=%DEFS% -dDEV_SEED=%~2UL
if /i "%~1"=="test" (
    set NAME=test_%~2
    set DEFS=-dDEVMODE -dTEST_PROGRAM
    set SOURCES=src\dev\main_test_%~2.c %GAME_SOURCES% %DEV_SOURCES% %TEST_SOURCES%
)

pushd "%~dp0"

if /i "%~1"=="test" if not exist "src\dev\main_test_%~2.c" (
    echo HIBA: nincs ilyen tesztprogram: "%~2" ^(src\dev\main_test_%~2.c^)
    goto fail_no_message
)

if not exist build mkdir build

rem a szovegek tomoritese; csak akkor keszul el ujra, ha a src\texts.c vagy a program ujabb a build\texts.c-nel
"%PYTHON%" compress_texts.py src\texts.c build\texts.c
if errorlevel 1 goto fail

rem a fejlesztoi build meretre fordul (-Os), kulonben nem ferne el; a jatek es a tesztprogramok -O2-vel
set OPT=-O2
if /i "%~1"=="dev" set OPT=-Os
"%OSCAR64%" %OPT% %DEFS% "-o=build\%NAME%.prg" "-d64=build\%NAME%.d64" %SOURCES%
if errorlevel 1 goto fail

for /f "tokens=1,3" %%a in ('findstr /c:"HEAP, heap" build\%NAME%.map') do set /a FREE=0x%%b-0x%%a
echo Szabad hely a fo regioban: %FREE% bajt

rem a ROM-ok alatti szabad hely: a texts regio vege (a src\platform\platform.c "#pragma region(texts, ..." soranak 2. cime)
rem es a .map texts soranak vege kozott
set TEXTS_REGION_END=
set ROM_FREE=
for /f "tokens=5 delims=(, " %%a in ('findstr /c:"#pragma region(texts," src\platform\platform.c') do set /a TEXTS_REGION_END=%%a
if defined TEXTS_REGION_END for /f "tokens=3" %%a in ('findstr /c:": DATA, texts" build\%NAME%.map') do set /a ROM_FREE=TEXTS_REGION_END-0x%%a
if defined ROM_FREE (
    echo Szabad hely a ROM-ok alatt: %ROM_FREE% bajt
) else (
    echo FIGYELMEZTETES: a ROM-ok alatti szabad hely nem szamolhato ^(nincs texts regio a src\platform\platform.c-ben, vagy texts sor a build\%NAME%.map-ben^)
)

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

echo Kesz: build\%NAME%.prg, build\%NAME%.d64
popd
exit /b 0

:fail
echo HIBA: a forditas nem sikerult
:fail_no_message
popd
exit /b 1
