#include "FliderMovementComponent.h"

#include "Components/PrimitiveComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/KismetSystemLibrary.h"

DEFINE_LOG_CATEGORY_STATIC(LogFliderMovement, Log, All);

namespace
{
	/** The body mass in kg at which the tuning values are plain accelerations. Forces are the tuned value times this. */
	constexpr float TuningMass = 100.f;

	/** How fast the G-load reading follows the measured one, per second. */
	constexpr float GLoadInterpSpeed = 10.f;

	/** The warning starts this far above the stall speed, and from this share of the stall angle. */
	constexpr float StallWarningSpeedShare = 1.3f;
	constexpr float StallWarningAngleShare = 0.6f;

	/** How quickly lift and control are lost and found again, per second. */
	constexpr float StallBlendRate = 4.f;

	/** A stall by angle ends below this share of the stall angle. */
	constexpr float StallAngleRecovery = 0.75f;

	/** Stands in for the weight when Gravity is 0 or less, so the force arrows keep a usable scale. */
	constexpr float EarthGravity = 980.f;
}

UFliderMovementComponent::UFliderMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Forces have to be in place before the physics step of the same frame.
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UFliderMovementComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!PhysicsTarget)
	{
		SetPhysicsTarget(nullptr);
	}

	if (!HasSimulatingTarget())
	{
		UE_LOG(LogFliderMovement, Warning, TEXT("%s has no physics target that simulates physics, so it will not fly. Give the actor a simulating root primitive or call SetPhysicsTarget."), *GetPathName());
	}
}

void UFliderMovementComponent::SetPhysicsTarget(UPrimitiveComponent* NewTarget)
{
	const AActor* Owner = GetOwner();
	PhysicsTarget = NewTarget ? NewTarget : (Owner ? Cast<UPrimitiveComponent>(Owner->GetRootComponent()) : nullptr);

	// What was measured on the previous target says nothing about this one
	PreviousDeltaTime = 0.f;
	GLoad = 1.f;

	if (PhysicsTarget && bConfigurePhysicsTarget)
	{
		PhysicsTarget->SetEnableGravity(false); // We use custom gravity like real men
		PhysicsTarget->SetLinearDamping(0.f); // We use our own **exponential** drag
		PhysicsTarget->SetAngularDamping(AngularDamping);
	}
}

void UFliderMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bThrottleApplied)
	{
		ThrustLevel = 0.f;
		// Nobody is working the engine, so it has run down.
		SpooledThrust = 0.f;
	}
	bThrottleApplied = false;

	LastThrustForce = PendingThrustForce;
	PendingThrustForce = FVector::ZeroVector;
	LastControlTorque = PendingControlTorque;
	PendingControlTorque = FVector::ZeroVector;
	DrawTorque(LastControlTorque, FColor::White);

	AppliedPitch = PendingPitch;
	AppliedRoll = PendingRoll;
	AppliedYaw = PendingYaw;
	PendingPitch = PendingRoll = PendingYaw = 0.f;

	UpdateGLoad(DeltaTime);
	UpdateStall(DeltaTime);

	ApplyDrag();
	ApplyGravity();
	ApplyLift();
	ApplySideForce();
	ApplyAerodynamicStability();

	if (bDebugForces)
	{
		const FVector Velocity = GetFlightVelocity();
		DrawArrow(Velocity * 0.01f * DebugVelocityArrowScale, FColor::Yellow, FString::Printf(TEXT("%.0f cm/s"), Velocity.Size()));
	}
}

bool UFliderMovementComponent::HasSimulatingTarget() const
{
	// Physics can be switched off during play (for example when the plane is destroyed); forces would then only warn.
	return PhysicsTarget && PhysicsTarget->IsSimulatingPhysics();
}

bool UFliderMovementComponent::CanApplyForces() const
{
	return bFlightEnabled && HasSimulatingTarget();
}

bool UFliderMovementComponent::CanControl() const
{
	return bControlEnabled && CanApplyForces();
}

FVector UFliderMovementComponent::AddTunedForce(const FVector& AccelerationAt100Kg) const
{
	if (!CanApplyForces())
	{
		return FVector::ZeroVector;
	}

	const FVector Force = AccelerationAt100Kg * TuningMass;
	PhysicsTarget->AddForce(Force);
	return Force;
}

