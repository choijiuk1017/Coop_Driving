#include "Online/LANMenuGameMode.h"
#include "Online/LANSessionSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "CoopLANMenu"
ALANMenuGameMode::ALANMenuGameMode()
{
    PlayerControllerClass = ALANMenuPlayerController::StaticClass();
    DefaultPawnClass = nullptr;
}

void ALANMenuPlayerController::LANConnect()
{
    GetGameInstance()->GetSubsystem<ULANSessionSubsystem>()->ConnectOrHost();
}

void ALANMenuPlayerController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController() || !GetGameInstance()->GetGameViewportClient()) return;
    const TWeakObjectPtr<ULANSessionSubsystem> Service = GetGameInstance()->GetSubsystem<ULANSessionSubsystem>();
    const FString ArtPath = FPaths::ProjectContentDir() / TEXT("TitleArt/Truck.png");
    UTexture2D* Texture = FImageUtils::ImportFileAsTexture2D(ArtPath);
    if (Texture)
    {
        TitleBackground.SetResourceObject(Texture);
        TitleBackground.SetImageSize(FVector2D(Texture->GetSizeX(), Texture->GetSizeY()));
        TitleBackground.DrawAs = ESlateBrushDrawType::Image;
    }
    MenuWidget = SNew(SOverlay)
        + SOverlay::Slot()
        [
            SNew(SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(0.018f, 0.025f, 0.04f, 1.0f))
        ]
        + SOverlay::Slot()
        [
            SNew(SScaleBox)
            .Visibility(Texture ? EVisibility::HitTestInvisible : EVisibility::Collapsed)
            .Clipping(EWidgetClipping::ClipToBounds)
            .Stretch(EStretch::ScaleToFill)
            .VAlign(VAlign_Top)
            [
                SNew(SImage).Image(&TitleBackground)
            ]
        ]
        + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(24.f, 24.f)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 12)
            [
                SNew(STextBlock).Text(LOCTEXT("Title", "COOP DRIVING"))
                .Font(FCoreStyle::GetDefaultFontStyle("Bold", 32))
                .ColorAndOpacity(FLinearColor::White)
                .ShadowOffset(FVector2D(2.f, 3.f))
                .ShadowColorAndOpacity(FLinearColor(0.02f, 0.01f, 0.04f, 0.95f))
            ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
            [
                SAssignNew(ConnectButton, SButton).ContentPadding(FMargin(48, 16))
                .IsEnabled_Lambda([Service]() { return Service.IsValid() && !Service->IsBusy(); })
                .OnClicked_Lambda([Service]()
                {
                    if (Service.IsValid()) Service->ConnectOrHost();
                    return FReply::Handled();
                })
                [
                    SNew(STextBlock).Text(LOCTEXT("Connect", "접속/방생성"))
                    .Font(FCoreStyle::GetDefaultFontStyle("Bold", 22))
                ]
            ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 12, 0, 0)
            [
                SNew(STextBlock)
                .Text_Lambda([Service]() { return Service.IsValid() ? Service->GetStatus() : FText::GetEmpty(); })
                .Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
                .ColorAndOpacity(FLinearColor::White)
                .ShadowOffset(FVector2D(1.f, 2.f))
                .ShadowColorAndOpacity(FLinearColor::Black)
                .Justification(ETextJustify::Center)
                .AutoWrapText(true)
            ]
        ];
    GetGameInstance()->GetGameViewportClient()->AddViewportWidgetContent(MenuWidget.ToSharedRef(), 100);
    bShowMouseCursor = true;
    FInputModeUIOnly InputMode;
    InputMode.SetWidgetToFocus(ConnectButton);
    SetInputMode(InputMode);
}

void ALANMenuPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (MenuWidget.IsValid() && GetGameInstance() && GetGameInstance()->GetGameViewportClient())
    {
        GetGameInstance()->GetGameViewportClient()->RemoveViewportWidgetContent(MenuWidget.ToSharedRef());
    }
    MenuWidget.Reset();
    ConnectButton.Reset();
    TitleBackground.SetResourceObject(nullptr);
    Super::EndPlay(Reason);
}
#undef LOCTEXT_NAMESPACE
