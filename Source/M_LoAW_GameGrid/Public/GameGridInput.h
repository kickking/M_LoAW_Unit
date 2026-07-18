// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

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
	TObjectPtr<class AGameGridGenerator> pGG;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Input")
	TObjectPtr<class UInputAction> ShowHideGridMeshAction;

public:	
	// Sets default values for this actor's properties
	AGameGridInput();

private:
	bool EnablePlayer();
	bool BindEnchancedInputAction();
	bool GetGameGridGenerator();

	UFUNCTION()
	void OnShowHideGameGrid(const FInputActionValue& Value);

	void FindActorsByClass(TSubclassOf<AActor> ActorClass, TArray<AActor*>& Actors);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
