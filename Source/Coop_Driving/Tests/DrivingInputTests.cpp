#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Vehicle/DrivingInputRules.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCoopLaunchTest, "CoopDriving.Input.HighGearLaunch",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCoopLaunchTest::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("Reverse launch"), GetLaunchThrottleScale(-1, 0.f), 1.f);
    TestEqual(TEXT("First gear launch"), GetLaunchThrottleScale(1, 0.f), 1.f);
    TestEqual(TEXT("Second gear launch"), GetLaunchThrottleScale(2, 0.f), 0.25f);
    TestEqual(TEXT("Third gear launch"), GetLaunchThrottleScale(3, 0.f), 0.f);
    TestEqual(TEXT("Fourth gear launch"), GetLaunchThrottleScale(4, 0.f), 0.f);
    TestEqual(TEXT("Rollback cannot release the limit"), GetLaunchThrottleScale(4, -50.f), 0.f);
    TestEqual(TEXT("Second recovers"), GetLaunchThrottleScale(2, 15.f), 1.f);
    TestEqual(TEXT("Third ramps up"), GetLaunchThrottleScale(3, 20.f), 0.5f);
    TestEqual(TEXT("Third recovers"), GetLaunchThrottleScale(3, 30.f), 1.f);
    TestEqual(TEXT("Fourth ramps up"), GetLaunchThrottleScale(4, 35.f), 0.5f);
    TestEqual(TEXT("Fourth recovers"), GetLaunchThrottleScale(4, 50.f), 1.f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCoopBrakeTapTest, "CoopDriving.Input.BrakeRequiresRepeatedTaps",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCoopBrakeTapTest::RunTest(const FString& Parameters)
{
    FBrakeTapState Brake;
    Brake.Tap(0.0, 0.6f, 0.35f);
    TestEqual(TEXT("A single press does not brake"), Brake.Pressure, 0.f);
    Brake.Tap(0.2, 0.6f, 0.35f);
    TestEqual(TEXT("Second tap builds pressure"), Brake.Pressure, 0.35f);
    Brake.Tap(0.21, 0.6f, 0.35f);
    TestEqual(TEXT("Duplicate packet cannot add pressure"), Brake.Pressure, 0.35f);
    Brake.Tap(0.4, 0.6f, 0.35f);
    Brake.Tap(0.6, 0.6f, 0.35f);
    TestEqual(TEXT("Pressure is capped"), Brake.Pressure, 1.f);
    Brake.Decay(2.f, 0.6f);
    TestEqual(TEXT("Holding/stopping taps releases brake"), Brake.Pressure, 0.f);
    Brake.Tap(3.0, 0.6f, 0.35f);
    TestEqual(TEXT("A late tap only primes a new series"), Brake.Pressure, 0.f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProgressiveGearPatternTest, "CoopDriving.Input.ProgressiveGears",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FProgressiveGearPatternTest::RunTest(const FString& Parameters)
{
    const int32 Expected[] = { 4, 4, 4, 6, 8, 0 };
    TArray<EGearArrow> Up, Down, Reverse;
    for (int32 Gear = -1; Gear <= 4; ++Gear)
    {
        const int32 Length = FGearPatternState::UpshiftLength(Gear, 4);
        TestEqual(TEXT("Upshift length follows selected gear"), Length, Expected[Gear + 1]);
        FGearPatternState::RollPattern(Up, EGearArrow::Up, Length);
        const TArray<EGearArrow> Previous = Up;
        FGearPatternState::RollPattern(Up, EGearArrow::Up, Length);
        FGearPatternState::RollPattern(Down, EGearArrow::Down, 4);
        FGearPatternState::RollPattern(Reverse, EGearArrow::Left, 4);
        TestEqual(TEXT("Generated sequence length"), Up.Num(), Length);
        if (Length) TestTrue(TEXT("Retry replaces the previous pattern"), Up != Previous);
        FGearPatternState State;
        for (int32 Index = 0; Index < Up.Num(); ++Index)
            TestEqual(TEXT("Only last arrow shifts up"), State.Push(Up[Index], Index * 0.5, 2.f, Up, Down, Reverse),
                Index == Length - 1 ? 1 : 0);
        for (int32 Index = 0; Index < 4; ++Index)
            TestEqual(TEXT("Downshift remains available"), State.Push(Down[Index], 5.0 + Index * 0.5, 2.f, Up, Down, Reverse),
                Index == 3 ? -1 : 0);
        for (int32 Index = 0; Index < 4; ++Index)
            TestEqual(TEXT("Reverse remains available"), State.Push(Reverse[Index], 8.0 + Index * 0.5, 2.f, Up, Down, Reverse),
                Index == 3 ? 3 : 0);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCoopGearPatternTest, "CoopDriving.Input.GearPatterns",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCoopGearPatternTest::RunTest(const FString& Parameters)
{
    const TArray<EGearArrow> Up = { EGearArrow::Up, EGearArrow::Right, EGearArrow::Down, EGearArrow::Up };
    const TArray<EGearArrow> Down = { EGearArrow::Down, EGearArrow::Left, EGearArrow::Up, EGearArrow::Down };
    FGearPatternState State;
    for (int32 Index = 0; Index < Up.Num(); ++Index)
        TestEqual(TEXT("Only the complete up pattern shifts"), State.Push(Up[Index], Index * 0.2, 2.f, Up, Down), Index == 3 ? 1 : 0);
    TestTrue(TEXT("Completion clears progress"), State.Entered.IsEmpty());
    for (int32 Index = 0; Index < Down.Num(); ++Index)
        TestEqual(TEXT("Complete down pattern shifts down"), State.Push(Down[Index], 1.0 + Index * 0.2, 2.f, Up, Down), Index == 3 ? -1 : 0);
    State.Push(EGearArrow::Up, 2.0, 2.f, Up, Down);
    TestEqual(TEXT("Wrong arrow rejects pattern"), State.Push(EGearArrow::Left, 2.1, 2.f, Up, Down), 2);
    TestTrue(TEXT("Wrong input clears progress"), State.Entered.IsEmpty());
    State.Push(EGearArrow::Up, 3.0, 2.f, Up, Down);
    TestFalse(TEXT("A timely next key remains valid"), State.Expire(4.9, 2.f));
    TestTrue(TEXT("Idle pattern expires"), State.Expire(5.1, 2.f));
    TestEqual(TEXT("Suffix after timeout cannot shift"), State.Push(EGearArrow::Right, 5.2, 2.f, Up, Down), 2);
    TestEqual(TEXT("Empty patterns cannot shift"), State.Push(EGearArrow::Up, 6.0, 2.f, {}, {}), 2);
    return true;
}

#endif
