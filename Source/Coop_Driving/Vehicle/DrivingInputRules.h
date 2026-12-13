#pragma once

#include "CoreMinimal.h"
#include "DrivingInputRules.generated.h"

UENUM(BlueprintType)
enum class EGearArrow : uint8
{
    Up,
    Down,
    Left,
    Right
};

// Signed road speed keeps wheelspin, sideways slides and rollback from unlocking high gears.
inline float GetLaunchThrottleScale(int32 Gear, float ForwardKmh)
{
    switch (Gear)
    {
    case 2: return 0.25f + 0.75f * FMath::Clamp(ForwardKmh / 15.f, 0.f, 1.f);
    case 3: return FMath::Clamp((ForwardKmh - 10.f) / 20.f, 0.f, 1.f);
    case 4: return FMath::Clamp((ForwardKmh - 20.f) / 30.f, 0.f, 1.f);
    default: return 1.f;
    }
}

// Server-owned state: first tap primes the brake, repeated taps build pressure.
struct FBrakeTapState
{
    float Pressure = 0.f;
    double LastTapTime = -1.0;

    void Tap(double Now, float Window, float Gain)
    {
        if (LastTapTime >= 0.0 && Now - LastTapTime < 0.06) return;
        if (LastTapTime >= 0.0 && Now - LastTapTime <= Window)
            Pressure = FMath::Clamp(Pressure + Gain, 0.f, 1.f);
        LastTapTime = Now;
    }

    void Decay(float DeltaSeconds, float Rate)
    {
        Pressure = FMath::Max(0.f, Pressure - FMath::Max(0.f, DeltaSeconds) * Rate);
    }
};

struct FGearPatternState
{
    TArray<EGearArrow> Entered;
    double LastInputTime = -1.0;

    static int32 UpshiftLength(int32 CurrentGear, int32 MaxGear)
    {
        if (CurrentGear >= MaxGear) return 0;
        return 4 + 2 * FMath::Clamp(CurrentGear - 1, 0, 2);
    }

    static void RollPattern(TArray<EGearArrow>& Pattern, EGearArrow First, int32 Length)
    {
        TArray<EGearArrow> Previous = MoveTemp(Pattern);
        Pattern.Reset(Length);
        if (Length == 0) return;
        Pattern.Add(First);
        for (int32 Step = 1; Step < Length; ++Step)
            Pattern.Add(static_cast<EGearArrow>(FMath::RandRange(0, 3)));
        if (Pattern == Previous)
            Pattern.Last() = static_cast<EGearArrow>((static_cast<uint8>(Pattern.Last()) + 1) % 4);
    }

    bool Expire(double Now, float Timeout)
    {
        if (!Entered.IsEmpty() && Now - LastInputTime > Timeout)
        {
            Entered.Reset();
            return true;
        }
        return false;
    }

    static bool IsPrefix(const TArray<EGearArrow>& Input, const TArray<EGearArrow>& Pattern)
    {
        if (Pattern.IsEmpty() || Input.Num() > Pattern.Num()) return false;
        for (int32 Index = 0; Index < Input.Num(); ++Index)
            if (Input[Index] != Pattern[Index]) return false;
        return true;
    }

    // 1/-1: shift, 3: reverse/drive toggle, 0: pending, 2: incorrect input.
    int32 Push(EGearArrow Arrow, double Now, float Timeout,
        const TArray<EGearArrow>& Up, const TArray<EGearArrow>& Down,
        const TArray<EGearArrow>& Reverse = {})
    {
        Expire(Now, Timeout);
        LastInputTime = Now;
        Entered.Add(Arrow);
        const bool bUp = IsPrefix(Entered, Up);
        const bool bDown = IsPrefix(Entered, Down);
        const bool bReverse = IsPrefix(Entered, Reverse);
        const int32 Result = bUp && Entered.Num() == Up.Num() ? 1
            : bDown && Entered.Num() == Down.Num() ? -1
            : bReverse && Entered.Num() == Reverse.Num() ? 3
            : !bUp && !bDown && !bReverse ? 2 : 0;
        if (Result != 0) Entered.Reset();
        return Result;
    }
};
