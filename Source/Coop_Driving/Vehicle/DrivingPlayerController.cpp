#include "Vehicle/DrivingPlayerController.h"
#include "Vehicle/CoopVehicle.h"
#include "Player/DrivingRoleAssignment.h"
#include "GameFramework/PlayerState.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "InputCoreTypes.h"

ADrivingPlayerController::ADrivingPlayerController()
{
    bShowMouseCursor = false;
    bAutoManageActiveCameraTarget = false;
}

void ADrivingPlayerController::BeginPlay()
{
    Super::BeginPlay();
    if (IsLocalController()) SetInputMode(FInputModeGameOnly());
    RefreshRoleBinding();
    // Read physical key edges below: old IMC assets cannot double-trigger braking or shifts.
}

void ADrivingPlayerController::OnRep_PlayerState()
{
    Super::OnRep_PlayerState();
    RefreshRoleBinding();
}

void ADrivingPlayerController::RefreshRoleBinding()
{
    APlayerState* State = GetPlayerState<APlayerState>();
    UPlayerRoleComponent* Component = State ? State->FindComponentByClass<UPlayerRoleComponent>() : nullptr;
    if (BoundRoleComponent.Get() == Component) return;
    if (BoundRoleComponent.IsValid()) BoundRoleComponent->OnAssignmentChanged.RemoveAll(this);
    BoundRoleComponent = Component;
    if (Component)
        Component->OnAssignmentChanged.AddUObject(this, &ThisClass::HandleRoleAssignmentChanged);
    HandleRoleAssignmentChanged();
}

void ADrivingPlayerController::HandleRoleAssignmentChanged()
{
    if (HasAuthority())
    {
        ClearDrivingInput();
        AppliedRole = GetDrivingRole();
        if (IsValid(SharedVehicle) && CanDriveAs(AppliedRole, EDrivingRole::Gear))
            RandomizeGearPatterns();
    }
    if (IsLocalController())
    {
        InputSendElapsed = 0.1f;
        if (BoundRoleComponent.IsValid()) BoundRoleComponent->RefreshLocalVoiceEffects();
    }
    UE_LOG(LogTemp, Log, TEXT("[Driving][%s] Player=%s Role=%s Vehicle=%s"),
        HasAuthority() ? TEXT("Server") : TEXT("Client"), *GetNameSafe(PlayerState),
        *UEnum::GetValueAsString(GetDrivingRole()), *GetNameSafe(SharedVehicle));
}

void ADrivingPlayerController::OnRep_SharedVehicle()
{
    RefreshRoleBinding();
    if (IsLocalController() && IsValid(SharedVehicle)) SetViewTarget(SharedVehicle);
}

EDrivingRole ADrivingPlayerController::GetDrivingRole() const
{
    const APlayerState* State = GetPlayerState<APlayerState>();
    const UPlayerRoleComponent* DrivingRole = State ? State->FindComponentByClass<UPlayerRoleComponent>() : nullptr;
    return DrivingRole ? DrivingRole->GetRole() : EDrivingRole::None;
}

void ADrivingPlayerController::SetSharedVehicle(ACoopVehicle* Vehicle)
{
    if (!HasAuthority()) return;
    RefreshRoleBinding();
    if (SharedVehicle == Vehicle) return;
    ClearDrivingInput();
    SharedVehicle = Vehicle;
    OnRep_SharedVehicle();
    HandleRoleAssignmentChanged();
    ForceNetUpdate();
}

void ADrivingPlayerController::ClearDrivingInput()
{
    if (!HasAuthority()) return;
    if (IsValid(SharedVehicle))
    {
        if (CanDriveAs(AppliedRole, EDrivingRole::Pedals))
        {
            SharedVehicle->SetThrottle(0.f);
            SharedVehicle->SetBrake(0.f);
        }
        if (CanDriveAs(AppliedRole, EDrivingRole::Steering)) SharedVehicle->SetSteering(0.f);
    }
    AppliedRole = EDrivingRole::None;
    BrakeState = FBrakeTapState();
    GearState = FGearPatternState();
    GearProgress.Reset();
    GearFeedback.Reset();
    LastDrivingPacket = -1.0;
}

void ADrivingPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (BoundRoleComponent.IsValid()) BoundRoleComponent->OnAssignmentChanged.RemoveAll(this);
    ClearDrivingInput();
    Super::EndPlay(EndPlayReason);
}

void ADrivingPlayerController::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    const EDrivingRole DrivingRole = GetDrivingRole();
    if (HasAuthority())
    {
        if (AppliedRole != DrivingRole)
        {
            ClearDrivingInput();
            AppliedRole = DrivingRole;
        }
        const double Now = GetWorld()->GetTimeSeconds();
        if (IsValid(SharedVehicle))
        {
            if (LastDrivingPacket < 0.0 || Now - LastDrivingPacket > 0.5)
            {
                if (CanDriveAs(DrivingRole, EDrivingRole::Pedals))
                {
                    SharedVehicle->SetThrottle(0.f);
                    BrakeState = FBrakeTapState();
                }
                if (CanDriveAs(DrivingRole, EDrivingRole::Steering)) SharedVehicle->SetSteering(0.f);
            }
            if (CanDriveAs(DrivingRole, EDrivingRole::Pedals))
            {
                BrakeState.Decay(DeltaTime, BrakeDecayPerSecond);
                SharedVehicle->SetBrake(BrakeState.Pressure);
            }
        }
        if (GearState.Expire(Now, GearInputTimeout))
        {
            GearProgress.Reset();
            GearFeedback = TEXT("시간 초과! 새 패턴에 도전하세요");
            RandomizeGearPatterns();
        }
    }

}

void ADrivingPlayerController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    const EDrivingRole DrivingRole = GetDrivingRole();
    if (!IsLocalController()) return;
    if (IsValid(SharedVehicle) && GetViewTarget() != SharedVehicle) SetViewTarget(SharedVehicle);
    if (IsValid(SharedVehicle) && SharedVehicle->IsDrivingDisabled()) return;

    const bool bThrottle = CanDriveAs(DrivingRole, EDrivingRole::Pedals) && IsInputKeyDown(EKeys::W);
    const float Steering = CanDriveAs(DrivingRole, EDrivingRole::Steering)
        ? (IsInputKeyDown(EKeys::D) ? 1.f : 0.f) - (IsInputKeyDown(EKeys::A) ? 1.f : 0.f) : 0.f;
    InputSendElapsed += DeltaTime;
    if (InputSendElapsed >= 0.1f || bThrottle != bPreviousThrottle || Steering != PreviousSteering)
    {
        ServerDrivingState(bThrottle, Steering);
        InputSendElapsed = 0.f;
        bPreviousThrottle = bThrottle;
        PreviousSteering = Steering;
    }
    if (CanDriveAs(DrivingRole, EDrivingRole::Pedals) && WasInputKeyJustPressed(EKeys::SpaceBar)) ServerBrakeTap();
    if (CanDriveAs(DrivingRole, EDrivingRole::Gear))
    {
        if (WasInputKeyJustPressed(EKeys::Up)) ServerGearArrow(EGearArrow::Up, PatternRevision);
        if (WasInputKeyJustPressed(EKeys::Down)) ServerGearArrow(EGearArrow::Down, PatternRevision);
        if (WasInputKeyJustPressed(EKeys::Left)) ServerGearArrow(EGearArrow::Left, PatternRevision);
        if (WasInputKeyJustPressed(EKeys::Right)) ServerGearArrow(EGearArrow::Right, PatternRevision);
    }
}

void ADrivingPlayerController::ServerDrivingState_Implementation(bool bThrottle, float Steering)
{
    const EDrivingRole DrivingRole = GetDrivingRole();
    if (!IsValid(SharedVehicle) || SharedVehicle->IsDrivingDisabled()) return;
    if (AppliedRole != DrivingRole)
    {
        ClearDrivingInput();
        AppliedRole = DrivingRole;
    }
    LastDrivingPacket = GetWorld()->GetTimeSeconds();
    if (CanDriveAs(DrivingRole, EDrivingRole::Pedals)) SharedVehicle->SetThrottle(bThrottle ? 1.f : 0.f);
    if (CanDriveAs(DrivingRole, EDrivingRole::Steering) && FMath::IsFinite(Steering))
        SharedVehicle->SetSteering(FMath::Clamp(Steering, -1.f, 1.f));
}

