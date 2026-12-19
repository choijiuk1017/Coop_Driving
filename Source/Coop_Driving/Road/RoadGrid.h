#pragma once

#include "CoreMinimal.h"
#include "Components/ArrowComponent.h"
#include "Engine/DataAsset.h"
#include "GameFramework/Actor.h"
#include "RoadGrid.generated.h"

class AGimmick;

UCLASS(ClassGroup=(Road), meta=(BlueprintSpawnableComponent))
class COOP_DRIVING_API URoadGimmickPoint : public UArrowComponent
{
    GENERATED_BODY()
public:
    URoadGimmickPoint();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gimmick") TSubclassOf<AGimmick> GimmickClass;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gimmick", meta=(ClampMin="0", ClampMax="1000"))
    int32 Weight = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gimmick") bool bEnabled = true;
};

UCLASS(Abstract, Blueprintable)
class COOP_DRIVING_API ARoadTile : public AActor
{
    GENERATED_BODY()
public:
    ARoadTile();
    URoadGimmickPoint* ChoosePoint(FRandomStream& Random) const;
};

UCLASS(BlueprintType)
class COOP_DRIVING_API URoadTileSet : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, Category="Tiles") TSubclassOf<ARoadTile> StartTile;
    UPROPERTY(EditAnywhere, Category="Tiles") TArray<TSubclassOf<ARoadTile>> StraightTiles;
    UPROPERTY(EditAnywhere, Category="Tiles") TArray<TSubclassOf<ARoadTile>> LeftTiles;
    UPROPERTY(EditAnywhere, Category="Tiles") TArray<TSubclassOf<ARoadTile>> RightTiles;
    UPROPERTY(EditAnywhere, Category="Tiles") TSubclassOf<ARoadTile> FinishTile;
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
    UPROPERTY(Transient) TArray<TObjectPtr<ARoadTile>> Instances;
};
