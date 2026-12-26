@echo off
setlocal enabledelayedexpansion
cd /d "%~dp0"

set "CONFIG_FILE=submodules.txt"

echo ==================================================
echo  CONFIGURING SUBMODULES FROM %CONFIG_FILE%
echo ==================================================

if not exist "%CONFIG_FILE%" (
    echo [ERROR] File "%CONFIG_FILE%" not found.
    pause
    exit /b 1
)

for /f "usebackq eol=# tokens=1,2,3,4 delims=	 " %%A in ("%CONFIG_FILE%") do (
    if not "%%A"=="" (
        call :ConfigureSubmodule "%%A" "%%B" "%%C" "%%D"
    )
)

echo.
echo [FINAL] Committing changes...
git add .gitmodules "%CONFIG_FILE%"
git commit -m "chore: configure submodules at specific tags or branches"
if errorlevel 1 (
    echo [INFO] No new changes to commit.
)

echo.
echo Process completed. Run: git submodule update --init --recursive
pause
exit /b 0

:: ==================================================
:: INTERNAL FUNCTION TO PROCESS EACH SUBMODULE
:: ==================================================
:ConfigureSubmodule
set "SUBREPO_URL=%~1"
set "FOLDER=%~2"
set "TAG=%~3"
set "BRANCH=%~4"
set "FOLDER_WIN=%FOLDER:/=\%"

if "%TAG%"=="-" set "TAG="
if "%BRANCH%"=="-" set "BRANCH="

set "HASH="
set "REF_LABEL="

echo.
echo --------------------------------------------------
echo Processing: %FOLDER% (Tag: %TAG:-none-% | Branch: %BRANCH:-none-%)
echo --------------------------------------------------

:: 1. Resolve commit hash from tag first, then fallback to branch
if not "%TAG%"=="" (
    for /f "tokens=1" %%i in ('git ls-remote --tags "%SUBREPO_URL%" "refs/tags/%TAG%^{}"') do set "HASH=%%i"
    if "!HASH!"=="" (
        for /f "tokens=1" %%i in ('git ls-remote --tags "%SUBREPO_URL%" "refs/tags/%TAG%"') do set "HASH=%%i"
    )
    if not "!HASH!"=="" set "REF_LABEL=tag %TAG%"
)

if "%HASH%"=="" if not "%BRANCH%"=="" (
    for /f "tokens=1" %%i in ('git ls-remote --heads "%SUBREPO_URL%" "refs/heads/%BRANCH%"') do set "HASH=%%i"
    if not "!HASH!"=="" set "REF_LABEL=branch %BRANCH%"
)

if "%HASH%"=="" (
    echo [ERROR] Neither tag "%TAG%" nor branch "%BRANCH%" was found in %SUBREPO_URL%. Skipping this submodule.
    exit /b 1
)
echo [OK] Commit found (%REF_LABEL%): %HASH%

:: 2. Clean up previous configuration completely
git submodule deinit -f "%FOLDER%" 2>nul
git rm -f --cached "%FOLDER%" 2>nul
git config --remove-section "submodule.%FOLDER%" 2>nul
git config -f .gitmodules --remove-section "submodule.%FOLDER%" 2>nul
if exist ".git\modules\%FOLDER_WIN%" rmdir /s /q ".git\modules\%FOLDER_WIN%"
if exist "%FOLDER_WIN%" rmdir /s /q "%FOLDER_WIN%"

:: 3. Register in .gitmodules, create empty mount folder, and write 160000 gitlink
mkdir "%FOLDER_WIN%" 2>nul
git config -f .gitmodules "submodule.%FOLDER%.path" "%FOLDER%"
git config -f .gitmodules "submodule.%FOLDER%.url" "%SUBREPO_URL%"
if not "%BRANCH%"=="" (
    git config -f .gitmodules "submodule.%FOLDER%.branch" "%BRANCH%"
)
git update-index --add --cacheinfo 160000 %HASH% "%FOLDER%"

echo [OK] %FOLDER% linked to %REF_LABEL%.
exit /b 0