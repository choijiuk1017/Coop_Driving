// Fill out your copyright notice in the Description page of Project Settings.


#include "Vehicle/CoopVehicle.h"
#include "Vehicle/DrivingInputRules.h"
#include "ChaosVehicleMovementComponent.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Net/UnrealNetwork.h"
#include "Components/StaticMeshComponent.h"
#include "Vehicle/PhysicsCargo.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"

ACoopVehicle::ACoopVehicle()
{
	PrimaryActorTick.bCanEverTick = false;

	bReplicates = true;
	bAlwaysRelevant = true; // Empty player pawns stay at spawn while the vehicle moves away.
	SetReplicateMovement(true);
	AutoPossessPlayer = EAutoReceiveInput::Disabled;
	AutoPossessAI = EAutoPossessAI::Disabled;

    // Set the component defaults before Chaos builds its physics state. BP_TestVehicle
    // uses 30.4771 cm wheels and 7000 rpm: 25 / 50 / 80 / 120 km/h, reverse 15.
    if (auto* Movement = Cast<UChaosWheeledVehicleMovementComponent>(GetVehicleMovementComponent()))
    {
        auto& Transmission = Movement->TransmissionSetup;
        Transmission.bUseAutomaticGears = false;
        Transmission.bUseAutoReverse = false;
        Transmission.FinalRatio = 8.043f;
        Transmission.ForwardGearRatios = { 4.f, 2.f, 1.25f, 5.f / 6.f };
        Transmission.ReverseGearRatios = { 20.f / 3.f };
    }

    CargoDeck = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CargoDeck"));
    CargoDeck->SetupAttachment(GetMesh());
    static ConstructorHelpers::FObjectFinder<UStaticMesh> DeckMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    CargoDeck->SetStaticMesh(DeckMesh.Object);
    CargoDeck->SetRelativeLocation(FVector(-140.f, 0.f, 110.f));
    CargoDeck->SetRelativeScale3D(FVector(1.6f, 1.6f, 0.12f));
    CargoDeck->SetCollisionProfileName(TEXT("BlockAll"));
    CargoDeck->BodyInstance.bAutoWeld = true;
    CargoClass = APhysicsCargo::StaticClass();
}

void ACoopVehicle::BeginPlay()
{
    Super::BeginPlay();

    if (!HasAuthority())
    {
        return;
    }

    UChaosVehicleMovementComponent* Movement = GetVehicleMovementComponent();

    if (Movement)
    {
        Movement->SetRequiresControllerForInputs(false);
        Movement->SetUseAutomaticGears(false);
        Movement->bReverseAsBrake = false;
        Movement->bThrottleAsBrake = false;
        Movement->SetThrottleInput(0.f);
        Movement->SetBrakeInput(0.f);
        Movement->SetHandbrakeInput(false);
        ChangeGear(1);
    }
    if (bSpawnCargo && CargoClass)
    {
        for (int32 Index = 0; Index < FMath::Clamp(CargoCount, 0, 12); ++Index)
        {
            const FVector Offset(-30.f + (Index % 2) * 60.f, -30.f + ((Index / 2) % 2) * 60.f,
                32.f + (Index / 4) * 48.f);
            const FVector Location = CargoDeck->GetComponentLocation() + CargoDeck->GetComponentQuat().RotateVector(Offset);
            FActorSpawnParameters Params;
            Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
            APhysicsCargo* Cargo = GetWorld()->SpawnActor<APhysicsCargo>(CargoClass, Location, CargoDeck->GetComponentRotation(), Params);
            if (Cargo) Cargo->Body->SetPhysicsLinearVelocity(GetVelocity());
            else UE_LOG(LogTemp, Warning, TEXT("[Cargo] Box %d blocked. Adjust CargoDeck position in the vehicle BP."), Index);
        }
    }
}

float ACoopVehicle::GetLaunchThrottleScale() const
{
    const float ForwardKmh = FVector::DotProduct(GetVelocity(), GetActorForwardVector()) * 0.036;
    return ::GetLaunchThrottleScale(SelectedGear, ForwardKmh);
}

void ACoopVehicle::SetThrottle(float Value)
{
	if (!HasAuthority() || bDrivingDisabled) return;

    RequestedThrottle = FMath::Clamp(Value, 0.f, 1.f);
    GetVehicleMovementComponent()->SetThrottleInput(RequestedThrottle * GetLaunchThrottleScale());
}

void ACoopVehicle::SetBrake(float Value)
{
	if (!HasAuthority() || bDrivingDisabled) return;

	BrakePressure = FMath::Clamp(Value, 0.f, 1.f);
	GetVehicleMovementComponent()->SetBrakeInput(BrakePressure);
}

void ACoopVehicle::SetSteering(float Value)
{
	if (!HasAuthority() || bDrivingDisabled) return;

	GetVehicleMovementComponent()->SetSteeringInput(FMath::Clamp(Value, -1.f, 1.f));
}

int32 ACoopVehicle::GetMaxForwardGear() const
{
    const auto* Movement = Cast<UChaosWheeledVehicleMovementComponent>(GetVehicleMovementComponent());
    return Movement ? Movement->TransmissionSetup.ForwardGearRatios.Num() : 0;
}

void ACoopVehicle::ChangeGear(int32 Gear)
{
	if (!HasAuthority() || bDrivingDisabled) return;

	UChaosWheeledVehicleMovementComponent* Movement = Cast<UChaosWheeledVehicleMovementComponent>(GetVehicleMovementComponent());
	if (!Movement) return;
	// cm/s: avoid engaging the opposite direction while travelling faster than 3.6 km/h.
	const float ForwardSpeed = Movement->GetForwardSpeed();
	if ((Gear < 0 && ForwardSpeed > 100.f) || (Gear > 0 && ForwardSpeed < -100.f)) return;
	const int32 MinGear = Movement->TransmissionSetup.ReverseGearRatios.IsEmpty() ? 0 : -1;
	SelectedGear = FMath::Clamp(Gear, MinGear, Movement->TransmissionSetup.ForwardGearRatios.Num());
    // Keep launch torque close to the previous drivetrain in both directions.
    const float TorqueLimit = SelectedGear < 0 ? ReverseTorqueLimit : ForwardTorqueLimit;
    Movement->SetMaxEngineTorque(FMath::Min(Movement->EngineSetup.MaxTorque, TorqueLimit));
	Movement->SetUseAutomaticGears(false);
	Movement->SetTargetGear(SelectedGear, true);
    // Reapply held W immediately, even when the gear operator is a different player.
    SetThrottle(RequestedThrottle);
}

void ACoopVehicle::DisableDriving()
{
    if (!HasAuthority() || bDrivingDisabled) return;
    bDrivingDisabled = true;
    RequestedThrottle = 0.f;
    BrakePressure = 1.f;
    if (UChaosVehicleMovementComponent* Movement = GetVehicleMovementComponent())
    {
        Movement->SetThrottleInput(0.f);
        Movement->SetSteeringInput(0.f);
        Movement->SetBrakeInput(1.f);
        Movement->SetHandbrakeInput(true);
    }
    ForceNetUpdate();
}

void ACoopVehicle::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACoopVehicle, SelectedGear);
    DOREPLIFETIME(ACoopVehicle, BrakePressure);
    DOREPLIFETIME(ACoopVehicle, bDrivingDisabled);
}
