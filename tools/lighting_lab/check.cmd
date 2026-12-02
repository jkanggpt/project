@echo off
chcp 65001 >nul
@rem 한글 안내를 위해 콘솔 코드 페이지를 UTF8로 설정함
cd /d "%~dp0"
castle_gpu_lab.exe --check-natural
@rem castle_gpu_lab.exe --check-natural 실행 명령을 이용함
if errorlevel 1 goto finish
castle_gpu_lab.exe --check-shadow-cut
@rem castle_gpu_lab.exe --check-shadow-cut 실행 명령을 이용함
:finish
pause
@rem 안내를 읽을 수 있도록 키 입력을 기다림
