@echo off
Rem run-tests.bat [unit|integration|functional|benchmark|all]
Rem
Rem   unit          unit tests only
Rem   integration   integration tests, every host
Rem   functional    functional tests, every host
Rem   benchmark     benchmarks, every host (needs a real GPU)
Rem   all           everything but the benchmarks (default)
Rem
Rem Hosts excluded with "xmake f --sfml=n --raylib=n --sdl=n" are skipped, and so is a
Rem level that has no test file yet.

for /f %%A in ('echo prompt $E ^| cmd') do set "ESC=%%A"

set "HOSTS=glfw sfml raylib sdl"
set "level=%~1"
if "%level%"=="" set "level=all"

set "valid=0"
for %%V in (unit integration functional benchmark all) do if /i "%level%"=="%%V" set "valid=1"
if "%valid%"=="0" (
    echo usage: %~nx0 [unit^|integration^|functional^|benchmark^|all] 1>&2
    EXIT /B 2
)

set "status=0"

Rem No -c here: it would reset the options, such as a host excluded with --sdl=n.
cmd /c "xmake f -m debug -y" || set "status=1"
cmd /c "xmake require -y" || set "status=1"
cmd /c "xmake" || set "status=1"

for %%H in (%HOSTS%) do call :build_host %%H
call :run_test "Build Glsl Shaders" "xmake build shaders" || EXIT /B 1

if /i "%level%"=="unit" call :run_level Unit unit-tests
if /i "%level%"=="all" call :run_level Unit unit-tests
if /i "%level%"=="integration" call :run_level Integration integration-tests
if /i "%level%"=="all" call :run_level Integration integration-tests
if /i "%level%"=="functional" call :run_level Functional functional-tests
if /i "%level%"=="all" call :run_level Functional functional-tests
if /i "%level%"=="benchmark" call :run_level Benchmark benchmarks

EXIT /B %status%

Rem build_host <host>: builds the host library, skipped when the host is excluded.
:build_host
cmd /c "xmake show -t shimera-%~1" >nul 2>&1 || EXIT /B 0
call :run_test "Build Shimera %~1" "xmake build shimera-%~1" || set "status=1"
EXIT /B 0

Rem run_level <title> <suffix>: builds then runs <host>-<suffix> (or <suffix> alone for unit)
Rem for every target that exists.
:run_level
echo "=====%~1 Tests====="
if "%~2"=="unit-tests" (
    call :run_target unit-tests
) else (
    for %%H in (%HOSTS%) do call :run_target %%H-%~2
)
EXIT /B 0

Rem run_target <target>: skipped when its host is excluded or its level has no test yet.
:run_target
cmd /c "xmake show -t %~1" >nul 2>&1 || EXIT /B 0
call :run_test "Build %~1" "xmake build %~1" || (
    set "status=1"
    EXIT /B 0
)
cmd /c "xmake run %~1" || set "status=1"
EXIT /B 0

:run_test
set name=%~1
set cmd=%~2
set filter=%~3

set "errorfile=%TEMP%\shimera_test_%RANDOM%.txt"
if "%filter%"=="" (
    cmd /c %cmd% > "%errorfile%" 2>&1
) else (
    cmd /c %cmd% > %errorfile% 2>&1
    findstr "%filter%" "%errorfile%"
)
set exit_code=%ERRORLEVEL%
if %exit_code% NEQ 0 (
    echo %name% ^> %ESC%[31mFAILED%ESC%[0m
    type "%errorfile%"
    del "%errorfile%"
    EXIT /B 1
) else (
    echo %name% ^> %ESC%[32mOK%ESC%[0m
    del "%errorfile%"
    EXIT /B 0
)
