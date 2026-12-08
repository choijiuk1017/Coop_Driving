# Truck rig

완성 파일:
- SKM_Truck_Rigged.fbx: Unreal 임포트용 스켈레탈 메시
- Truck_Rigged.blend: 수정 가능한 Blender 4.5 원본
- Truck_Rigged_Preview.png: 외형 확인 이미지
- rig_validation.json: 본/가중치/FBX 재임포트 검사 결과

SportsCar에서 가져온 바퀴, 차축, 댐퍼 본 이름과 계층을 유지했습니다.
Blender가 원본의 Root를 아마추어 객체로 해석하므로, 출력에서는 명시적인 Root 본으로 복원하고 기존 최상위 본들을 연결했습니다.
차체는 Root, 네 바퀴는 Phys_Wheel_FL / FR / BL / BR에 각각 가중치 1로 연결했습니다.
바퀴 회전 검사에서 해당 바퀴만 움직이고 차체와 다른 바퀴는 정지하는 것을 확인했습니다.
원본 메시의 크기, UV 및 재질 슬롯을 유지하고 전방을 +X, 위쪽을 +Z로 정렬했습니다. 원점은 앞뒤 차축의 중간 지면입니다.
외부 텍스처 파일은 별도로 제공되지 않았으며, 기존 FBX의 재질 값을 유지했습니다.

## Unreal 적용

1. FBX를 새 폴더에 Skeletal Mesh로 임포트하세요. 최초 검증 시 Skeleton은 None으로 새로 생성해 기존 SportsCar Skeleton의 기준 포즈를 덮어쓰지 마세요.
2. Import Animations는 끄고 새 Physics Asset을 생성하세요.
3. 차량 BP 복사본에 새 메시를 적용하고, 새 스켈레톤에 맞는 Vehicle Anim BP를 지정하세요. 기존 Wheel Controller 노드와 본 이름 설정을 재사용할 수 있습니다.
4. 앞뒤 Wheel Class의 Wheel Radius는 약 30.477cm, Wheel Width는 약 24.275cm입니다. 본 중심을 사용하므로 기존 Additional Offset이 있다면 재확인하세요.
5. Physics Asset의 차체 충돌, 질량, 서스펜션, 카메라와 화물 적재 위치는 트럭 형상에 맞춰 조정해야 합니다.
6. 기존 차량 에셋/BP/레벨은 이 작업에서 교체하지 않았으며 Unreal 주행은 아직 검증하지 않았습니다.

## 재생성

Source 폴더에 입력 FBX 원본과 ASCII→Binary 변환본을 보관했습니다.
Blender background 모드에서 rig_truck.py 실행 후 verify_fbx.py를 실행하면 재생성과 검증이 가능합니다.
rig_validation.json의 좌표는 Blender +X 전방/+Z 위 좌표를 cm로 표시한 값입니다.

## WheelFixed 차량 설정 (2026-12-08)

- `SKM_Truck_WheelFixed.fbx`: 우측 두 바퀴 메시만 Z축 180도 회전. 본과 가중치, UV는 기존과 동일.
- 현재 FBX의 Root 기준 스케일은 100입니다. UE 5.5 `LocateBoneOffset`은 Root 기준 행렬의 역변환으로 바퀴 위치를 계산하므로, BP_TestVehicle의 Wheel Setups > Additional Offset에 실측 위치의 99%를 더했습니다. 본/임포트 스케일을 변경하면 이 보정도 다시 계산해야 합니다.
- 접지 중심(cm): 앞 X=106.312386, 뒤 X=-106.312386, FL/BL Y=-50.459015, FR/BR Y=50.459015, Z=30.477127. 이름의 좌우는 현재 FBX의 본 이름을 유지합니다.
- 바퀴 반지름 30.4771cm, 너비 24.2751cm. Truck_WheelsFront/Rear를 사용합니다.
- Physics Asset: Root에 적재함 바닥/4개 벽/운전석/보닛 박스 7개. 바퀴 4개는 Kinematic 및 NoCollision이며 접지는 Chaos 서스펜션이 처리합니다.
- 차량 COM override=(0,0,25)cm. 임시 CargoDeck 및 자동 화물 생성은 비활성 상태를 유지합니다.
