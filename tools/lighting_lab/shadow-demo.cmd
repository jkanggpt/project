@echo off
chcp 65001 >nul
@rem 한글 안내를 위해 콘솔 코드 페이지를 UTF8로 설정함
cd /d "%~dp0"
castle_gpu_lab.exe --scene shadow-cut --pixel-scale 3 --azimuth 225 --elevation 40 %*
@rem castle_gpu_lab.exe --scene shadow-cut --pixel-scale 3 --azimuth 225 --elevation 40 %* 실행 명령을 이용함
if errorlevel 1 pause
