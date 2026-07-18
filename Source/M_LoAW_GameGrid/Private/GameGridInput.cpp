// Fill out your copyright notice in the Description page of Project Settings.


#include "GameGridInput.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "GameGridGenerator.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY(GameGridInput);

// Sets default values
AGameGridInput::AGameGridInput()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	AutoReceiveInput = EAutoReceiveInput::Player0;

}

bool AGameGridInput::EnablePlayer()
{
	APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (PlayerController) {
		EnableInput(PlayerController);
		Controller = PlayerController;
		return true;
	}
	UE_LOG(GameGridInput, Warning, TEXT("EnablePlayer Error!"));
	return false;
}

bool AGameGridInput::BindEnchancedInputAction()
{
	if (InputComponent) {
		if (ShowHideGridMeshAction) {
			UEnhancedInputComponent* EnhancedInputComp = Cast<UEnhancedInputComponent>(InputComponent);
			EnhancedInputComp->BindAction(ShowHideGridMeshAction, ETriggerEvent::Completed, this,
				&AGameGridInput::OnShowHideGameGrid);
			return true;
		}
		else {
			UE_LOG(GameGridInput, Warning, TEXT("No setting for input action."));
		}
	}
	UE_LOG(GameGridInput, Warning, TEXT("BindEnchancedInputAction error."));
	return false;
}

bool AGameGridInput::GetGameGridGenerator()
{
	TArray<AActor*> FoundActors;
	FindActorsByClass(AGameGridGenerator::StaticClass(), FoundActors);
	if (FoundActors.Num() == 1) {
		pGG = Cast<AGameGridGenerator>(FoundActors[0]);
		return true;
	}
	UE_LOG(GameGridInput, Warning, TEXT("AGameGridInput::GetGameGridGenerator() Error!"));
	return false;

}

void AGameGridInput::OnShowHideGameGrid(const FInputActionValue& Value)
{
	pGG->ShowHideGameGrid();
}

void AGameGridInput::FindActorsByClass(TSubclassOf<AActor> ActorClass, TArray<AActor*>& Actors)
{
	UWorld* World = GetWorld();
	if (World) {
		UGameplayStatics::GetAllActorsOfClass(World, ActorClass, Actors);
	}
}

// Called when the game starts or when spawned
void AGameGridInput::BeginPlay()
{
	Super::BeginPlay();
	if (!EnablePlayer() || !BindEnchancedInputAction() || !GetGameGridGenerator()) {
		UE_LOG(GameGridInput, Warning, TEXT("AGameGridInput::BeginPlay() Error!"));
	}
	
}

// Called every frame
void AGameGridInput::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

