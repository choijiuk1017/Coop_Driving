# 160m 도로 타일 편집

UE 5.5에서 에디터 모듈을 빌드한 뒤 콘텐츠 브라우저의 `/Game/RoadGrid/L_RoadGrid`를 연다. Play 설정에서 **플레이어 1명 / Play Standalone**으로 실행한다. 로비와 분리된 테스트 맵이다. 편집 화면에는 생성기, PlayerStart와 조명만 있고 도로는 실행 시 로딩된다.

## 원주햄의 편집 순서

1. `RoadGrid/Tiles`에서 편집할 맵을 연다. 개별 타일은 조명이 없으므로 **Unlit(Alt+3)** 뷰로 작업한다. 중앙 원점이 기준이고 전체 바닥이 160m 정사각형이다.
2. `RoadGrid/Blueprints`의 `BP_Townhouse02~04`, `BP_AvenueTree`, `BP_StreetLamp`, `BP_FinishArch`를 원하는 위치로 드래그한다. 새 프랍은 기존 BP를 복제하고 Class Defaults에서 Prop Mesh를 교체한다. 차량 통행 공간과 타일 경계를 확인한다.
3. 랜덤 후보는 **BP_Point_** 로 시작하는 BP를 드래그한다. 이름에 Point가 없는 실제 기믹 BP를 직접 놓으면 추첨과 무관하게 발동한다. 화살표는 로컬 +X 방향이다. 신호등은 차량 진행 방향, 고라니는 횡단 방향을 가리키게 둔다. 방지턱의 긴 축은 도로를 가로지르게 한다. 고라니 기본 몸체의 중심은 지면보다 약 70cm 위에 둔다.
4. Details에서 Gimmick Class와 Weight를 조정한다. 1, 1, 2로 설정하면 각각 25%, 25%, 50%다. Enabled를 끄거나 Weight를 0으로 두면 제외된다. 후보가 없으면 비어 있고 출발·도착은 항상 추첨을 건너뛴다.
5. 타일 맵을 저장하고 `L_RoadGrid`에서 다시 Play한다. 동일 타일이 여러 번 나와도 각 칸에서 독립적으로 뽑는다. 경찰·고라니는 뽑힌 뒤 기존 차량 접근 규칙에 따라 발동한다.

## 도로 스타일 추가

기존 타일 맵을 복제한 뒤 도로 메시와 프랍을 교체하고 `DA_RoadTiles`에서 같은 연결 형태의 배열에 추가한다. 일반 레벨(월드 파티션 사용 안 함)로 유지한다. 타일 안에 생성기나 PlayerStart를 추가하지 않는다.

| 맵 | 진입 | 출구 |
|---|---|---|
| L_Start | 중앙에서 +X로 출발 | (+8000, 0) |
| L_Straight, L_Bend | (-8000, 0) | (+8000, 0) |
| L_Left | (-8000, 0) | (0, -8000) |
| L_Right | (-8000, 0) | (0, +8000) |
| L_Finish | (-8000, 0) | 중앙 배송 구역 |

단위는 cm. 경계에서 직각으로 연결하고 차도 폭 1200, 바닥 윗면 Z=0을 유지한다. 예제는 기존 DistrictLanes의 차도 규격과 Streets 재질을 사용한다. 차량 충돌은 Ground가 담당하며 도로 표면과 도색은 시각용이다. 고저차를 추가하면 지면과 도로 충돌도 함께 제작한다.

## 경로 재현

`L_RoadGrid`의 RoadGridGenerator에서 Grid Size와 Tile Count를 수정한다. 기본 5×4, 시작과 끝을 포함한 10칸이다. 첫 이동은 +X로 고정되고 이후 동서남북을 무작위 탐색한다. 이미 사용한 칸을 피하고 막히면 되돌아간다. 길이가 맞으면 마지막 칸이 도착지다.

Output Log에서 `[RoadGrid]`를 검색한다. Ready 줄의 Seed를 입력하고 Randomize Seed를 끄면 동일한 타일 목록과 포인트 구성에서 경로와 추첨을 재현한다. 생성기 위치나 Yaw를 바꾸면 PlayerStart도 함께 옮긴다. Grid Size는 X 2~32, Y 1~32, 길이는 2~128 이내이며 칸 수를 넘길 수 없다. 탐색 한도 또는 로딩 제한을 초과하면 로그에 오류를 남기고 차량 생성을 중단한다.

자동 검사 이름은 `CoopDriving.RoadGrid.Connections`다. 별도 에디터에서 `-EnablePlugins=PythonScriptPlugin -ExecutePythonScript=<Tools/test_road_grid.py 절대경로> -nullrhi -unattended -nosound -nop4`로 기본 샘플 구성을 검사할 수 있다. 1인 Standalone 설정에서 실행하며 종료 시 해당 에디터가 닫힌다.
