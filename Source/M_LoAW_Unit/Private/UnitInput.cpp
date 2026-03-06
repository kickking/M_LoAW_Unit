// Fill out your copyright notice in the Description page of Project Settings.


#include "UnitInput.h"
#include "EnhancedInputComponent.h"
#include "UnitSelectableInterface.h"
#include "Kismet/GameplayStatics.h"
#include "M_LoAW_Terrain/Public/TerrainInput.h"

DEFINE_LOG_CATEGORY(UnitInput);

// Sets default values
AUnitInput::AUnitInput()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	AutoReceiveInput = EAutoReceiveInput::Player0;
	BindDelegate();

}

bool AUnitInput::EnablePlayer()
{
	APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (PlayerController) {
		EnableInput(PlayerController);
		Controller = PlayerController;
		return true;
	}
	UE_LOG(UnitInput, Warning, TEXT("EnablePlayer Error!"));
	return false;
}

bool AUnitInput::BindEnchancedInputAction()
{
	if (InputComponent) {
		if (UnitSelectAction && UnitDeSelectAction) {
			UEnhancedInputComponent* EnhancedInputComp = Cast<UEnhancedInputComponent>(InputComponent);
			EnhancedInputComp->BindAction(UnitSelectAction, ETriggerEvent::Completed, this,
				&AUnitInput::OnUnitSelect);
			EnhancedInputComp->BindAction(UnitDeSelectAction, ETriggerEvent::Completed, this,
				&AUnitInput::OnUnitDeSelect);

			UnitSelectAction->bConsumeInput = false;
			UnitDeSelectAction->bConsumeInput = false;
			return true;
		}
		else {
			UE_LOG(UnitInput, Warning, TEXT("No setting Input Action."));
		}
	}
	UE_LOG(UnitInput, Warning, TEXT("BindEnchancedInputAction error."));
	return false;
}

void AUnitInput::BindDelegate()
{
	TerrainInputDelegate.BindUFunction(Cast<UObject>(this), TEXT("OnTerrainInput"));
}

void AUnitInput::OnUnitSelect(const FInputActionValue& Value)
{
	if (Controller)
	{
		if (pTI && pTI->IsMouseMoveBlock())
		{
			if (!SelectActor)
			{
				FHitResult Result;
				Controller->GetHitResultUnderCursor(COLLISION_UNITSELECT, false, Result);
				SelectActor = Result.GetActor();
				if (SelectActor)
				{
					if (SelectActor->GetClass()->ImplementsInterface(UUnitSelectableInterface::StaticClass()))
					{
						IUnitSelectableInterface* ISelector = Cast<IUnitSelectableInterface>(SelectActor);
						ISelector->SelectUnit(true);
					}
				}
			}
		}
	}

}

void AUnitInput::OnUnitDeSelect(const FInputActionValue& Value)
{
	if (Controller)
	{
		if (pTI && pTI->IsMouseMoveBlock())
		{
			if (SelectActor)
			{
				if (SelectActor->GetClass()->ImplementsInterface(UUnitSelectableInterface::StaticClass()))
				{
					IUnitSelectableInterface* ISelector = Cast<IUnitSelectableInterface>(SelectActor);
					ISelector->SelectUnit(false);
					SelectActor = nullptr;
				}
			}
		}
	}
}

void AUnitInput::OnTerrainInput()
{
	TArray<AActor*> FoundActors;
	FindActors(ATerrainInput::StaticClass(), FoundActors);
	if (FoundActors.Num() == 1) {
		pTI = Cast<ATerrainInput>(FoundActors[0]);
	}
	else {
		FTimerHandle TimerHandle;
		GetWorldTimerManager().SetTimer(TimerHandle, TerrainInputDelegate, TimingForWaitTerrain, false);
	}
}

void AUnitInput::FindActors(TSubclassOf<AActor> ActorClass, TArray<AActor*>& Actors)
{
	UWorld* World = GetWorld();
	if (World) {
		UGameplayStatics::GetAllActorsOfClass(World, ActorClass, Actors);
	}
}

// Called when the game starts or when spawned
void AUnitInput::BeginPlay()
{
	Super::BeginPlay();
	
	if (!EnablePlayer() || !BindEnchancedInputAction()) {
		UE_LOG(UnitInput, Warning, TEXT("AUnitInput::BeginPlay() Error!"));
	}

	FTimerHandle TimerHandleTI;
	GetWorldTimerManager().SetTimer(TimerHandleTI, TerrainInputDelegate, TimingForWaitTerrain, false);
}

// Called every frame
void AUnitInput::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

