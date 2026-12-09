// Fill out your copyright notice in the Description page of Project Settings.


#include "GameGridBridgeGenerator.h"

DEFINE_LOG_CATEGORY(GameGridBridgeGenerator);

// Sets default values
AGameGridBridgeGenerator::AGameGridBridgeGenerator()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

}

// Called when the game starts or when spawned
void AGameGridBridgeGenerator::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AGameGridBridgeGenerator::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AGameGridBridgeGenerator::CreateBridgeLevelBridges()
{
	for (auto& BLBPair : BridgeLevelToBridge)
	{
		if (BLBPair.Value) {
			BLBPair.Value->CreateHISMCForSamples();
		}
	}
}

int32 AGameGridBridgeGenerator::AddBridgeByBridgeLevel(int32 BridgeLevel, FStructBridgeRecord& OutRecord, 
	const FVector& Loc, float Width, float Length, int32 Dir)
{
	int32 Ret = -1;
	for (const auto& BLBPair : BridgeLevelToBridge)
	{
		FIntPoint Key = BLBPair.Key;
		if (BridgeLevel >= Key.X && BridgeLevel <= Key.Y)
		{
			AGameGridBridge* Bridge = BridgeLevelToBridge[Key];
			if (Bridge) {
				Ret = Bridge->AddBridgeInstance(OutRecord, Loc, Width, Length, Dir);
			}
			break;
		}
	}
	
	return Ret;
}

