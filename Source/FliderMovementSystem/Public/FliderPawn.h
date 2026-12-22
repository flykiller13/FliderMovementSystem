// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Components/SphereComponent.h"
#include "FliderPawn.generated.h"

/** Broadcast every time throttle is applied. ActionValue is the raw input (-1 to 1). */
DECLARE_MULTICAST_DELEGATE_OneParam(FFliderThrottleAppliedSignature, float /*ActionValue*/);

/**
 * Physics-based flight pawn with aerodynamic simulation.
 * Implements thrust, lift, drag, gravity, and stability forces for realistic glider-like flight behavior.
 * Uses a sphere component with custom physics forces instead of standard movement components.
 */
UCLASS(Blueprintable)
class FLIDERMOVEMENTSYSTEM_API AFliderPawn : public APawn
{
	GENERATED_BODY()

public:
	/** Sets default values for this pawn's properties */
	AFliderPawn();

protected:
	/** Called when the game starts or when spawned */
	virtual void BeginPlay() override;

public:	
	/** Called every frame */
	virtual void Tick(float DeltaTime) override;

	/** Called to bind functionality to input */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	/** Applies pitch torque */
	UFUNCTION(BlueprintCallable)
	void PitchFlider(float ActionValue);

	/** Applies roll torque */
	UFUNCTION(BlueprintCallable)
	void RollFlider(float ActionValue);

	/** Applies yaw torque */
	UFUNCTION(BlueprintCallable)
	void YawFlider(float ActionValue);
	
	/** Applies forward thrust force */
	UFUNCTION(BlueprintCallable)
	void ApplyThrottle(float ActionValue);

	/** Thrust force (before it is applied) for the given input: Throttle * ActionValue * ThrottleLimit. */
	UFUNCTION(BlueprintPure)
	float GetEffectiveThrottleForce(float ActionValue) const;

	/** Fired by ApplyThrottle so other systems (for example fuel) can react to thrust without the pawn knowing them. */
	FFliderThrottleAppliedSignature OnThrottleApplied;

	/** Applies gravity force */
	UFUNCTION(BlueprintCallable)
	void ApplyGravity();

	/** Applies lift force perpendicular to wings based on angle of attack and speed */
	UFUNCTION(BlueprintCallable)
	void ApplyLift();

	/** Applies exponential drag force opposing velocity */
	UFUNCTION(BlueprintCallable)
	void ApplyDrag();

	/** Applies stabilizing torque to align forward vector with velocity direction */
	UFUNCTION(BlueprintCallable)
	void ApplyAerodynamicStability();

	/** Returns the current speed magnitude */
	UFUNCTION(BlueprintPure)
	float GetSpeed() const;

	/** Returns the (signed) angle in radians between forward vector and velocity in the pitch plane */
	UFUNCTION(BlueprintPure)
	float GetAngleOfAttack() const;

	/** Draws a debug arrow from actor location representing the given vector */
	UFUNCTION(BlueprintCallable)
	void DrawVector(FVector Vector, FColor Color);
	
	/** Root sphere component with physics simulation enabled */
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category="Flider")
	USphereComponent* Sphere;

	/** Forward thrust force magnitude */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Flider")
	float Throttle;

	/** Scales all thrust, 0 to 1. Other systems set it to 0 to cut thrust (for example when out of fuel). */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="Flider", meta=(ClampMin="0", ClampMax="1"))
	float ThrottleLimit = 1.f;

	/** Gravity force magnitude */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Flider")
	float Gravity;

	/** Multiplier for lift force */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Flider")
	float LiftMultiplier;

	/** Coefficient for exponential drag calculation */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Flider")
	float DragCoefficient;

	/** Multiplier for stabilization torque strength */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Flider")
	float StabilityMultiplier;

	/** Multiplier for pitch input torque */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Flider")
	float PitchMultiplier;

	/** Multiplier for roll input torque */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Flider")
	float RollMultiplier;

	/** Multiplier for yaw input torque */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Flider")
	float YawMultiplier;

	/** Some forces will not be applied below this speed */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Flider")
	float MinSpeedForAerodynamics = 10.f;
	
	/** Whether to draw debug arrows for forces */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category="Flider")
	bool bDebugForces;
};
