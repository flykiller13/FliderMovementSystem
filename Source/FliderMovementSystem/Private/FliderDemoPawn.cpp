// Fill out your copyright notice in the Description page of Project Settings.


#include "FliderDemoPawn.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "FliderMovementComponent.h"
#include "UObject/ConstructorHelpers.h"

AFliderDemoPawn::AFliderDemoPawn()
{
	// BP_FliderDemoPawn applies throttle on tick
	PrimaryActorTick.bCanEverTick = true;

	FliderMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FliderMesh"));
	SetRootComponent(FliderMesh);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/FliderMovementSystem/SM_Flider.SM_Flider"));
	if (PlaneMesh.Succeeded())
	{
		FliderMesh->SetStaticMesh(PlaneMesh.Object);
	}
	FliderMesh->SetCollisionProfileName("PhysicsActor");
	FliderMesh->SetSimulatePhysics(true);
	FliderMesh->SetMassOverrideInKg(NAME_None, 100.f); // The mass the tuning values are made for

	// Flies the root by default and sets its gravity and damping
	FlightMovement = CreateDefaultSubobject<UFliderMovementComponent>(TEXT("FlightMovement"));
}

void AFliderDemoPawn::PitchFlider(float ActionValue)
{
	FlightMovement->Pitch(ActionValue);
}

void AFliderDemoPawn::RollFlider(float ActionValue)
{
	FlightMovement->Roll(ActionValue);
}

void AFliderDemoPawn::YawFlider(float ActionValue)
{
	FlightMovement->Yaw(ActionValue);
}

void AFliderDemoPawn::ApplyThrottle(float ActionValue)
{
	FlightMovement->ApplyThrottle(ActionValue);
}

float AFliderDemoPawn::GetSpeed() const
{
	return FlightMovement->GetSpeed();
}
