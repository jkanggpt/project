/* CSV 정본에서 생성한100업적. 기존65개의 ID·판정·목표를 보존합니다. */
#include "achievements.h"
static const AchievementDefinition DEFINITIONS[CORE_ACHIEVEMENT_COUNT] = {
    {0, ACH_BUILDING, CORE_BLD_GARDEN, 1, 0, 0, u8"첫 텃밭", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {0, ACH_BUILDING, CORE_BLD_GARDEN, 1, 0, 0, u8"첫 텃밭" 초기 데이터를 배치함 */
     u8"농업 탭에서 텃밭을 지어 식량 생산 기반을 마련하세요.", 0},
    {0, ACH_RESIDENCE, 0, 1, 0, 0, u8"첫 보금자리",
     u8"주택 등 거주 시설을 완공하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"주택 등 거주 시설을 완공하세요.", 0} 초기 데이터를 배치함 */
    {0, ACH_MANUAL_WORKER, 0, 1, 0, 0, u8"첫 일꾼",
     u8"건물 선택에서 주민을 직접 일터에 배치하세요.", 0},
    {0, ACH_ROADS, 0, 10, 0, 0, u8"도로 잇기", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {0, ACH_ROADS, 0, 10, 0, 0, u8"도로 잇기" 초기 데이터를 배치함 */
     u8"영주관과 연결되는 길 10칸을 확보하세요.", 0},
    {0, ACH_RANK, 0, 1, 0, 0, u8"촌락의 시작",
     u8"영지 탭의 승급 조건을 채워 촌락으로 올라가세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"영지 탭의 승급 조건을 채워 촌락으로 올라가세요.", 0} 초기 데이터를 배치함 */
    {1, ACH_ROADS, 0, 20, 15, 0, u8"새 길의 연결",
     u8"영주관과 연결된 도로를 더 확장하세요.", 0},
    {1, ACH_RESOURCE, CORE_RES_FOOD, 70, 15, 0, u8"안정된 식량", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {1, ACH_RESOURCE, CORE_RES_FOOD, 70, 15, 0, u8"안정된 식량" 초기 데이터를 배치함 */
     u8"경작지·채집장·사냥 등으로 식량을 비축하세요.", 0},
    {1, ACH_BUILDING, CORE_BLD_HEALER, 1, 18, 0, u8"첫 치료소",
     u8"역병에 대비해 치료소를 짓고 근무자를 배치하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"역병에 대비해 치료소를 짓고 근무자를 배치하세요.", 0} 초기 데이터를 배치함 */
    {1, ACH_BUILDING, CORE_BLD_HUNTER_CAMP, 1, 20, 0, u8"사냥꾼의 출발",
     u8"야영지를 설치하고 실제 수렵 인력을 배치하세요.", 0},
    {1, ACH_BUILDING, CORE_BLD_LOGGING_SITE, 1, 16, 0, u8"지속 가능한 벌목", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {1, ACH_BUILDING, CORE_BLD_LOGGING_SITE, 1, 16, 0, u8"지속 가능한 벌목" 초기 데이터를 배치함 */
     u8"벌목지를 운영하고 원목을 확보하세요.", 0},
    {1, ACH_BUILDING, CORE_BLD_WAREHOUSE, 1, 16, 0, u8"작은 창고",
     u8"저장고를 설치해 자원 상한을 늘려 보세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"저장고를 설치해 자원 상한을 늘려 보세요.", 0} 초기 데이터를 배치함 */
    {1, ACH_BUILDING, CORE_BLD_CROPLAND, 1, 17, 0, u8"기초 경작",
     u8"경작지의 실제 근무와 수확 시기를 확인하세요.", 0},
    {1, ACH_POPULATION, 0, 12, 20, 0, u8"열두 명의 백성", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {1, ACH_POPULATION, 0, 12, 20, 0, u8"열두 명의 백성" 초기 데이터를 배치함 */
     u8"주택·식수·행복 조건을 맞춰 이주를 유도하세요.", 0},
    {1, ACH_RESOURCE, CORE_RES_STONE, 40, 16, 0, u8"돌을 쌓다",
     u8"채석장과 광맥을 이용해 건설용 돌을 확보하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"채석장과 광맥을 이용해 건설용 돌을 확보하세요.", 0} 초기 데이터를 배치함 */
    {1, ACH_RANK, 0, 2, 30, 0, u8"마을을 향하여",
     u8"영지 탭에서 다음 승급 조건을 확인하세요.", 0},
    {2, ACH_BUILDING, CORE_BLD_RANCH, 1, 23, 0, u8"가축을 기르다", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {2, ACH_BUILDING, CORE_BLD_RANCH, 1, 23, 0, u8"가축을 기르다" 초기 데이터를 배치함 */
     u8"축사를 가동하고 적합한 가축을 구매하세요.", 0},
    {2, ACH_BUILDING, CORE_BLD_CLINIC, 1, 26, 0, u8"의원의 문을 열다",
     u8"의원에는 적합한 의료 인력이 필요합니다.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"의원에는 적합한 의료 인력이 필요합니다.", 0} 초기 데이터를 배치함 */
    {2, ACH_BUILDING, CORE_BLD_HUNTING_LODGE, 1, 28, 0, u8"수렵의 전문화",
     u8"수렵기지는 대형 동물까지 능동 사냥할 수 있습니다.", 0},
    {2, ACH_BUILDING, CORE_BLD_SMELTER, 1, 29, 0, u8"제련의 시작", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {2, ACH_BUILDING, CORE_BLD_SMELTER, 1, 29, 0, u8"제련의 시작" 초기 데이터를 배치함 */
     u8"원광석과 연료를 확보한 뒤 제련소를 가동하세요.", 0},
    {2, ACH_BUILDING, CORE_BLD_MINE, 1, 26, 0, u8"광물 생산",
     u8"광산을 지어 실제 광상 접근 경로를 점검하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"광산을 지어 실제 광상 접근 경로를 점검하세요.", 0} 초기 데이터를 배치함 */
    {2, ACH_POPULATION, 0, 25, 30, 0, u8"스물다섯 주민",
     u8"식량·물·주거·행복을 관리해 인구를 늘리세요.", 0},
    {2, ACH_TOTAL, ACH_TOTAL_HUNTS, 5, 29, 0, u8"수렵 첫 성과", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {2, ACH_TOTAL, ACH_TOTAL_HUNTS, 5, 29, 0, u8"수렵 첫 성과" 초기 데이터를 배치함 */
     u8"수렵 사냥꾼이 실제 야생동물을 처치해야 집계됩니다.", 0},
    {2, ACH_BUILDING, CORE_BLD_SAWMILL, 1, 25, 0, u8"목재 가공",
     u8"제재소로 원목을 목재로 가공해 보세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"제재소로 원목을 목재로 가공해 보세요.", 0} 초기 데이터를 배치함 */
    {2, ACH_BUILDING, CORE_BLD_BARRACKS, 1, 26, 0, u8"마을의 치안",
     u8"근무자가 실제 배치된 병영을 확보하세요.", 0},
    {2, ACH_TOTAL, ACH_TOTAL_TRADES, 1, 32, 0, u8"교역을 시작하다", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {2, ACH_TOTAL, ACH_TOTAL_TRADES, 1, 32, 0, u8"교역을 시작하다" 초기 데이터를 배치함 */
     u8"떠돌이 상인이 도착하면 거래를 완료하세요.", 0},
    {2, ACH_RANK, 0, 3, 45, 1, u8"도시로의 발전",
     u8"영지 탭의 각 승급 조건과 공물을 확인하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"영지 탭의 각 승급 조건과 공물을 확인하세요.", 0} 초기 데이터를 배치함 */
    {3, ACH_BUILDING, CORE_BLD_PORT, 1, 36, 0, u8"항구의 활기",
     u8"수역에 인접하도록 항구를 지으세요.", 0},
    {3, ACH_BUILDING, CORE_BLD_SCHOOL, 1, 34, 0, u8"학교의 수업", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {3, ACH_BUILDING, CORE_BLD_SCHOOL, 1, 34, 0, u8"학교의 수업" 초기 데이터를 배치함 */
     u8"학교를 운영하여 주민 교육을 시작하세요.", 0},
    {3, ACH_BUILDING, CORE_BLD_LIBRARY, 1, 37, 0, u8"도서관의 문",
     u8"도서관을 짓고 연구 자격 근무자를 배치하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"도서관을 짓고 연구 자격 근무자를 배치하세요.", 0} 초기 데이터를 배치함 */
    {3, ACH_BUILDING, CORE_BLD_WATER_TOWER, 1, 37, 0, u8"안정적인 급수",
     u8"급수탑의 공급 범위와 유지비를 확인하세요.", 0},
    {3, ACH_BUILDING, CORE_BLD_MARKET, 1, 34, 0, u8"시장 거래의 기초", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {3, ACH_BUILDING, CORE_BLD_MARKET, 1, 34, 0, u8"시장 거래의 기초" 초기 데이터를 배치함 */
     u8"시장에 근무자를 배치하고 거래를 시작하세요.", 0},
    {3, ACH_BUILDING, CORE_BLD_MAGIC_WORKSHOP, 1, 40, 0, u8"마법 공방",
     u8"마법 자원과 고급 제작 설비를 확보하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"마법 자원과 고급 제작 설비를 확보하세요.", 0} 초기 데이터를 배치함 */
    {3, ACH_POPULATION, 0, 50, 40, 0, u8"쉰 명의 주민",
     u8"식수·주거·식량을 함께 늘려 인구를 유지하세요.", 0},
    {3, ACH_RESEARCH, 0, 2, 40, 0, u8"연구의 시작", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {3, ACH_RESEARCH, 0, 2, 40, 0, u8"연구의 시작" 초기 데이터를 배치함 */
     u8"연구 탭에서 선행연구와 근무조건을 점검하세요.", 0},
    {3, ACH_TOTAL, ACH_TOTAL_TRADES, 3, 38, 0, u8"반복하는 교역",
     u8"상인과 성공적으로 세 차례 교환하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"상인과 성공적으로 세 차례 교환하세요.", 0} 초기 데이터를 배치함 */
    {3, ACH_TOTAL, ACH_TOTAL_HUNTS, 20, 42, 0, u8"수렵의 성장",
     u8"수렵기지의 실제 처치 기록을 쌓으세요.", 0},
    {3, ACH_RESOURCE, CORE_RES_FOOD, 250, 38, 0, u8"도시의 비축", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {3, ACH_RESOURCE, CORE_RES_FOOD, 250, 38, 0, u8"도시의 비축" 초기 데이터를 배치함 */
     u8"곡창과 저장고로 식량 보관 여유를 확보하세요.", 0},
    {3, ACH_RANK, 0, 4, 65, 1, u8"성채로의 발전",
     u8"성채 승급에 필요한 방어·연구·공물 조건을 확인하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"성채 승급에 필요한 방어·연구·공물 조건을 확인하세요.", 0} 초기 데이터를 배치함 */
    {4, ACH_BUILDING, CORE_BLD_GARRISON, 1, 50, 0, u8"군영 운영",
     u8"성채 단계에서 군영의 실제 근무를 확보하세요.", 0},
    {4, ACH_BUILDING, CORE_BLD_LIGHTHOUSE, 1, 50, 0, u8"등대의 불빛", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {4, ACH_BUILDING, CORE_BLD_LIGHTHOUSE, 1, 50, 0, u8"등대의 불빛" 초기 데이터를 배치함 */
     u8"어업 시설이 있는 호수 옆에 등대를 건설하세요.", 0},
    {4, ACH_PAVED_ROADS, 0, 12, 49, 0, u8"돌로 포장한 길",
     u8"연결망 안에 포장 돌길을 12칸 확보하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"연결망 안에 포장 돌길을 12칸 확보하세요.", 0} 초기 데이터를 배치함 */
    {4, ACH_BUILDING, CORE_BLD_HOSPITAL, 1, 56, 0, u8"병원 체계",
     u8"치료소·의원·병원의 인력과 약초를 점검하세요.", 0},
    {4, ACH_BUILDING, CORE_BLD_PASTURE, 1, 50, 0, u8"넓은 방목장", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {4, ACH_BUILDING, CORE_BLD_PASTURE, 1, 50, 0, u8"넓은 방목장" 초기 데이터를 배치함 */
     u8"방목장에는 해당 시설에서 허용되는 가축만 기르세요.", 0},
    {4, ACH_BUILDING, CORE_BLD_CROSSBOW_TOWER, 1, 54, 0, u8"군사 방어 강화",
     u8"쇠뇌탑을 실제 방어 경로에 맞춰 설치하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"쇠뇌탑을 실제 방어 경로에 맞춰 설치하세요.", 0} 초기 데이터를 배치함 */
    {4, ACH_RESEARCH, 0, 6, 58, 0, u8"성채의 학문",
     u8"연구자 근무와 마정석 수급을 관리하세요.", 0},
    {4, ACH_POPULATION, 0, 80, 60, 0, u8"여든 명의 주민", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {4, ACH_POPULATION, 0, 80, 60, 0, u8"여든 명의 주민" 초기 데이터를 배치함 */
     u8"인구 증가에 맞춰 식량·의료·주거를 확장하세요.", 0},
    {4, ACH_BUILDING, CORE_BLD_LOGISTICS, 1, 52, 0, u8"상업의 중심",
     u8"물류창고를 활용하여 저장 한도를 넓히세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"물류창고를 활용하여 저장 한도를 넓히세요.", 0} 초기 데이터를 배치함 */
    {4, ACH_TOTAL, ACH_TOTAL_TRADES, 7, 55, 0, u8"여러 품목 교역",
     u8"여러 번의 상인 교환을 완료하세요.", 0},
    {4, ACH_TOTAL, ACH_TOTAL_REPAIRS, 5, 50, 0, u8"방어 보수", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {4, ACH_TOTAL, ACH_TOTAL_REPAIRS, 5, 50, 0, u8"방어 보수" 초기 데이터를 배치함 */
     u8"손상 건물의 수리 비용을 먼저 확인하세요.", 0},
    {4, ACH_RANK, 0, 5, 200, 4, u8"왕성으로의 발전",
     u8"영지 등급을 왕성까지 승급시키세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"영지 등급을 왕성까지 승급시키세요.", 0} 초기 데이터를 배치함 */
    {5, ACH_BUILDING, CORE_BLD_OBSERVATORY, 1, 85, 0, u8"천문대 관측",
     u8"천문대 예보에는 오탐이 존재할 수 있습니다.", 0},
    {5, ACH_BUILDING, CORE_BLD_ART_MUSEUM, 1, 85, 0, u8"미술관 운영", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {5, ACH_BUILDING, CORE_BLD_ART_MUSEUM, 1, 85, 0, u8"미술관 운영" 초기 데이터를 배치함 */
     u8"예술시설을 실제로 운영하세요.", 0},
    {5, ACH_BUILDING, CORE_BLD_ACADEMY, 1, 92, 0, u8"학술원 연구",
     u8"고급 연구 인력을 고용하여 학술원을 운영하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"고급 연구 인력을 고용하여 학술원을 운영하세요.", 0} 초기 데이터를 배치함 */
    {5, ACH_BUILDING, CORE_BLD_GRAND_MAGE_TOWER, 1, 100, 0, u8"대마탑의 마법",
     u8"마정석과 연구 성과로 대마탑을 건설하세요.", 0},
    {5, ACH_BUILDING, CORE_BLD_TRADING_POST, 1, 84, 0, u8"교역소 운영", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {5, ACH_BUILDING, CORE_BLD_TRADING_POST, 1, 84, 0, u8"교역소 운영" 초기 데이터를 배치함 */
     u8"교역소를 운영해 상업망을 확장하세요.", 0},
    {5, ACH_POPULATION, 0, 100, 90, 0, u8"백 명의 백성",
     u8"주민의 주거·물·건강 상태를 유지하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"주민의 주거·물·건강 상태를 유지하세요.", 0} 초기 데이터를 배치함 */
    {5, ACH_RESEARCH, 0, 12, 105, 2, u8"열두 연구",
     u8"지속적인 연구 능력과 자원 투입을 확보하세요.", 0},
    {5, ACH_RESOURCE, CORE_RES_FOOD, 500, 90, 0, u8"거대한 식량 창고", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {5, ACH_RESOURCE, CORE_RES_FOOD, 500, 90, 0, u8"거대한 식량 창고" 초기 데이터를 배치함 */
     u8"곡창과 물류창고를 운영해 식량을 비축하세요.", 0},
    {5, ACH_TOTAL, ACH_TOTAL_HUNTS, 80, 110, 2, u8"숙련된 사냥꾼",
     u8"사냥 가능한 서식지의 재생과 안전을 확인하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"사냥 가능한 서식지의 재생과 안전을 확인하세요.", 0} 초기 데이터를 배치함 */
    {5, ACH_TOTAL, ACH_TOTAL_TRADES, 12, 95, 0, u8"상단의 단골",
     u8"상인 교환은 시장 매매와 별도로 집계됩니다.", 0},
    {5, ACH_TOTAL, ACH_TOTAL_BUILDINGS, 50, 110, 0, u8"건설의 역사", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {5, ACH_TOTAL, ACH_TOTAL_BUILDINGS, 50, 110, 0, u8"건설의 역사" 초기 데이터를 배치함 */
     u8"도로·성벽 등 선형 타일을 제외한 완공 시설 누계입니다.", 0},
    {5, ACH_TOTAL, ACH_TOTAL_CURES, 25, 112, 2, u8"치유를 베풀다",
     u8"실제 시설 치료 완료만 누적합니다.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"실제 시설 치료 완료만 누적합니다.", 0} 초기 데이터를 배치함 */
    {5, ACH_DAYS, 0, 150, 125, 2, u8"오랜 통치",
     u8"장기 플레이 중 전투·저장·생산 안정성을 유지하세요.", 0},
    {5, ACH_TOTAL, ACH_TOTAL_REPAIRS, 20, 105, 0, u8"성채의 장인", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {5, ACH_TOTAL, ACH_TOTAL_REPAIRS, 20, 105, 0, u8"성채의 장인" 초기 데이터를 배치함 */
     u8"수리 성공 건수를 누적하며 실패·취소는 제외합니다.", 0},
    {5, ACH_DAYS, 0, 300, 160, 4, u8"지속되는 번영",
     u8"장기 플레이 기록입니다. 기존 게임 승리 이후에도 진행됩니다.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"장기 플레이 기록입니다. 기존 게임 승리 이후에도 진행됩니다.", 0} 초기 데이터를 배치함 */
    {0, ACH_ROADS, 0, 30, 16, 0, u8"더 넓은 첫 길",
     u8"영주관과 연결된 길을 30칸 확보하세요.", 0},
    {0, ACH_RESOURCE, CORE_RES_FOOD, 100, 18, 0, u8"첫 겨울의 식량", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {0, ACH_RESOURCE, CORE_RES_FOOD, 100, 18, 0, u8"첫 겨울의 식량" 초기 데이터를 배치함 */
     u8"식량 100개를 현재 창고에 확보하세요.", 0},
    {0, ACH_DAYS, 0, 24, 22, 0, u8"한 계절의 경영",
     u8"24일차에 도달하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"24일차에 도달하세요.", 0} 초기 데이터를 배치함 */
    {0, ACH_BATTLE, ACH_BATTLE_RAIDS_SURVIVED, 1, 28, 0, u8"첫 방어 성공",
     u8"영주관이 살아 있는 상태로 일반 습격을 한 번 종료하세요.", 0},
    {0, ACH_BATTLE, ACH_BATTLE_WARNING, 1, 30, 0, u8"불길한 예언", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {0, ACH_BATTLE, ACH_BATTLE_WARNING, 1, 30, 0, u8"불길한 예언" 초기 데이터를 배치함 */
     u8"5년 봄의 드래곤 예고를 확인하세요.", 1},
    {0, ACH_BATTLE, ACH_BATTLE_STARTED, 1, 45, 1, u8"겨울의 도전자",
     u8"5년 겨울 정오의 최종 결전에 진입하세요.", 1}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"5년 겨울 정오의 최종 결전에 진입하세요.", 1} 초기 데이터를 배치함 */
    {0, ACH_BATTLE, ACH_BATTLE_DEFEATED, 1, 140, 5, u8"드래곤의 최후",
     u8"드래곤을 처치해 용의 심장을 얻으세요.", 1},
    {0, ACH_BATTLE, ACH_BATTLE_WYVERNS, 1, 45, 0, u8"드래곤의 선봉을 꺾다", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {0, ACH_BATTLE, ACH_BATTLE_WYVERNS, 1, 45, 0, u8"드래곤의 선봉을 꺾다" 초기 데이터를 배치함 */
     u8"최종 결전에서 지상형 와이번을 1마리 처치하세요.", 1},
    {1, ACH_ROADS, 0, 50, 25, 0, u8"마을길의 질서",
     u8"영주관 도로망을 50칸으로 확장하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"영주관 도로망을 50칸으로 확장하세요.", 0} 초기 데이터를 배치함 */
    {1, ACH_RESOURCE, CORE_RES_STONE, 100, 22, 0, u8"돌의 비축",
     u8"돌을 현재 100개 이상 보유하세요.", 0},
    {1, ACH_TOTAL, ACH_TOTAL_REPAIRS, 2, 25, 0, u8"고친 손길", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {1, ACH_TOTAL, ACH_TOTAL_REPAIRS, 2, 25, 0, u8"고친 손길" 초기 데이터를 배치함 */
     u8"시설 수리를 두 번 성공시키세요.", 0},
    {1, ACH_POPULATION, 0, 20, 30, 0, u8"스무 가구의 바람",
     u8"영구 주민을 20명 확보하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"영구 주민을 20명 확보하세요.", 0} 초기 데이터를 배치함 */
    {1, ACH_TOTAL, ACH_TOTAL_CURES, 3, 25, 0, u8"세 번의 회복",
     u8"의료시설에서 환자 3명의 치료를 완료하세요.", 0},
    {1, ACH_TOTAL, ACH_TOTAL_HUNTS, 10, 30, 0, u8"야생의 발자취", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {1, ACH_TOTAL, ACH_TOTAL_HUNTS, 10, 30, 0, u8"야생의 발자취" 초기 데이터를 배치함 */
     u8"직업 수렵자가 야생동물 10마리를 처치하세요.", 0},
    {2, ACH_POPULATION, 0, 35, 35, 0, u8"서른다섯 주민",
     u8"영구 주민이 35명 이상이 되도록 관리하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"영구 주민이 35명 이상이 되도록 관리하세요.", 0} 초기 데이터를 배치함 */
    {2, ACH_TOTAL, ACH_TOTAL_TRADES, 2, 33, 0, u8"두 번째 교역",
     u8"떠돌이 상인과 거래를 2회 성공하세요.", 0},
    {2, ACH_TOTAL, ACH_TOTAL_HUNTS, 12, 36, 0, u8"수렵의 기반", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {2, ACH_TOTAL, ACH_TOTAL_HUNTS, 12, 36, 0, u8"수렵의 기반" 초기 데이터를 배치함 */
     u8"수렵자의 실제 처치를 12회 누적하세요.", 0},
    {2, ACH_RESOURCE, CORE_RES_FOOD, 180, 30, 0, u8"넉넉한 식량",
     u8"식량을 현재 180개 비축하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"식량을 현재 180개 비축하세요.", 0} 초기 데이터를 배치함 */
    {2, ACH_TOTAL, ACH_TOTAL_BUILDINGS, 15, 36, 0, u8"열다섯 시설",
     u8"도로·성벽 등을 제외한 완공 시설 누계 15개를 만드세요.", 0},
    {2, ACH_BATTLE, ACH_BATTLE_RAIDS_SURVIVED, 2, 44, 0, u8"두 번의 저항", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {2, ACH_BATTLE, ACH_BATTLE_RAIDS_SURVIVED, 2, 44, 0, u8"두 번의 저항" 초기 데이터를 배치함 */
     u8"일반 습격 두 번을 영주관 생존으로 마무리하세요.", 0},
    {3, ACH_ROADS, 0, 130, 45, 0, u8"도시의 대로",
     u8"연결 도로 130칸을 확보하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"연결 도로 130칸을 확보하세요.", 0} 초기 데이터를 배치함 */
    {3, ACH_RESEARCH, 0, 4, 48, 0, u8"지식의 수확",
     u8"완료 연구 4종을 확보하세요.", 0},
    {3, ACH_TOTAL, ACH_TOTAL_CURES, 10, 47, 0, u8"회복의 기록", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {3, ACH_TOTAL, ACH_TOTAL_CURES, 10, 47, 0, u8"회복의 기록" 초기 데이터를 배치함 */
     u8"시설 치료 완료를 10회 누적하세요.", 0},
    {3, ACH_TOTAL, ACH_TOTAL_TRADES, 5, 44, 0, u8"교역망의 신뢰",
     u8"떠돌이 상인 정산을 5회 성공하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"떠돌이 상인 정산을 5회 성공하세요.", 0} 초기 데이터를 배치함 */
    {3, ACH_BATTLE, ACH_BATTLE_RAIDS_FULL_CLEAR, 1, 60, 1, u8"완벽한 방어",
     u8"일반 습격에서 최초 편성 적 전원을 처치해 전멸 판정을 한 번 받으세요.", 0},
    {3, ACH_BUILDING, CORE_BLD_CROSSBOW_TOWER, 2, 50, 0, u8"이중 쇠뇌 방어선", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {3, ACH_BUILDING, CORE_BLD_CROSSBOW_TOWER, 2, 50, 0, u8"이중 쇠뇌 방어선" 초기 데이터를 배치함 */
     u8"운용 가능한 쇠뇌탑 2기를 확보하세요.", 0},
    {4, ACH_RESEARCH, 0, 8, 60, 1, u8"고급 연구의 진전",
     u8"완료 연구 8개에 도달하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"완료 연구 8개에 도달하세요.", 0} 초기 데이터를 배치함 */
    {4, ACH_PAVED_ROADS, 0, 40, 60, 0, u8"포장 도로의 확장",
     u8"영주관 연결망 안의 포장 도로를 40칸 확보하세요.", 0},
    {4, ACH_BATTLE, ACH_BATTLE_RAIDS_SURVIVED, 5, 75, 1, u8"다섯 번의 수호", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {4, ACH_BATTLE, ACH_BATTLE_RAIDS_SURVIVED, 5, 75, 1, u8"다섯 번의 수호" 초기 데이터를 배치함 */
     u8"일반 습격을 5회 영주관 생존으로 끝내세요.", 0},
    {4, ACH_TOTAL, ACH_TOTAL_REPAIRS, 12, 65, 0, u8"성채의 수리공",
     u8"수리 성공을 12회 누적하세요.", 0}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"수리 성공을 12회 누적하세요.", 0} 초기 데이터를 배치함 */
    {4, ACH_BATTLE, ACH_BATTLE_PHASE2, 1, 40, 0, u8"재앙의 날개",
     u8"드래곤 체력 70% 이하 페이즈에 도달하세요.", 1},
    {4, ACH_BATTLE, ACH_BATTLE_PHASE3, 1, 55, 1, u8"종말의 불꽃", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {4, ACH_BATTLE, ACH_BATTLE_PHASE3, 1, 55, 1, u8"종말의 불꽃" 초기 데이터를 배치함 */
     u8"드래곤 체력 35% 이하 페이즈에 도달하세요.", 1},
    {4, ACH_BATTLE, ACH_BATTLE_KEEP_PCT, 25, 100, 2, u8"성채의 마지막 방패",
     u8"드래곤을 쓰러뜨릴 때 영주관의 남은 체력이 최대치 25% 이상이도록 하세요.", 1}, /* 정의목록(DEFINITIONS)의 순서에 맞춰 u8"드래곤을 쓰러뜨릴 때 영주관의 남은 체력이 최대치 25% 이상이도록 하세요.", 1} 초기 데이터를 배치함 */
    {5, ACH_RESOURCE, CORE_RES_FOOD, 1000, 125, 1, u8"왕성의 대곡창",
     u8"왕성 이후 식량을 1,000개 비축하세요.", 0},
    {5, ACH_DAYS, 0, 500, 200, 5, u8"오백 날의 군주", /* 정의목록(DEFINITIONS)의 순서에 맞춰 {5, ACH_DAYS, 0, 500, 200, 5, u8"오백 날의 군주" 초기 데이터를 배치함 */
     u8"500일차까지 살아남아 영지를 계속 다스리세요.", 0},
};
const AchievementDefinition *achievement_definition(int index) { /* 업적 정의 관련 처리를 수행함 */
    return index >= 0 && index < CORE_ACHIEVEMENT_COUNT ? &DEFINITIONS[index] : NULL;
}
