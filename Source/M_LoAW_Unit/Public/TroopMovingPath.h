// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "PMCRender.h"

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TroopMovingPath.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(TroopMovingPath, Log, All);

class UGridDataGameInstance;
class AGameGridGenerator;

UCLASS()
class M_LOAW_UNIT_API ATroopMovingPath : public AActor
{
	GENERATED_BODY()
	
private:
	PMCRender PathRender;

	TObjectPtr<UGridDataGameInstance> pGI;
	TObjectPtr<AGameGridGenerator> pGG;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Material", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMaterialInstance> PathMaterialIns = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Param", meta = (AllowPrivateAccess = "true"))
	float PathRadius = 75.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Param", meta = (AllowPrivateAccess = "true"))
	float PathZOffset = 1.f;

public:	
	// Sets default values for this actor's properties
	ATroopMovingPath();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

public:
	void DrawPath(int32 Goal, int32 Start, const TMap<int32, int32>& CameFrom);
	void DrawPath(const TArray<int32> Path);

private:
	void SetPathAllLineDatas(const TArray<int32>& Path);
	void SetLineData(int32 Start, int32 End, int32 Next, int32 LoopIndex);
	float GetSignedRadianBetweenVectors(FVector VecA, FVector VecB, FVector VxisRef);

public:
	FORCEINLINE void SetPGI(UGridDataGameInstance* GI)
	{
		pGI = GI;
	}

	FORCEINLINE void SetPGG(AGameGridGenerator* GG)
	{
		pGG = GG;
	}

};
