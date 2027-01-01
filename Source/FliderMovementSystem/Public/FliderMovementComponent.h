#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FliderMovementComponent.generated.h"

class UPrimitiveComponent;

/** Broadcast each time throttle is applied, with the thrust level actually used (0 to 1). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FFliderThrustAppliedSignature, float, ThrustLevel);

/** Broadcast when the wings stall or start flying again. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FFliderStallChangedSignature, bool, bStalled);

/**
 * Physics-based glider flight for any actor: thrust, gravity, lift, drag and a torque that turns the nose into the
 * direction of travel. Add it to an actor with a physics-simulating primitive and call Pitch, Roll, Yaw and
 * ApplyThrottle every frame while there is input. The other forces are applied by the component's own tick.
 *
 * Forces act on the physics target: the owner's root primitive, or the one given to SetPhysicsTarget. Thrust, lift and
 * drag are real forces on the target's own mass, so a heavier plane speeds up, climbs and slows down less. Gravity accelerates every mass the
 * same. Turning (input and stability) is applied as acceleration, so the controls do not depend on the target's mass,
 * shape or inertia.
 *
 * Stall (off while StallSpeed is 0): below StallSpeed, or with the nose further than StallAngle above the direction of
 * travel, the wings stop holding the plane up, the nose drops and the controls go soft. Speed gained in the dive gets
 * the plane flying again. GetStallWarning rises as a stall comes near, and the plane shakes (StallBuffet).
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

	/** Starts the engine already giving this share of full thrust (0 to 1), for example when spawning in flight. */
	UFUNCTION(BlueprintCallable, Category="Flider|Thrust")
	void SetSpooledThrust(float Level) { SpooledThrust = FMath::Clamp(Level, 0.f, 1.f); }

	/** False when there is no simulating target, the throttle limit is 0, or control or flight is disabled. */
	UFUNCTION(BlueprintPure, Category="Flider|Thrust")
	bool CanApplyThrust() const;

	UPROPERTY(BlueprintAssignable, Category="Flider|Thrust")
	FFliderThrustAppliedSignature OnThrustApplied;

	/** Whether the target is fast enough for lift, drag and stability (MinSpeedForAerodynamics). */
	UFUNCTION(BlueprintPure, Category="Flider")
	bool IsAerodynamicsActive() const;

	/**
	 * Turns the player's control on or off, for example for an intro, death or a cutscene. While off, Pitch, Roll, Yaw
	 * and ApplyThrottle do nothing. Gravity, lift, drag and stability keep acting.
	 */
	UFUNCTION(BlueprintCallable, Category="Flider|State")
	void SetControlEnabled(bool bEnabled);

	/** Whether the player's control is on, as set by SetControlEnabled. */
	UFUNCTION(BlueprintPure, Category="Flider|State")
	bool IsControlEnabled() const { return bControlEnabled; }

	/**
	 * Suspends every force of this component, gravity and control included. The body keeps its velocity, so it drifts
	 * on in a straight line. The component's tick keeps running.
	 */
	UFUNCTION(BlueprintCallable, Category="Flider|State")
	void SetFlightEnabled(bool bEnabled);

	/** Whether the component applies its forces, as set by SetFlightEnabled. */
	UFUNCTION(BlueprintPure, Category="Flider|State")
	bool IsFlightEnabled() const { return bFlightEnabled; }

	/**
	 * Brings the physics target to rest and clears what the component remembers of its flight: thrust, readouts and
	 * G-load. Use it to respawn, after moving the target. Tuning, the throttle limit and the control and flight
	 * switches stay as they are, so gravity pulls the plane down again right after, unless flight is disabled.
	 */
	UFUNCTION(BlueprintCallable, Category="Flider|State")
	void ResetMotion();

	/**
	 * The pitch input that acted in the last tick, exactly as it was used. It is not clamped: a value past 1 turns the
	 * plane faster, and is returned as it is. Zero while control is disabled.
	 */
	UFUNCTION(BlueprintPure, Category="Flider|Input")
	float GetAppliedPitch() const { return AppliedPitch; }

	/**
	 * The roll input that acted in the last tick, exactly as it was used. It is not clamped: a value past 1 turns the
	 * plane faster, and is returned as it is. Zero while control is disabled.
	 */
	UFUNCTION(BlueprintPure, Category="Flider|Input")
	float GetAppliedRoll() const { return AppliedRoll; }

	/**
	 * The yaw input that acted in the last tick, exactly as it was used. It is not clamped: a value past 1 turns the
	 * plane faster, and is returned as it is. Zero while control is disabled.
	 */
	UFUNCTION(BlueprintPure, Category="Flider|Input")
	float GetAppliedYaw() const { return AppliedYaw; }

	/** Whether the wings are stalled. */
	UFUNCTION(BlueprintPure, Category="Flider|Stall")
	bool IsStalled() const { return bStalled; }

	/** 0 while flying safely, rising to 1 as a stall is reached. 1 while stalled. */
	UFUNCTION(BlueprintPure, Category="Flider|Stall")
	float GetStallWarning() const { return StallWarning; }

	/** Turns stalling off while something else holds the plane up, for example its wheels. */
	UFUNCTION(BlueprintCallable, Category="Flider|Stall")
	void SetStallEnabled(bool bEnabled);

	UPROPERTY(BlueprintAssignable, Category="Flider|Stall")
	FFliderStallChangedSignature OnStallChanged;

	/** The warning (0 to 1) for this airspeed (cm/s) and angle of attack (degrees) with the component's values. */
	float ComputeStallWarning(float Speed, float AngleOfAttackDegrees) const;

	// What the component applied in its last tick, in world space. Zero for anything that did not act.

	/** Thrust in the last tick, as a force (kg cm/s^2). Divide by the target's mass for its acceleration. */
	UFUNCTION(BlueprintPure, Category="Flider|Readouts")
	FVector GetLastThrustForce() const { return LastThrustForce; }

	/** Lift in the last tick, as a force (kg cm/s^2). */
	UFUNCTION(BlueprintPure, Category="Flider|Readouts")
	FVector GetLastLiftForce() const { return LastLiftForce; }

	/** Drag in the last tick, as a force (kg cm/s^2). */
	UFUNCTION(BlueprintPure, Category="Flider|Readouts")
	FVector GetLastDragForce() const { return LastDragForce; }

	/** The sideways push of the body and tail in the last tick, as a force (kg cm/s^2). */
	UFUNCTION(BlueprintPure, Category="Flider|Readouts")
	FVector GetLastSideForce() const { return LastSideForce; }

	/** Gravity in the last tick, as a force (kg cm/s^2): the target's weight. */
	UFUNCTION(BlueprintPure, Category="Flider|Readouts")
	FVector GetLastGravityForce() const { return LastGravityForce; }

	/** Stability in the last tick, as angular acceleration (rad/s^2) around the vector. Turning ignores mass. */
	UFUNCTION(BlueprintPure, Category="Flider|Readouts")
	FVector GetLastStabilityTorque() const { return LastStabilityTorque; }

	/** Pitch, roll and yaw input together in the last tick, as angular acceleration (rad/s^2) around the vector. */
	UFUNCTION(BlueprintPure, Category="Flider|Readouts")
	FVector GetLastControlTorque() const { return LastControlTorque; }

	// The forces below are applied by the component's tick. They are public for debugging: turn the tick off to apply
	// them one at a time.

	/** Applies gravity, straight down in the world. */
	UFUNCTION(BlueprintCallable, Category="Flider|Forces")
	void ApplyGravity();

	/** Applies lift along the up axis, based on angle of attack and speed. */
	UFUNCTION(BlueprintCallable, Category="Flider|Forces")
	void ApplyLift();

	/** Applies drag against the velocity, growing with the square of the speed. */
	UFUNCTION(BlueprintCallable, Category="Flider|Forces")
	void ApplyDrag();

	/** Applies the push against sliding sideways. */
	UFUNCTION(BlueprintCallable, Category="Flider|Forces")
	void ApplySideForce();

	/** Applies the torque that turns the nose into the direction of travel. */
	UFUNCTION(BlueprintCallable, Category="Flider|Forces")
	void ApplyAerodynamicStability();

	/** Velocity of the physics target. */
	UFUNCTION(BlueprintPure, Category="Flider")
	FVector GetFlightVelocity() const;

	/** Speed of the physics target. */
	UFUNCTION(BlueprintPure, Category="Flider")
	float GetSpeed() const;

	/** How fast the physics target climbs in cm/s. Negative when it sinks. */
	UFUNCTION(BlueprintPure, Category="Flider")
	float GetVerticalSpeed() const;

	/**
	 * Load along the plane's up axis in g, slightly smoothed: 1 in level flight, 0 in free fall, more when pulling up.
	 * One g is the component's own Gravity. 0 when Gravity is 0.
	 */
	UFUNCTION(BlueprintPure, Category="Flider")
	float GetGLoad() const { return GLoad; }

	/** Signed angle in radians between the nose and the velocity, in the pitch plane. */
	UFUNCTION(BlueprintPure, Category="Flider")
	float GetAngleOfAttack() const;

	/** World rotation of the flight axes: X is the nose, Y the right wing, Z up. */
	UFUNCTION(BlueprintPure, Category="Flider")
	FQuat GetFlightRotation() const;

	/** Draws a debug arrow from the physics target. */
	UFUNCTION(BlueprintCallable, Category="Flider|Debug")
	void DrawVector(FVector Vector, FColor Color) const;

	/** Forward acceleration at full thrust, for a 100 kg body. A heavier body gets less. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Tuning")
	float Throttle = 10000.f;

	/** Downward acceleration. Replaces the engine's gravity. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Tuning")
	float Gravity = 980.f;

	/** Multiplier for lift, for a 100 kg body. A heavier body gets less. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Tuning")
	float LiftMultiplier = 5.f;

	/** Multiplier for drag, for a 100 kg body. A heavier body gets less. Top speed is about sqrt(Throttle / DragCoefficient). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Tuning")
	float DragCoefficient = 0.001f;

	/**
	 * How hard the body and tail resist sliding sideways, for a 100 kg body: a push along the wings against the sideways
	 * speed, growing with the speed. 0 leaves a slide to die out on its own.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Tuning", meta=(ClampMin="0"))
	float SideForceMultiplier = 0.f;

	/**
	 * 0 makes lift grow in step with the speed. Above 0, lift grows with the speed squared, and is the same as it would be
	 * in step with the speed at this speed (cm/s).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Tuning", meta=(ClampMin="0"))
	float LiftReferenceSpeed = 0.f;

	/** Seconds the engine takes from no thrust to full thrust, and back. 0 follows the throttle at once. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Tuning", meta=(ClampMin="0"))
	float ThrustSpoolTime = 0.f;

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

	/** Below this speed (cm/s) the wings stall. 0 turns stalling off. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Stall", meta=(ClampMin="0"))
	float StallSpeed = 0.f;

	/** Nose this far above the direction of travel (degrees) stalls at any speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Stall", meta=(ClampMin="1", ClampMax="80"))
	float StallAngle = 22.f;

	/** Above this speed the angle alone does not stall, so a fast plane can pull hard. 0 is any speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Stall", meta=(ClampMin="0"))
	float StallAngleSpeed = 0.f;

	/** A stall ends above StallSpeed times this, with the nose back down. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Stall", meta=(ClampMin="1"))
	float StallRecovery = 1.15f;

	/** Share of the lift left in a stall. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Stall", meta=(ClampMin="0", ClampMax="1"))
	float StallLift = 0.15f;

	/** How hard the nose drops in a stall (rad/s^2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Stall", meta=(ClampMin="0"))
	float StallNoseDrop = 3.f;

	/** Share of the control strength left in a stall. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Stall", meta=(ClampMin="0", ClampMax="1"))
	float StallControl = 0.35f;

	/** How hard the plane shakes near and in a stall (rad/s^2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Stall", meta=(ClampMin="0"))
	float StallBuffet = 1.5f;

	/**
	 * Rotation from the physics target's own axes to the flight axes. Leave at zero when the body's X axis is the
	 * nose. A mesh modelled with its nose along +Y needs a yaw of 90.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Physics")
	FRotator FlightAxesOffset = FRotator::ZeroRotator;

	/**
	 * Prepares the physics target: engine gravity and linear damping off (the component has its own gravity and drag)
	 * and AngularDamping applied. The mass is left as it is. Turn it off to manage these settings yourself.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Physics")
	bool bConfigurePhysicsTarget = true;

	/** Angular damping given to the physics target. The control and stability strengths are tuned for this value. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Physics", meta=(EditCondition="bConfigurePhysicsTarget", ClampMin="0"))
	float AngularDamping = 2.f;

	/**
	 * Draws the forces as arrows with their size in newtons: thrust red, lift green, drag purple, gravity cyan. Also
	 * the velocity in yellow, and the turning axes of stability (orange) and input (white). The numbers need a HUD
	 * actor, which every game mode has by default.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Debug")
	bool bDebugForces = false;

	/**
	 * Length in cm of the arrow for the plane's own weight. All forces share this scale: lift as long as this arrow
	 * carries the plane, and thrust twice as long is twice its weight.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Debug", meta=(ClampMin="0"))
	float DebugWeightArrowLength = 50.f;

	/** Length in cm of the velocity arrow for each m/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Debug", meta=(ClampMin="0"))
	float DebugVelocityArrowScale = 10.f;

	/** Length in cm of the turning arrows (stability and input) for each rad/s^2. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Debug", meta=(ClampMin="0"))
	float DebugTurnArrowScale = 50.f;

	/** Arrows longer than this (cm) are cut off, with a gap before the head. Their number stays the real one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flider|Debug", meta=(ClampMin="1"))
	float DebugMaxArrowLength = 550.f;

private:
	bool HasSimulatingTarget() const;
	bool CanApplyForces() const;
	bool CanControl() const;

	/** Adds the force that gives a 100 kg body this acceleration, and returns the force. */
	FVector AddTunedForce(const FVector& AccelerationAt100Kg) const;

	/** Draws a force, scaled against the target's weight. */
	void DrawForce(const FVector& Force, const FColor& Color) const;

	/** Draws a turning axis. */
	void DrawTorque(const FVector& Torque, const FColor& Color) const;

	/** Draws an arrow of this length (cm) from the target with a label at its tip, cut off at DebugMaxArrowLength. */
	void DrawArrow(const FVector& Arrow, const FColor& Color, const FString& Label) const;

	void AddAngularAcceleration(const FVector& Acceleration) const;

	/** Turns the plane around an axis for one of the inputs and keeps track of it for the readouts. */
	void AddControlInput(const FVector& Axis, float ActionValue, float Multiplier, float& PendingInput);

	void UpdateGLoad(float DeltaTime);

	/** Decides whether the wings are stalled and applies what a stall does besides the lost lift. */
	void UpdateStall(float DeltaTime);

	bool bStalled = false;
	bool bStallEnabled = true;
	/** Only a plane that has been flying can stall: set once it passes StallSpeed, so one dropped from rest can dive first. */
	bool bStallArmed = false;
	float StallWarning = 0.f;
	/** How far into the stall the forces are, 0 to 1, so lift and control do not jump. */
	float StallBlend = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UPrimitiveComponent> PhysicsTarget;

	// Input since the last tick. The tick moves it to the readouts.
	FVector PendingThrustForce = FVector::ZeroVector;
	FVector PendingControlTorque = FVector::ZeroVector;
	float PendingPitch = 0.f;
	float PendingRoll = 0.f;
	float PendingYaw = 0.f;

	float AppliedPitch = 0.f;
	float AppliedRoll = 0.f;
	float AppliedYaw = 0.f;

	FVector LastThrustForce = FVector::ZeroVector;
	FVector LastLiftForce = FVector::ZeroVector;
	FVector LastDragForce = FVector::ZeroVector;
	FVector LastGravityForce = FVector::ZeroVector;
	FVector LastSideForce = FVector::ZeroVector;
	FVector LastStabilityTorque = FVector::ZeroVector;
	FVector LastControlTorque = FVector::ZeroVector;

	float GLoad = 1.f;

	/** Velocity and frame time of the last tick, to measure acceleration. No frame time means there is no last tick. */
	FVector PreviousVelocity = FVector::ZeroVector;
	float PreviousDeltaTime = 0.f;

	bool bControlEnabled = true;
	bool bFlightEnabled = true;

	float ThrottleLimit = 1.f;
	float ThrustLevel = 0.f;
	/** What the engine gives, trailing ThrustLevel by ThrustSpoolTime. */
	float SpooledThrust = 0.f;

	/** Whether ApplyThrottle ran since the last tick, so the level drops to 0 when the caller stops. */
	bool bThrottleApplied = false;
};
