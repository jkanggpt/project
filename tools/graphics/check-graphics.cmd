@echo off
chcp 65001 >nul
@rem 한글 안내를 위해 콘솔 코드 페이지를 UTF8로 설정함
cd /d "%~dp0"
castle_game.exe --gpu-transitions 3 --no-audio --width 800 --height 600 > graphics-check.log 2>&1
@rem castle_game.exe --gpu-transitions 3 --no-audio --width 800 --height 600 > graphics-check.log 2>&1 실행 명령을 이용함
if errorlevel 1 (
  echo 그래픽 전환 검사에 실패했습니다. graphics-check.log를 확인하세요.
@rem 실행·오류 안내 문구를 표시함
) else (
  echo 새 게임·튜토리얼·이어하기·불러오기와 제목 화면 반복 검사를 통과했습니다.
@rem 실행·오류 안내 문구를 표시함
)
pause
@rem 안내를 읽을 수 있도록 키 입력을 기다림
