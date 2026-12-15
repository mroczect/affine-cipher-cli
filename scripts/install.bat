@echo off
setlocal enabledelayedexpansion

set REPO=mroczect/affine-cipher-cli
set BIN_NAME=cipher_tool
set TARGET=x86_64-windows-gnu
set EXT=zip

echo.
echo === affine-cipher-cli Installer ===
echo.

:: Check if PowerShell is available
where powershell >nul 2>&1
if %errorlevel% neq 0 (
    echo ERROR: PowerShell not found
    exit /b 1
)

:: Fetch latest version
echo Fetching latest release...
for /f "tokens=2 delims=:," %%a in ('powershell -Command "(Invoke-RestMethod -Uri 'https://api.github.com/repos/%REPO%/releases/latest').tag_name"') do (
    set VERSION=%%~a
)

if "%VERSION%"=="" (
    echo ERROR: Failed to fetch latest version
    exit /b 1
)

echo Latest version: %VERSION%

:: Construct download URL
set ARCHIVE_NAME=%BIN_NAME%-%TARGET%-%VERSION%.%EXT%
set URL=https://github.com/%REPO%/releases/download/%VERSION%/%ARCHIVE_NAME%

echo Downloading %ARCHIVE_NAME%...

:: Create temp directory
set TMPDIR=%TEMP%\cipher_tool_install
if exist "%TMPDIR%" rmdir /s /q "%TMPDIR%"
mkdir "%TMPDIR%"

:: Download using PowerShell
powershell -Command "Invoke-WebRequest -Uri '%URL%' -OutFile '%TMPDIR%\%ARCHIVE_NAME%' -UseBasicParsing"
if %errorlevel% neq 0 (
    echo ERROR: Download failed
    rmdir /s /q "%TMPDIR%"
    exit /b 1
)

:: Extract
echo Extracting...
powershell -Command "Expand-Archive -Path '%TMPDIR%\%ARCHIVE_NAME%' -DestinationPath '%TMPDIR%' -Force"
if %errorlevel% neq 0 (
    echo ERROR: Extraction failed
    rmdir /s /q "%TMPDIR%"
    exit /b 1
)

:: Find binary
set BINARY=
for /r "%TMPDIR%" %%f in (%BIN_NAME%.exe) do (
    set BINARY=%%f
    goto :found
)
:found

if "%BINARY%"=="" (
    echo ERROR: Binary not found in archive
    rmdir /s /q "%TMPDIR%"
    exit /b 1
)

:: Determine install location
if defined PREFIX (
    set BINDIR=%PREFIX%\bin
) else if exist "%LOCALAPPDATA%\Programs" (
    set BINDIR=%LOCALAPPDATA%\Programs\cipher_tool
) else (
    set BINDIR=%USERPROFILE%\.local\bin
)

if not exist "%BINDIR%" mkdir "%BINDIR%"

:: Install
set DEST=%BINDIR%\%BIN_NAME%.exe
echo Installing to %DEST%

copy /y "%BINARY%" "%DEST%" >nul
if %errorlevel% neq 0 (
    echo ERROR: Failed to copy binary
    rmdir /s /q "%TMPDIR%"
    exit /b 1
)

:: Add to PATH (user scope)
echo Adding to PATH...
powershell -Command "[Environment]::SetEnvironmentVariable('Path', [Environment]::GetEnvironmentVariable('Path', 'User') + ';%BINDIR%', 'User')"

:: Cleanup
rmdir /s /q "%TMPDIR%"

:: Verify
echo.
echo === Installation complete! ===
echo.
echo Binary installed to: %DEST%
echo.
echo Please restart your terminal or run:
echo   set "PATH=%PATH%;%BINDIR%"
echo.
echo Then test with:
echo   cipher_tool --help
echo.

endlocal
exit /b 0
