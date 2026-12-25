#include "FliderMovementComponent.h"

#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"
#include "Kismet/KismetSystemLibrary.h"

DEFINE_LOG_CATEGORY_STATIC(LogFliderMovement, Log, All);

namespace
{
	/** The body mass in kg at which the tuning values are plain accelerations. Forces are the tuned value times this. */
	constexpr float TuningMass = 100.f;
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

	if (!CanApplyForces())
	{
		UE_LOG(LogFliderMovement, Warning, TEXT("%s has no physics target that simulates physics, so it will not fly. Give the actor a simulating root primitive or call SetPhysicsTarget."), *GetPathName());
	}
}

void UFliderMovementComponent::SetPhysicsTarget(UPrimitiveComponent* NewTarget)
{
	const AActor* Owner = GetOwner();
	PhysicsTarget = NewTarget ? NewTarget : (Owner ? Cast<UPrimitiveComponent>(Owner->GetRootComponent()) : nullptr);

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
	}
	bThrottleApplied = false;

	ApplyDrag();
	ApplyGravity();
	ApplyLift();
	ApplyAerodynamicStability();

	if (bDebugForces)
	{
		DrawVector(GetFlightVelocity(), FColor::Yellow);
	}
}

bool UFliderMovementComponent::CanApplyForces() const
{
	// Physics can be switched off during play (for example when the plane is destroyed); forces would then only warn.
	return PhysicsTarget && PhysicsTarget->IsSimulatingPhysics();
}

void UFliderMovementComponent::AddAcceleration(const FVector& Acceleration) const
{
	if (CanApplyForces())
	{
		PhysicsTarget->AddForce(Acceleration, NAME_None, true);
	}
}

FVector UFliderMovementComponent::AddTunedForce(const FVector& AccelerationAt100Kg) const
{
	if (!CanApplyForces())
	{
		return FVector::ZeroVector;
	}

	const FVector Force = AccelerationAt100Kg * TuningMass;
	PhysicsTarget->AddForce(Force);
	return Force / PhysicsTarget->GetMass();
}

void UFliderMovementComponent::AddAngularAcceleration(const FVector& Acceleration) const
{
	if (CanApplyForces())
	{
		PhysicsTarget->AddTorqueInRadians(Acceleration, NAME_None, true);
	}
}

void UFliderMovementComponent::Pitch(float ActionValue)
{
	AddAngularAcceleration(GetFlightRotation().GetRightVector() * ActionValue * PitchMultiplier);
}

void UFliderMovementComponent::Roll(float ActionValue)
{
	AddAngularAcceleration(GetFlightRotation().GetForwardVector() * ActionValue * RollMultiplier);
}

void UFliderMovementComponent::Yaw(float ActionValue)
{
	AddAngularAcceleration(GetFlightRotation().GetUpVector() * ActionValue * YawMultiplier);
}

void UFliderMovementComponent::ApplyThrottle(float ActionValue)
{
	if (!CanApplyForces())
	{
		return;
	}

	ThrustLevel = FMath::Min(FMath::Clamp(ActionValue, 0.f, 1.f), ThrottleLimit);
	bThrottleApplied = true;
	AddTunedForce(GetFlightRotation().GetForwardVector() * Throttle * ThrustLevel);
	OnThrustApplied.Broadcast(ThrustLevel);
}

void UFliderMovementComponent::SetThrottleLimit(float NewLimit)
{
	ThrottleLimit = FMath::Clamp(NewLimit, 0.f, 1.f);
}

bool UFliderMovementComponent::CanApplyThrust() const
{
	return ThrottleLimit > 0.f && CanApplyForces();
}

void UFliderMovementComponent::ApplyGravity()
{
	// Gravity always points down (world). Weight grows with mass, so the acceleration is the same for every mass.
	const FVector GravityForce = FVector::DownVector * Gravity;
	AddAcceleration(GravityForce);

	if (bDebugForces)
	{
		DrawVector(GravityForce, FColor::Cyan);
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
	const FVector Lift = AddTunedForce(FlightRotation.GetUpVector() * EffectiveSpeed * LiftMultiplier * LiftCoefficient);

	if (bDebugForces)
	{
		DrawVector(Lift, FColor::Green);
	}
}

void UFliderMovementComponent::ApplyDrag()
{
	const float Speed = GetSpeed();
	if (Speed < MinSpeedForAerodynamics) // No drag at low speeds
	{
		return;
	}

	// NOTE: Drag grows with the square of the speed. It is more realistic and slows the object at high speeds, although
	//		 it can feel floaty. Linear drag lets the object gain more momentum (which can be fun), although it can gain
	//		 too much speed and go out of control.
	const FVector Drag = AddTunedForce(-GetFlightVelocity().GetSafeNormal() * Speed * Speed * DragCoefficient);

	if (bDebugForces)
	{
		DrawVector(Drag, FColor::Purple);
	}
}

void UFliderMovementComponent::ApplyAerodynamicStability()
{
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
	const FVector StabilityTorque = RotationAxis.GetSafeNormal() * Angle * Speed * StabilityMultiplier;
	AddAngularAcceleration(StabilityTorque);

	if (bDebugForces)
	{
		DrawVector(StabilityTorque, FColor::Orange);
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
