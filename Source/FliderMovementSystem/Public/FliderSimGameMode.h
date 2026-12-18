// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "FliderSimRunner.h"
#include "FliderSimGameMode.generated.h"

/**
 * 
 */
UCLASS()
class FLIDERMOVEMENTSYSTEM_API AFliderSimGameMode : public AGameMode
{
	GENERATED_BODY()
	
public:
	AFliderSimGameMode() : SimRunner() {}
	
	FliderSimRunner SimRunner;
	
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
};
