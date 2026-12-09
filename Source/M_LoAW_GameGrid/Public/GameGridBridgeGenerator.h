// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "GameGridBridge.h"
#include "GameGridStructDefine.h"

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameGridBridgeGenerator.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(GameGridBridgeGenerator, Log, All);

UCLASS()
class M_LOAW_GAMEGRID_API AGameGridBridgeGenerator : public AActor
{
	GENERATED_BODY()
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom")
	TMap<FIntPoint, AGameGridBridge*> BridgeLevelToBridge;

public:	
	// Sets default values for this actor's properties
	AGameGridBridgeGenerator();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

public:
	void CreateBridgeLevelBridges();
	int32 AddBridgeByBridgeLevel(int32 BridgeLevel, FStructBridgeRecord& OutRecord, const FVector& Loc, float Width, float Length, int32 Dir);

};
