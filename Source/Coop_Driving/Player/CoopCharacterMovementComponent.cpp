#include "Player/CoopCharacterMovementComponent.h"
#include "GameFramework/Character.h"

namespace
{
class FSavedMove_Coop : public FSavedMove_Character
{
public:
    using Super = FSavedMove_Character;
    bool bSavedSprint = false;

    virtual void Clear() override
    {
        Super::Clear();
        bSavedSprint = false;
    }

    virtual uint8 GetCompressedFlags() const override
    {
        return Super::GetCompressedFlags() | (bSavedSprint ? FLAG_Custom_0 : 0);
    }

    virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* Character, float MaxDelta) const override
    {
        if (bSavedSprint != static_cast<const FSavedMove_Coop*>(NewMove.Get())->bSavedSprint) return false;
        return Super::CanCombineWith(NewMove, Character, MaxDelta);
    }

    virtual void SetMoveFor(ACharacter* Character, float InDeltaTime, const FVector& NewAcceleration,
        FNetworkPredictionData_Client_Character& ClientData) override
    {
        Super::SetMoveFor(Character, InDeltaTime, NewAcceleration, ClientData);
        bSavedSprint = CastChecked<UCoopCharacterMovementComponent>(Character->GetCharacterMovement())->bWantsToSprint;
    }

    virtual void PrepMoveFor(ACharacter* Character) override
    {
        Super::PrepMoveFor(Character);
        CastChecked<UCoopCharacterMovementComponent>(Character->GetCharacterMovement())->bWantsToSprint = bSavedSprint;
    }
};

class FNetworkPredictionData_Client_Coop : public FNetworkPredictionData_Client_Character
{
public:
    explicit FNetworkPredictionData_Client_Coop(const UCharacterMovementComponent& Movement)
        : FNetworkPredictionData_Client_Character(Movement) {}

    virtual FSavedMovePtr AllocateNewMove() override { return FSavedMovePtr(new FSavedMove_Coop()); }
};
}

float UCoopCharacterMovementComponent::GetMaxSpeed() const
{
    if (bWantsToSprint && !IsCrouching() && (IsMovingOnGround() || IsFalling()))
        return FMath::Max(MaxWalkSpeed, SprintSpeed);
    return Super::GetMaxSpeed();
}

void UCoopCharacterMovementComponent::UpdateFromCompressedFlags(uint8 Flags)
{
    Super::UpdateFromCompressedFlags(Flags);
    bWantsToSprint = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;
}

FNetworkPredictionData_Client* UCoopCharacterMovementComponent::GetPredictionData_Client() const
{
    if (!ClientPredictionData)
    {
        auto* MutableThis = const_cast<UCoopCharacterMovementComponent*>(this);
        MutableThis->ClientPredictionData = new FNetworkPredictionData_Client_Coop(*this);
    }
    return ClientPredictionData;
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCoopSprintMoveTest, "CoopDriving.Movement.SprintPrediction",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCoopSprintMoveTest::RunTest(const FString& Parameters)
{
    FSavedMove_Coop Walk;
    FSavedMovePtr Sprint(new FSavedMove_Coop());
    static_cast<FSavedMove_Coop*>(Sprint.Get())->bSavedSprint = true;
    TestFalse(TEXT("Walk and sprint moves cannot be combined"), Walk.CanCombineWith(Sprint, nullptr, 1.f));
    TestTrue(TEXT("Sprint is carried in movement flags"),
        (Sprint->GetCompressedFlags() & FSavedMove_Character::FLAG_Custom_0) != 0);

    UCoopCharacterMovementComponent* Movement = NewObject<UCoopCharacterMovementComponent>();
    Movement->MovementMode = MOVE_Walking;
    Movement->MaxWalkSpeed = 250.f;
    Movement->SprintSpeed = 600.f;
    Movement->UpdateFromCompressedFlags(Sprint->GetCompressedFlags());
    TestEqual(TEXT("Server decodes sprint speed"), Movement->GetMaxSpeed(), 600.f);
    Movement->UpdateFromCompressedFlags(Walk.GetCompressedFlags());
    TestEqual(TEXT("Release restores walking speed"), Movement->GetMaxSpeed(), 250.f);
    Sprint->Clear();
    TestFalse(TEXT("Reused moves do not retain sprint"),
        (Sprint->GetCompressedFlags() & FSavedMove_Character::FLAG_Custom_0) != 0);
    return true;
}
#endif