void UFliderMovementComponent::DrawForce(const FVector& Force, const FColor& Color) const
{
	if (bDebugForces && CanApplyForces())
	{
		// Measured against the weight, so the arrows compare with each other and mean the same for every mass
		const float ArrowLengthPerForce = DebugWeightArrowLength / (PhysicsTarget->GetMass() * (Gravity > 0.f ? Gravity : EarthGravity));
		DrawArrow(Force * ArrowLengthPerForce, Color, FString::Printf(TEXT("%.0f N"), Force.Size() * 0.01f)); // 1 N is 100 kg cm/s^2
	}
}

void UFliderMovementComponent::DrawTorque(const FVector& Torque, const FColor& Color) const
{
	if (bDebugForces)
	{
		DrawArrow(Torque * DebugTurnArrowScale, Color, FString::Printf(TEXT("%.2f rad/s2"), Torque.Size()));
	}
}

void UFliderMovementComponent::DrawArrow(const FVector& Arrow, const FColor& Color, const FString& Label) const
{
	if (!PhysicsTarget || Arrow.IsNearlyZero())
	{
		return;
	}

	const UWorld* World = GetWorld();
	const FVector Start = PhysicsTarget->GetComponentLocation();
	const FVector Direction = Arrow.GetSafeNormal();
	const float Length = Arrow.Size();
	const float DrawnLength = FMath::Min(Length, DebugMaxArrowLength);
	const FVector End = Start + Direction * DrawnLength;
	const float HeadSize = FMath::Min(DrawnLength * 0.3f, 20.f);
	constexpr float Thickness = 2.f;

	// In front of everything, or the short ones would be hidden inside the plane
	FVector HeadStart = Start;
	if (Length > DebugMaxArrowLength)
	{
		// Leave a gap before the head to show that the arrow is cut off
		HeadStart = Start + Direction * DrawnLength * 0.9f;
		DrawDebugLine(World, Start, Start + Direction * DrawnLength * 0.8f, Color, false, 0.f, SDPG_Foreground, Thickness);
	}
	DrawDebugDirectionalArrow(World, HeadStart, End, HeadSize, Color, false, 0.f, SDPG_Foreground, Thickness);
	DrawDebugString(World, End, Length > DebugMaxArrowLength ? Label + TEXT(" (cut off)") : Label, nullptr, Color, 0.f, true);
}

void UFliderMovementComponent::AddAngularAcceleration(const FVector& Acceleration) const
{
	if (CanApplyForces())
	{
		PhysicsTarget->AddTorqueInRadians(Acceleration, NAME_None, true);
	}
}

void UFliderMovementComponent::AddControlInput(const FVector& Axis, float ActionValue, float Multiplier, float& PendingInput)
{
	if (CanControl())
	{
		const FVector Torque = Axis * ActionValue * Multiplier * FMath::Lerp(1.f, StallControl, StallBlend);
		AddAngularAcceleration(Torque);
		PendingControlTorque += Torque;
		PendingInput += ActionValue;
	}
}

void UFliderMovementComponent::Pitch(float ActionValue)
{
	AddControlInput(GetFlightRotation().GetRightVector(), ActionValue, PitchMultiplier, PendingPitch);
}

void UFliderMovementComponent::Roll(float ActionValue)
{
	AddControlInput(GetFlightRotation().GetForwardVector(), ActionValue, RollMultiplier, PendingRoll);
}

void UFliderMovementComponent::Yaw(float ActionValue)
{
	AddControlInput(GetFlightRotation().GetUpVector(), ActionValue, YawMultiplier, PendingYaw);
}

void UFliderMovementComponent::ApplyThrottle(float ActionValue)
{
	if (!CanControl())
	{
		return;
	}

	ThrustLevel = FMath::Min(FMath::Clamp(ActionValue, 0.f, 1.f), ThrottleLimit);
	bThrottleApplied = true;
	SpooledThrust = ThrustSpoolTime > 0.f
		? FMath::FInterpConstantTo(SpooledThrust, ThrustLevel, GetWorld()->GetDeltaSeconds(), 1.f / ThrustSpoolTime)
		: ThrustLevel;
	const FVector ThrustForce = AddTunedForce(GetFlightRotation().GetForwardVector() * Throttle * SpooledThrust);
	PendingThrustForce += ThrustForce;
	DrawForce(ThrustForce, FColor::Red);
	OnThrustApplied.Broadcast(ThrustLevel);
}

