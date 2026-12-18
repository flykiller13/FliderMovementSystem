// Fill out your copyright notice in the Description page of Project Settings.


#include "FliderSimGameMode.h"

void AFliderSimGameMode::BeginPlay()
{
	Super::BeginPlay();
	
	FFliderState InitialState;
	InitialState.Velocity.X = 100.0f;
	
	SimRunner.Start(InitialState);
	
	UE_LOG(LogGameMode, Log, TEXT("Flider Sim Begin Play"));
}

void AFliderSimGameMode::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	const FFliderState& State = SimRunner.GetState();
	
}
