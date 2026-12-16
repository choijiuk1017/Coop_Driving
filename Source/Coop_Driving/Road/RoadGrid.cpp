#include "Road/RoadGrid.h"
#include "Road/GridRoute.h"
#include "Components/ArrowComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Level.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/World.h"
#include "GameMode/DrivingGameMode.h"
#include "Gimmick/Gimmick.h"
#include "TimerManager.h"

ARoadGridProp::ARoadGridProp()
{
    Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
    SetRootComponent(Body);
}

void ARoadGridProp::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    Body->SetStaticMesh(PropMesh);
}

AGimmickSpawnPoint::AGimmickSpawnPoint()
{
    auto* Arrow = CreateDefaultSubobject<UArrowComponent>(TEXT("Direction"));
    SetRootComponent(Arrow);
    Arrow->ArrowColor = FColor::Orange;
    Arrow->ArrowSize = 3.f;
    Arrow->SetHiddenInGame(true);
}

ARoadGridGenerator::ARoadGridGenerator()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("GridOrigin")));
}

void ARoadGridGenerator::BeginPlay()
{
    Super::BeginPlay();
    if (GetNetMode() != NM_Standalone) return;
    if (bRandomizeSeed) Seed = FMath::Rand();
    Random.Initialize(Seed);
    TArray<GridRoute::FTile> Route;
    if (!TileSet || !GridRoute::Generate(GridSize, TileCount, Random, Route))
    {
        Fail(TEXT("Missing TileSet or invalid/unreachable grid length"));
        return;
    }

    const FRotator Base(0, GetActorRotation().Yaw, 0);
    for (const auto& Tile : Route)
    {
        TSoftObjectPtr<UWorld> Map;
        const TArray<TSoftObjectPtr<UWorld>>* Options = nullptr;
        switch (Tile.Shape)
        {
        case GridRoute::EShape::Start: Map = TileSet->Start; break;
        case GridRoute::EShape::Finish: Map = TileSet->Finish; break;
        case GridRoute::EShape::Straight: Options = &TileSet->Straight; break;
        case GridRoute::EShape::Left: Options = &TileSet->Left; break;
        case GridRoute::EShape::Right: Options = &TileSet->Right; break;
        }
        if (Options && !Options->IsEmpty())
            Map = (*Options)[Random.RandRange(0, Options->Num()-1)];
        const FVector Offset = FVector(Tile.Cell.X, Tile.Cell.Y, 0) * GridRoute::CellSize;
        bool bSuccess = false;
        auto* Instance = ULevelStreamingDynamic::LoadLevelInstanceBySoftObjectPtr(this, Map,
            GetActorLocation() + Base.RotateVector(Offset), FRotator(0, Base.Yaw + Tile.Yaw, 0), bSuccess);
        if (!Instance || !bSuccess)
        {
            Fail(FString::Printf(TEXT("Cannot load tile %d: %s"), Instances.Num(), *Map.ToString()));
            return;
        }
        Instances.Add(Instance);
        UE_LOG(LogTemp, Log, TEXT("[RoadGrid] %d %s %s yaw=%d"), Instances.Num()-1,
            *Tile.Cell.ToString(), *Map.GetAssetName(), Tile.Yaw);
    }
    Deadline = GetWorld()->GetTimeSeconds() + 60;
    GetWorldTimerManager().SetTimer(LoadTimer, this, &ThisClass::CheckTiles, 0.05f, true);
}

void ARoadGridGenerator::Fail(const FString& Reason)
{
    GetWorldTimerManager().ClearTimer(LoadTimer);
    for (ULevelStreamingDynamic* Instance : Instances) Instance->SetIsRequestingUnloadAndRemoval(true);
    UE_LOG(LogTemp, Error, TEXT("[RoadGrid] Seed=%d: %s"), Seed, *Reason);
}

void ARoadGridGenerator::CheckTiles()
{
    for (ULevelStreamingDynamic* Instance : Instances)
    {
        if (Instance->IsLevelVisible()) continue;
        if (Instance->GetLevelStreamingState() == ELevelStreamingState::FailedToLoad ||
            GetWorld()->GetTimeSeconds() > Deadline)
            Fail(Instance->GetWorldAssetPackageName());
        return;
    }
    GetWorldTimerManager().ClearTimer(LoadTimer);
    int32 Spawned = 0;
    // Sample one weighted point per level instance. Never pool repeated copies of the same map.
    for (int32 Index = 1; Index < Instances.Num()-1; ++Index)
    {
        AGimmickSpawnPoint* Selected = nullptr;
        int32 Total = 0;
        for (AActor* Actor : Instances[Index]->GetLoadedLevel()->Actors)
        {
            auto* Point = Cast<AGimmickSpawnPoint>(Actor);
            if (!IsValid(Point) || !Point->bEnabled || Point->Weight <= 0 ||
                !Point->GimmickClass || Point->GimmickClass->HasAnyClassFlags(CLASS_Abstract)) continue;
            const int32 Weight = FMath::Min(Point->Weight, 1000);
            Total += Weight;
            if (Random.RandRange(1, Total) <= Weight) Selected = Point;
        }
        if (!Selected) continue;
        FActorSpawnParameters Params;
        Params.OverrideLevel = Selected->GetLevel();
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        if (GetWorld()->SpawnActor<AGimmick>(Selected->GimmickClass, Selected->GetActorTransform(), Params))
        {
            ++Spawned;
            UE_LOG(LogTemp, Log, TEXT("[RoadGrid] Tile %d spawned %s"), Index, *Selected->GimmickClass->GetName());
        }
        else UE_LOG(LogTemp, Warning, TEXT("[RoadGrid] Spawn failed on tile %d"), Index);
    }
    bReady = true;
    UE_LOG(LogTemp, Log, TEXT("[RoadGrid] Ready seed=%d tiles=%d gimmicks=%d"), Seed, Instances.Num(), Spawned);
    if (auto* Mode = GetWorld()->GetAuthGameMode<ADrivingGameMode>()) Mode->OnRoadGridReady();
}
