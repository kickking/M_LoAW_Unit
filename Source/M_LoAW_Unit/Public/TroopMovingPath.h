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
	
public:
	TArray<int32> PathIndices = {};

private:
	PMCRender PathRender;
	PMCRender GoalArrowRender;

	FTimerHandle DelayHandle;

	TObjectPtr<UGridDataGameInstance> pGI;
	TObjectPtr<AGameGridGenerator> pGG;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Material", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMaterialInstance> PathMaterialIns = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Material", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMaterialInstance> GoalArrowMaterialIns = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Material", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMaterialInstance> GrayPathMaterialIns = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Material", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMaterialInstance> GrayGoalArrowMaterialIns = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Material", meta = (AllowPrivateAccess = "true"))
	int32 StencilValuePath = 2;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Material", meta = (AllowPrivateAccess = "true"))
	int32 StencilValueArrow = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Material", meta = (AllowPrivateAccess = "true"))
	int32 StencilValueGray = 4;


	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Param|Delay", meta = (AllowPrivateAccess = "true"))
	float DelayTimerRate = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Param|Path", meta = (AllowPrivateAccess = "true"))
	float PathRadiusRatio = 0.2;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Param|Path", meta = (AllowPrivateAccess = "true"))
	float PathZOffset = 32.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Param|Path", meta = (AllowPrivateAccess = "true"))
	float PathZOffsetGray = 31.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Param|Goal", meta = (AllowPrivateAccess = "true"))
	float GoalRadiusRatio = 0.8;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Param|Goal", meta = (AllowPrivateAccess = "true"))
	float GoalZOffset = 42.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Param|Goal", meta = (AllowPrivateAccess = "true"))
	float GoalZOffsetGray = 41.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Param|Goal", meta = (AllowPrivateAccess = "true"))
	int32 GoalParts = 12;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Param|Arrow", meta = (AllowPrivateAccess = "true"))
	float GoalArrowEdgeRatio = 4.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Param|Arrow", meta = (AllowPrivateAccess = "true"))
	float GoalArrowCenterRatio = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Param|Arrow", meta = (AllowPrivateAccess = "true"))
	float GoalArrowHalfAngle = 20.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Param|Arrow", meta = (AllowPrivateAccess = "true"))
	float GoalArrowRotationSpeed = 120.f;

public:	
	// Sets default values for this actor's properties
	ATroopMovingPath();

private:
	bool GetGameInstance();
	bool CheckMaterials();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

public:
	//void DrawPath(int32 Goal, int32 Start, const TMap<int32, int32>& CameFrom);
	void DrawPath(const TArray<int32> Path, bool IsGray = false, bool IsDrawArrow = true);

public:
	UFUNCTION()
	void Draw(bool IsGray = false, bool IsDrawArrow = true);
	UFUNCTION()
	void ResetRenders();

	void DelayDraw(bool IsGray = false, bool IsDrawArrow = true);
	void DelayResetRenders();

private:
	void CancelDelay();

private:
	void SetPathAllLineDatas(const TArray<int32>& Path, bool IsGray);
	void SetLineData(int32 Start, int32 End, int32 Next, int32 LoopIndex, bool IsGray);
	float GetSignedRadianBetweenVectors(FVector VecA, FVector VecB, FVector VxisRef);

	void SetGoalData(int32 GoalIndex, bool IsGray);

	void SetGoalArrowData(int32 GoalIndex, bool IsGray);
	void RotateGoalArrow(float DeltaTime);

public:
	int32 GetGoalIndex();

public:
	FORCEINLINE void CopyFrom(ATroopMovingPath* pPath)
	{
		PathIndices = pPath->PathIndices;
	}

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
