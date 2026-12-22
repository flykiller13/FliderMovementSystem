// Fill out your copyright notice in the Description page of Project Settings.


#include "FliderPawn.h"

#include "Components/SphereComponent.h"
#include "Kismet/KismetSystemLibrary.h"

// Sets default values
AFliderPawn::AFliderPawn()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	SetRootComponent(Sphere);

	Sphere->SetCollisionProfileName("PhysicsActor");
	Sphere->SetSimulatePhysics(true);
	Sphere->SetEnableGravity(false); // We use custom gravity like real men
	Sphere->SetAngularDamping(2.0f);
	Sphere->SetLinearDamping(0.f); // We use our own **exponential** drag

	// Set default flight values
	Throttle = 10000.f;
	Gravity = 980.f;
	LiftMultiplier = 5.f;
	DragCoefficient = 0.001f;
	StabilityMultiplier = 0.001f;
	PitchMultiplier = 4.f;
	RollMultiplier = 6.f;
	YawMultiplier = 4.f;
}

// Called when the game starts or when spawned
void AFliderPawn::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AFliderPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Apply forces
	// Throttle is applied on tick through blueprints, based on input. Uncomment this if you want constant thrust.
	// ApplyThrottle(1.f);
	ApplyDrag();
	ApplyGravity();
	ApplyLift();

	// Stabilize flider towards velocity
	ApplyAerodynamicStability();
	
	if (bDebugForces) // Draw Velocity
		DrawVector(GetVelocity(), FColor::Yellow);
}

// Called to bind functionality to input
void AFliderPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

void AFliderPawn::PitchFlider(float ActionValue)
{
	// Rotation axis is the RIGHT vector
	FVector PitchForce = GetActorRightVector() * ActionValue * PitchMultiplier;
	if (Sphere)
		Sphere->AddTorqueInRadians(PitchForce, NAME_None, true);
}

void AFliderPawn::RollFlider(float ActionValue)
{
	// Rotation axis is the FORWARD vector
	FVector RollForce = GetActorForwardVector() * ActionValue * RollMultiplier;
	if (Sphere)
		Sphere->AddTorqueInRadians(RollForce, NAME_None, true);
}

void AFliderPawn::YawFlider(float ActionValue)
{
	// Rotation axis is the UP vector
	FVector YawForce = GetActorUpVector() * ActionValue * YawMultiplier;
	if (Sphere)
		Sphere->AddTorqueInRadians(YawForce, NAME_None, true);
}

void AFliderPawn::ApplyThrottle(float ActionValue)
{
	FVector ThrottleForce = GetActorForwardVector() * GetEffectiveThrottleForce(ActionValue);
	if (Sphere)
		Sphere->AddForce(ThrottleForce, NAME_None, true);
	OnThrottleApplied.Broadcast(ActionValue);
}

float AFliderPawn::GetEffectiveThrottleForce(float ActionValue) const
{
	return Throttle * ActionValue * FMath::Clamp(ThrottleLimit, 0.f, 1.f);
}

void AFliderPawn::ApplyGravity()
{
	// Gravity always points down (world)
	FVector GravityForce = FVector(0,0,-1) * Gravity;
	
	if (Sphere)
		Sphere->AddForce(GravityForce, NAME_None, true);
	
	if (bDebugForces)
		DrawVector(GravityForce, FColor::Cyan);
}

float AFliderPawn::GetSpeed() const
{
	return GetVelocity().Size();
}

float AFliderPawn::GetAngleOfAttack() const
{
	// Project velocity onto the plane's pitch plane (remove sideways component)
	FVector VelocityNorm = GetVelocity().GetSafeNormal();
	FVector VelocityInPitchPlane = FVector::VectorPlaneProject(VelocityNorm, GetActorRightVector());
	
	if (VelocityInPitchPlane.SizeSquared() < 0.01f) // Nearly pure sideways motion
		return 0.f;
	
	VelocityInPitchPlane.Normalize();
	FVector ForwardNorm = GetActorForwardVector();

	// Determine the angle between the flider's nose and the forward velocity
	float DotProduct = FVector::DotProduct(ForwardNorm, VelocityInPitchPlane);
	DotProduct = FMath::Clamp(DotProduct, -1.f, 1.f);
	float AngleRad = FMath::Acos(DotProduct);
	
	// Determine if angle is positive or negative using the up vector
	FVector Cross = FVector::CrossProduct(ForwardNorm, VelocityInPitchPlane);
	float Sign = FVector::DotProduct(Cross, GetActorRightVector());
	
	// Apply sign to angle
	if (Sign < 0.f)
	{
		AngleRad = -AngleRad;
	}
	
	return AngleRad;
}

