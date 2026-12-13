// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "WheeledVehiclePawn.h"
#include "CoopVehicle.generated.h"

/**
 * 
 */
UCLASS()
class COOP_DRIVING_API ACoopVehicle : public AWheeledVehiclePawn
{
	GENERATED_BODY()

public:
	ACoopVehicle();
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cargo")
    TObjectPtr<class UStaticMeshComponent> CargoDeck;
    UPROPERTY(EditDefaultsOnly, Category="Cargo") bool bSpawnCargo = true;
    UPROPERTY(EditDefaultsOnly, Category="Cargo", meta=(ClampMin="0", ClampMax="12")) int32 CargoCount = 4;
    UPROPERTY(EditDefaultsOnly, Category="Cargo") TSubclassOf<class APhysicsCargo> CargoClass;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	int32 GetSelectedGear() const { return SelectedGear; }
    int32 GetMaxForwardGear() const;
	float GetBrakePressure() const { return BrakePressure; }
    float GetLaunchThrottleScale() const;

    UFUNCTION(BlueprintPure, Category = "Vehicle")
    bool IsDrivingDisabled() const { return bDrivingDisabled; }

    void DisableDriving();

	UFUNCTION(BlueprintCallable, Category = "Vehicle") 
	void SetThrottle(float Value);

	UFUNCTION(BlueprintCallable, Category = "Vehicle")
	void SetBrake(float Value);

	UFUNCTION(BlueprintCallable, Category = "Vehicle")
	void SetSteering(float Value);

	UFUNCTION(BlueprintCallable, Category = "Vehicle")
	void ChangeGear(int32 Gear);

protected:
	virtual void BeginPlay() override;

    UPROPERTY(EditDefaultsOnly, Category = "Vehicle|Transmission", meta = (ClampMin = "0", DisplayName = "Forward Torque Limit (Nm)"))
    float ForwardTorqueLimit = 205.f;

    UPROPERTY(EditDefaultsOnly, Category = "Vehicle|Transmission", meta = (ClampMin = "0", DisplayName = "Reverse Torque Limit (Nm)"))
    float ReverseTorqueLimit = 120.f;

    UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "Vehicle")
    bool bDrivingDisabled = false;

	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "Vehicle")
	int32 SelectedGear = 1;

	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "Vehicle")
	float BrakePressure = 0.f;

private:
    float RequestedThrottle = 0.f;
};
