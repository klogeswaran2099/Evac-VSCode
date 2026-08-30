# Build script for EVAC-SIM
$ErrorActionPreference = "Continue"

Write-Host "Starting EVAC-SIM build..."

# Set location
Set-Location "c:\Users\Logeswaran\Documents\New folder (2)\evacsim"

# Initialize VS environment
Write-Host "Initializing VS environment..."
& "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat" amd64 2>&1 | Out-Null

# Build
Write-Host "Building..."
$buildOutput = cmake --build build --config Release 2>&1

# Log output
$buildOutput | Out-File -FilePath "build_output.txt" -Encoding utf8

# Check for errors
if ($buildOutput -match "error|Error|FAILED") {
    Write-Host "`n=== BUILD FAILED ===" -ForegroundColor Red
    $buildOutput | Select-String -Pattern "error|Error" | Select-Object -First 30
    exit 1
} else {
    Write-Host "`n=== BUILD SUCCESS ===" -ForegroundColor Green
    
    # List generated libraries
    $libs = Get-ChildItem -Path "build" -Recurse -Filter "*.lib" -ErrorAction SilentlyContinue
    if ($libs) {
        Write-Host "`nGenerated libraries:"
        $libs | Select-Object FullName
    }
    
    exit 0
}