void ADrivingPlayerController::ServerBrakeTap_Implementation()
{
    const EDrivingRole DrivingRole = GetDrivingRole();
    if (!CanDriveAs(DrivingRole, EDrivingRole::Pedals) || !IsValid(SharedVehicle) || SharedVehicle->IsDrivingDisabled()) return;
    if (AppliedRole != DrivingRole)
    {
        ClearDrivingInput();
        AppliedRole = DrivingRole;
    }
    BrakeState.Tap(GetWorld()->GetTimeSeconds(), BrakeTapWindow, BrakeGainPerTap);
    SharedVehicle->SetBrake(BrakeState.Pressure);
}

void ADrivingPlayerController::ServerGearArrow_Implementation(EGearArrow Arrow, uint32 ExpectedRevision)
{
    const EDrivingRole DrivingRole = GetDrivingRole();
    if (!CanDriveAs(DrivingRole, EDrivingRole::Gear) || !IsValid(SharedVehicle)
        || SharedVehicle->IsDrivingDisabled()
        || static_cast<uint8>(Arrow) > static_cast<uint8>(EGearArrow::Right)) return;
    if (AppliedRole != DrivingRole)
    {
        ClearDrivingInput();
        AppliedRole = DrivingRole;
    }
    if (ExpectedRevision != PatternRevision) return;
    if (GearState.Expire(GetWorld()->GetTimeSeconds(), GearInputTimeout))
    {
        GearFeedback = TEXT("시간 초과! 새 패턴에 도전하세요");
        RandomizeGearPatterns();
        return;
    }
    const int32 Result = GearState.Push(Arrow, GetWorld()->GetTimeSeconds(), GearInputTimeout,
        ShiftUpPattern, ShiftDownPattern, ReversePattern);
    GearProgress = GearState.Entered;
    if (Result == 1 || Result == -1 || Result == 3)
    {
        const int32 Before = SharedVehicle->GetSelectedGear();
        const int32 Target = Result == 3 ? (Before < 0 ? 1 : -1) : Before + Result;
        SharedVehicle->ChangeGear(Target);
        GearFeedback = Before == SharedVehicle->GetSelectedGear()
            ? TEXT("속도와 기어를 확인하세요")
            : SharedVehicle->GetSelectedGear() < 0 ? TEXT("후진 기어! W로 후진하세요") : TEXT("변속 성공!");
    }
    else GearFeedback = Result == 2 ? TEXT("앗! 다시 입력하세요") : TEXT("");
    if (Result != 0) RandomizeGearPatterns();
    ForceNetUpdate();
}

void ADrivingPlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ADrivingPlayerController, SharedVehicle);
    DOREPLIFETIME(ADrivingPlayerController, ShiftUpPattern);
    DOREPLIFETIME(ADrivingPlayerController, ShiftDownPattern);
    DOREPLIFETIME(ADrivingPlayerController, ReversePattern);
    DOREPLIFETIME(ADrivingPlayerController, PatternRevision);
    DOREPLIFETIME(ADrivingPlayerController, GearProgress);
    DOREPLIFETIME(ADrivingPlayerController, GearFeedback);
}

void ADrivingPlayerController::RandomizeGearPatterns()
{
    if (!HasAuthority() || !IsValid(SharedVehicle)) return;
    TArray<EGearArrow> Starts = { EGearArrow::Up, EGearArrow::Down, EGearArrow::Left, EGearArrow::Right };
    for (int32 Index = Starts.Num() - 1; Index > 0; --Index)
        Starts.Swap(Index, FMath::RandRange(0, Index));
    const int32 Length = FGearPatternState::UpshiftLength(SharedVehicle->GetSelectedGear(), SharedVehicle->GetMaxForwardGear());
    FGearPatternState::RollPattern(ShiftUpPattern, Starts[0], Length);
    FGearPatternState::RollPattern(ShiftDownPattern, Starts[1], 4);
    FGearPatternState::RollPattern(ReversePattern, Starts[2], 4);
    GearState = FGearPatternState();
    GearProgress.Reset();
    ++PatternRevision;
    ForceNetUpdate();
}
