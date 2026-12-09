// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "M_LoAW_GridData/Public/Hex.h"

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameGridInput.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(GameGridInput, Log, All);

UCLASS()
class M_LOAW_GAMEGRID_API AGameGridInput : public AActor
{
	GENERATED_BODY()
private:

	TObjectPtr<APlayerController> Controller;
	TObjectPtr<class UGridDataGameInstance> pGI;
	TObjectPtr<class AGameGridGenerator> pGG;
	TObjectPtr<class ATerrainInput> pTI;

	//Delegate
	FTimerDynamicDelegate CheckMouseOverDelegate;

	FTimerHandle CheckTimerHandle;

	Hex CheckHex;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Input")
	TObjectPtr<class UInputAction> ShowHideGridMeshAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Timer")
	float CheckTimerRate = 0.02f;

public:	
	// Sets default values for this actor's properties
	AGameGridInput();

private:
	void BindDelegate();
	bool EnablePlayer();
	bool BindEnchancedInputAction();
	bool GetGameInstance();
	bool GetGameGridGenerator();
	bool GetTerrainInput();

	UFUNCTION()
	void CheckMouseOver();

	void MouseOverGrid(const FVector2D& MousePos);

	UFUNCTION()
	void OnShowHideGameGrid(const FInputActionValue& Value);

	void FindActorsByClass(TSubclassOf<AActor> ActorClass, TArray<AActor*>& Actors);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

public:
	UFUNCTION(BlueprintCallable)
	void StartCheckMouseOver();

	UFUNCTION(BlueprintCallable)
	void StopCheckMouseOver();

};
