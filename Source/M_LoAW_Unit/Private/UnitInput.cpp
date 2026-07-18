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
#include "TroopMovingPathGroup.h"
#include "UnitStructDefine.h"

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
		if (UnitSelectAction && UnitDeSelectAction && UnitConfirmAction && UnitShiftConfirmAction) {
			UEnhancedInputComponent* EnhancedInputComp = Cast<UEnhancedInputComponent>(InputComponent);
			EnhancedInputComp->BindAction(UnitSelectAction, ETriggerEvent::Completed, this,
				&AUnitInput::OnUnitSelect);
			EnhancedInputComp->BindAction(UnitDeSelectAction, ETriggerEvent::Completed, this,
				&AUnitInput::OnUnitDeSelect);
			EnhancedInputComp->BindAction(UnitConfirmAction, ETriggerEvent::Completed, this,
				&AUnitInput::OnUnitConfirm);
			EnhancedInputComp->BindAction(UnitShiftConfirmAction, ETriggerEvent::Completed, this,
				&AUnitInput::OnUnitShiftConfirm);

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
				AActor* Select = GetMouseHitUnitSelect();
				if (Select)
				{
					if (Select->GetClass()->ImplementsInterface(UUnitSelectableInterface::StaticClass()))
					{
						IUnitSelectableInterface* ISelector = Cast<IUnitSelectableInterface>(Select);
						ISelector->SelectUnit(true);
						SelectActor = Select;

						ATroopBase* Troop = Cast<ATroopBase>(Select);
						if (Troop)
						{
							pGG->RemoveTroopBlocks(Troop->GetOGGIndex(), Troop->GetTroopAttributes()->MapSize);
						}

						MouseOverActor = nullptr;
					}
				}
			}
		}
	}
}

void AUnitInput::OnUnitDeSelect(const FInputActionValue& Value)
{
	if (SelectActor)
	{
		if (pTI && pTI->IsMouseMoveBlock())
		{
			if (CurrentShiftConfirmTimes > 0)
			{
				PathGroup->RemoveLastRelay();
				MouseOverGridIndex = -1;
				CheckMouseOver();
				CurrentShiftConfirmTimes--;
			}
			else {
				ATroopBase* Troop = Cast<ATroopBase>(SelectActor);
				if (Troop)
				{
					Troop->ResetPathRenders();
					pGG->AddTroopBlocks(Troop->GetOGGIndex(), Troop->GetTroopAttributes()->MapSize);
				}
				DeSelectUnit();
				PathGroup->ResetPaths();
				MouseOverGridIndex = -1;
				HasDrawSelectPath = false;
				CurrentShiftConfirmTimes = 0;
			}
		}
	}
}

void AUnitInput::DeSelectUnit()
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

void AUnitInput::OnUnitConfirm(const FInputActionValue& Value)
{
	if (!Controller || Controller->IsInputKeyDown(EKeys::LeftShift))
	{
		return;
	}

	if (SelectActor && !PathGroup->IsCurrentPathEmpty())
	{
		/*AActor* Select = GetMouseHitUnitSelect();
		if (SelectActor == Select)
		{
			return;
		}*/
		
		if (pTI && pTI->IsMouseMoveBlock() && pTI->IsMouseClickTerrain())
		{
			ATroopBase* Troop = Cast<ATroopBase>(SelectActor);
			if (Troop)
			{
				Troop->ResetPathRenders();
				Troop->AddPathGroup(PathGroup);
				pGG->AddTroopBlocks(Troop->GetOGGIndex(), Troop->GetTroopAttributes()->MapSize);

				DeSelectUnit();
				PathGroup->ResetPaths();
				MouseOverGridIndex = -1;
				HasDrawSelectPath = false;
				CurrentShiftConfirmTimes = 0;
			}
		}
	}
}

