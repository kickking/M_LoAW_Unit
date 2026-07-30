// Fill out your copyright notice in the Description page of Project Settings.


#include "TroopBase.h"
#include "Components/SphereComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "M_LoAW_GridData/Public/GridDataGameInstance.h"
#include "Components/DecalComponent.h"
#include "UnitStructDefine.h"
#include "M_LoAW_GameGrid/Public/GameGridGenerator.h"
#include "Kismet/GameplayStatics.h"
#include "M_LoAW_Terrain/Public/AStarUtility.h"
#include "M_LoAW_GridData/Public/GridDataStructDefine.h"
#include "M_LoAW_Terrain/Public/TerrainGenerator.h"
#include "TroopMovingPath.h"
#include "TroopMovingPathGroup.h"
#include "Kismet/KismetMaterialLibrary.h"

DEFINE_LOG_CATEGORY(TroopBase);

// Sets default values
ATroopBase::ATroopBase()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	TroopSphere = CreateDefaultSubobject<USphereComponent>(TEXT("TroopSphere"));
	TroopSphere->SetupAttachment(RootComponent);
	TroopSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TroopSphere->SetCollisionResponseToChannel(ECollisionChannel::COLLISION_UNITSELECT, ECR_Block);
	TroopSphere->InitSphereRadius(100.0f);

	TroopMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("TroopMesh"));
	TroopMesh->SetupAttachment(TroopSphere);
	TroopMesh->SetReceivesDecals(false);
	TroopMesh->SetRenderCustomDepth(true);

	TroopSelectionMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("TroopSelectionMesh"));
	TroopSelectionMesh->SetupAttachment(RootComponent);
	TroopSelectionMesh->SetMobility(EComponentMobility::Movable);

	SelectedIndicatorDecal = CreateDefaultSubobject<UDecalComponent>(TEXT("SelectedIndicatorDecal"));
	SelectedIndicatorDecal->SetupAttachment(TroopSphere);
}

// Called when the game starts or when spawned
void ATroopBase::BeginPlay()
{
	Super::BeginPlay();
	Init();

}

void ATroopBase::Init()
{
	if (!GetGameInstance()) {
		UE_LOG(TroopBase, Warning, TEXT("ATroopBase::Init() Error!"));
		return;
	}
	
	if (pGI->IsGameLoaded)
	{
		if (!GetGameGridGenerator() || !GetTerrainGenerator()) {
			UE_LOG(TroopBase, Warning, TEXT("ATroopBase::Init() Error!"));
			return;
		}

		if (!InitTroopAttributes()) {
			UE_LOG(TroopBase, Warning, TEXT("ATroopBase::Init() Error!"));
			return;
		}

		if (!CreateMovingPath() || !CheckMaterials()) {
			UE_LOG(TroopBase, Warning, TEXT("ATroopBase::Init() Error!"));
			return;
		}

		InitTroopSphere();
		InitTroopMesh();
		InitTroopMaterial();
		InitIndicatorDecal();
	}
}

bool ATroopBase::GetGameInstance()
{
	UWorld* world = GetWorld();
	if (world) {
		pGI = Cast<UGridDataGameInstance>(world->GetGameInstance());
		if (pGI) {
			return true;
		}
	}
	UE_LOG(TroopBase, Warning, TEXT("GetGameInstance Error!"));
	return false;
}

bool ATroopBase::GetGameGridGenerator()
{
	if (pGI && pGI->pGG)
	{
		pGG = pGI->pGG;
		return true;
	}
	return false;
}

bool ATroopBase::GetTerrainGenerator()
{
	if (pGI && pGI->pTG)
	{
		pTG = pGI->pTG;
		return true;
	}
	return false;
}

bool ATroopBase::InitTroopAttributes()
{
	if (TroopAttributeTable)
	{
		if (TroopType > ETroopTypes::None)
		{
			FName RowName;
			if (GetTroopTypesAsFName(TroopType, RowName))
			{
				TroopAttributes = TroopAttributeTable->FindRow<FStructTroopAttributes>(RowName, TEXT(""));
				return true;
			}
		}
	}
	return false;
}

void ATroopBase::InitTroopSphere()
{
	float Radius = CalGridCenterDist();
	TroopSphere->SetSphereRadius(Radius);
}

void ATroopBase::InitTroopMesh()
{
	FVector Extent = TroopMesh->Bounds.GetBox().GetExtent();
	float LongSide = FMath::Max(Extent.X, Extent.Y);

	float SideLength = CalGridSideLength();
	float Scale = SideLength / LongSide;

	Scale *= TroopScale;

	TroopMesh->SetRelativeScale3D(FVector(Scale));

	TroopSelectionMesh->SetRelativeScale3D(FVector(Scale));
	TroopSelectionMesh->SetHiddenInGame(true);
}