void UFliderMovementComponent::SetThrottleLimit(float NewLimit)
{
	ThrottleLimit = FMath::Clamp(NewLimit, 0.f, 1.f);
}

bool UFliderMovementComponent::CanApplyThrust() const
{
	return ThrottleLimit > 0.f && CanControl();
}

void UFliderMovementComponent::SetControlEnabled(bool bEnabled)
{
	bControlEnabled = bEnabled;
	if (!bControlEnabled)
	{
		ThrustLevel = 0.f;
	}
}

void UFliderMovementComponent::SetFlightEnabled(bool bEnabled)
{
	bFlightEnabled = bEnabled;
	if (!bFlightEnabled)
	{
		ThrustLevel = 0.f;
	}
}

void UFliderMovementComponent::ResetMotion()
{
	if (HasSimulatingTarget())
	{
		PhysicsTarget->SetPhysicsLinearVelocity(FVector::ZeroVector);
		PhysicsTarget->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
		if (FBodyInstance* Body = PhysicsTarget->GetBodyInstance())
		{
			// Input from earlier in this frame would still push it
			Body->ClearForces();
			Body->ClearTorques();
		}
	}

	ThrustLevel = SpooledThrust = 0.f;
	bThrottleApplied = false;
	PendingThrustForce = PendingControlTorque = FVector::ZeroVector;
	PendingPitch = PendingRoll = PendingYaw = 0.f;
	AppliedPitch = AppliedRoll = AppliedYaw = 0.f;
	LastThrustForce = LastLiftForce = LastDragForce = LastGravityForce = LastSideForce = FVector::ZeroVector;
	LastStabilityTorque = LastControlTorque = FVector::ZeroVector;

	PreviousDeltaTime = 0.f;
	GLoad = 1.f;

	bStalled = bStallArmed = false;
	StallWarning = StallBlend = 0.f;
}

bool UFliderMovementComponent::IsAerodynamicsActive() const
{
	return GetSpeed() >= MinSpeedForAerodynamics;
}

void UFliderMovementComponent::UpdateGLoad(float DeltaTime)
{
	const FVector Velocity = GetFlightVelocity();
	if (Gravity <= 0.f)
	{
		GLoad = 0.f;
	}
	else if (PreviousDeltaTime > 0.f)
	{
		// The velocity changed during the previous frame's physics step. A body that does not accelerate still carries
		// its own weight, which is the 1 g of level flight.
		const FVector Acceleration = (Velocity - PreviousVelocity) / PreviousDeltaTime;
		const FVector Load = Acceleration + FVector::UpVector * Gravity;
		const float MeasuredGLoad = FVector::DotProduct(Load, GetFlightRotation().GetUpVector()) / Gravity;
		GLoad = FMath::FInterpTo(GLoad, MeasuredGLoad, DeltaTime, GLoadInterpSpeed);
	}
	PreviousVelocity = Velocity;
	PreviousDeltaTime = DeltaTime;
}

void UFliderMovementComponent::SetStallEnabled(bool bEnabled)
{
	bStallEnabled = bEnabled;
}

float UFliderMovementComponent::ComputeStallWarning(float Speed, float AngleOfAttackDegrees) const
{
	if (StallSpeed <= 0.f)
	{
		return 0.f;
	}
	const float BySpeed = (StallSpeed * StallWarningSpeedShare - Speed) / (StallSpeed * (StallWarningSpeedShare - 1.f));
	const float ByAngle = StallAngleSpeed > 0.f && Speed > StallAngleSpeed ? 0.f
		: (AngleOfAttackDegrees - StallAngle * StallWarningAngleShare) / (StallAngle * (1.f - StallWarningAngleShare));
	return FMath::Clamp(FMath::Max(BySpeed, ByAngle), 0.f, 1.f);
}

