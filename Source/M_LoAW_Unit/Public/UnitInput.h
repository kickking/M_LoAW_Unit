// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UnitInput.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(UnitInput, Log, All);

class ATroopMovingPathGroup;

UCLASS()
class M_LOAW_UNIT_API AUnitInput : public AActor
{
	GENERATED_BODY()

private:
	APlayerController* Controller;

	AActor* SelectActor = nullptr;
	AActor* MouseOverActor = nullptr;

	TObjectPtr<class UGridDataGameInstance> pGI;
	TObjectPtr<class ATerrainInput> pTI;
	TObjectPtr<class AGameGridGenerator> pGG;

	TObjectPtr<ATroopMovingPathGroup> PathGroup;

	//TObjectPtr<class ATroopMovingPath> TroopPath;
	//TArray<int32> PathIndices = {};
	int32 CurrentShiftConfirmTimes = 0;
	//TArray<int32> ShiftConfirmPointIndices = {};

	int32 MouseOverGridIndex = -1;
	bool HasDrawSelectPath = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	TSubclassOf<class ATroopMovingPath> MovingPathClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	TSubclassOf<ATroopMovingPathGroup> PathGroupClass;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Input")
	TObjectPtr<class UInputAction> UnitSelectAction;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Input")
	TObjectPtr<class UInputAction> UnitDeSelectAction;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Input")
	TObjectPtr<class UInputAction> UnitConfirmAction;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Input")
	TObjectPtr<class UInputAction> UnitShiftConfirmAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Timer")
	float TimingForWaitTerrain = 0.1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Timer")
	int32 ShiftConfirmTimesMax = 5;

public:	
	// Sets default values for this actor's properties
	AUnitInput();

private:
	bool EnablePlayer();
	bool BindEnchancedInputAction();

	UFUNCTION()
	void OnUnitSelect(const FInputActionValue& Value);

	UFUNCTION()
	void OnUnitDeSelect(const FInputActionValue& Value);
	void DeSelectUnit();

	UFUNCTION()
	void OnUnitConfirm(const FInputActionValue& Value);

	UFUNCTION()
	void OnUnitShiftConfirm(const FInputActionValue& Value);

	bool GetGameInstance();
	bool GetTerrainInput();
	bool GetGameGridGenerator();

	//void CreateTroopPath();
	bool CreatePathGroup();

	void CheckMouseOver();
	void DoMouseOver(const FVector2D& MousePos);
	void DoMouseOverSelect(const FVector2D& MousePos);
	void DoMouseOverShowSelectPath();
	void DoMouseOverGrid(const FVector2D& MousePos);
	void DoMouseOverNotSelect();

	AActor* GetMouseHitUnitSelect();

	void FindActorsByClass(TSubclassOf<AActor> ActorClass, TArray<AActor*>& Actors);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
