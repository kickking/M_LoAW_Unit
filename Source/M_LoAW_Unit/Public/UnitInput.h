// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UnitInput.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(UnitInput, Log, All);

#define COLLISION_UNITSELECT ECC_GameTraceChannel1

UCLASS()
class M_LOAW_UNIT_API AUnitInput : public AActor
{
	GENERATED_BODY()

private:
	APlayerController* Controller;

	AActor* SelectActor;

	TObjectPtr<class UGridDataGameInstance> pGI;
	TObjectPtr<class ATerrainInput> pTI;
	TObjectPtr<class AGameGridGenerator> pGG;

	TObjectPtr<class ATroopMovingPath> TestGridMarkPath;

	int32 MouseOverGridIndex = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	TSubclassOf<class ATroopMovingPath> MovingPathClass;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Input")
	TObjectPtr<class UInputAction> UnitSelectAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Input")
	TObjectPtr<class UInputAction> UnitDeSelectAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Timer")
	float TimingForWaitTerrain = 0.1;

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

	bool GetGameInstance();
	bool GetTerrainInput();
	bool GetGameGridGenerator();

	void CreateTestPath();

	void CheckMouseOver();
	void MouseOverGrid(const FVector2D& MousePos);

	void FindActors(TSubclassOf<AActor> ActorClass, TArray<AActor*>& Actors);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
