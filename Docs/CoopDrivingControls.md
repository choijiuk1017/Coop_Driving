# 1인 및 4인 협동 운전 조작

목적지 배치, 운전 맵 선택 및 로비 왕복 설정은 [DrivingRoundFlow.md](DrivingRoundFlow.md)를 참고한다.

## 실행

혼자 테스트하려면 `TestVehicle` 또는 `InGameMapTest`에서 **Number of Players = 1**로 실행한다. 로비에서도 접속자가 혼자라면 전환 구역에서 기존 대기 시간이 지나면 출발한다. 화면에 SOLO와 세 가지 변속 패턴이 함께 표시된다. 1인일 때는 시야와 음성 제한이 없다.

두 번째 플레이어가 들어오면 서버가 단독 운전 권한을 회수하고 입력을 초기화한다. 새로 시작하는 2~3인 방은 4명이 될 때까지 기다린다. 4인 주행 도중 한 명만 남으면 그 플레이어에게 모든 조작을 넘긴다.

### 4인 실행

1. 프로젝트를 빌드한 뒤 에디터를 다시 연다. 컨트롤러 공통 부모 클래스가 추가되어 기존 에디터의 Live Coding만으로 확인하지 않는다.
2. 전체 흐름은 `MenuMap`의 기존 LAN 접속 → `Untitled` 로비 → 4명이 전환 구역에 모임 → `InGameMapTest`다. 한 PC에서 전환만 검사하려면 `Untitled`을 열고 **Number of Players = 4**, **Net Mode = Play As Listen Server**, **New Editor Window (PIE)**로 실행한다. 운전만 바로 검사할 때는 `InGameMapTest` 또는 `TestVehicle`에서 같은 설정으로 시작한다.
3. 네 명이 준비되면 기존 `DrivingGameMode`가 Briefing / Steering / Pedals / Gear를 한 번씩 랜덤 배정한다. 이미 역할이 있는 클라이언트는 재추첨하지 않으며 미배정 인원에게만 남은 역할을 배정한다. 각 창 위쪽 HUD에서 담당 역할을 확인한다.
4. 해당 창을 클릭하여 입력 포커스를 준 뒤 담당 키를 사용한다. 한 PC에서 네 창을 실행하면 동시에 여러 창에 키보드 입력을 보낼 수 없으므로 실제 동시 협동은 여러 PC에서도 확인한다.

| 역할 | 조작 |
| --- | --- |
| Solo | A / D 조향, W 가속, Space 연타 제동, 방향키로 상승·하강·후진 패턴 입력 |
| Steering | A / D 좌우 조향. 동시에 누르면 조향 입력 0 |
| Pedals | W 누르는 동안 가속. Space 반복 누르기로 제동 |
| Gear | HUD에 표시되는 랜덤 4방향 패턴으로 상승/하강/R↔D 선택 |
| Briefing | 운전 조작 없음. 기존 브리핑 역할 유지 |

## 브레이크 및 변속 규칙

- 정차 후에는 1단으로 내리면 정상 출발할 수 있다. 후진도 가속 입력 제한이 없다.
- 2단은 정차 시 가속 입력의 25%만 적용하고 15km/h까지 점차 회복한다. 3단은 전진 속도 10km/h 이하, 4단은 20km/h 이하에서 가속 입력이 차단된다. 각각 30km/h, 50km/h에서 100%로 회복한다.
- HUD에 NO DRIVE 또는 LOW POWER가 표시되면 저단으로 내린다. 서버는 차체의 전진 속도를 기준으로 판단하므로 뒤로 밀리거나 옆으로 미끄러져도 제한이 풀리지 않는다.
- 첫 Space 입력은 연타를 준비하며 제동량을 추가하지 않는다.
- 이전 유효 입력에서 0.6초 이내 다시 누르면 제동량이 0.35 증가한다. 최대 1.0이다.
- 제동량은 초당 0.6 감소한다. 키를 계속 누르고 있어도 추가 입력으로 처리하지 않는다.
- 0.06초 미만 중복 입력은 무시한다.
- 변속 패턴을 끝까지 완성하면 한 단만 변속한다. 오입력 또는 다음 키까지 2초 초과 시 입력을 초기화한다.
- 차량은 1단으로 시작하며 자동 변속은 꺼진다. 0은 중립, -1은 후진이다. 최고 전진 기어는 실제 차량의 Forward Gear Ratios 개수에 맞춰 제한한다.
- BP_DrivingPlayerController의 Class Defaults → Driving에서 연타 수치와 제한 시간을 조정한다. 변속 패턴은 서버에서 랜덤 생성하며 에디터 고정 패턴은 사용하지 않는다.

## 연결 구조

