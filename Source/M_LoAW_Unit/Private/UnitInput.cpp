// Fill out your copyright notice in the Description page of Project Settings.


#include "UnitInput.h"
#include "EnhancedInputComponent.h"
#include "UnitSelectableInterface.h"
#include "Kismet/GameplayStatics.h"
#include "M_LoAW_Terrain/Public/TerrainInput.h"
#include "M_LoAW_GameGrid/Public/GameGridGenerator.h"
#include "M_LoAW_GridData/Public/GridDataGameInstance.h"
#include "TroopMovingPath.h"
#include "M_LoAW_GameGrid/Public/GameGridStructDefine.h"
#include "TroopBase.h"

DEFINE_LOG_CATEGORY(UnitInput);

// Sets default values
AUnitInput::AUnitInput()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	AutoReceiveInput = EAutoReceiveInput::Player0;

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
				AActor* Select = Result.GetActor();
				if (Select)
				{
					if (Select->GetClass()->ImplementsInterface(UUnitSelectableInterface::StaticClass()))
					{
						IUnitSelectableInterface* ISelector = Cast<IUnitSelectableInterface>(Select);
						ISelector->SelectUnit(true);
						SelectActor = Select;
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

bool AUnitInput::GetGameInstance()
{
	UWorld* world = GetWorld();
	if (world) {
		pGI = Cast<UGridDataGameInstance>(world->GetGameInstance());
		if (pGI && pGI->IsGameGridLoaded) {
			return true;
		}
	}
	UE_LOG(UnitInput, Warning, TEXT("GetGameInstance Error!"));
	return false;
}

bool AUnitInput::GetTerrainInput()
{
	TArray<AActor*> FoundActors;
	FindActors(ATerrainInput::StaticClass(), FoundActors);
	if (FoundActors.Num() == 1) {
		pTI = Cast<ATerrainInput>(FoundActors[0]);
		return true;
	}
	UE_LOG(UnitInput, Warning, TEXT("AUnitInput::GetTerrainInput() Error!"));
	return false;
}

bool AUnitInput::GetGameGridGenerator()
{
	TArray<AActor*> FoundActors;
	FindActors(AGameGridGenerator::StaticClass(), FoundActors);
	if (FoundActors.Num() == 1) {
		pGG = Cast<AGameGridGenerator>(FoundActors[0]);
		return true;
	}
	UE_LOG(UnitInput, Warning, TEXT("AUnitInput::GetGameGridGenerator() Error!"));
	return false;

}

void AUnitInput::CreateTroopPath()
{
	UWorld* World = GetWorld();
	if (World)
	{
		FVector Loc(0.f, 0.f, 0.f);
		FRotator Rot(0.f, 0.f, 0.f);
		FVector Scale(1.f, 1.f, 1.f);
		FTransform Trans(Rot, Loc, Scale);

		TroopPath = Cast<ATroopMovingPath>(World->SpawnActor(MovingPathClass, &Trans));
		TroopPath->SetPGI(pGI);
		TroopPath->SetPGG(pGG);
	}

}

void AUnitInput::CheckMouseOver()
{
	if (pGG->IsLoadingCompleted()) {
		FVector MousePos = pTI->GetMousePosition();
		FVector2D Pos2D(MousePos.X, MousePos.Y);
		MouseOverGrid(Pos2D);
	}

}

void AUnitInput::MouseOverGrid(const FVector2D& MousePos)
{
	Hex hex = Hex::PosToHex(MousePos, pGI->GameGridParam.TileSize);
	int32 GoalIndex = pGG->GetHexIndex(hex);
	if (MouseOverGridIndex != GoalIndex)
	{
		MouseOverGridIndex = GoalIndex;
		if (pGG->IsAreaBlockOrIsland(GoalIndex))
		{
			return;
		}
		/*FStructGameGridMark Mark;
		if (pGG->DebugGetGridMarkAt(Mark))
		{
			int32 StartIndex = Mark.Index;
			if (TroopPath)
			{
				TroopPath->DrawPath(GoalIndex, StartIndex, Mark.MinCosts[2].AllPointsCameFrom);
			}
		}*/
		if (SelectActor)
		{
			ATroopBase* Troop = Cast<ATroopBase>(SelectActor);
			if (Troop)
			{
				//UE_LOG(UnitInput, Warning, TEXT("ATroopBase!"));
				TArray<int32> Path;
				int32 TroopIndex = Troop->GetOGGIndex();
				Troop->FindPath(Troop->GetOGGIndex(), GoalIndex, Path);
				if (TroopPath && !Path.IsEmpty())
				{
					TroopPath->DrawPath(Path);
				}
			}
		}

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
	
	if (!EnablePlayer() || !BindEnchancedInputAction() || 
		!GetGameInstance() || !GetTerrainInput() || !GetGameGridGenerator()) {
		UE_LOG(UnitInput, Warning, TEXT("AUnitInput::BeginPlay() Error!"));
	}

	CreateTroopPath();
}

// Called every frame
void AUnitInput::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	CheckMouseOver();
}

