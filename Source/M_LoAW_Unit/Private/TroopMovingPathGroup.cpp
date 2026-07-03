// Fill out your copyright notice in the Description page of Project Settings.


#include "TroopMovingPathGroup.h"
#include "TroopMovingPath.h"
#include "M_LoAW_GridData/Public/GridDataGameInstance.h"

DEFINE_LOG_CATEGORY(TroopMovingPathGroup);

// Sets default values
ATroopMovingPathGroup::ATroopMovingPathGroup()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

}

ATroopMovingPath* ATroopMovingPathGroup::CreateTroopPath()
{
	UWorld* World = GetWorld();
	if (World)
	{
		ATroopMovingPath* Path = Cast<ATroopMovingPath>(World->SpawnActor(MovingPathClass));
		if (Path)
		{
			return Path;
		}
		
	}
	return nullptr;
}

bool ATroopMovingPathGroup::CreateCurrentTroopPath()
{
	CurrentTroopPath = CreateTroopPath();
	if (CurrentTroopPath)
	{
		return true;
	}
	return false;
}

bool ATroopMovingPathGroup::GetGameInstance()
{
	UWorld* world = GetWorld();
	if (world) {
		pGI = Cast<UGridDataGameInstance>(world->GetGameInstance());
		if (pGI) {
			return true;
		}
	}
	return false;
}

// Called when the game starts or when spawned
void ATroopMovingPathGroup::BeginPlay()
{
	Super::BeginPlay();

	if (!CreateCurrentTroopPath() || !GetGameInstance()) 
	{
		UE_LOG(TroopMovingPathGroup, Warning, TEXT("TroopMovingPathGroup::BeginPlay() Error!"));
	}
}

// Called every frame
void ATroopMovingPathGroup::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ATroopMovingPathGroup::Draw()
{
	DrawRelayTroopPaths();
	DrawCurrentTroopPath();
}

void ATroopMovingPathGroup::DrawRelayTroopPaths()
{
	for (int32 i = 0; i < RelayTroopPaths.Num(); i++)
	{
		RelayTroopPaths[i]->Draw();
	}
}

void ATroopMovingPathGroup::DrawCurrentTroopPath()
{
	CurrentTroopPath->Draw(false, false);
}

void ATroopMovingPathGroup::CombinePathsTo(ATroopMovingPath* pPath)
{
	if (pPath)
	{
		pPath->PathIndices.Empty();
		for (int32 i = 0; i < RelayTroopPaths.Num(); i++)
		{
			pPath->PathIndices.Append(RelayTroopPaths[i]->PathIndices.GetData(), RelayTroopPaths[i]->PathIndices.Num() - 1);
		}
		pPath->PathIndices.Append(CurrentTroopPath->PathIndices);
	}
}

void ATroopMovingPathGroup::ResetPaths()
{
	ResetRelayTroopPaths();
	CurrentTroopPath->PathIndices.Empty();
	CurrentTroopPath->ResetRenders();
	LastRelayGoalIndex = -1;
}

bool ATroopMovingPathGroup::IsEmpty()
{
	return RelayTroopPaths.IsEmpty() && IsCurrentPathEmpty();
}

bool ATroopMovingPathGroup::IsCurrentPathEmpty()
{
	return CurrentTroopPath->PathIndices.IsEmpty();
}

bool ATroopMovingPathGroup::CurrrentToRelay()
{
	int32 Last = GetLastGoalIndex();
	int32 Start = CurrentTroopPath->GetGoalIndex();
	if (Last != Start)
	{
		ATroopMovingPath* pPath = CreateTroopPath();
		if (pPath)
		{
			pPath->CopyFrom(CurrentTroopPath);
			RelayTroopPaths.Add(pPath);
			UpdateLastGoalIndex();
			return true;
		}
	}
	return false;
}
bool ATroopMovingPathGroup::RemoveLastRelay()
{
	if (RelayTroopPaths.Num() > 0)
	{
		ATroopMovingPath* pPath = RelayTroopPaths.Pop();
		if (pPath)
		{
			pPath->PathIndices.Empty();
			pPath->ResetRenders();
			UpdateLastGoalIndex();
			return true;
		}
	}
	return false;
}

void ATroopMovingPathGroup::UpdateLastGoalIndex()
{
	int32 Index = -1;
	int32 Num = RelayTroopPaths.Num();
	if (Num > 0)
	{
		Index = RelayTroopPaths[Num - 1]->GetGoalIndex();
	}
	LastRelayGoalIndex = Index;
}

void ATroopMovingPathGroup::ResetRelayTroopPaths()
{
	for (int32 i = 0; i < RelayTroopPaths.Num(); i++)
	{
		RelayTroopPaths[i]->PathIndices.Empty();
		RelayTroopPaths[i]->ResetRenders();
	}
	RelayTroopPaths.Empty();
}