void UFliderMovementComponent::UpdateStall(float DeltaTime)
{
	const bool bStallOn = bStallEnabled && StallSpeed > 0.f && CanApplyForces();
	bStallArmed = bStallOn && (bStallArmed || GetSpeed() >= StallSpeed);
	const bool bCanStall = bStallArmed;
	const float Speed = bCanStall ? GetSpeed() : 0.f;
	// Below the aerodynamic speed there is no direction of travel to speak of.
	const float Angle = bCanStall && IsAerodynamicsActive() ? FMath::RadiansToDegrees(GetAngleOfAttack()) : 0.f;

	bool bNowStalled = false;
	if (bCanStall)
	{
		bNowStalled = bStalled
			? Speed < StallSpeed * StallRecovery || Angle > StallAngle * StallAngleRecovery
			: Speed < StallSpeed || (Angle > StallAngle && (StallAngleSpeed <= 0.f || Speed <= StallAngleSpeed));
	}
	StallWarning = !bCanStall ? 0.f : bNowStalled ? 1.f : ComputeStallWarning(Speed, Angle);
	// Switched off, there is nothing to ease out of: whatever holds the plane up now has all of it at once.
	StallBlend = bCanStall ? FMath::FInterpConstantTo(StallBlend, bNowStalled ? 1.f : 0.f, DeltaTime, StallBlendRate) : 0.f;

	if (bNowStalled != bStalled)
	{
		bStalled = bNowStalled;
		OnStallChanged.Broadcast(bStalled);
	}
	if (!bCanStall)
	{
		return;
	}

	if (StallBlend > 0.f)
	{
		// The nose falls towards straight down, harder the further from it.
		const FVector Drop = FVector::CrossProduct(GetFlightRotation().GetForwardVector(), FVector::DownVector);
		AddAngularAcceleration(Drop * StallNoseDrop * StallBlend);
	}
	if (StallWarning > 0.f)
	{
		const float Time = GetWorld()->GetTimeSeconds() * 14.f;
		const FQuat FlightRotation = GetFlightRotation();
		AddAngularAcceleration((FlightRotation.GetForwardVector() * FMath::PerlinNoise1D(Time)
			+ FlightRotation.GetRightVector() * FMath::PerlinNoise1D(Time + 37.f)) * StallBuffet * StallWarning);
	}
}

void UFliderMovementComponent::ApplyGravity()
{
	// Gravity always points down (world). Weight grows with mass, so the acceleration is the same for every mass.
	LastGravityForce = FVector::ZeroVector;
	if (CanApplyForces())
	{
		const FVector Acceleration = FVector::DownVector * Gravity;
		PhysicsTarget->AddForce(Acceleration, NAME_None, true);
		LastGravityForce = Acceleration * PhysicsTarget->GetMass();
		DrawForce(LastGravityForce, FColor::Cyan);
	}
}

FVector UFliderMovementComponent::GetFlightVelocity() const
{
	return PhysicsTarget ? PhysicsTarget->GetComponentVelocity() : FVector::ZeroVector;
}

float UFliderMovementComponent::GetSpeed() const
{
	return GetFlightVelocity().Size();
}

float UFliderMovementComponent::GetVerticalSpeed() const
{
	return GetFlightVelocity().Z;
}

FQuat UFliderMovementComponent::GetFlightRotation() const
{
	return PhysicsTarget ? PhysicsTarget->GetComponentQuat() * FlightAxesOffset.Quaternion() : FQuat::Identity;
}

float UFliderMovementComponent::GetAngleOfAttack() const
{
	const FQuat FlightRotation = GetFlightRotation();
	const FVector Forward = FlightRotation.GetForwardVector();
	const FVector Right = FlightRotation.GetRightVector();

	// Project velocity onto the plane's pitch plane (remove sideways component)
	FVector VelocityInPitchPlane = FVector::VectorPlaneProject(GetFlightVelocity().GetSafeNormal(), Right);
	if (VelocityInPitchPlane.SizeSquared() < 0.01f) // Nearly pure sideways motion
	{
		return 0.f;
	}
	VelocityInPitchPlane.Normalize();

	// Angle between the nose and the velocity, signed by which side of the nose the velocity is on
	const float Angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(Forward, VelocityInPitchPlane), -1.f, 1.f));
	const float Side = FVector::DotProduct(FVector::CrossProduct(Forward, VelocityInPitchPlane), Right);
	return Side < 0.f ? -Angle : Angle;
}