void ATroopBase::InitTroopMaterial()
{
	SetTroopMaterial();
	SetTroopSelectionMaterial();
}

void ATroopBase::InitIndicatorDecal()
{
	float SideLength = CalGridSideLength();

	SelectedIndicatorDecal->DecalSize.Set(SideLength, SideLength, SideLength);
	SelectedIndicatorDecal->SetRelativeRotation(FRotator(90.0, 0.0, 0.0));
	SelectedIndicatorDecal->SetHiddenInGame(!IsSelected);

	SelectedIndicatorDecal->SetVisibleFlag(true);
}

bool ATroopBase::CreateMovingPath()
{
	UWorld* World = GetWorld();
	if (World)
	{
		MovingPath = Cast<ATroopMovingPath>(World->SpawnActor(MovingPathClass));
		if (MovingPath)
		{
			return true;
		}

	}
	return false;
}

bool ATroopBase::CheckMaterials()
{
	bool Flag = false;
	if (TroopMaterial && TroopSelectionMaterial && TroopMPC)
	{
		Flag = true;
	}
	return Flag;
}

float ATroopBase::CalGridCenterDist()
{
	float Dist = 0.f;
	if (TroopAttributes && pGI)
	{
		int32 Size = TroopAttributes->MapSize;
		float TileSize = pGI->GameGridParam.TileSize;
		if (Size == 1)
		{
			Dist = FMath::Sqrt(3.0) / 2.0 * TileSize;
		}
		else if (Size > 1)
		{
			Dist = (float)(Size - 1) * FMath::Sqrt(3.0) * TileSize;
		}
	}
	return Dist;
}

float ATroopBase::CalGridSideLength()
{
	float Length = 0.f;
	if (TroopAttributes && pGI)
	{
		int32 Size = TroopAttributes->MapSize;
		float TileSize = pGI->GameGridParam.TileSize;

		Length = (FMath::Sqrt(3.0) / 2.0 + (float)(Size - 1) * FMath::Sqrt(3.0)) * TileSize;
	}
	return Length;
}

bool ATroopBase::GetTroopTypesAsFName(const ETroopTypes Type, FName& Name)
{
	const UEnum* EnumPtr = StaticEnum<ETroopTypes>();
	if (EnumPtr)
	{
		FString EnumString = EnumPtr->GetNameStringByValue((uint8)Type);
		Name = FName(*EnumString);
		return true;
	}
	return false;
}

// Called every frame
void ATroopBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void ATroopBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

void ATroopBase::SelectUnit(const bool Select)
{
	IsSelected = Select;
	SelectedIndicatorDecal->SetHiddenInGame(!IsSelected);
	TroopSelectionMesh->SetHiddenInGame(!IsSelected);
}

void ATroopBase::FindPath(int32 StartIndex, int32 GoalIndex, TArray<int32>& Path)
{
	TStructAStarData<int32> FindPathData = {};
	FindPathData.Frontier.Push(StartIndex, 0.0);
	FindPathData.CameFrom.Add(StartIndex, -1);
	FindPathData.CostSoFar.Add(StartIndex, 0.0);
	FindPathData.Goal = GoalIndex;

	auto NextPoint = [&](const int32& Current, int32& Next, int32& Index) -> bool
		{
			bool Flag = false;
			if (pGG)
			{
				Flag = pGG->NextPoint(Current, Next, Index);
			}
			return Flag;
		};

	auto GridCost = [&](const int32& Current, const int32& Next) -> float 
		{
			float Cost = 0.f;
			bool IsBlock = false;
			FStructGameGridPointData PointData;
			if (pGG && pGG->GetPointDataByIndex(Next, PointData))
			{
				if (PointData.IsLand || PointData.AreaBlockLevel < TroopAttributes->MapSize || 
					PointData.TroopBlockLevel < TroopAttributes->MapSize)
				{
					IsBlock = true;
				}
				Cost = GetMoveCostForTT(PointData.TerrainType, IsBlock);
			}
			return Cost;
		};

	auto GridHeuristic = [&](const int32& Goal, const int32& Next) -> float 
		{
			float H = 0.f;
			if (pGG && pTG)
			{
				int32 Dist = pGG->GetPointsDistance(Goal, Next);
				float DistCost = (float)Dist * pTG->GetTTBaseCostFast();
				H = DistCost;
				int32 MarkNum = pGG->GetGridMarkNum();
				float G2M, N2M, G2N;
				for (int32 i = 0; i < MarkNum; i++)
				{
					G2M = pGG->GetMarkCost(i, TroopAttributes->MapSize - 1, Goal);
					N2M = pGG->GetMarkCost(i, TroopAttributes->MapSize - 1, Next);
					if (G2M >= 0.f && N2M > 0.f)
					{
						G2N = FMath::Abs<float>(G2M - N2M);
						H = FMath::Max<float>(H, G2N);
					}
				}
			}
			return H;
		};

	AStarUtility::AStarSearchFunction<int32>(FindPathData, NextPoint, GridCost, GridHeuristic);
	AStarUtility::ReconstructPath<int32>(GoalIndex, StartIndex, FindPathData.CameFrom, Path);
}

