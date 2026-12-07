// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/MainPlayerController.h"
#include "Player/PlayerCharacter.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "Engine/LocalPlayer.h"
#include "InputCoreTypes.h"

AMainPlayerController::AMainPlayerController()
{
	
}

void AMainPlayerController::BeginPlay()
{
    Super::BeginPlay();

    if (!IsLocalController())
    {
        return;
    }

    ULocalPlayer* LocalPlayer = GetLocalPlayer();
    SetInputMode(FInputModeGameOnly());
    bShowMouseCursor = false;

    if (!LocalPlayer)
    {
        return;
    }

    UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);

    if (Subsystem && DefaultMappingContext)
    {
        Subsystem->AddMappingContext(DefaultMappingContext, 0);
    }
    EnsureSprintInput();
    if (Subsystem && SprintMappingContext)
    {
        Subsystem->AddMappingContext(SprintMappingContext, 1);
    }
}

void AMainPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent);
    if (!EnhancedInput) return;

    EnsureSprintInput();
    EnhancedInput->BindAction(SprintAction, ETriggerEvent::Triggered, this, &AMainPlayerController::StartSprint);
    EnhancedInput->BindAction(SprintAction, ETriggerEvent::Completed, this, &AMainPlayerController::StopSprint);
    EnhancedInput->BindAction(SprintAction, ETriggerEvent::Canceled, this, &AMainPlayerController::StopSprint);

    EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMainPlayerController::Move);
    EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMainPlayerController::Look);
    EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &AMainPlayerController::StartJump);
    EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &AMainPlayerController::StopJump);

}

void AMainPlayerController::EnsureSprintInput()
{
    if (!SprintAction)
    {
        SprintAction = NewObject<UInputAction>(this, TEXT("SprintAction"));
        SprintAction->ValueType = EInputActionValueType::Boolean;
    }
    if (!SprintMappingContext)
    {
        SprintMappingContext = NewObject<UInputMappingContext>(this, TEXT("SprintMappingContext"));
        SprintMappingContext->MapKey(SprintAction, EKeys::LeftShift);
        SprintMappingContext->MapKey(SprintAction, EKeys::RightShift);
    }
}

void AMainPlayerController::StartSprint()
{
    if (APlayerCharacter* SprintCharacter = Cast<APlayerCharacter>(GetPawn()))
        SprintCharacter->SetSprinting(!IsMoveInputIgnored());
}

void AMainPlayerController::StopSprint()
{
    if (APlayerCharacter* SprintCharacter = Cast<APlayerCharacter>(GetPawn()))
        SprintCharacter->SetSprinting(false);
}

void AMainPlayerController::Move(const FInputActionValue& Value)
{
    const FVector2D MovementVector = Value.Get<FVector2D>();

    APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(GetPawn());

    if (PlayerCharacter)
    {
        PlayerCharacter->MoveCharacter(MovementVector);
    }
}

void AMainPlayerController::Look(const FInputActionValue& Value)
{
    const FVector2D LookVector = Value.Get<FVector2D>();

    AddYawInput(LookVector.X);
    AddPitchInput(LookVector.Y);
}

void AMainPlayerController::StartJump()
{
    APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(GetPawn());

    if (PlayerCharacter)
    {
        PlayerCharacter->Jump();
    }
}

void AMainPlayerController::StopJump()
{
    APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(GetPawn());

    if (PlayerCharacter)
    {
        PlayerCharacter->StopJumping();
    }
}
