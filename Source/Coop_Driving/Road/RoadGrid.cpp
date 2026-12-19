#include "Road/RoadGrid.h"
#include "Road/GridRoute.h"
#include "Components/ArrowComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameMode/DrivingGameMode.h"
#include "Gimmick/Gimmick.h"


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

URoadGimmickPoint::URoadGimmickPoint()
{
    ArrowColor = FColor::Orange;
    ArrowSize = 3.f;
    SetHiddenInGame(true);
}

ARoadTile::ARoadTile()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("TileOrigin")));
#if WITH_EDITORONLY_DATA
    auto* Bounds = CreateEditorOnlyDefaultSubobject<UBoxComponent>(TEXT("GridBounds"));
    if (Bounds)
    {
        Bounds->SetupAttachment(RootComponent);
        Bounds->SetBoxExtent(FVector(GridRoute::CellSize / 2, GridRoute::CellSize / 2, 10));
        Bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Bounds->SetGenerateOverlapEvents(false);
        Bounds->ShapeColor = FColor::Cyan;
        Bounds->SetHiddenInGame(true);
    }
#endif
}

URoadGimmickPoint* ARoadTile::ChoosePoint(FRandomStream& Random) const
{
    TInlineComponentArray<URoadGimmickPoint*> Points(this);
    // Component registration order can change across editor sessions.
    Points.Sort([](const URoadGimmickPoint& A, const URoadGimmickPoint& B)
    {
        return A.GetFName().LexicalLess(B.GetFName());
    });
    URoadGimmickPoint* Selected = nullptr;
    int32 Total = 0;
    for (auto* Point : Points)
    {
        if (!Point->bEnabled || Point->Weight <= 0 || !Point->GimmickClass ||
            Point->GimmickClass->HasAnyClassFlags(CLASS_Abstract)) continue;
        const int32 Weight = FMath::Min(Point->Weight, 1000);
        Total += Weight;
        if (Random.RandRange(1, Total) <= Weight) Selected = Point;
    }
    return Selected;
}

void ARoadGridGenerator::BeginPlay()
{
    Super::BeginPlay();
    if (GetNetMode() != NM_Standalone) return;
    if (bRandomizeSeed) Seed = FMath::Rand();
    FRandomStream Random(Seed);
    TArray<GridRoute::FTile> Route;
    if (!TileSet || !GridRoute::Generate(GridSize, TileCount, Random, Route))
    {
        UE_LOG(LogTemp, Error, TEXT("[RoadGrid] Seed=%d: missing TileSet or invalid/unreachable length"), Seed);
        return;
    }

    FActorSpawnParameters Params;
    Params.Owner = this;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const FRotator Base(0, GetActorRotation().Yaw, 0);
    for (const auto& Tile : Route)
    {
        TSubclassOf<ARoadTile> Class;
        const TArray<TSubclassOf<ARoadTile>>* Options = nullptr;
        switch (Tile.Shape)
        {
        case GridRoute::EShape::Start: Class = TileSet->StartTile; break;
        case GridRoute::EShape::Finish: Class = TileSet->FinishTile; break;
        case GridRoute::EShape::Straight: Options = &TileSet->StraightTiles; break;
        case GridRoute::EShape::Left: Options = &TileSet->LeftTiles; break;
        case GridRoute::EShape::Right: Options = &TileSet->RightTiles; break;
        }
        if (Options && !Options->IsEmpty())
            Class = (*Options)[Random.RandRange(0, Options->Num()-1)];
        const FVector Offset = FVector(Tile.Cell.X, Tile.Cell.Y, 0) * GridRoute::CellSize;
        auto* Instance = Class ? GetWorld()->SpawnActor<ARoadTile>(Class, GetActorLocation() +
            Base.RotateVector(Offset), FRotator(0, Base.Yaw + Tile.Yaw, 0), Params) : nullptr;
        if (!Instance)
        {
            UE_LOG(LogTemp, Error, TEXT("[RoadGrid] Seed=%d: cannot spawn tile %d at %s"), Seed,
                Instances.Num(), *Tile.Cell.ToString());
            for (ARoadTile* SpawnedTile : Instances) SpawnedTile->Destroy();
            Instances.Reset();
            return;
        }
        Instances.Add(Instance);
        UE_LOG(LogTemp, Log, TEXT("[RoadGrid] %d %s %s yaw=%d"), Instances.Num()-1,
            *Tile.Cell.ToString(), *Class->GetName(), Tile.Yaw);
    }

    int32 Spawned = 0;
    for (int32 Index = 1; Index < Instances.Num()-1; ++Index)
    {
        auto* Selected = Instances[Index]->ChoosePoint(Random);
        if (!Selected) continue;
        Params.Owner = Instances[Index];
        if (GetWorld()->SpawnActor<AGimmick>(Selected->GimmickClass, Selected->GetComponentTransform(), Params))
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
