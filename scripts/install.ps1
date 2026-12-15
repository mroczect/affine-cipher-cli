#!/usr/bin/env pwsh
# Installation script for affine-cipher-cli
# Usage: iwr -useb https://raw.githubusercontent.com/mroczect/affine-cipher-cli/master/scripts/install.ps1 | iex

$ErrorActionPreference = 'Stop'

$REPO = "mroczect/affine-cipher-cli"
$BIN_NAME = "cipher_tool"

function Write-Info {
    param([string]$Message)
    Write-Host "==> " -ForegroundColor Green -NoNewline
    Write-Host $Message
}

function Write-Warn {
    param([string]$Message)
    Write-Host "==> " -ForegroundColor Yellow -NoNewline
    Write-Host $Message
}

function Write-Err {
    param([string]$Message)
    Write-Host "ERROR: " -ForegroundColor Red -NoNewline
    Write-Host $Message
    exit 1
}

# Detect OS
if ($IsWindows -or $env:OS -match "Windows") {
    $OS = "windows"
    $TARGET = "x86_64-windows-gnu"
    $EXT = "zip"
    $BIN_EXT = ".exe"
} elseif ($IsMacOS) {
    $OS = "macos"
    $ARCH = if ([System.Runtime.InteropServices.RuntimeInformation]::OSArchitecture -eq "Arm64") { "aarch64" } else { "x86_64" }
    $TARGET = "$ARCH-macos"
    $EXT = "tar.gz"
    $BIN_EXT = ""
} elseif ($IsLinux) {
    $OS = "linux"
    $ARCH = if ([System.Runtime.InteropServices.RuntimeInformation]::OSArchitecture -eq "Arm64") { "aarch64" } else { "x86_64" }
    $TARGET = "$ARCH-linux"
    $EXT = "tar.gz"
    $BIN_EXT = ""
} else {
    Write-Err "Unsupported OS"
}

Write-Info "Detected: $OS"

# Fetch latest version
Write-Info "Fetching latest release..."
try {
    $Release = Invoke-RestMethod -Uri "https://api.github.com/repos/$REPO/releases/latest"
    $VERSION = $Release.tag_name
} catch {
    Write-Err "Failed to fetch latest version: $_"
}

Write-Info "Latest version: $VERSION"

# Construct download URL
$ARCHIVE_NAME = "$BIN_NAME-$TARGET-$VERSION.$EXT"
$URL = "https://github.com/$REPO/releases/download/$VERSION/$ARCHIVE_NAME"

Write-Info "Downloading $ARCHIVE_NAME..."

# Create temp directory
$TMPDIR = Join-Path $env:TEMP "cipher_tool_install"
if (Test-Path $TMPDIR) {
    Remove-Item -Recurse -Force $TMPDIR
}
New-Item -ItemType Directory -Path $TMPDIR | Out-Null

try {
    # Download
    $ARCHIVE = Join-Path $TMPDIR $ARCHIVE_NAME
    Invoke-WebRequest -Uri $URL -OutFile $ARCHIVE -UseBasicParsing

    # Extract
    Write-Info "Extracting..."
    if ($EXT -eq "zip") {
        Expand-Archive -Path $ARCHIVE -DestinationPath $TMPDIR -Force
    } else {
        # For tar.gz on non-Windows
        Push-Location $TMPDIR
        tar -xzf $ARCHIVE
        Pop-Location
    }

    # Find binary
    $BINARY = Get-ChildItem -Path $TMPDIR -Recurse -Filter "$BIN_NAME$BIN_EXT" | Select-Object -First 1
    if (-not $BINARY) {
        Write-Err "Binary not found in archive"
    }

    # Determine install location
    if ($env:PREFIX) {
        $BINDIR = Join-Path $env:PREFIX "bin"
    } elseif ($OS -eq "windows") {
        $BINDIR = Join-Path $env:LOCALAPPDATA "Programs\cipher_tool"
    } else {
        $BINDIR = Join-Path $env:HOME ".local/bin"
    }

    if (-not (Test-Path $BINDIR)) {
        New-Item -ItemType Directory -Path $BINDIR -Force | Out-Null
    }

    # Install
    $DEST = Join-Path $BINDIR "$BIN_NAME$BIN_EXT"
    Write-Info "Installing to $DEST"

    Copy-Item -Path $BINARY.FullName -Destination $DEST -Force

    # Make executable on Unix
    if ($OS -ne "windows") {
        chmod +x $DEST
    }

    # Add to PATH
    if ($OS -eq "windows") {
        $CurrentPath = [Environment]::GetEnvironmentVariable('Path', 'User')
        if ($CurrentPath -notlike "*$BINDIR*") {
            [Environment]::SetEnvironmentVariable('Path', "$CurrentPath;$BINDIR", 'User')
            Write-Info "Added to user PATH"
        }
    } else {
        $ProfilePath = if (Test-Path "$env:HOME/.bashrc") { "$env:HOME/.bashrc" } else { "$env:HOME/.zshrc" }
        $PathLine = "export PATH=`"$BINDIR`":`$PATH"
        if (-not (Select-String -Path $ProfilePath -Pattern $PathLine -Quiet)) {
            Add-Content -Path $ProfilePath -Value "`n$PathLine"
            Write-Info "Added to $ProfilePath"
        }
    }

    Write-Host ""
    Write-Host "=== Installation complete! ===" -ForegroundColor Green
    Write-Host ""
    Write-Host "Binary installed to: $DEST"
    Write-Host ""

    if ($OS -eq "windows") {
        Write-Host "Please restart your terminal, then test with:"
    } else {
        Write-Host "Run 'source $ProfilePath' or restart your terminal, then test with:"
    }
    Write-Host "  cipher_tool --help"
    Write-Host ""

} finally {
    # Cleanup
    if (Test-Path $TMPDIR) {
        Remove-Item -Recurse -Force $TMPDIR
    }
}
