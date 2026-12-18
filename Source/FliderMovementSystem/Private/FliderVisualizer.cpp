// Fill out your copyright notice in the Description page of Project Settings.


#include "FliderVisualizer.h"

#include "FliderSimGameMode.h"

// Sets default values
AFliderVisualizer::AFliderVisualizer()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AFliderVisualizer::BeginPlay()
{
	Super::BeginPlay();
	
	GM = GetWorld()->GetAuthGameMode<AFliderSimGameMode>();
	
}

// Called every frame
void AFliderVisualizer::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	// Grab flider sim transform, convert to unreal structs
	FVector FliderPosition = FVector(GM->SimRunner.GetState().Position.X, GM->SimRunner.GetState().Position.Y, GM->SimRunner.GetState().Position.Z);
	FQuat FliderRotation = FQuat(GM->SimRunner.GetState().Rotation.X, GM->SimRunner.GetState().Rotation.Y, GM->SimRunner.GetState().Rotation.Z, GM->SimRunner.GetState().Rotation.W);
	
	GEngine->AddOnScreenDebugMessage(1, 1.0f, FColor::Yellow, FString::Printf(TEXT("Flider Location: %s"), *FliderPosition.ToString()));
	GEngine->AddOnScreenDebugMessage(2, 1.0f, FColor::Blue, FString::Printf(TEXT("Flider Rotation: %s"), *FliderRotation.ToString()));
	
	SetActorLocationAndRotation(FliderPosition, FliderRotation);
}