void AUnitInput::OnUnitShiftConfirm(const FInputActionValue& Value)
{
	if (!Controller)
	{
		return;
	}
	
	if (SelectActor && !PathGroup->IsCurrentPathEmpty())
	{
		
		/*AActor* Select = GetMouseHitUnitSelect();
		if (SelectActor == Select)
		{
			return;
		}*/
		
		if (pTI && pTI->IsMouseMoveBlock() && pTI->IsMouseClickTerrain())
		{
			if (CurrentShiftConfirmTimes < ShiftConfirmTimesMax)
			{
				if (PathGroup->CurrrentToRelay())
				{
					CurrentShiftConfirmTimes++;
					PathGroup->Draw();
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
		if (pGI) {
			return true;
		}
	}
	UE_LOG(UnitInput, Warning, TEXT("GetGameInstance Error!"));
	return false;
}

bool AUnitInput::GetTerrainInput()
{
	TArray<AActor*> FoundActors;
	FindActorsByClass(ATerrainInput::StaticClass(), FoundActors);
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
	FindActorsByClass(AGameGridGenerator::StaticClass(), FoundActors);
	if (FoundActors.Num() == 1) {
		pGG = Cast<AGameGridGenerator>(FoundActors[0]);
		return true;
	}
	UE_LOG(UnitInput, Warning, TEXT("AUnitInput::GetGameGridGenerator() Error!"));
	return false;

}

//void AUnitInput::CreateTroopPath()
//{
//	UWorld* World = GetWorld();
//	if (World)
//	{
//		FVector Loc(0.f, 0.f, 0.f);
//		FRotator Rot(0.f, 0.f, 0.f);
//		FVector Scale(1.f, 1.f, 1.f);
//		FTransform Trans(Rot, Loc, Scale);
//
//		TroopPath = Cast<ATroopMovingPath>(World->SpawnActor(MovingPathClass, &Trans));
//		TroopPath->SetPGI(pGI);
//		TroopPath->SetPGG(pGG);
//	}
//
//}

bool AUnitInput::CreatePathGroup()
{
	bool Ret = false;
	UWorld* World = GetWorld();
	if (World)
	{
		PathGroup = Cast<ATroopMovingPathGroup>(World->SpawnActor(PathGroupClass));
		if (PathGroup)
		{
			Ret = true;
		}
	}
	return Ret;
}

void AUnitInput::CheckMouseOver()
{
	if (pGG && pGG->IsLoadingCompleted()) {
		FVector MousePos = pTI->GetMousePosition();
		FVector2D Pos2D(MousePos.X, MousePos.Y);
		DoMouseOver(Pos2D);
	}
}

void AUnitInput::DoMouseOver(const FVector2D& MousePos)
{
	DoMouseOverSelect(MousePos);
	DoMouseOverNotSelect();
}

void AUnitInput::DoMouseOverSelect(const FVector2D& MousePos)
{
	if (SelectActor)
	{
		DoMouseOverShowSelectPath();
		DoMouseOverGrid(MousePos);
	}
}

void AUnitInput::DoMouseOverShowSelectPath()
{
	ATroopBase* Troop = Cast<ATroopBase>(SelectActor);
	if (Troop && !HasDrawSelectPath)
	{
		Troop->DrawPath(true);
		HasDrawSelectPath = true;
	}
}

void AUnitInput::DoMouseOverGrid(const FVector2D& MousePos)
{
	Hex hex = Hex::PosToHex(MousePos, pGI->GameGridParam.TileSize);
	int32 GoalIndex = pGG->GetHexIndex(hex);

	if (MouseOverGridIndex != GoalIndex)
	{
		MouseOverGridIndex = GoalIndex;
		PathGroup->GetCurrentTroopPath()->PathIndices.Empty();
		
		ATroopBase* Troop = Cast<ATroopBase>(SelectActor);
		if (Troop)
		{
			if (pGG->IsTroopCanReach(GoalIndex, Troop->GetTroopAttributes()->MapSize))
			{
				/*AActor* Target = GetMouseHitUnitSelect();
				if (Target)
				{
					if (SelectActor == Target)
					{
						return;
					}
				}*/
				
				/*int32 StartIndex = PathGroup->GetLastGoalIndex();
				if (StartIndex < 0)
				{
					StartIndex = Troop->GetOGGIndex();
				}
				if (StartIndex != GoalIndex)
				{
					int32 FindGoal;
					if (Troop->FindValidGoalPath(GoalIndex, StartIndex, FindGoal)) {
						GoalIndex = FindGoal;
						Troop->FindPath(StartIndex, GoalIndex, PathGroup->GetCurrentTroopPath()->PathIndices);
					}
				}*/
				int32 StartIndex = PathGroup->GetLastGoalIndex();
				if (StartIndex < 0)
				{
					StartIndex = Troop->GetOGGIndex();
				}
				if (StartIndex != GoalIndex)
				{
					Troop->FindPath(StartIndex, GoalIndex, PathGroup->GetCurrentTroopPath()->PathIndices);
					Troop->UpdateTroopSelectionMesh(hex, false);
				}
				else {
					Troop->UpdateTroopSelectionMesh(hex, true);
				}
			}
			else {
				Troop->UpdateTroopSelectionMesh(hex, true);
			}
			PathGroup->DrawCurrentTroopPath();
		}
	}
}

void AUnitInput::DoMouseOverNotSelect()
{
	if (!SelectActor)
	{
		AActor* Over = GetMouseHitUnitSelect();
		if (Over)
		{
			ATroopBase* Troop = Cast<ATroopBase>(Over);
			if (Troop && !MouseOverActor)
			{
				Troop->DrawPath();
				MouseOverActor = Over;
			}
		}else {
			if (MouseOverActor)
			{
				ATroopBase* Troop = Cast<ATroopBase>(MouseOverActor);
				if (Troop)
				{
					Troop->ResetPathRenders();
					MouseOverActor = nullptr;
				}
			}
		}
	}
}

AActor* AUnitInput::GetMouseHitUnitSelect()
{
	FHitResult Result;
	bool Flag = Controller->GetHitResultUnderCursor(COLLISION_UNITSELECT, false, Result);
	if (Flag)
	{
		AActor* Actor = Result.GetActor();
		if (Actor)
		{
			return Actor;
		}
	}
	return nullptr;
}

void AUnitInput::FindActorsByClass(TSubclassOf<AActor> ActorClass, TArray<AActor*>& Actors)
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
		!GetGameInstance() || !GetTerrainInput() || !GetGameGridGenerator() || 
		!CreatePathGroup()) {
		UE_LOG(UnitInput, Warning, TEXT("AUnitInput::BeginPlay() Error!"));
	}

	//CreateTroopPath();
}

// Called every frame
void AUnitInput::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	CheckMouseOver();
}

