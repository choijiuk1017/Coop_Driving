#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DrivingHUD.generated.h"

UCLASS()
class COOP_DRIVING_API ADrivingHUD : public AHUD
{
    GENERATED_BODY()
protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    TSharedPtr<class SWidget> Dashboard;
    TWeakObjectPtr<class ULocalPlayer> DashboardPlayer;
    TWeakObjectPtr<class UGameViewportClient> DashboardViewport;
};
