#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameFramework/Actor.h"
#include "RoadGrid.generated.h"

class AGimmick;
class ULevelStreamingDynamic;

UCLASS(BlueprintType)
class COOP_DRIVING_API URoadTileSet : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, Category="Tiles") TSoftObjectPtr<UWorld> Start;
    UPROPERTY(EditAnywhere, Category="Tiles") TArray<TSoftObjectPtr<UWorld>> Straight;
    UPROPERTY(EditAnywhere, Category="Tiles") TArray<TSoftObjectPtr<UWorld>> Left;
    UPROPERTY(EditAnywhere, Category="Tiles") TArray<TSoftObjectPtr<UWorld>> Right;
    UPROPERTY(EditAnywhere, Category="Tiles") TSoftObjectPtr<UWorld> Finish;
};

UCLASS()
class COOP_DRIVING_API ARoadGridProp : public AActor
{
    GENERATED_BODY()
public:
    ARoadGridProp();
    virtual void OnConstruction(const FTransform& Transform) override;
    UPROPERTY(EditDefaultsOnly, Category="Prop") TObjectPtr<UStaticMesh> PropMesh;
    UPROPERTY(VisibleAnywhere, Category="Prop") TObjectPtr<UStaticMeshComponent> Body;
};

UCLASS()
class COOP_DRIVING_API AGimmickSpawnPoint : public AActor
{
    GENERATED_BODY()
public:
    AGimmickSpawnPoint();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gimmick") TSubclassOf<AGimmick> GimmickClass;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gimmick", meta=(ClampMin="0", ClampMax="1000"))
    int32 Weight = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gimmick") bool bEnabled = true;
};

UCLASS()
class COOP_DRIVING_API ARoadGridGenerator : public AActor
{
    GENERATED_BODY()
public:
    ARoadGridGenerator();
    virtual void BeginPlay() override;
    UPROPERTY(EditAnywhere, Category="Grid") TObjectPtr<URoadTileSet> TileSet;
    UPROPERTY(EditAnywhere, Category="Grid") FIntPoint GridSize = FIntPoint(5,4);
    UPROPERTY(EditAnywhere, Category="Grid", meta=(ClampMin="2", ClampMax="128")) int32 TileCount = 10;
    UPROPERTY(EditAnywhere, Category="Grid") bool bRandomizeSeed = true;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid") int32 Seed = 41;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Grid") bool bReady = false;

private:
    UPROPERTY(Transient) TArray<TObjectPtr<ULevelStreamingDynamic>> Instances;
    FRandomStream Random;
    FTimerHandle LoadTimer;
    double Deadline = 0;
    void CheckTiles();
    void Fail(const FString& Reason);
};
