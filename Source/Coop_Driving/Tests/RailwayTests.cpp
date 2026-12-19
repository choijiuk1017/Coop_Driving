#if WITH_DEV_AUTOMATION_TESTS

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Gimmick/RailwayGimmick.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRailwayCycleTest, "CoopDriving.Gimmick.RailwayCycle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRailwayCycleTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
    ON_SCOPE_EXIT { World->DestroyWorld(false); };
    auto* Rail = World->SpawnActor<ARailwayGimmick>();
    if (!TestNotNull(TEXT("Railway"), Rail)) return false;
    auto* Signal = Rail->FindComponentByClass<UPointLightComponent>();
    if (!TestNotNull(TEXT("Signal"), Signal)) return false;
    Rail->bRandomStartTime = false;
    Rail->SetGimmickActive(false);
    Rail->SetGimmickActive(true);
    TestFalse(TEXT("Train starts hidden"), Rail->TrainRoot->IsVisible());
    Rail->Tick(8.1f);
    TestTrue(TEXT("Warning starts"), Rail->Phase == ERailwayPhase::Warning && Signal->IsVisible());
    Rail->Tick(.25f);
    TestFalse(TEXT("Warning flashes"), Signal->IsVisible());
    Rail->Tick(3.15f);
    TestTrue(TEXT("Train and signal visible"), Rail->Phase == ERailwayPhase::Passing &&
        Rail->TrainRoot->IsVisible() && Signal->IsVisible());
    TestTrue(TEXT("Approach"), FMath::IsNearlyEqual(Rail->TrainRoot->GetRelativeLocation().Y, -4500., .1));
    Rail->Tick(1.5f);
    TestTrue(TEXT("Road center"), Rail->TrainRoot->GetRelativeLocation().IsNearlyZero(.1));

    TInlineComponentArray<UInstancedStaticMeshComponent*> Groups(Rail);
    TestFalse(TEXT("Crossing geometry exists"), Groups.IsEmpty());
    for (auto* Group : Groups)
    {
        TestTrue(*Group->GetName(), Group->GetInstanceCount() > 0 &&
            Group->GetCollisionEnabled() == ECollisionEnabled::NoCollision && !Group->GetGenerateOverlapEvents());
    }
    Rail->Tick(2.1f);
    TestTrue(TEXT("Clear again"), Rail->Phase == ERailwayPhase::Safe &&
        !Rail->TrainRoot->IsVisible() && !Signal->IsVisible());
    Rail->Tick(12.f);
    TestTrue(TEXT("Second pass"), Rail->TrainRoot->IsVisible());
    Rail->SetGimmickActive(false);
    TestFalse(TEXT("Disable mid-pass"), Rail->TrainRoot->IsVisible() || Signal->IsVisible());
    return true;
}

#endif
