@echo off
rem Forditas, majd a jatek inditasa VICE-ban a lemezkeprol (autostart).
rem "run.bat dev monsters", "run.bat dev items": ugyanez a fejlesztoi build valamelyik fajtajaval (build.bat)
rem "run.bat dev monsters 12345": a fejlesztoi builddel, rogzitett seeddel
rem "full" barhol az argumentumok kozott: teljes kepernyon (pl. "run.bat full", "run.bat dev monsters full 12345")
rem (a tesztprogramokat a test.bat forditja es futtatja)
rem (ebben a fajlban csak ASCII karakter legyen, mert a cmd az ekezeteket felreolvassa)

rem --- az emulator helye: masik gepen eleg itt atirni ---
set VICE=C:\GTK3VICE-3.10-win64\bin\x64sc.exe

rem a shift a %%0-t is lepteti, ezert a mappa elore elmentve
set ROOT=%~dp0

rem az argumentumok: a "full" csak a VICE-nek szol, a tobbi sorrendben megy a build.bat-nak
set NAME=rogue
set FULLSCREEN=+VICIIfull
set BUILD_ARGS=
:next_argument
if "%~1"=="" goto arguments_done
if /i "%~1"=="full" (
    set FULLSCREEN=-VICIIfull
) else (
    if /i "%~1"=="monsters" set NAME=rogue_dev_monsters
    if /i "%~1"=="items" set NAME=rogue_dev_items
    set BUILD_ARGS=%BUILD_ARGS% %1
)
shift
goto next_argument
:arguments_done

call "%ROOT%build.bat"%BUILD_ARGS%
if errorlevel 1 exit /b 1

rem a "start" miatt a konzol nem var a VICE bezarasara
start "" "%VICE%" %FULLSCREEN% -autostart "%ROOT%build\%NAME%.d64"
