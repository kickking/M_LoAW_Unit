// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TroopMovingPathGroup.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(TroopMovingPathGroup, Log, All);

class UGridDataGameInstance;
class AGameGridGenerator;
class ATroopMovingPath;

UCLASS()
class M_LOAW_UNIT_API ATroopMovingPathGroup : public AActor
{
	GENERATED_BODY()

private:
	TObjectPtr<ATroopMovingPath> CurrentTroopPath;
	TArray<TObjectPtr<ATroopMovingPath>> RelayTroopPaths;

	TObjectPtr<UGridDataGameInstance> pGI;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	TSubclassOf<class ATroopMovingPath> MovingPathClass;

	int32 LastRelayGoalIndex = -1;

public:	
	// Sets default values for this actor's properties
	ATroopMovingPathGroup();

private:
	ATroopMovingPath* CreateTroopPath();
	bool CreateCurrentTroopPath();
	bool GetGameInstance();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

public:
	void Draw();
	void DrawRelayTroopPaths();
	void DrawCurrentTroopPath();

public:
	FORCEINLINE int32 GetLastGoalIndex()
	{
		return LastRelayGoalIndex;
	}

	FORCEINLINE ATroopMovingPath* GetCurrentTroopPath()
	{
		return CurrentTroopPath;
	}

public:
	void CombinePathsTo(ATroopMovingPath* pPath);
	void ResetPaths();
	bool IsEmpty();
	bool IsCurrentPathEmpty();

	bool CurrrentToRelay();
	bool RemoveLastRelay();

private:
	void UpdateLastGoalIndex();

private:
	void ResetRelayTroopPaths();
};
