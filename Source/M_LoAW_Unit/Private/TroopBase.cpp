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

DEFINE_LOG_CATEGORY(TroopBase);

// Sets default values
ATroopBase::ATroopBase()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	TroopSphere = CreateDefaultSubobject<USphereComponent>(TEXT("TroopSphere"));
	this->SetRootComponent(TroopSphere);
	TroopSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TroopSphere->SetCollisionResponseToChannel(ECollisionChannel::COLLISION_UNITSELECT, ECR_Block);
	TroopSphere->InitSphereRadius(100.0f);

	TroopMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("TroopMesh"));
	TroopMesh->SetupAttachment(TroopSphere);
	TroopMesh->SetReceivesDecals(false);
	TroopMesh->bRenderCustomDepth = true;

	/*SelectedIndicatorMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("SelectedIndicatorMesh"));
	SelectedIndicatorMesh->SetupAttachment(TroopMesh);
	SelectedIndicatorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SelectedIndicatorMesh->SetRelativeLocation(FVector(0.0, 0.0, 0.0));
	SelectedIndicatorMesh->SetAbsolute(false, false, true);
	SelectedIndicatorMesh->SetReceivesDecals(true);*/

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
	if (!GetGameInstance() || !GetGameGridGenerator() || !GetTerrainGenerator()) {
		return;
	}
	
	if (!InitTroopAttributes()) {
		return;
	}

	InitTroopSphere();
	InitTroopMesh();
	InitIndicatorDecal();
	//CreateIndicatorPlane();
}

bool ATroopBase::GetGameInstance()
{
	UWorld* world = GetWorld();
	if (world) {
		pGI = Cast<UGridDataGameInstance>(world->GetGameInstance());
		if (pGI && pGI->IsGameGridLoaded) {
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

	//TroopSphere->bHiddenInGame = false;
}

void ATroopBase::InitTroopMesh()
{
	FVector Extent = TroopMesh->Bounds.GetBox().GetExtent();
	float LongSide = FMath::Max(Extent.X, Extent.Y);

	float SideLength = CalGridSideLength();
	float Scale = SideLength / LongSide;

	Scale *= TroopScale;

	TroopMesh->SetRelativeScale3D(FVector(Scale));
	TroopMesh->SetCustomDepthStencilValue(-1);

}

void ATroopBase::InitIndicatorDecal()
{
	float SideLength = CalGridSideLength();

	SelectedIndicatorDecal->DecalSize.Set(SideLength, SideLength, SideLength);
	SelectedIndicatorDecal->SetRelativeRotation(FRotator(90.0, 0.0, 0.0));
	SelectedIndicatorDecal->SetHiddenInGame(!IsSelected);

	SelectedIndicatorDecal->SetVisibleFlag(false);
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

//void ATroopBase::CreateIndicatorPlane()
//{
//	CreateIndicatorVerticesAndUVs();
//	CreateIndicatorTriangles();
//	CreateIndicatorNormals();
//	CreateIndicatorMesh();
//	SetIndicatorMaterial();
//}

//void ATroopBase::CreateIndicatorVerticesAndUVs()
//{
//	int32 Size = TroopAttributes->MapSize;
//	int32 TileSize = pGI->GameGridParam.TileSize;
//
//	float SideLength = (FMath::Sqrt(3.0) / 2.0 + (float)(Size - 1) * FMath::Sqrt(3.0)) * TileSize;
//
//	SelectedIndicatorVertices.Add(FVector(SideLength, SideLength, 1.0));
//	SelectedIndicatorVertices.Add(FVector(-SideLength, SideLength, 1.0));
//	SelectedIndicatorVertices.Add(FVector(-SideLength, -SideLength, 1.0));
//	SelectedIndicatorVertices.Add(FVector(SideLength, -SideLength, 1.0));
//
//	SelectedIndicatorUVs.Add(FVector2D(1.0, 1.0));
//	SelectedIndicatorUVs.Add(FVector2D(0.0, 1.0));
//	SelectedIndicatorUVs.Add(FVector2D(0.0, 0.0));
//	SelectedIndicatorUVs.Add(FVector2D(1.0, 0.0));
//
//}
//
//void ATroopBase::CreateIndicatorTriangles()
//{
//	SelectedIndicatorTriangles.Add(0);
//	SelectedIndicatorTriangles.Add(3);
//	SelectedIndicatorTriangles.Add(1);
//	SelectedIndicatorTriangles.Add(3);
//	SelectedIndicatorTriangles.Add(2);
//	SelectedIndicatorTriangles.Add(1);
//}
//
//void ATroopBase::CreateIndicatorNormals()
//{
//	int32 i;
//	for (i = 0; i <= 3; i++) {
//		SelectedIndicatorNormals.Add(FVector(0, 0, 1.0));
//	}
//}
//
//void ATroopBase::CreateIndicatorMesh()
//{
//	SelectedIndicatorMesh->CreateMeshSection_LinearColor(0, SelectedIndicatorVertices, SelectedIndicatorTriangles,
//		SelectedIndicatorNormals, SelectedIndicatorUVs, TArray<FLinearColor>(), TArray<FProcMeshTangent>(), true);
//}
//
//void ATroopBase::SetIndicatorMaterial()
//{
//	SelectedIndicatorMesh->SetMaterial(0, SelectedIndicatorMaterialIns);
//}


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
	if (IsSelected)
	{
		TroopMesh->SetCustomDepthStencilValue(StencilValueForTroopOutLine);
	}
	else
	{
		TroopMesh->SetCustomDepthStencilValue(-1);
	}
	SelectedIndicatorDecal->SetHiddenInGame(!IsSelected);

}

void ATroopBase::FindPath(int32 StartIndex, int32 GoalIndex, TArray<int32>& Path)
{
	
	TStructAStarData<int32> FindPathCostData = {};
	FindPathCostData.Frontier.Push(StartIndex, 0.0);
	FindPathCostData.CameFrom.Add(StartIndex, -1);
	FindPathCostData.CostSoFar.Add(StartIndex, 0.0);
	FindPathCostData.Goal = GoalIndex;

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
				if (PointData.IsLand || PointData.AreaBlockLevel < TroopAttributes->MapSize)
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
				float DistCost = (float)Dist * pTG->GetTTBaseCostNormal();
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

	AStarUtility::AStarSearchFunction<int32>(FindPathCostData, NextPoint, GridCost, GridHeuristic);
	AStarUtility::ReconstructPath<int32>(GoalIndex, StartIndex, FindPathCostData.CameFrom, Path);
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