bool ATroopBase::FindValidGoalPath(int32 StartIndex, int32 GoalIndex, int32& FindGoal)
{
	TStructAStarData<int32> FindPathData = {};
	FindPathData.Frontier.Push(StartIndex, 0.0);
	FindPathData.CameFrom.Add(StartIndex, -1);
	FindPathData.CostSoFar.Add(StartIndex, 0.0);
	FindPathData.Goal = GoalIndex;

	auto IsValidGoal = [&](const int32& Current) -> bool
		{
			FStructGameGridPointData PointData;
			if (pGG && pGG->GetPointDataByIndex(Current, PointData))
			{
				if (!PointData.IsLand && PointData.AreaBlockLevel >= TroopAttributes->MapSize &&
					PointData.TroopBlockLevel >= TroopAttributes->MapSize)
				{
					return true;
				}
			}
			return false;
		};
	
	auto NextPoint = [&](const int32& Current, int32& Next, int32& Index) -> bool
		{
			bool Flag = false;
			if (pGG)
			{
				Flag = pGG->NextPoint(Current, Next, Index);
			}
			return Flag;
		};

	auto GridCost = [&](const int32& Current, const int32& Next) -> float
		{
			float Cost = 0.f;
			return Cost;
		};

	auto GridHeuristic = [&](const int32& Goal, const int32& Next) -> float
		{
			float H = 0.f;
			if (pGG && pTG)
			{
				int32 Dist = pGG->GetPointsDistance(Goal, Next);
				float DistCost = (float)Dist * pTG->GetTTBaseCostFast();
				H = DistCost;
			}
			return H;
		};
	if (AStarUtility::AStarSearchEEFunction<int32>(FindPathData, IsValidGoal, NextPoint, GridCost, GridHeuristic))
	{
		FindGoal = FindPathData.Goal;
		return true;
	}
	return false;
}

void ATroopBase::AddPathGroup(ATroopMovingPathGroup* pGroup)
{
	if (pGroup)
	{
		pGroup->CombinePathsTo(MovingPath);
	}
}

void ATroopBase::DrawPath(bool IsGray)
{
	if (MovingPath)
	{
		MovingPath->DelayDraw(IsGray);
	}
}

void ATroopBase::ResetPathRenders()
{
	if (MovingPath)
	{
		MovingPath->DelayResetRenders();
	}
}

float ATroopBase::GetMoveCostForTT(Enum_TerrainType TT, bool IsBlock)
{
	float CostB = 0.f;
	float CostT = 0.f;
	if (pTG)
	{
		CostB = pTG->GetTTBaseCost(IsBlock, TT);
	}
	if (TroopAttributes)
	{
		TMap<Enum_TerrainType, float> MoveCosts = TroopAttributes->MoveCosts;
		if (MoveCosts.Contains(TT))
		{
			CostT = MoveCosts[TT];
		}
	}
	
	return FMath::Max<float>(CostB, CostT);
}

void ATroopBase::SetTroopMaterial()
{
	if (TroopMaterial)
	{
		TroopMesh->SetMaterial(0, TroopMaterial);
	}
}

void ATroopBase::SetTroopSelectionMaterial()
{
	if (TroopSelectionMaterial)
	{
		TroopSelectionMesh->SetMaterial(0, TroopSelectionMaterial);
		UKismetMaterialLibrary::SetScalarParameterValue(this, TroopMPC, TEXT("IsBlock"), 0.f);
	}
}

void ATroopBase::UpdateTroopSelectionMesh(Hex& TroopHex, bool IsBlock)
{
	FVector TroopPos;
	pGG->GetSpawnTroopHexPos(TroopHex, TroopAttributes->MapSize, TroopPos);
	if (TroopPos.Z < 0) {
		TroopPos.Z = 0;
	}
	TroopSelectionMesh->SetWorldLocation(TroopPos);

	float CustomValue = IsBlock ? 1.f : 0.f;
	UKismetMaterialLibrary::SetScalarParameterValue(this, TroopMPC, TEXT("IsBlock"), CustomValue);
}