- 역할은 기존 `CoopPlayerState.PlayerRoleComponent`에서 읽는다. 기존 결손 ID 배정은 수정하지 않았다.
- GameMode가 기존 `CoopVehicle`을 찾거나 `SharedVehicleClass`로 한 대 생성하고 모든 운전 컨트롤러에 같은 참조를 복제한다. 배치 차량을 쓸 경우 한 대만 둔다.
- 플레이어는 빈 Pawn을 소유하고 차량은 직접 소유하지 않는다. 각 클라이언트는 차량의 기존 카메라를 ViewTarget으로 사용한다.
- BP_DrivingGameMode에 남아 있는 걷기용 컨트롤러 설정은 InitGame에서 운전 컨트롤러로 보정한다. PlayerState와 HUD도 필요한 기본 클래스로 보정한다.
- `TestVehicle` / `InGameMapTest`를 바로 실행할 때 저장된 GameMode가 운전용이 아니면 `CoopDrivingGameInstance`에서 협동 DrivingGameMode로 보정한다. 이미 설정된 운전 GameMode의 파생 클래스는 유지한다.
- Untitled → InGameMapTest라는 기존 BP_LobbyGameMode의 목적지 설정은 유지한다. 이동 URL에 `?game=`으로 `InGameGameMode`(기본 BP_DrivingGameMode)를 명시하므로 목적지 맵의 이전 테스트용 설정에 의존하지 않는다. 지정 클래스가 로드되지 않으면 세션을 닫기 전에 이동을 중단한다.
- PlayerState가 Seamless Travel 중 교체되면 `CopyProperties`에서 역할과 결손 ID 목록을 함께 복사한다. 역할/PlayerState/공용 차량의 복제 도착 순서가 달라도 컨트롤러가 현재 배정에 연결된다. `[Driving][Server/Client]` 로그에서 플레이어·역할·차량을 확인할 수 있다.
- 로비와 운전 컨트롤러는 `LANPlayerController`를 공통 부모로 사용한다. 운전 중에도 ESC/LANLeave, LANVoiceStatus, 오픈 마이크 및 역할별 청취·발화 제한 정책을 유지한다. 음성 서브시스템의 컨트롤러 검사도 이 공통 부모를 기준으로 한다.
- 입력은 W/A/D/Space/방향키의 실제 상태와 눌림 이벤트를 읽는다. 기존 IMC_Driving/IA 자산을 변경하지 않으며 이 컨트롤러에서 등록하지 않는다.
- 가속/조향 상태를 변경 시 및 0.1초마다 보내고, 서버에서 0.5초 동안 상태를 받지 못하면 해당 입력을 해제한다. 역할 변경 및 퇴장 시에도 입력을 정리한다.
- 서버 측 제동 감쇠와 시간 초과는 `Tick`에서 실행한다. `PlayerTick`은 서버의 원격 플레이어에게 호출되지 않으므로 로컬 키 입력에만 사용한다.

## 확인할 동작

- 4명에게 중복 없이 네 역할이 배정되고 차량 한 대를 보고 있는지 확인한다.
- 담당 외의 키가 차량에 영향을 주지 않는지 확인한다. 호스트와 클라이언트 역할을 바꿔서 확인한다.
- Space 한 번/길게 누르기는 지속 제동하지 않으며 연타 시 HUD의 Brake 값이 증가하는지 확인한다.
- 잘못된 패턴, 시간 초과, 정상 상승/하강, 중립/후진 및 최고 기어 제한을 확인한다.
- 가속/조향 중 창 포커스 이동 및 담당 플레이어 퇴장 시 입력이 남지 않는지 확인한다.
- Untitled에서 4명이 구역에 모여 이동한 뒤에도 역할 HUD와 차량 조작이 동작하는지 확인한다.
- 인게임에서 `LANVoiceStatus`로 역할별 Mute/Deaf 상태를 확인하고, ESC로 기존 LAN 퇴장 흐름이 실행되는지 확인한다.
- 1인 주행 중 가속과 조향을 유지한 채 변속하고, 멈춘 뒤 R / D 패턴과 W로 후진하는지 확인한다.

## 자동 검사

`CoopDriving.Round.SoloControls`는 1인 권한, 이전 역할 제한 해제, 협동 역할별 입력 분리와 대기 상태를 검사한다.

`CoopDriving.Input.BrakeRequiresRepeatedTaps` 및 `CoopDriving.Input.GearPatterns`를 Unreal Session Frontend의 Automation에서 실행할 수 있다. 연타 누적/상한/감쇠와 변속의 정상 입력/오입력/시간 초과를 검사한다.

