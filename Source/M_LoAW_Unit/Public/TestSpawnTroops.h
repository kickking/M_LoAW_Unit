// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TestSpawnTroops.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(TestSpawnTroops, Log, All);

UCLASS()
class M_LOAW_UNIT_API ATestSpawnTroops : public AActor
{
	GENERATED_BODY()

private:
	TObjectPtr<APlayerController> Controller;
	TObjectPtr<class UGridDataGameInstance> pGI;
	TObjectPtr<class AGameGridGenerator> pGG;
	TObjectPtr<class ATerrainInput> pTI;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Troop", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<class ATroopBase> TroopClass;

	//TArray<TObjectPtr<class ATroopBase>> SpawnedTroops = {};
	TQueue<TObjectPtr<class ATroopBase>> SpawnedTroops = {};

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Troop", meta = (AllowPrivateAccess = "true"))
	int32 SpawnedMaxSize = 2;

	int32 CurrentSpawnedSize = 0;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Input")
	TObjectPtr<class UInputAction> SpawnTroopsAction;

public:	
	// Sets default values for this actor's properties
	ATestSpawnTroops();

private:
	bool EnablePlayer();
	bool BindEnchancedInputAction();
	bool GetGameInstance();
	bool GetGameGridGenerator();
	bool GetTerrainInput();

	UFUNCTION()
	void OnSpawnTroop(const FInputActionValue& Value);

	void SpawnTroopAt(const FVector2D& MousePos);
	void AddTroopQueue(class ATroopBase* pTroop, class Hex& hex);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
