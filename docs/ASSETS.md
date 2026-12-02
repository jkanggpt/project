# 아트·오디오·폰트

런타임 정본은 game/assets/assets_manifest.json입니다. 논리ID·실제 경로·종류·치수·격자·프레임·SHA256/CRC·권리·생산자·해제 책임을 한 번 정의합니다. CMake가 이 원장으로 C 인덱스를 만들며 로더·검사기·복사·설치가 같은 목록을 사용합니다. 문자열 조합으로 불러오는 건물4방향, 영주관6단계, 자원15종도 모두 원장에 등록합니다.

현재 런타임 원장은 GPU 재료를 포함한1886개 리소스와532개 제작 입력을 연결합니다. 새 일반 동물4종·얼룩말 반격과 별도로 그린 바이옴 아종10종을 적용합니다. 아종은 원종의 체형·표정·자세를 참고해 새로 그렸으며 색과 작은 무늬로 구분합니다. 색 필터나 팔레트 스왑은 사용하지 않습니다. 동물 전용 피격·사망 그림은 만들지 않습니다. 걷기·수영·새끼는4프레임이며 기존 공격 모양과 방향별 효과를 유지합니다. 새 물가 원화2장은 온·냉수역 각각9개 육상 바이옴을 포함하며 곡선·대각선·혼합 바이옴 연결 시트로 발행합니다.

art/art_manifest.json은 실제 제작 입력532개와 발행 리소스를 연결합니다. art/recipes/pipeline.json이 단계 순서, art/recipes/provenance.json이 기존 요청의 전문을 보존합니다. 프롬프트 근거 안의 과거 표기/참조 문자열은 근거 자료 예외이며 실행·빌드·로딩에 사용하지 않습니다. 파일 경로로 명령을 실행하지 않습니다.

단일 진입점 castle_art_pipeline은 base → buildings → nature → scenery → residents → uniform_alpha → effects/manor → services → production → wildlife → carried_lights → production_update → sprite_materials 순서입니다. 각 단계는 일반 C 모듈이고 공통 image_ops/trace만 공유합니다. 입력을 덮어쓰지 않고 별도 work에 중간 시트를 만든 뒤 원장에 있는 출력만 발행합니다. 모든 실제 읽기/쓰기는 ARTINPUT/ARTOUTPUT으로 추적할 수 있습니다.

재생성 명령과 별도 출력 검사 방법은 BUILD_AND_TEST.md를 참고하세요. 그림 로딩은 크기와 필수ID를 검사하고 누락을 명확히 기록합니다. 기존 동물0~34행은 얼룩말 반격 행을 제외해 픽셀을 보존합니다. 새 원화는96×96픽셀 셀로 패킹하며, 기존 동물 행 ID를 이동하지 않습니다. 주민 원본의 반투명 배경은 이진 알파로 굳히기 전에 제거합니다. 사냥복의 확인된6셀 외부 흰 얼룩도 제거하며 의상·무기의 흰 픽셀은 보호합니다. 새 회전 장치와 아종에도 GPU 알베도·법선·표면을 함께 재생성합니다. 권리 고지는 CREDITS.md와 game/assets/licenses(설치본 assets/licenses)를 따릅니다.

주민 검토판은 `castle_uniform_alpha --review game/assets/units build/reports/uniform-review`로 생성할 수 있습니다. 기본 주민과 다섯 복장의 모든 방향·동작을 밝은 대비 바탕에 표시합니다. 실행 자산은 변경하지 않습니다.

작업 원화4장·22종·88프레임은 art/sources/work_effects에서 effects/work.png로 발행합니다. 동작마다 같은 경계와 배율을 사용하며, 투명 배경의 잔여 색을 제거합니다. 환경 효과와 분리된 실제 근무 표시입니다.

1.3.1 신규 아트: 전신 드래곤72시트·576프레임, 방역복1152셀, 육지 접합1624셀, GPU 바이옴36셀, 신규3건물4방향 및 아이콘. 내장 image_gen 원본은 art/sources/settlement, 프롬프트·참조는 art/recipes/provenance.json입니다. [추가 규칙](SETTLEMENT_UPDATE.md)을 따릅니다.

현재 생산·결전 아트는 art/sources/production_update의 원화10장과 tools/art/production_update.c에서 발행합니다. 신규4시설·교체 수렵기지/마도 포대4방향, 가축 초상화14셀, 휘장3셀, 경보 아이콘, 교량 부품을 포함합니다. 정확한 프롬프트·참조·내장 image_gen 모드는 art/recipes/production_update_prompts.json에 보존합니다. 기존 드래곤72시트와 곡선 물가는 유지하며 육지 접합 강도만 변경합니다.

천문대 예보 아이콘은 `art/sources/production_update/event_forecast.png`의 4×2 원화에서 64px 셀 8개로 발행합니다. 가뭄·역병·폭풍·혹한·풍년·광산 붕괴·교역 호황과 망원경을 포함하며, 실제 사건 목록은 첫 7개를 이용합니다. 내장 image_gen의 원문 프롬프트와 배치는 `art/recipes/forecast_icons.json`, 실행 시트는 `game/assets/ui/event_forecast.png`에 보존합니다.
