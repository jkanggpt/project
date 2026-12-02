@echo off
chcp 65001 >nul
@rem 한글 안내를 위해 콘솔 코드 페이지를 UTF8로 설정함
cd /d "%~dp0"
castle_gpu_lab.exe --scene natural-slice --pixel-scale 3 %*
@rem castle_gpu_lab.exe --scene natural-slice --pixel-scale 3 %* 실행 명령을 이용함
if errorlevel 1 (
  echo 실행하지 못했습니다. OpenGL 4.3 이상을 지원하는 그래픽 드라이버를 확인하세요.
@rem 실행·오류 안내 문구를 표시함
  pause
)
@rem ) 실행 명령을 이용함
