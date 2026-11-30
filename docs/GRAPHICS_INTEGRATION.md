# 클래식 원화와 선택형 GPU 풍경

기본은 원본 PNG를 화면 해상도에 직접 그리는 **클래식**입니다. 클래식에서는 안개·구름·조명·그림자·물결·날씨·풀·잎·연기 등 환경 효과와 해당 설정을 사용할 수 없습니다. **추가 그래픽 사용** 또는 낮음·보통·높음을 선택하면 이전 GPU 풍경으로 전환하고 효과를 설정할 수 있습니다. 새 게임·튜토리얼·이어하기·불러오기와 제목 배경에 같은 선택을 적용하며 게임 규칙과 저장 형식은 유지합니다.

## 실행

Windows 배포본을 모두 푼 뒤 `start-game.cmd` 또는 `castle_game.exe`를 실행합니다. 조명 검수 장면은 `lighting-review.cmd`, 실제 게임 성능 기록은 `benchmark-game.cmd`입니다. 실행 파일 옆의 `assets`와 `data` 폴더를 함께 둡니다. OpenGL 4.3 이상을 지원하는 드라이버가 필요하며 Windows 11·RTX 4060을 주 대상으로 합니다. 관리자 권한이나 추가 런타임 설치는 필요하지 않습니다.

메인 화면의 새 게임이나 튜토리얼로 시작합니다. 휠은 1~6의 정수 배율, 가운데 버튼은 지도 이동입니다. 낮·밤은 실제 게임 시각을 따릅니다. 실험실의 숫자·방향키·효과 전환 단축키는 게임에 추가하지 않으며 기존 배속·이동 조작을 유지합니다.

![실제 게임의 조명과 풍경](art/game_graphics.png)

클래식에서는 강제 저해상도·팔레트·절차적 지형 대체를 사용하지 않습니다. 이전 설정에 효과가 켜져 있어도 클래식에서는 해제합니다. 미탐험 지역은 검은 시야 마스크로 가립니다. 물가는 온·냉수역과9개 육상 바이옴에 맞춰 새로 그린 원화를 곡선 연결 타일로 사용하며 판정은 물로 유지합니다. 새로 그린 작업22종·88프레임은 환경 효과와 독립된 근무 표시로 클래식에서도 나타납니다.

## 적용 범위

- 원화와 알파를 유지한 2D 법선 조명, 태양과 건물의 따뜻한 지역 광원.
- 상자·박공 지붕·굴뚝의 큰 그림자와 실제 원화 밑선에서 자른 둥근 그림자. 바위·나무·인물의 부유 타원을 제거합니다.
- 이어지는 초지·해안·돌길, 다섯 종류의 풀 군집, 흔들리는 잎과 풀, 흐르는 물결·거품, 네 배로 커진 굴뚝 연기.
- 실제 월드 씨앗·도로 등급·계절·탐험 상태·건물 가동 상태를 사용합니다. 미탐험 지형·물체가 보이는 화면을 바꾸지 않게 합니다.
- 건설 입력·물체 선택·툴팁·체력 표시·튜토리얼 지도 강조가 현재 렌더러와 같은 카메라를 사용합니다. 클래식은 원래 배율, 픽셀 풍경은 정수 논리 격자입니다.
- 새 게임·불러오기·제목 배경 생성 시 움직임을 명시적으로 초기화합니다. 같은 시드·메모리 주소를 다시 사용해도 이전 세계의 연기를 넘기지 않습니다.

비교 장면과 게임은 `castle_gpu` 정적 라이브러리 하나를 연결합니다. GLSL은 빌드할 때 실행 파일에 포함하므로 배포본에 셰이더 소스 경로가 필요하지 않습니다. 원화 알파에서 만든 접촉 자료도 GPU에서 캐시하고 일반 프레임에 CPU로 읽지 않습니다.

## 검사 방법

`check-graphics.cmd`는 별도의 검사 저장 폴더에서 새 게임·튜토리얼·이어하기·불러오기→제목을 세 번 반복하고 `graphics-check.log`에 기록합니다. 클래식·높음·보통·낮음의 전환과 GPU 자원 회수를 검사합니다. 실제 플레이 저장을 덮어쓰지 않습니다.

```sh
castle_game --gpu-transitions 3 --no-audio --width 800 --height 600
castle_game --graphics classic
castle_game --graphics high
castle_game --screenshot work.png --screen work --graphics classic
castle_game --screenshot title.png --screen title --width 1024 --height 768 --no-audio
castle_game --screenshot tutorial.png --screen tutorial --no-audio
castle_game --screenshot game.png --screen game --no-audio
castle_game --smoke-test --days 20 --seed 42
```

소스의 MSVC 전체 검사:

```powershell
cmake --preset windows-msvc -DCASTLE_WERROR=ON -DCASTLE_GPU_TESTS=ON
cmake --build --preset windows-msvc
ctest --preset windows-msvc --output-on-failure
```

## 통합 검사 기록

Linux Release의 `CASTLE_WERROR=ON` 전체 286검사를 통과했습니다. 아트 재생성·재현성, GPU 검사 6개, 실제 원화 밑선·반전·조명 30조합과 같은 세계를 다시 열 때 연기 그림이 원래 상태로 돌아오는 회귀 검사를 포함합니다. 같은 씨앗·시각을 다시 연 연기 화면의 차이는 0화소입니다.

설치 자료만 둔 한글·공백 경로의 실행본을 `/tmp`에서 실행했습니다. 800×600·1024×768·1440×900·1920×1080에서 제목·튜토리얼 건설 단계·게임, 합계 12화면을 촬영했습니다. 설치된 런타임 원화 420개는 원본과 바이트가 일치합니다.

![같은 카메라에 맞춘 튜토리얼 지도 강조](art/game_graphics_tutorial.png)

ASan·UBSan의 메뉴 반복은 3회·72프레임을 완료했고 소유 GPU 자원은 반복 중 같은 크기, 종료 뒤 0개였습니다. Mesa GLX 드라이버의 481개·108,124바이트 수명 잔류분은 `libGLX_mesa.so.0` 스택에만 적용한 필터로 분리했습니다. 전체 프로세스의 잔류 메모리가 0바이트라는 뜻은 아닙니다. 로컬 원문은 `build/reports/lighting-prototype/integration-*`에 둡니다.

## 검수 경계

모든 원화 방향·동작의 수작업 법선과 숨은 접촉 깊이를 완성한 상태는 아닙니다. 게임은 구운 재료가 있는 시트에서 여섯 보정 표본 대신 지침별 자동 재료를 모든 프레임에 씁니다. 지역 광원은 화면에 닿는 모든 광원을 칸별 목록으로 처리합니다. 재료 표면·받침 흙·등불·구름·물 반짝임과 조명 검수 모드는 [그래픽 마무리](GRAPHICS_FINISH.md)에 기록합니다.

로컬 Windows 호환성 빌드는 MinGW의 `CASTLE_WERROR=ON` 전체 타깃으로 확인했습니다. MSVC 빌드·테스트는 별도 CI 기록을 따르며 교차 빌드로 대신하지 않습니다. Linux 소프트웨어 OpenGL의 기능 검사를 실제 RTX 성능으로 기록하지 않습니다. 실제 RTX 4060 측정·30분 하드웨어 실행은 후속 확인 항목입니다. 원화·폰트·라이브러리 권리는 함께 배포하는 `CREDITS.md`, `assets/licenses`, `licenses`에 있습니다.