void UFliderMovementComponent::ApplyLift()
{
	LastLiftForce = FVector::ZeroVector;
	if (GetSpeed() < MinSpeedForAerodynamics) // No lift at low speeds
	{
		return;
	}

	const FQuat FlightRotation = GetFlightRotation();

	// Only motion in the pitch plane generates lift, sideways motion does not
	const float EffectiveSpeed = FVector::VectorPlaneProject(GetFlightVelocity(), FlightRotation.GetRightVector()).Size();
	if (EffectiveSpeed < MinSpeedForAerodynamics)
	{
		return;
	}

	// Simplified lift coefficient - Sin allows having a Critical Angle of Attack.
	const float LiftCoefficient = FMath::Clamp(FMath::Sin(GetAngleOfAttack() * 2.f), -0.5f, 1.5f); // TODO - Fix magic numbers

	// Lift acts perpendicular to the wings (along the plane's up vector)
	const float SpeedTerm = LiftReferenceSpeed > 0.f ? FMath::Square(EffectiveSpeed) / LiftReferenceSpeed : EffectiveSpeed;
	LastLiftForce = AddTunedForce(FlightRotation.GetUpVector() * SpeedTerm * LiftMultiplier * LiftCoefficient
		* FMath::Lerp(1.f, StallLift, StallBlend));
	DrawForce(LastLiftForce, FColor::Green);
}

void UFliderMovementComponent::ApplyDrag()
{
	LastDragForce = FVector::ZeroVector;
	const float Speed = GetSpeed();
	if (Speed < MinSpeedForAerodynamics) // No drag at low speeds
	{
		return;
	}

	// NOTE: Drag grows with the square of the speed. It is more realistic and slows the object at high speeds, although
	//		 it can feel floaty. Linear drag lets the object gain more momentum (which can be fun), although it can gain
	//		 too much speed and go out of control.
	LastDragForce = AddTunedForce(-GetFlightVelocity().GetSafeNormal() * Speed * Speed * DragCoefficient);
	DrawForce(LastDragForce, FColor::Purple);
}

void UFliderMovementComponent::ApplySideForce()
{
	LastSideForce = FVector::ZeroVector;
	const float Speed = GetSpeed();
	if (SideForceMultiplier <= 0.f || Speed < MinSpeedForAerodynamics)
	{
		return;
	}

	const FVector Right = GetFlightRotation().GetRightVector();
	const float SideSpeed = FVector::DotProduct(GetFlightVelocity(), Right);
	LastSideForce = AddTunedForce(-Right * SideSpeed * Speed * SideForceMultiplier);
	DrawForce(LastSideForce, FColor::Blue);
}

void UFliderMovementComponent::ApplyAerodynamicStability()
{
	LastStabilityTorque = FVector::ZeroVector;
	const float Speed = GetSpeed();
	if (Speed < MinSpeedForAerodynamics) // No stability torque at low speeds
	{
		return;
	}

	const FVector VelocityNorm = GetFlightVelocity().GetSafeNormal();
	const FVector Forward = GetFlightRotation().GetForwardVector();

	// The rotation axis is perpendicular to velocity and forward. If they are nearly parallel, no correction is needed.
	const FVector RotationAxis = FVector::CrossProduct(Forward, VelocityNorm);
	if (RotationAxis.SizeSquared() < 0.001f)
	{
		return;
	}

	// Torque strength increases with speed and angle
	// NOTE: Use squared speed for more aggressive correction at high speeds
	const float Angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(Forward, VelocityNorm), -1.f, 1.f));
	if (CanApplyForces())
	{
		LastStabilityTorque = RotationAxis.GetSafeNormal() * Angle * Speed * StabilityMultiplier;
		AddAngularAcceleration(LastStabilityTorque);
		DrawTorque(LastStabilityTorque, FColor::Orange);
	}
}

void UFliderMovementComponent::DrawVector(FVector Vector, FColor Color) const
{
	if (!PhysicsTarget)
	{
		return;
	}

	const FVector Start = PhysicsTarget->GetComponentLocation();
	UKismetSystemLibrary::DrawDebugArrow(this, Start, Start + Vector, 100.f, Color, 0.f, 3.f);
}
