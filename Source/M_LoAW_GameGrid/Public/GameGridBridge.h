// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "GameGridStructDefine.h"

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameGridBridge.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(GameGridBridge, Log, All);

USTRUCT(BlueprintType)
struct FStructBridgeSample
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UStaticMesh* BridgeMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float PropOfAll = 0.0f;
};

UCLASS()
class M_LOAW_GAMEGRID_API AGameGridBridge : public AActor
{
	GENERATED_BODY()

private:
	TArray<class UHierarchicalInstancedStaticMeshComponent*> HISMCs;
	bool IsInitHISMC = false;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FStructBridgeSample> Bridges;

public:	
	// Sets default values for this actor's properties
	AGameGridBridge();

	void CreateHISMCForSamples();

	int32 AddBridgeInstance(FStructBridgeRecord& OutRecord, const FVector& Loc, float Width, float Length, int32 Dir);
	int32 AddBridgeInstanceByRecord(const FStructBridgeRecord& InRecord);

private:
	int32 GetRandomSampleIndex();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
