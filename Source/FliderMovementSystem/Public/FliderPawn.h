// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "FliderPawn.generated.h"

class UFliderMovementComponent;
class USphereComponent;

/**
 * Example pawn: a physics sphere flown by a UFliderMovementComponent, which holds the flight model and its tuning.
 * BP_Flider adds the mesh, camera and input. A game should add the component to its own pawn instead of
 * inheriting from this one.
 */
UCLASS(Blueprintable)
class FLIDERMOVEMENTSYSTEM_API AFliderPawn : public APawn
{
	GENERATED_BODY()

public:
	AFliderPawn();

	// Shortcuts to the movement component, called by the input events of BP_Flider.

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

	/** Root and physics body */
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category="Flider")
	TObjectPtr<USphereComponent> Sphere;

	/** The flight model and its tuning values */
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category="Flider")
	TObjectPtr<UFliderMovementComponent> FlightMovement;
};
