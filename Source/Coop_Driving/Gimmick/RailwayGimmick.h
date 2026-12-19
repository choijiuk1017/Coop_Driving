#pragma once

#include "CoreMinimal.h"
#include "Gimmick/Gimmick.h"
#include "RailwayGimmick.generated.h"

class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UAudioComponent;

UENUM(BlueprintType)
enum class ERailwayPhase : uint8 { Safe, Warning, Passing };

// Local +X follows the road. The train travels along +Y. All geometry is visual only.
UCLASS()
class COOP_DRIVING_API ARailwayGimmick : public AGimmick
{
    GENERATED_BODY()
public:
    ARailwayGimmick();
    virtual void OnConstruction(const FTransform& Transform) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crossing", meta=(ClampMin="0.1", Units="s"))
    float SafeDuration = 8.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crossing", meta=(ClampMin="0.1", Units="s"))
    float WarningDuration = 3.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crossing", meta=(ClampMin="1", Units="cm/s"))
    float TrainSpeed = 3000.f;
    UPROPERTY(EditAnywhere, Category="Crossing", meta=(ClampMin="1600", ClampMax="16000", Units="cm"))
    float TrackLength = 9000.f;
    UPROPERTY(EditAnywhere, Category="Crossing", meta=(ClampMin="2000", ClampMax="6000", Units="cm"))
    float TrainLength = 3000.f;
    UPROPERTY(EditAnywhere, Category="Crossing") bool bRandomStartTime = true;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Crossing") ERailwayPhase Phase = ERailwayPhase::Safe;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Crossing") TObjectPtr<USceneComponent> TrainRoot;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Crossing") TObjectPtr<UAudioComponent> Bell;

protected:
    virtual void OnActivationChanged() override;
    virtual void UpdateGimmick(float DeltaSeconds) override;

private:
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Steel;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Wood;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Paint;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Trim;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Glass;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Wheels;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Lenses;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lights;
    UPROPERTY() TObjectPtr<UMaterialInterface> Yellow;
    UPROPERTY() TObjectPtr<UMaterialInterface> Red;
    double Elapsed = 0;
    int32 LastPulse = INDEX_NONE;
};
