#include "Vehicle/DrivingHUD.h"
#include "Vehicle/DrivingPlayerController.h"
#include "Vehicle/CoopVehicle.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

void ADrivingHUD::DrawHUD()
{
    Super::DrawHUD();
    const ADrivingPlayerController* PC = Cast<ADrivingPlayerController>(GetOwningPlayerController());
    if (!PC || !Canvas || !GEngine) return;
    const float Scale = FMath::Clamp(Canvas->ClipX / 1000.f, 0.65f, 1.2f);
    DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.7f), 12.f, 12.f, Canvas->ClipX - 24.f, 190.f * Scale);
    TArray<FString> Lines;
    PC->GetDrivingHelp().ParseIntoArrayLines(Lines);
    float Y = 24.f;
    for (const FString& Line : Lines)
    {
        DrawText(Line, FLinearColor::White, 24.f, Y, GEngine->GetSmallFont(), Scale);
        Y += 23.f * Scale;
    }
    if (const ACoopVehicle* Vehicle = PC->GetSharedVehicle())
    {
        const int32 Gear = Vehicle->GetSelectedGear();
        const FString GearLabel = Gear < 0 ? TEXT("R") : Gear == 0 ? TEXT("N") : FString::FromInt(Gear);
        const float LaunchScale = Vehicle->IsDrivingDisabled() ? 1.f : Vehicle->GetLaunchThrottleScale();
        const TCHAR* Hint = LaunchScale <= 0.f ? TEXT(" | NO DRIVE - SHIFT DOWN")
            : LaunchScale < 1.f ? TEXT(" | LOW POWER - SHIFT DOWN") : TEXT("");
        DrawText(FString::Printf(TEXT("Gear: %s | %.0f km/h | Brake: %.0f%%%s"),
            *GearLabel, Vehicle->GetVelocity().Size2D() * 0.036, Vehicle->GetBrakePressure() * 100.f, Hint),
            LaunchScale < 1.f ? FLinearColor(1.f, 0.45f, 0.1f) : FLinearColor::Yellow,
            24.f, Y + 6.f, GEngine->GetSmallFont(), Scale);
    }
    else DrawText(TEXT("Waiting for shared vehicle..."), FLinearColor::Yellow, 24.f, Y + 6.f);
}
