# Source ESP-IDF v6.1.1 environment for Metalio E-Ink4-Plus (esp32s31)
# Usage: . C:\metalio4plus\setup-idf.ps1   (dot-source trong PowerShell session trước khi build)
# Build: idf.py --no-ccache -C C:\metalio4plus -B C:\b build
$env:PYTHONUTF8 = 1
chcp 65001 *> $null
$env:IDF_PATH = "C:\Espressif\frameworks\esp-idf-v6.1.1"
$env:IDF_TOOLS_PATH = "C:\Users\Huang\.espressif"
& "C:\Espressif\frameworks\esp-idf-v6.1.1\export.ps1" *> $null
Write-Host "ESP-IDF env ready. idf.py version:" -ForegroundColor Green
idf.py --version
