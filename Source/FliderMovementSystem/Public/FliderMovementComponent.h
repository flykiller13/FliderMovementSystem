#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FliderMovementComponent.generated.h"

class UPrimitiveComponent;

/** Broadcast each time throttle is applied, with the thrust level actually used (0 to 1). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FFliderThrustAppliedSignature, float, ThrustLevel);

/**
 * Physics-based glider flight for any actor: thrust, gravity, lift, drag and a torque that turns the nose into the
 * direction of travel. Add it to an actor with a physics-simulating primitive and call Pitch, Roll, Yaw and
 * ApplyThrottle every frame while there is input. The other forces are applied by the component's own tick.
 *
 * Forces act on the physics target: the owner's root primitive, or the one given to SetPhysicsTarget. Everything is
 * applied as an acceleration, so flight does not depend on the target's mass, shape or inertia, and the tuning values
 * need no scaling when the body changes.
 */
UCLASS(ClassGroup=(Flider), meta=(BlueprintSpawnableComponent))
class FLIDERMOVEMENTSYSTEM_API UFliderMovementComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFliderMovementComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/**
	 * Sets the primitive that flies. It has to simulate physics. Can be called before or during play; pass null to go
	 * back to the owner's root. The previous target keeps the damping and gravity settings it was given.
	 */
	UFUNCTION(BlueprintCallable, Category="Flider")
	void SetPhysicsTarget(UPrimitiveComponent* NewTarget);

	UFUNCTION(BlueprintPure, Category="Flider")
	UPrimitiveComponent* GetPhysicsTarget() const { return PhysicsTarget; }

	/** Applies pitch torque for this frame. */
	UFUNCTION(BlueprintCallable, Category="Flider|Input")
	void Pitch(float ActionValue);

	/** Applies roll torque for this frame. */
	UFUNCTION(BlueprintCallable, Category="Flider|Input")
	void Roll(float ActionValue);

	/** Applies yaw torque for this frame. */
	UFUNCTION(BlueprintCallable, Category="Flider|Input")
	void Yaw(float ActionValue);

	/** Applies forward thrust for this frame. ActionValue is clamped to 0 to 1, then capped by the throttle limit. */
	UFUNCTION(BlueprintCallable, Category="Flider|Input")
	void ApplyThrottle(float ActionValue);

	/** The thrust level being applied (0 to 1), after clamping and the limit. 0 once throttle stops being applied. */
	UFUNCTION(BlueprintPure, Category="Flider|Thrust")
	float GetThrustLevel() const { return ThrustLevel; }

	/** Caps the thrust level (0 to 1). Set 0 to cut thrust, for example when out of fuel, and 1 to give it back. */
	UFUNCTION(BlueprintCallable, Category="Flider|Thrust")
	void SetThrottleLimit(float NewLimit);

	UFUNCTION(BlueprintPure, Category="Flider|Thrust")
	float GetThrottleLimit() const { return ThrottleLimit; }

	/** False when there is no simulating target or the throttle limit is 0. */
	UFUNCTION(BlueprintPure, Category="Flider|Thrust")
	bool CanApplyThrust() const;

	UPROPERTY(BlueprintAssignable, Category="Flider|Thrust")
	FFliderThrustAppliedSignature OnThrustApplied;

	// The forces below are applied by the component's tick. They are public for debugging: turn the tick off to apply
	// them one at a time.

	/** Applies gravity, straight down in the world. It is stronger without thrust, see UnpoweredGravityScale. */
	UFUNCTION(BlueprintCallable, Category="Flider|Forces")
	void ApplyGravity();

	/** Applies lift along the up axis, based on angle of attack and speed. */
	UFUNCTION(BlueprintCallable, Category="Flider|Forces")
	void ApplyLift();

	/** Applies drag against the velocity, growing with the square of the speed. */
	UFUNCTION(BlueprintCallable, Category="Flider|Forces")
	void ApplyDrag();

	/** Applies the torque that turns the nose into the direction of travel. */
	UFUNCTION(BlueprintCallable, Category="Flider|Forces")
	void ApplyAerodynamicStability();

	/** Velocity of the physics target. */
	UFUNCTION(BlueprintPure, Category="Flider")
	FVector GetFlightVelocity() const;

	/** Speed of the physics target. */
	UFUNCTION(BlueprintPure, Category="Flider")
	float GetSpeed() const;

	/** Signed angle in radians between the nose and the velocity, in the pitch plane. */
	UFUNCTION(BlueprintPure, Category="Flider")
	float GetAngleOfAttack() const;

	/** World rotation of the flight axes: X is the nose, Y the right wing, Z up. */
	UFUNCTION(BlueprintPure, Category="Flider")
	FQuat GetFlightRotation() const;

	/** Draws a debug arrow from the physics target. */
	UFUNCTION(BlueprintCallable, Category="Flider|Debug")
	void DrawVector(FVector Vector, FColor Color) const;

	/** Forward acceleration at full thrust. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Tuning")
	float Throttle = 10000.f;

	/** Downward acceleration. Replaces the engine's gravity. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Tuning")
	float Gravity = 980.f;

	/**
	 * How many times stronger gravity gets without thrust, so losing the engine means losing altitude. 1 leaves
	 * gravity alone, which gives a long, floaty glide.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Tuning", meta=(ClampMin="1"))
	float UnpoweredGravityScale = 3.f;

	/** Thrust level from which gravity is normal. Below it, UnpoweredGravityScale fades in down to zero thrust. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Tuning", meta=(ClampMin="0", ClampMax="1"))
	float PoweredThrustLevel = 0.1f;

	/** Multiplier for lift. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Tuning")
	float LiftMultiplier = 5.f;

	/** Multiplier for drag. Top speed is about sqrt(acceleration / DragCoefficient). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Tuning")
	float DragCoefficient = 0.001f;

	/** Strength of the torque that turns the nose into the direction of travel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Tuning")
	float StabilityMultiplier = 0.001f;

	/** Pitch input strength. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Tuning")
	float PitchMultiplier = 4.f;

	/** Roll input strength. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Tuning")
	float RollMultiplier = 6.f;

	/** Yaw input strength. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Tuning")
	float YawMultiplier = 4.f;

	/** Lift, drag and stability are off below this speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Tuning")
	float MinSpeedForAerodynamics = 10.f;

	/**
	 * Rotation from the physics target's own axes to the flight axes. Leave at zero when the body's X axis is the
	 * nose. A mesh modelled with its nose along +Y needs a yaw of 90.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Physics")
	FRotator FlightAxesOffset = FRotator::ZeroRotator;

	/**
	 * Prepares the physics target: engine gravity and linear damping off (the component has its own gravity and drag)
	 * and AngularDamping applied. Turn it off to manage these settings yourself.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Physics")
	bool bConfigurePhysicsTarget = true;

	/** Angular damping given to the physics target. The control and stability strengths are tuned for this value. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Physics", meta=(EditCondition="bConfigurePhysicsTarget", ClampMin="0"))
	float AngularDamping = 2.f;

	/** Draws the forces as arrows. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Debug")
	bool bDebugForces = false;

private:
	bool CanApplyForces() const;
	void AddAcceleration(const FVector& Acceleration) const;
	void AddAngularAcceleration(const FVector& Acceleration) const;

	UPROPERTY(Transient)
	TObjectPtr<UPrimitiveComponent> PhysicsTarget;

	float ThrottleLimit = 1.f;
	float ThrustLevel = 0.f;

	/** Whether ApplyThrottle ran since the last tick, so the level drops to 0 when the caller stops. */
	bool bThrottleApplied = false;
};
