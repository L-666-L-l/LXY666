@echo off
setlocal
set "REPO=https://github.com/L-666-L-l/LXY666.git"
set "DEST=D:\lxy"

echo ==================================================
echo  Copy beep demo to %DEST% and push to GitHub
echo  Repo: %REPO%
echo ==================================================
echo.

if not exist "D:\" (
    echo [ERROR] Drive D: not found.
    pause
    exit /b 1
)

where git >nul 2>nul
if errorlevel 1 (
    echo [ERROR] Git not found.
    echo         Install Git for Windows: https://git-scm.com/download/win
    pause
    exit /b 1
)

pushd "%~dp0"
set "SRC=%CD%"
popd

echo [1/5] Create folder %DEST%
if not exist "%DEST%\" mkdir "%DEST%"
if errorlevel 1 (
    echo [ERROR] Cannot create %DEST%
    pause
    exit /b 1
)

echo [2/5] Copy source files
if /i "%SRC%"=="%DEST%" (
    echo        Already in %DEST%, skip copy.
) else (
    for %%F in (beep.c beep.h delay.c delay.h main.c README.md) do (
        if exist "%SRC%\%%F" (
            copy /y "%SRC%\%%F" "%DEST%\" >nul && echo        %%F  OK
        ) else (
            echo        %%F  MISSING
        )
    )
)

echo [3/5] Init local repository
cd /d "%DEST%"
if not exist ".git\" git init >nul
git checkout -B main >nul 2>nul

git config user.name >nul 2>nul || git config user.name "lxy"
git config user.email >nul 2>nul || git config user.email "lxy@users.noreply.github.com"

git remote remove origin >nul 2>nul
git remote add origin %REPO%

echo [4/5] Commit
git add -A
git commit -m "feat: STM32F103 beep on/off state machine with SysTick ms delay" 
if errorlevel 1 echo        Nothing to commit.

echo [5/5] Push to GitHub
git push -u origin main
if errorlevel 1 (
    echo.
    echo        Push failed. Try rebase on remote then push again...
    git pull --rebase origin main
    git push -u origin main
)

echo.
if errorlevel 1 (
    echo [FAILED] Check the messages above.
) else (
    echo [DONE] Files are in %DEST% and pushed to %REPO%
)
echo.
pause