#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "CoopCharacterMovementComponent.generated.h"

UCLASS()
class COOP_DRIVING_API UCoopCharacterMovementComponent : public UCharacterMovementComponent
{
    GENERATED_BODY()
public:
    // MaxWalkSpeed remains the walking speed; this is the speed while Shift is held.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character Movement: Walking", meta = (ClampMin = "0", Units = "cm/s"))
    float SprintSpeed = 600.f;

    bool bWantsToSprint = false;

    virtual float GetMaxSpeed() const override;
    virtual void UpdateFromCompressedFlags(uint8 Flags) override;
    virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
};
