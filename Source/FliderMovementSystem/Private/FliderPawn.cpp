// Fill out your copyright notice in the Description page of Project Settings.


#include "FliderPawn.h"

#include "Components/SphereComponent.h"
#include "FliderMovementComponent.h"

AFliderPawn::AFliderPawn()
{
	// BP_Flider applies throttle on tick
	PrimaryActorTick.bCanEverTick = true;

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	SetRootComponent(Sphere);
	Sphere->SetCollisionProfileName("PhysicsActor");
	Sphere->SetSimulatePhysics(true);

	// Flies the root by default and sets its gravity and damping
	FlightMovement = CreateDefaultSubobject<UFliderMovementComponent>(TEXT("FlightMovement"));
}

void AFliderPawn::PitchFlider(float ActionValue)
{
	FlightMovement->Pitch(ActionValue);
}

void AFliderPawn::RollFlider(float ActionValue)
{
	FlightMovement->Roll(ActionValue);
}

void AFliderPawn::YawFlider(float ActionValue)
{
	FlightMovement->Yaw(ActionValue);
}

void AFliderPawn::ApplyThrottle(float ActionValue)
{
	FlightMovement->ApplyThrottle(ActionValue);
}

float AFliderPawn::GetSpeed() const
{
	return FlightMovement->GetSpeed();
}
