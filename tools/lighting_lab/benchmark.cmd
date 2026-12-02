@echo off
chcp 65001 >nul
@rem 한글 안내를 위해 콘솔 코드 페이지를 UTF8로 설정함
cd /d "%~dp0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0benchmark_gpu.ps1"
@rem PowerShell의 빌드·측정 스크립트를 실행함
pause
