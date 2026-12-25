// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "FliderDemoPawn.generated.h"

class UFliderMovementComponent;
class UStaticMeshComponent;

/**
 * Demo pawn: the plane's mesh as physics body, flown by a UFliderMovementComponent, which holds the flight model and
 * its tuning. BP_FliderDemoPawn adds the camera and input. A game should add the component to its own pawn instead of
 * inheriting from this one.
 */
UCLASS(Blueprintable)
class FLIDERMOVEMENTSYSTEM_API AFliderDemoPawn : public APawn
{
	GENERATED_BODY()

public:
	AFliderDemoPawn();

	// Shortcuts to the movement component, called by the input events of BP_FliderDemoPawn.

	UFUNCTION(BlueprintCallable, Category="Flider")
	void PitchFlider(float ActionValue);

	UFUNCTION(BlueprintCallable, Category="Flider")
	void RollFlider(float ActionValue);

	UFUNCTION(BlueprintCallable, Category="Flider")
	void YawFlider(float ActionValue);

	UFUNCTION(BlueprintCallable, Category="Flider")
	void ApplyThrottle(float ActionValue);

	UFUNCTION(BlueprintPure, Category="Flider")
	float GetSpeed() const;

	/** Root, physics body and visible plane. The mesh has to have simple collision. */
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category="Flider")
	TObjectPtr<UStaticMeshComponent> FliderMesh;

	/** The flight model and its tuning values */
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category="Flider")
	TObjectPtr<UFliderMovementComponent> FlightMovement;
};