`CoopDriving.Integration.PreserveAssignedClients`는 기존 역할 보존, 미배정 인원에게 남은 역할만 배정, 중복 역할 및 4명 미만 거부를 검사한다. `CoopDriving.Integration.LANControllerCompatibility`는 로비·운전의 공통 음성/퇴장 부모 및 LAN 입장 정책 상속을 검사한다. 이는 네트워크 실행 검사를 대체하지 않는다.

빌드 명령:

```powershell
$env:UBA_ROOT = 'C:\Git_Repository\Coop_Driving\Saved\AgentUBA'
& 'C:\Program Files\Epic Games\UE_5.5\Engine\Build\BatchFiles\Build.bat' Coop_DrivingEditor Win64 Development '-Project=C:\Git_Repository\Coop_Driving\Coop_Driving.uproject' -WaitMutex -NoHotReloadFromIDE -NoUBA -UBALocal
```

제한된 실행 환경에서는 UBA의 임시 저장 위치를 프로젝트의 Saved 아래로 지정하여 ProgramData 쓰기 오류를 피했다. 이 명령으로 최종 Editor 타깃의 컴파일과 링크가 통과했다.

검증 범위: C++/UHT/링크 빌드 및 diff 검사는 완료했다. 이 실행 환경에서는 UnrealEditor-Cmd가 로그/결과를 남기지 않고 종료되어 자동 테스트의 실제 실행 결과와 4인 PIE의 동작은 아직 확인하지 못했다. 위 수동 확인 절차를 수행해야 한다.

## 물리 화물 시제품

- 차량의 CargoDeck 위에 기본 화물 4개를 서버에서 생성한다. 화물은 차량에 붙이거나 고정하지 않으며 중력, 충돌, 관성으로 움직인다. 이동/물리 상태를 복제한다.
- BP_TestVehicle의 CargoDeck 컴포넌트 위치/크기를 실제 차량의 뒤쪽에 맞게 조절한다. 기본 위치는 차량 메시 기준 (-140, 0, 110) cm다. 화물이 생성되지 않으면 [Cargo] 경고와 적재판/차체의 겹침을 확인한다.
- Cargo Count, Cargo Class, Spawn Cargo로 화물 구성을 조절한다. PhysicsCargo를 부모로 BP를 만들면 Body 메시와 Mass Kg를 설정할 수 있다. 기본 질량은 25kg이다.
- 시험용 방지턱 자동 생성 코드와 옵션은 제거했다. 방지턱 등 기믹은 개발자가 레벨에 직접 배치한 액터만 동작한다. 화물 생성은 기존대로 유지한다.
- 저속과 고속으로 방지턱을 통과하여 화물의 이탈 정도를 비교한다. 특정 속도에서 강제로 날리는 로직은 없으며 충돌로 발생하는 가속도에 따라 움직인다. 적재 위치, 차체 서스펜션 및 충돌 형상에 따라 튜닝이 필요하다.
- 에디터 빌드는 통과했다. 실제 주행, 적재판의 용접 충돌, 화물의 이탈 강도 및 원격 클라이언트 물리 보정은 아직 플레이 검증하지 못했다.

## 후진 선택

기어 담당자가 HUD의 R / D 랜덤 패턴을 완성하면 현재 단수에서 R(-1)로 직접 전환한다. R 상태에서는 현재 표시된 R / D 패턴을 완성하면 전진 1단으로 복귀한다. 중립 및 상승/하강 동작은 유지한다.

페달 담당자는 R 상태에서도 W로 가속하며 Space 연타로 제동한다. 서버는 반대 방향으로 100cm/s(3.6km/h)를 초과해 이동하는 동안 방향 전환을 거부한다. 먼저 감속/정지하고 패턴을 다시 입력한다. 차량의 Reverse Gear Ratios가 비어 있으면 후진할 수 없으므로 차량 설정도 유지해야 한다.

HUD는 후진 R, 중립 N, 전진 단수를 구분해 표시한다. 컴파일 검증과 실제 멀티플레이 주행 검증은 별개이며 실제 주행은 추가 확인이 필요하다.

## 랜덤 패턴
상향 변속은 1→2단에서 4개, 2→3단에서 6개, 3→4단에서 8개를 입력한다. 최고단에서는 UP에 MAX가 표시된다. 후진·중립에서 한 단계 올리기, 하향 변속, R/D 전환은 4개로 유지한다. 2초 제한은 연속한 두 입력 사이에 적용된다.

서버가 운전 권한을 부여할 때 현재 기어에 맞춰 패턴을 생성한다. 시도 완료(변속 거부 포함), 오입력, 시간 초과 시 패턴을 새로 만든다. 명령마다 첫 방향이 다르고 직전의 동일 명령 패턴과도 다르다. 입력 중에는 패턴을 유지한다. 패턴과 버전을 소유 클라이언트에 복제하며, 이전 버전으로 보낸 지연 입력은 무시한다.