void AFliderPawn::ApplyLift()
{
	float Speed = GetSpeed();
	if (Speed < MinSpeedForAerodynamics) // No lift at low speeds
		return;

	// Project velocity onto pitch plane to ignore sideways velocity
	FVector Velocity = GetVelocity();
	FVector VelocityInPitchPlane = FVector::VectorPlaneProject(Velocity, GetActorRightVector());
	float EffectiveSpeed = VelocityInPitchPlane.Size();
	
	// Only generate lift when moving forward/backward (not pure sideways)
	if (EffectiveSpeed < MinSpeedForAerodynamics)
		return;
	
	float AngleOfAttack = GetAngleOfAttack();
	
	// Simplified lift coefficient - Sin allows having a Critical Angle of Attack.
	float LiftCoefficient = FMath::Sin(AngleOfAttack * 2.f); // TODO - Fix magic numbers
	LiftCoefficient = FMath::Clamp(LiftCoefficient, -0.5f, 1.5f);

	// Lift acts perpendicular to the wings (along the plane's up vector)
	FVector LiftDirection = GetActorUpVector();
	
	// Calculate lift force
	FVector LiftForce = LiftDirection * EffectiveSpeed * LiftMultiplier * LiftCoefficient;
	
	if (Sphere)
		Sphere->AddForce(LiftForce, NAME_None, true);
	
	if (bDebugForces) // DEBUG
		DrawVector(LiftForce, FColor::Green);
}

void AFliderPawn::ApplyDrag()
{
	float Speed = GetSpeed();
	if (Speed < MinSpeedForAerodynamics) // No drag at low speeds
		return;

	// Drag acts opposite the velocity
	// NOTE: Exponential Drag - More realistic and slows the object at high speeds, although it can feel floaty.
	//		 Normal Drag - Allows the object to gain more momentum (which can be fun), although it can
	//		 gain too much speed and go out of control
	FVector DragForce = -GetVelocity().GetSafeNormal() * Speed * Speed * DragCoefficient;
	
	if (Sphere)
		Sphere->AddForce(DragForce, NAME_None, true);
	
	if (bDebugForces) // DEBUG
		DrawVector(DragForce, FColor::Purple);
}

void AFliderPawn::ApplyAerodynamicStability()
{
	float Speed = GetSpeed();
	if (Speed < MinSpeedForAerodynamics) // No stability torque at low speeds
		return;
	
	FVector VelocityNorm = GetVelocity().GetSafeNormal();
	FVector ForwardNorm = GetActorForwardVector();
	
	// Calculate the rotation axis - Perpendicular to velocity and forward
	FVector RotationAxis = FVector::CrossProduct(ForwardNorm, VelocityNorm);
	
	// If vectors are nearly parallel, no correction needed
	if (RotationAxis.SizeSquared() < 0.001f)
		return;
	
	// Calculate angle between forward and velocity
	float DotProduct = FVector::DotProduct(ForwardNorm, VelocityNorm);
	DotProduct = FMath::Clamp(DotProduct, -1.f, 1.f);
	float Angle = FMath::Acos(DotProduct);
	
	// Torque strength increases with speed and angle
	// NOTE: Use squared speed for more aggressive correction at high speeds
	float TorqueStrength = Angle * Speed * StabilityMultiplier;
	
	FVector StabilityTorque = RotationAxis.GetSafeNormal() * TorqueStrength;

	if (Sphere)
		Sphere->AddTorqueInRadians(StabilityTorque, NAME_None, true);

	if (bDebugForces) // DEBUG
		DrawVector(StabilityTorque, FColor::Orange);
}

void AFliderPawn::DrawVector(FVector Vector, FColor Color)
{
	UKismetSystemLibrary::DrawDebugArrow(
		GetWorld(),
		GetActorLocation(),
		GetActorLocation() + Vector,
		100.f,
		Color,
		0.f,
		3.f
	);
}

