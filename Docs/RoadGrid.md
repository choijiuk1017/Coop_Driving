# 160m 도로 블루프린트 편집

UE 5.5의 `Coop_DrivingEditor`를 Win64 Development로 빌드하고 `/Game/RoadGrid/L_RoadGrid`를 연다. 플레이어 1명, **Play Standalone**으로 실행한다. 플레이가 시작되면 생성기가 같은 레벨 안에 도로 BP를 배치한다. 로비와 분리된 테스트 맵이다.

## 기찻길 바로 확인하기

1. `L_RoadGrid`의 **RoadGridGenerator**에서 **Randomize Seed**를 끄고 **Seed**에 `15`를 입력한다. 기본 5×4, 10칸과 기본 타일 목록을 사용한다.
2. 플레이 후 직진한다. 출발점에서 160m 앞, 첫 번째 직선 타일 중앙에 건널목이 있다. 양쪽 노란불이 깜빡이고 벨이 울리면 잠시 뒤 빨간불과 함께 열차가 지나간다. 차량은 그대로 통과할 수 있다.
3. 랜덤 코스로 돌아갈 때 **Randomize Seed**를 켠다. 시드는 경로와 후보 선택을 고정한다. 열차의 첫 대기 시간은 `BP_RailwayGimmick`의 **Random Start Time**으로 따로 제어한다.

## 프랍과 기믹 배치

1. `RoadGrid/Blueprints`에서 `BP_Road_Straight` 등 원하는 타일 BP를 열고 **Viewport**로 이동한다. 컴포넌트에서 **Ground**를 선택하고 F를 누르면 타일 전체가 보인다. 기존 `RoadGrid/Tiles/L_*` 맵은 보관용이며 변경해도 BP에 반영되지 않는다.
2. **Props** 아래의 **Child Actor**를 복제하거나 프랍 BP를 컴포넌트 패널로 드래그한다. **Child Actor Class**에서 `BP_Townhouse02`, `BP_AvenueTree`, `BP_StreetLamp` 등을 선택하고 위치와 회전을 조절한다. 새 프랍은 기존 프랍 BP를 복제하고 Class Defaults에서 Prop Mesh를 교체한다.
3. **GimmickPoints** 아래의 기존 포인트를 복제하거나 **Add → Road Gimmick Point**를 추가한다. **Gimmick Class**에는 실제 기믹 BP를 지정한다. 기존 타일 맵용 `BP_Point_*`는 여기서 사용하지 않는다. 실제 기믹을 Child Actor로 넣으면 추첨과 관계없이 동작한다.
4. 주황색 화살표가 로컬 +X다. 신호등·기찻길은 차량 진행 방향, 고라니는 횡단 방향을 가리킨다. 고라니 중심은 지면보다 약 70cm 높게 둔다. 건널목은 도로 중앙, Z=0에 두고 철로 양쪽 공간을 비운다.
5. **Weight**를 1, 1, 2로 설정하면 각 선택 확률은 25%, 25%, 50%다. **Enabled**를 끄거나 가중치를 0으로 두면 후보에서 제외된다. 유효한 후보가 있는 중간 타일마다 하나를 뽑는다. 출발·도착과 후보가 없는 타일은 건너뛴다.
6. **Compile → Save** 후 `L_RoadGrid`에서 다시 플레이한다. 같은 타일 BP가 여러 번 나와도 각 칸에서 독립적으로 뽑는다.

## 도로 스타일 추가

기존 타일 BP를 복제한 뒤 도로 메시와 프랍을 교체하고 `DA_RoadTiles`에서 연결 형태가 같은 배열에 추가한다. 타일 중심이 원점이다. Entry와 Exit는 편집용 화살표이며 생성기는 등록된 배열에 따라 타일을 90도 단위로 회전한다. 도착 타일에는 배송 구역을 하나만 둔다.

| 타일 BP | 진입 | 출구 |
|---|---|---|
| BP_Road_Start | 중앙에서 +X로 출발 | (+8000, 0) |
| BP_Road_Straight, BP_Road_Bend | (-8000, 0) | (+8000, 0) |
| BP_Road_Left | (-8000, 0) | (0, -8000) |
| BP_Road_Right | (-8000, 0) | (0, +8000) |
| BP_Road_Finish | (-8000, 0) | 중앙 배송 구역 |

단위는 cm. 경계에서 직각으로 연결하고 차도 폭 1200, 바닥 윗면 Z=0을 유지한다. 예제는 기존 DistrictLanes의 차도 규격과 Streets 재질을 사용한다. 차량 충돌은 Ground가 담당하며 도로 표면과 도색은 시각용이다. 고저차를 추가하면 지면과 도로 충돌도 함께 제작한다.

## 경로 재현

`L_RoadGrid`의 RoadGridGenerator에서 Grid Size와 Tile Count를 수정한다. 기본 5×4, 시작과 끝을 포함한 10칸이다. 첫 이동은 +X로 고정되고 이후 동서남북을 무작위 탐색한다. 이미 사용한 칸을 피하고 막히면 되돌아간다. 길이가 맞으면 마지막 칸이 도착지다.

Output Log에서 `[RoadGrid]`를 검색한다. Ready 줄의 Seed를 입력하고 Randomize Seed를 끄면 동일한 타일 목록과 포인트 구성에서 경로와 추첨을 재현한다. 생성기 위치나 Yaw를 바꾸면 PlayerStart도 함께 옮긴다. Grid Size는 X 2~32, Y 1~32, 길이는 2~128 이내이며 칸 수를 넘길 수 없다. 탐색 한도를 넘거나 타일 생성에 실패하면 로그에 오류를 남기고 차량 생성을 중단한다.

자동 검사 이름은 `CoopDriving.RoadGrid.Connections`와 `CoopDriving.Gimmick.RailwayCycle`이다. 별도 에디터에서 `-EnablePlugins=PythonScriptPlugin -ExecutePythonScript=<Tools/test_road_grid.py 절대경로> -nullrhi -unattended -nosound -nop4`로 기본 샘플 구성을 검사할 수 있다. 1인 Standalone 설정에서 실행하며 종료 시 해당 에디터가 닫힌다.
