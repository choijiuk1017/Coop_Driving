#if WITH_DEV_AUTOMATION_TESTS
#include "Road/GridRoute.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridRouteTest, "CoopDriving.RoadGrid.Connections",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGridRouteTest::RunTest(const FString& Parameters)
{
    using namespace GridRoute;
    TArray<FTile> Tiles;
    TSet<FIntPoint> Ends;
    for (int32 Seed = 0; Seed < 1000; ++Seed)
    {
        FRandomStream Stream(Seed);
        if (!Generate({5,4}, 10, Stream, Tiles) || Tiles.Num() != 10) return false;
        TSet<FIntPoint> Seen;
        FVector PreviousExit = FVector::ZeroVector;
        for (int32 I = 0; I < Tiles.Num(); ++I)
        {
            const auto& Tile = Tiles[I];
            if (Seen.Contains(Tile.Cell) || Tile.Cell.X < 0 || Tile.Cell.X >= 5 ||
                Tile.Cell.Y < 0 || Tile.Cell.Y >= 4) return false;
            Seen.Add(Tile.Cell);
            if ((Tile.Shape == EShape::Start) != (I == 0) ||
                (Tile.Shape == EShape::Finish) != (I == 9)) return false;
            const FTransform Pose(FRotator(0, Tile.Yaw, 0), FVector(Tile.Cell.X, Tile.Cell.Y, 0) * CellSize);
            if (I && !PreviousExit.Equals(Pose.TransformPosition(FVector(-8000,0,0)), 0.01))
                return false;
            PreviousExit = Pose.TransformPosition(Tile.Shape == EShape::Left ? FVector(0,-8000,0) :
                Tile.Shape == EShape::Right ? FVector(0,8000,0) : FVector(8000,0,0));
        }
        Ends.Add(Tiles.Last().Cell);
    }
    TestTrue(TEXT("Variable destination"), Ends.Num() > 1);
    FRandomStream Stream(1);
    TestFalse(TEXT("Reject oversize paths"), Generate({5,4}, 21, Stream, Tiles));
    return true;
}
#endif
