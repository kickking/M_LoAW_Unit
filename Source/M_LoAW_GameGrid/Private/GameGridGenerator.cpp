// Fill out your copyright notice in the Description page of Project Settings.


#include "GameGridGenerator.h"
#include "M_LoAW_Terrain/Public/TerrainGenerator.h"
#include "M_LoAW_GridData/Public/Hex.h"
#include "M_LoAW_GridData/Public/HexGridCreator.h"
#include "M_LoAW_GridData/Public/GridDataGameInstance.h"
#include "GameGridTerrainTypeTree.h"
#include "GameGridTreeGenerator.h"
#include "M_LoAW_GridData/Public/GridDataLoader.h"
#include "M_LoAW_GridData/Public/StencilValueDefine.h"
#include "GameGridBridge.h"
#include "GameGridBridgeGenerator.h"

#include <ProceduralMeshComponent.h>
#include <Components/InstancedStaticMeshComponent.h>
#include <Kismet/GameplayStatics.h>
#include <Kismet/KismetMathLibrary.h>
#include <Math/UnrealMathUtility.h>
#include <Kismet/KismetMaterialLibrary.h>

DEFINE_LOG_CATEGORY(GameGridGenerator);

AGameGridGenerator::AGameGridGenerator() : pGI(nullptr), pTG(nullptr)
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;


	GridMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("GridMesh"));
	GridMesh->SetupAttachment(RootComponent);
	GridMesh->SetMobility(EComponentMobility::Static);
	GridMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GridMesh->SetCastShadow(false);
	GridMesh->bUseAsyncCooking = true;

	GridInstMesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("GridInstMesh"));
	GridInstMesh->SetupAttachment(RootComponent);
	GridInstMesh->SetMobility(EComponentMobility::Static);
	GridInstMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	BindDelegate();
}

// Called when the game starts or when spawned
void AGameGridGenerator::BeginPlay()
{
	Super::BeginPlay();
	
	WorkflowState = Enum_GameGridGeneratorState::InitWorkflow;

	ExecTimeStart = FDateTime::UtcNow();

	DoWorkFlow();
}

void AGameGridGenerator::BindDelegate()
{
	WorkflowDelegate.BindUFunction(Cast<UObject>(this), TEXT("DoWorkFlow"));
}

void AGameGridGenerator::DoWorkFlow()
{
	switch (WorkflowState)
	{
	case Enum_GameGridGeneratorState::InitWorkflow:
		InitWorkflow();
		break;
	case Enum_GameGridGeneratorState::CreateGridPoints:
		CreateGridPoints();
		break;
	case Enum_GameGridGeneratorState::WaitTerrain:
		WaitTerrain();
		break;
	case Enum_GameGridGeneratorState::SetGridPosZ:
		SetGridPosZ();
		break;
	case Enum_GameGridGeneratorState::CalGridNormal:
		CalGridNormal();
		break;
	case Enum_GameGridGeneratorState::CreateVertices:
		CreateVertices();
		break;
	case Enum_GameGridGeneratorState::CreateTriangles:
		CreateTriangles();
		break;
	case Enum_GameGridGeneratorState::CreateNormals:
		CreateNormals();
		break;
	case Enum_GameGridGeneratorState::CreateGridMesh:
		CreateGridMesh();
		SetGridMeshMaterial();
		WorkflowState = Enum_GameGridGeneratorState::SetGridTT;
	case Enum_GameGridGeneratorState::SetGridTT:
		SetGridTT();
		break;
	case Enum_GameGridGeneratorState::SetGridTTEdge:
		SetGridTTEdge();
		break;
	case Enum_GameGridGeneratorState::AddTreeInstances:
		AddTreeInstances();
		break;
	case Enum_GameGridGeneratorState::SetBridge:
	case Enum_GameGridGeneratorState::FindAllBridgeLevel:
	case Enum_GameGridGeneratorState::FindBridgeCenter:
	case Enum_GameGridGeneratorState::FindBridge:
	case Enum_GameGridGeneratorState::AddBridgeInstances:
	/*case Enum_GameGridGeneratorState::FindAllBridgeLevelEx:
	case Enum_GameGridGeneratorState::FindAllBridgeCenter:*/
		SetBridge();
		break;
	case Enum_GameGridGeneratorState::SetGridAreaBlockLevel:
		SetGridAreaBlockLevel();
		break;
	/*case Enum_GameGridGeneratorState::SetGridAreaBlockLevelEx:
		SetGridAreaBlockLevelEx();
		break;*/
	case Enum_GameGridGeneratorState::CheckAreaConnection:
	case Enum_GameGridGeneratorState::InitCheckAreaConnection:
	case Enum_GameGridGeneratorState::BreakMABToChunk:
	case Enum_GameGridGeneratorState::CheckChunksAreaConnection:
		CheckAreaConnection();
		break;
	case Enum_GameGridGeneratorState::FindGridIsland:
		FindGridIsland();
		break;
	case Enum_GameGridGeneratorState::SetGridBuildingBlockLevel:
		SetGridBuildingBlockLevel();
		break;
	case Enum_GameGridGeneratorState::SetGridBuildingBlockLevelEx:
		SetGridBuildingBlockLevelEx();
		break;
	case Enum_GameGridGeneratorState::SetGridFlyingBlockLevel:
		SetGridFlyingBlockLevel();
		break;
	/*case Enum_GameGridGeneratorState::SetGridFlyingBlockLevelEx:
		SetGridFlyingBlockLevelEx();
		break;*/
	case Enum_GameGridGeneratorState::FindGridFlyingIsland:
		FindGridFlyingIsland();
		break;
	case Enum_GameGridGeneratorState::SetGridMarksAndCosts:
	case Enum_GameGridGeneratorState::SetGridMarks:
	case Enum_GameGridGeneratorState::SetGridMarkCosts:
		SetGridMarksAndCosts();
		break;
	case Enum_GameGridGeneratorState::AddGridInstances:
		AddGridInstances();
		break;
	case Enum_GameGridGeneratorState::Done:
		DoWorkflowDone();
		UE_LOG(GameGridGenerator, Log, TEXT("Create game grid done."));
		break;
	case Enum_GameGridGeneratorState::Error:
		UE_LOG(GameGridGenerator, Warning, TEXT("DoWorkFlow Error!"));
		break;
	default:
		break;
	}
}

void AGameGridGenerator::InitWorkflow()
{
	TmpExecTimeStart = FDateTime::UtcNow();
	
	FTimerHandle TimerHandle;
	if (!GetGameInstance() || !InitTree() || !InitBridge() || !CheckMaterial()) {
		WorkflowState = Enum_GameGridGeneratorState::Error;
		GetWorldTimerManager().SetTimer(TimerHandle, WorkflowDelegate, DefaultTimerRate, false);
		return;
	}

	InitMesh();
	InitProgress();
	InitLoopData();

	WorkflowState = Enum_GameGridGeneratorState::CreateGridPoints;
	GetWorldTimerManager().SetTimer(TimerHandle, WorkflowDelegate, DefaultTimerRate, false);

	float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
	UE_LOG(GameGridGenerator, Log, TEXT("InitWorkflow ExecTimeMs=%f"), ExecTimeMs);
	TmpExecTimeStart = FDateTime::UtcNow();
}

bool AGameGridGenerator::GetGameInstance()
{
	UWorld* world = GetWorld();
	if (world) {
		pGI = Cast<UGridDataGameInstance>(world->GetGameInstance());
		if (pGI && pGI->IsGameGridLoaded) {
			return true;
		}
	}
	UE_LOG(GameGridGenerator, Warning, TEXT("GetGameInstance Error!"));
	return false;
}

bool AGameGridGenerator::InitTree()
{
	if (TreeGenerator) {
		TreeGenerator->CreateTerrainTypeTrees();
		return true;
	}
	UE_LOG(GameGridGenerator, Warning, TEXT("Set AGameGridTreeGenerator first!"));
	return false;
}

bool AGameGridGenerator::InitBridge()
{
	if (BridgeGenerator) {
		BridgeGenerator->CreateBridgeLevelBridges();
		return true;
	}
	return false;
}

bool AGameGridGenerator::CheckMaterial()
{
	if (!GridMaterialIns || !GameGridMPC ) {
		UE_LOG(GameGridGenerator, Warning, TEXT("CheckMaterial Error!"));
		return false;
	}
	return true;
}

void AGameGridGenerator::InitMesh()
{
	IsGameGridVisible = false;
	float value = IsGameGridVisible ? 1.f : 0.f;
	UKismetMaterialLibrary::SetScalarParameterValue(this, GameGridMPC, TEXT("IsVisible"), value);

	GridMesh->SetRenderCustomDepth(true);
	GridMesh->SetCustomDepthStencilValue(STENCIL_VALUE_GAME_GRID);

	float StencilValue = STENCIL_VALUE_GAME_GRID;
	UKismetMaterialLibrary::SetScalarParameterValue(this, GameGridMPC, TEXT("StencilValueGameGrid"), StencilValue);
}

void AGameGridGenerator::InitProgress()
{
	ProgressPassed = 0.f;
	Progress = 0.f;
	StepTotalCount = MAX_int32;
}

void AGameGridGenerator::InitLoopData()
{
	FlowControlUtility::InitLoopData(CreateGridPointsLoopData);
	FlowControlUtility::InitLoopData(SetGridPosZLoopData);
	FlowControlUtility::InitLoopData(CalGridNormalLoopData);

	FlowControlUtility::InitLoopData(CreateVerticesLoopData);
	FlowControlUtility::InitLoopData(CreateTrianglesLoopData);
	FlowControlUtility::InitLoopData(CreateNormalsLoopData);

	FlowControlUtility::InitLoopData(SetGridTTLoopData);
	FlowControlUtility::InitLoopData(SetGridTTEdgeLoopData);
	FlowControlUtility::InitLoopData(AddTreeInstancesLoopData);

	FlowControlUtility::InitLoopData(FindAllBridgeLevelLoopData);
	/*FlowControlUtility::InitLoopData(FindAllBridgeLevelExLoopData);
	FlowControlUtility::InitLoopData(FindAllBridgeCenterLoopData);*/

	FlowControlUtility::InitLoopData(SetGridAreaBlockLevelLoopData);
	/*FlowControlUtility::InitLoopData(SetGridAreaBlockLevelExLoopData);
	InitExLoopDatas(AreaBlockExTimes, SetGridAreaBlockLevelExLoopData, AreaBlockLevelExLoopDatas);*/

	FlowControlUtility::InitLoopData(BreakMABToChunkLoopData);

	FlowControlUtility::InitLoopData(FindGridIsLandLoopData);

	FlowControlUtility::InitLoopData(SetGridBuildingBlockLevelLoopData);
	FlowControlUtility::InitLoopData(SetGridBuildingBlockLevelExLoopData);
	InitExLoopDatas(BuildingBlockExTimes, SetGridBuildingBlockLevelExLoopData, BuildingBlockLevelExLoopDatas);

	FlowControlUtility::InitLoopData(SetGridFlyingBlockLevelLoopData);
	/*FlowControlUtility::InitLoopData(SetGridFlyingBlockLevelExLoopData);
	InitExLoopDatas(FlyingBlockExTimes, SetGridFlyingBlockLevelExLoopData, FlyingBlockLevelExLoopDatas);*/

	FlowControlUtility::InitLoopData(FindGridFlyingIsLandLoopData);

	FlowControlUtility::InitLoopData(SetGridMarkCostsLoopData);

	FlowControlUtility::InitLoopData(AddGridInstancesLoopData);
}

void AGameGridGenerator::InitExLoopDatas(int32 ExTimes, const FStructLoopData& Data, 
	TArray<FStructLoopData>& Datas)
{
	for (int32 i = 0; i < ExTimes; i++)
	{
		FStructLoopData LoopData(Data);
		Datas.Add(LoopData);
	}
}

bool AGameGridGenerator::GameGridPointsLoopFunction(TFunction<void()> InitFunc, 
	TFunction<void(int32 LoopIndex)> LoopFunc, 
	FStructLoopData& LoopData, 
	Enum_GameGridGeneratorState State, 
	bool bProgress, float ProgressWeight)
{
	int32 Count = 0;
	TArray<int32> Indices = { 0 };
	bool SaveLoopFlag = false;

	if (InitFunc && !LoopData.HasInitialized) {
		LoopData.HasInitialized = true;
		InitFunc();
		StepTotalCount = GameGridPointsData.Num();
	}

	int32 i = LoopData.IndexSaved[0];
	for (; i < StepTotalCount; i++)
	{
		Indices[0] = i;
		FlowControlUtility::SaveLoopData(this, LoopData, Count, Indices, WorkflowDelegate, SaveLoopFlag);
		if (SaveLoopFlag) {
			return false;
		}
		LoopFunc(i);
		if (bProgress) {
			Progress = ProgressPassed + (float)LoopData.Count / (float)StepTotalCount * ProgressWeight;
		}
		Count++;
	}

	if (bProgress) {
		ProgressPassed += ProgressWeight;
	}

	FTimerHandle TimerHandle;
	WorkflowState = State;
	GetWorldTimerManager().SetTimer(TimerHandle, WorkflowDelegate, LoopData.Rate, false);
	return true;
}

void AGameGridGenerator::CreateGridPoints()
{
	int32 Count = 0;
	TArray<int32> Indices = { 0 };
	bool SaveLoopFlag = false;

	if (!CreateGridPointsLoopData.HasInitialized) {
		CreateGridPointsLoopData.HasInitialized = true;
		StepTotalCount = 1 + (HEX_SIDE_NUM + pGI->GameGridParam.GridRange * HEX_SIDE_NUM) * pGI->GameGridParam.GridRange / 2;
	}

	int32 i = CreateGridPointsLoopData.IndexSaved[0];
	for (; i < StepTotalCount; i++) {
		Indices[0] = i;

		FlowControlUtility::SaveLoopData(this, CreateGridPointsLoopData, Count, Indices, WorkflowDelegate, SaveLoopFlag);
		if (SaveLoopFlag) {
			return;
		}

		AddPointData(i);

		Progress = ProgressPassed + (float)CreateGridPointsLoopData.Count / (float)StepTotalCount * ProgressWeight_CreateGridPoints;
		Count++;
	}
	ProgressPassed += ProgressWeight_CreateGridPoints;

	WorkflowState = Enum_GameGridGeneratorState::WaitTerrain;
	FTimerHandle TimerHandle;
	GetWorldTimerManager().SetTimer(TimerHandle, WorkflowDelegate, CreateGridPointsLoopData.Rate, false);
	UE_LOG(GameGridGenerator, Log, TEXT("CreateGridPoints done."));

	float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
	UE_LOG(GameGridGenerator, Log, TEXT("CreateGridPoints ExecTimeMs=%f"), ExecTimeMs);
	TmpExecTimeStart = FDateTime::UtcNow();
}

void AGameGridGenerator::AddPointData(int32 Index)
{
	FStructGameGridPointData Data;
	Data.GridDataIndex = Index;
	GameGridPointsData.Add(Data);
	FIntPoint Key = pGI->GameGridPoints[Index].AxialCoord;
	GameGridPointsIndices.Add(Key, Index);
}

void AGameGridGenerator::WaitTerrain()
{
	FTimerHandle TimerHandle;
	TArray<AActor*> Out_Actors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ATerrainGenerator::StaticClass(), Out_Actors);
	if (Out_Actors.Num() == 1) {
		pTG = Cast<ATerrainGenerator>(Out_Actors[0]);
		if (pTG && pTG->IsLoadingCompleted()) {
			WorkflowState = Enum_GameGridGeneratorState::SetGridPosZ;
			GetWorldTimerManager().SetTimer(TimerHandle, WorkflowDelegate, DefaultTimerRate, false);
			UE_LOG(GameGridGenerator, Log, TEXT("Wait terrain done!"));

			float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
			UE_LOG(GameGridGenerator, Log, TEXT("WaitTerrain ExecTimeMs=%f"), ExecTimeMs);
			TmpExecTimeStart = FDateTime::UtcNow();

			return;
		}
	}
	GetWorldTimerManager().SetTimer(TimerHandle, WorkflowDelegate, WaitTerrainTimerRate, false);
	return;
}

void AGameGridGenerator::SetGridPosZ()
{
	if (GameGridPointsLoopFunction(nullptr, [this](int32 i) { SetTilePosZ(i); },
		SetGridPosZLoopData, 
		Enum_GameGridGeneratorState::CalGridNormal,
		true, ProgressWeight_SetGridPosZ)) {
		UE_LOG(GameGridGenerator, Log, TEXT("Set grid pos z done!"));

		float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
		UE_LOG(GameGridGenerator, Log, TEXT("SetGridPosZ ExecTimeMs=%f"), ExecTimeMs);
		TmpExecTimeStart = FDateTime::UtcNow();
	}
}

void AGameGridGenerator::SetTilePosZ(int32 Index)
{
	SetTileCenterPosZ(Index);
	SetTileVerticesPosZ(Index);
}

void AGameGridGenerator::SetTileCenterPosZ(int32 Index)
{
	FVector Loc;
	FVector2D Pos2D = GetPointPosition2D(Index);
	float WaterBase = pTG->GetWaterBase();

	if (pTG->GetTerrainPointBy2DPos(Pos2D, Pos2D, Loc)) {
		FStructGameGridPointData& Data = GameGridPointsData[Index];
		Data.PositionZ = Loc.Z;		//Actaul Z value
		if (Loc.Z < WaterBase)
		{
			Data.PositionZOnWaterLv = WaterBase;
		}
		else {
			Data.PositionZOnWaterLv = Loc.Z;
		}
		Data.InTerrainRange = true;
	}
}

void AGameGridGenerator::SetTileVerticesPosZ(int32 Index)
{
	float Sum = 0.0;
	float WaterBase = pTG->GetWaterBase();
	for (int32 i = 0; i < HEX_SIDE_NUM; i++)
	{
		FVector Loc;
		FVector2D Pos2D = GetTileVertexPosition2D(Index, i);
		FStructGameGridPointData& Data = GameGridPointsData[Index];
		if (pTG->GetTerrainPointBy2DPos(Pos2D, Pos2D, Loc)) {
			
			if (Loc.Z < WaterBase) {
				Loc.Z = WaterBase;
			}
			Data.VerticesPositionZ.Add(Loc.Z);
			Sum += Loc.Z;
		}
		else {
			//Data.VerticesPositionZ.Add(Data.PositionZ);
			Data.VerticesPositionZ.Add(Data.PositionZOnWaterLv);
			Sum += Data.PositionZ;
		}
	}
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	Data.AvgPositionZ = Sum / (float)HEX_SIDE_NUM;
}

void AGameGridGenerator::CalGridNormal()
{
	if (GameGridPointsLoopFunction(nullptr, [this](int32 i) { CalTileNormal(i); },
		CalGridNormalLoopData, 
		Enum_GameGridGeneratorState::CreateVertices,
		true, ProgressWeight_CalGridNormal)) {
		UE_LOG(GameGridGenerator, Log, TEXT("CalGridNormal done!"));

		float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
		UE_LOG(GameGridGenerator, Log, TEXT("CalGridNormal ExecTimeMs=%f"), ExecTimeMs);
		TmpExecTimeStart = FDateTime::UtcNow();
	}
}

void AGameGridGenerator::CalTileNormal(int32 Index)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	FVector TileNormal(0.0, 0.0, 0.0);
	for (int32 i = 0; i < 2; i++) {
		FVector v0(GetTileVertexPosition2D(Index, i).X, GetTileVertexPosition2D(Index, i).Y, Data.VerticesPositionZ[i]);
		FVector v1(GetTileVertexPosition2D(Index, i + 2).X, GetTileVertexPosition2D(Index, i + 2).Y, Data.VerticesPositionZ[i + 2]);
		FVector v2(GetTileVertexPosition2D(Index, i + 4).X, GetTileVertexPosition2D(Index, i + 4).Y, Data.VerticesPositionZ[i + 4]);
		TileNormal += FVector::CrossProduct(v2 - v0, v2 - v1);
	}
	TileNormal.Normalize();
	Data.Normal = TileNormal;

	float DotProduct = FVector::DotProduct(GridInstMesh->GetUpVector(), TileNormal);
	Data.AngleToUp = acosf(DotProduct);
}

void AGameGridGenerator::CreateVertices()
{
	if (GameGridPointsLoopFunction(nullptr, [this](int32 i) { CreateVerticesPerPoint(i); },
		CreateVerticesLoopData,
		Enum_GameGridGeneratorState::CreateTriangles,
		true, ProgressWeight_CreateVertices))
	{
		//ReleaseGameGridVertexDatas();
		UE_LOG(GameGridGenerator, Log, TEXT("Create vertices done!"));

		float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
		UE_LOG(GameGridGenerator, Log, TEXT("CreateVertices ExecTimeMs=%f"), ExecTimeMs);
		TmpExecTimeStart = FDateTime::UtcNow();
	}
}

void AGameGridGenerator::CreateVerticesPerPoint(int32 Index)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	int32 Num = GetTileVerticesNum(Index);
	FVector Point = GetPointPosition(Index, true);
	Point = Point + Data.Normal * GridMeshOffset;
	for (int32 i = 0; i < Num; i++)
	{
		FVector Vertex = GetTileVertexPosition(Index, i);
		Vertex = Vertex + Data.Normal * GridMeshOffset;
		FVector Direction = Point - Vertex;
		Direction.Normalize();
		FVector VertexIn = Vertex + Direction * pGI->GameGridParam.TileSize * GridEdgeThickRatio;
		Vertices.Add(Vertex);
		Vertices.Add(VertexIn);
		UVs.Add(FVector2D(i / Num, 1));
		UVs.Add(FVector2D(i / Num, 0));
	}
}

//void AGameGridGenerator::ReleaseGameGridVertexDatas()
//{
//	for (int32 i = 0; i < GameGridPointsData.Num(); i++)
//	{
//		GameGridPointsData[i].VerticesPositionZ.Empty();
//		pGI->GameGridPoints[GameGridPointsData[i].GridDataIndex].VerticesPostion2D.Empty();
//	}
//}

void AGameGridGenerator::CreateTriangles()
{
	if (GameGridPointsLoopFunction(nullptr, [this](int32 i) { CreateTrianglesPerPoint(i); },
		CreateTrianglesLoopData,
		Enum_GameGridGeneratorState::CreateNormals,
		true, ProgressWeight_CreateTriangles))
	{
		UE_LOG(GameGridGenerator, Log, TEXT("Create triangles done!"));

		float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
		UE_LOG(GameGridGenerator, Log, TEXT("CreateTriangles ExecTimeMs=%f"), ExecTimeMs);
		TmpExecTimeStart = FDateTime::UtcNow();
	}
}

void AGameGridGenerator::CreateTrianglesPerPoint(int32 Index)
{
	int32 Start = Index * 12;
	for (int32 i = 0; i < 12; i += 2)
	{
		Triangles.Add(Start + i);
		Triangles.Add(Start + i + 1);
		Triangles.Add(Start + (i + 3) % 12);

		Triangles.Add(Start + i);
		Triangles.Add(Start + (i + 3) % 12);
		Triangles.Add(Start + (i + 2) % 12);
	}
}

void AGameGridGenerator::CreateNormals()
{
	if (GameGridPointsLoopFunction(nullptr, [this](int32 i) { CreateNormalsPerPoint(i); },
		CreateNormalsLoopData,
		Enum_GameGridGeneratorState::CreateGridMesh,
		true, ProgressWeight_CreateNormals))
	{
		UE_LOG(GameGridGenerator, Log, TEXT("Create normals done!"));

		float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
		UE_LOG(GameGridGenerator, Log, TEXT("CreateNormals ExecTimeMs=%f"), ExecTimeMs);
		TmpExecTimeStart = FDateTime::UtcNow();
	}
}

void AGameGridGenerator::CreateNormalsPerPoint(int32 Index)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	for (int32 i = 0; i < 12; i++)
	{
		Normals.Add(Data.Normal);
	}
}

void AGameGridGenerator::CreateGridMesh()
{
	GridMesh->ClearMeshSection(0);
	GridMesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, TArray<FLinearColor>(), TArray<FProcMeshTangent>(), true);
	
	ReleaseGridMeshRender();

	UE_LOG(GameGridGenerator, Log, TEXT("Create grid mesh done!"));

	float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
	UE_LOG(GameGridGenerator, Log, TEXT("CreateGridMesh ExecTimeMs=%f"), ExecTimeMs);
	TmpExecTimeStart = FDateTime::UtcNow();

}

void AGameGridGenerator::ReleaseGridMeshRender()
{
	Vertices.Empty();
	Triangles.Empty();
	Normals.Empty();
	UVs.Empty();
}

void AGameGridGenerator::SetGridMeshMaterial()
{
	GridMesh->SetMaterial(0, GridMaterialIns);
}

void AGameGridGenerator::SetGridTT()
{
	if (GameGridPointsLoopFunction(nullptr, [this](int32 i) { SetTileTT(i); },
		SetGridTTLoopData,
		Enum_GameGridGeneratorState::SetGridTTEdge,
		true, ProgressWeight_SetGridTT)) {
		UE_LOG(GameGridGenerator, Log, TEXT("Set grid terrain type done!"));

		float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
		UE_LOG(GameGridGenerator, Log, TEXT("SetGridTT ExecTimeMs=%f"), ExecTimeMs);
		TmpExecTimeStart = FDateTime::UtcNow();
	}
}

void AGameGridGenerator::SetTileTT(int32 Index)
{
	FVector2D Pos2D = GetPointPosition2D(Index);
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	float Moisture;
	float Temperature;
	Data.TerrainType = pTG->GetTerrainType(Pos2D, Moisture, Temperature);
}

void AGameGridGenerator::SetGridTTEdge()
{
	if (GameGridPointsLoopFunction([this]() { InitSetGridTTEdge(); },
		[this](int32 i) { SetTileTTEdgeByNeighbors(i); },
		SetGridTTEdgeLoopData,
		Enum_GameGridGeneratorState::AddTreeInstances,
		true, ProgressWeight_SetGridTTEdge)) {
		UE_LOG(GameGridGenerator, Log, TEXT("Set grid terrain type edge done!"));

		float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
		UE_LOG(GameGridGenerator, Log, TEXT("SetGridTTEdge ExecTimeMs=%f"), ExecTimeMs);
		TmpExecTimeStart = FDateTime::UtcNow();
	}
}

void AGameGridGenerator::InitSetGridTTEdge()
{
	TTEdgeLevelMax = pGI->GameGridParam.NeighborRange + 1;
}

void AGameGridGenerator::SetTileTTEdgeByNeighbors(int32 Index)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	for (int32 i = 0; i < GetPointNeighborNum(Index); i++)
	{
		if (SetTileTTEdgeByNeighbor(Index, i)) {
			return;
		}
	}
	Data.TerrainTypeEdgeRatio = 1.0f;
}

bool AGameGridGenerator::SetTileTTEdgeByNeighbor(int32 Index, int32 NeighborRangeIndex)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	FStructGridDataNeighbors& Neighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[NeighborRangeIndex];

	int32 TileIndex;
	for (int32 i = 0; i < Neighbors.Points.Num(); i++)
	{
		FIntPoint key = Neighbors.Points[i];
		if (!GameGridPointsIndices.Contains(key)) {
			continue;
		}
		TileIndex = GameGridPointsIndices[key];
		if (SetTileTTEdgeLevel(Index, TileIndex, Neighbors.Radius))
		{
			return true;
		}
	}
	
	return false;
}

bool AGameGridGenerator::SetTileTTEdgeLevel(int32 Index, int32 CheckIndex, int32 Level)
{
	bool flag = CheckTileTTEdge(Index, CheckIndex);
	if (flag) {
		FStructGameGridPointData& Data = GameGridPointsData[Index];
		Data.TerrainTypeEdgeRatio = (float)Level / (float)TTEdgeLevelMax;
	}
	return flag;
}

bool AGameGridGenerator::CheckTileTTEdge(int32 Index, int32 CheckIndex)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	FStructGameGridPointData& CheckData = GameGridPointsData[CheckIndex];

	if (!CheckData.InTerrainRange
		|| (Data.TerrainType != CheckData.TerrainType 
			&& CheckData.TerrainType > Enum_TerrainType::WaterLevel 
			&& CheckData.TerrainType < Enum_TerrainType::PlainLevel)) {
		return true;
	}

	return false;
}

void AGameGridGenerator::AddTreeInstances()
{

	if (GameGridPointsLoopFunction([this]() { InitAddTreeInstances(); },
		[this](int32 i) { AddTileTreeInstanceInRange(i); },
		AddTreeInstancesLoopData,
		Enum_GameGridGeneratorState::SetBridge,
		true, ProgressWeight_AddTreeInstances)) {
		UE_LOG(GameGridGenerator, Log, TEXT("AddTreeInstances done!"));

		float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
		UE_LOG(GameGridGenerator, Log, TEXT("AddTreeInstances ExecTimeMs=%f"), ExecTimeMs);
		TmpExecTimeStart = FDateTime::UtcNow();
	}
}

void AGameGridGenerator::InitAddTreeInstances()
{
}

void AGameGridGenerator::AddTileTreeInstanceInRange(int32 Index)
{
	if (IsInMapRange(Index))
	{
		if (pTG->HasTreeAt(FVector2D(GetPointPosition2D(Index))))
		{
			FStructGameGridPointData& Data = GameGridPointsData[Index];
			int32 TreeNum = GetTreeNum(Data);
			for (int32 i = 0; i < TreeNum; i++)
			{
				FStructTreeRecord Record = {};
				int32 InstanceIndex = AddTreeInstance(Index, Data, Record);
				//Data.TreeRecords.Add(Record);
				if (InstanceIndex > 0)
				{
					AddTreeInstanceData(Index, InstanceIndex, Record);
				}
			}
		}
	}
}

int32 AGameGridGenerator::AddTreeInstance(int32 Index, FStructGameGridPointData& Data, FStructTreeRecord& Record)
{
	int32 Ret = -1;
	if (TreeGenerator) {
		FVector2D TreePoint2D = FMath::RandPointInCircle(pGI->GameGridParam.TileSize);
		TreePoint2D += GetPointPosition2D(Index);
		Ret = TreeGenerator->AddTreeByTerraintype(Data.TerrainType, Record, FVector(TreePoint2D, Data.PositionZ), bShowTree);
		Data.TreeRecords.Add(Record);
	}

	return Ret;
}

int32 AGameGridGenerator::GetTreeNum(const FStructGameGridPointData& Data)
{
	float TreeDensity = pTG->GetTreeDensity(Data.TerrainType);
	float Rand = UKismetMathLibrary::RandomFloat();
	float ValueOnTreeNum = 1.0 - (1.0 - Data.TerrainTypeEdgeRatio) * TTEdgeLevelOnTreeNum;
	return UKismetMathLibrary::Round(Rand * TreeDensity * ValueOnTreeNum);
}

void AGameGridGenerator::AddTreeInstanceData(int32 PointIndex, int32 InstanceIndex, const FStructTreeRecord& Record)
{
	FStructGameGridPointData Data = GameGridPointsData[PointIndex];
	if (TreeGenerator) {
		TreeGenerator->AddTreeDataByTerraintype(Data.TerrainType, Data, InstanceIndex, Record);
	}
}

void AGameGridGenerator::SetBridge()
{
	switch (WorkflowState)
	{
	case Enum_GameGridGeneratorState::SetBridge:
		WorkflowState = Enum_GameGridGeneratorState::FindAllBridgeLevel;
	case Enum_GameGridGeneratorState::FindAllBridgeLevel:
		FindAllBridgeLevel();
		break;
	case Enum_GameGridGeneratorState::FindBridgeCenter:
		FindBridgeCenter();
		break;
	case Enum_GameGridGeneratorState::FindBridge:
		FindBridge();
		break;
	case Enum_GameGridGeneratorState::AddBridgeInstances:
		AddBridgeInstances();
		break;
	/*case Enum_GameGridGeneratorState::FindAllBridgeLevelEx:
		FindAllBridgeLevelEx();
		break;
	case Enum_GameGridGeneratorState::FindAllBridgeCenter:
		FindAllBridgeCenter();
		break;*/
	default:
		break;
	}
}

void AGameGridGenerator::FindAllBridgeLevel()
{
	if (GameGridPointsLoopFunction([this]() { InitFindAllBridgeLevel(); },
		[this](int32 i) { FindBridgeLevelByIndex(i); },
		FindAllBridgeLevelLoopData,
		Enum_GameGridGeneratorState::FindBridgeCenter,
		true, ProgressWeight_FindAllBridgeLevel)) {
		UE_LOG(GameGridGenerator, Log, TEXT("FindAllBridgeLevel done!"));

		float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
		UE_LOG(GameGridGenerator, Log, TEXT("FindAllBridgeLevel ExecTimeMs=%f"), ExecTimeMs);
		TmpExecTimeStart = FDateTime::UtcNow();
	}
}

void AGameGridGenerator::InitFindAllBridgeLevel()
{
	//BridgeLevelUpperLimit = pGI->GameGridParam.NeighborRange + 1;
	BridgeDepthUpper = pTG->GetBridgeUpperRatio() * pTG->GetTileAltitudeMultiplier();
	BridgeDepthLower = pTG->GetBridgeLowerRatio() * pTG->GetTileAltitudeMultiplier();
	MountainLine = pTG->GetMountainRatio() * pTG->GetTileAltitudeMultiplier();
	//BridgeLvNeedEx = false;
}

void AGameGridGenerator::FindBridgeLevelByIndex(int32 Index)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];

	int32 Range = 0;
	int32 Level = -1;
	TArray<int32> Times = {2, 2, 2, 2, 2, 2};

	while (Range <= BridgeLevelMax)
	{
		for (int32 i = 0; i < 6; i++)
		{
			if (FindBridgeLevelByRange(Index, i, Range, Level))
			{
				if (Level == 0)
				{
					Data.BridgeLevel = Level;
					return;
				}

				if (Level > 0) 
				{
					if (FindBridgeLevelByRange(Index, i + 3, Range, Level))
					{
						if (Level > 0)
						{
							if (CheckBridgeBehind(Index, i, Range) && CheckBridgeBehind(Index, i + 3, Range))
							{
								Data.BridgeLevel = Level;
								Data.BridgeDirection = i;
								if (Data.BridgeLevel >= BridgePointMinLevel)
								{
									BridgePointIndices.Add(Index);
								}
								
								return;
							}
						}
					}
				}

				Times[i]--;
				if (Times[i] == 0)
				{
					Data.BridgeLevel = 0;
					return;
				}
			}
		}
		Range++;
	}
	Data.BridgeLevel = 0;

}

bool AGameGridGenerator::FindBridgeLevelByRange(int32 DataIndex, int32 DirIndex, int32 Range, int32& Level)
{
	bool Ret = true;
	FStructGameGridPointData& Data = GameGridPointsData[DataIndex];
	int32 StartDirIndex = (HEX_RING_DIRECTION_START_INDEX + DirIndex) % 6;
	Hex StartDir = Hex::Direction(StartDirIndex);
	Hex CheckHex = Hex::Add(Hex::Scale(StartDir, Range), Hex(GetPointAxialCoord(DataIndex)));
	int32 CheckDirIndex = (StartDirIndex + 2) % 6;

	for (int32 i = 0; i <= Range; i++)
	{
		if (CheckBridgeHex(CheckHex) < 0)
		{
			Level = 0;
			Ret = true;
			return Ret;
		}

		if (CheckBridgeHex(CheckHex) == 0)
		{
			Level = 0;
			Ret = false;
		}
		CheckHex = Hex::Neighbor(CheckHex, CheckDirIndex);
	}

	if (Ret) {
		Level = FMath::Max<int32>(Range - 1, 0);
	}
	
	return Ret;
}

int32 AGameGridGenerator::CheckBridgeHex(Hex& hex)
{
	int32 Ret = -1;
	FIntPoint Key = hex.ToIntPoint();
	if (GameGridPointsIndices.Contains(Key))
	{
		int32 Index = GameGridPointsIndices[Key];
		FStructGameGridPointData& CheckData = GameGridPointsData[Index];
		if (CheckData.InTerrainRange)
		{
			if (CheckData.PositionZ < BridgeDepthUpper && CheckData.PositionZ > BridgeDepthLower)
			{
				Ret = 0;
			}
			else if (CheckData.PositionZ < MountainLine && CheckData.PositionZ >= BridgeDepthUpper)
			{
				Ret = 1;
			}
		}
	}
	return Ret;
}

bool AGameGridGenerator::CheckBridgeBehind(int32 DataIndex, int32 DirIndex, int32 Range)
{
	FStructGameGridPointData& Data = GameGridPointsData[DataIndex];
	int32 StartDirIndex = (HEX_RING_DIRECTION_START_INDEX + DirIndex) % 6;
	Hex StartDir = Hex::Direction(StartDirIndex);
	int32 CheckDirIndex = (StartDirIndex + 2) % 6;

	Hex CheckHex;
	for (int32 i = 1; i <= CheckBridgeBehindRange; i++)
	{
		CheckHex = Hex::Add(Hex::Scale(StartDir, Range + i), Hex(GetPointAxialCoord(DataIndex)));
		for (int32 j = 0; j <= Range + i; j++)
		{
			if (CheckBridgeHex(CheckHex) != 1)
			{
				return false;
			}
			CheckHex = Hex::Neighbor(CheckHex, CheckDirIndex);
		}
	}

	return true;
}

void AGameGridGenerator::FindBridgeCenter()
{
	while (!BridgePointIndices.IsEmpty())
	{
		TArray<int32> Arr = BridgePointIndices.Array();
		int32 Num = Arr.Num();

		float Rand = FMath::FRand();
		int32 Index = FMath::Floor(Rand * Num);
		int32 FindIndex = Arr[Index];
		BridgeCenterIndices.Add(FindIndex);
		GameGridPointsData[FindIndex].IsBridgeCenter = true;
		GameGridPointsData[FindIndex].IsBridge = true;

		for (int32 i = 0; i < Num; i++)
		{
			if (Hex::Distance(Hex(GetPointAxialCoord(Arr[i])), Hex(GetPointAxialCoord(FindIndex))) < MinDistBetweenBridges)
			{
				BridgePointIndices.Remove(Arr[i]);
			}
		}
	}

	float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
	UE_LOG(GameGridGenerator, Log, TEXT("FindBridgeCenter ExecTimeMs=%f"), ExecTimeMs);
	TmpExecTimeStart = FDateTime::UtcNow();

	FTimerHandle TimerHandle;
	WorkflowState = Enum_GameGridGeneratorState::FindBridge;
	GetWorldTimerManager().SetTimer(TimerHandle, WorkflowDelegate, DefaultTimerRate, false);
}

void AGameGridGenerator::FindBridge()
{
	for (int32 i = 0; i < BridgeCenterIndices.Num(); i++)
	{
		FVector2D Projection;
		int32 Index = BridgeCenterIndices[i];
		FindBridgeWidthProjection(Index, Projection);
		float HalfBridgeWidth = 0.f;
		float HalfBridgeLength = 0.f;
		FindHalfBridgeDimension(Index, Projection, HalfBridgeWidth, HalfBridgeLength);
		FindBridgeSpiral(Index, Projection, HalfBridgeWidth);

		FStructGameGridPointData& Data = GameGridPointsData[Index];
		Data.HalfBridgeWidth = HalfBridgeWidth;
		Data.HalfBridgeLength = HalfBridgeLength;
	}
	
	float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
	UE_LOG(GameGridGenerator, Log, TEXT("FindBridge ExecTimeMs=%f"), ExecTimeMs);
	TmpExecTimeStart = FDateTime::UtcNow();

	FTimerHandle TimerHandle;
	WorkflowState = Enum_GameGridGeneratorState::AddBridgeInstances;
	GetWorldTimerManager().SetTimer(TimerHandle, WorkflowDelegate, DefaultTimerRate, false);
}

void AGameGridGenerator::FindBridgeSpiral(int32 Index, const FVector2D& Projection, float HalfBridgeWidth)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];

	Hex Direction;
	Hex CheckHex;
	for (int32 i = 1; i <= Data.BridgeLevel; i++)
	{
		Direction = Hex::Direction(HEX_RING_DIRECTION_START_INDEX);
		CheckHex = Hex::Add(Hex::Scale(Direction, i), Hex(GetPointAxialCoord(Index)));
		for (int32 j = 0; j < 6; j++)
		{
			for (int32 k = 0; k < i; k++)
			{
				SetBridgeHex(Index, CheckHex, Projection, HalfBridgeWidth);
				CheckHex = Hex::Neighbor(CheckHex, j);
			}
		}
	}
}

bool AGameGridGenerator::SetBridgeHex(int32 Index, Hex& Checkhex, const FVector2D& Projection, float HalfBridgeWidth)
{
	bool Ret = false;
	FIntPoint Key = Checkhex.ToIntPoint();
	if (GameGridPointsIndices.Contains(Key))
	{
		int32 CheckIndex = GameGridPointsIndices[Key];
		FVector2D CheckVec2D = GetPointPosition2D(CheckIndex) - GetPointPosition2D(Index);
		float CheckWidth = FMath::Abs<float>(FVector2D::DotProduct(CheckVec2D, Projection));
		if (FMath::IsNearlyEqual(CheckWidth, HalfBridgeWidth, 2.f))
		{
			GameGridPointsData[CheckIndex].IsBridge = true;
			GameGridPointsData[CheckIndex].IsBridgeBlock = true;
			Ret = true;
		}
		else if(CheckWidth < HalfBridgeWidth)
		{
			GameGridPointsData[CheckIndex].IsBridge = true;
			Ret = true;
		}
	}
	
	return Ret;
}

void AGameGridGenerator::FindBridgeWidthProjection(int32 Index, FVector2D& Projection)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	int32 ProjDirIndex = (HEX_RING_DIRECTION_START_INDEX + Data.BridgeDirection + 5) % 6;
	Hex ProjDir = Hex::Direction(ProjDirIndex);
	Hex ProjHex = Hex::Add(Hex::Scale(ProjDir, 1), Hex(GetPointAxialCoord(Index)));
	FIntPoint Key = ProjHex.ToIntPoint();
	if (GameGridPointsIndices.Contains(Key))
	{
		int32 ProjDataIndex = GameGridPointsIndices[Key];
		Projection = GetPointPosition2D(ProjDataIndex) - GetPointPosition2D(Index);
		Projection.Normalize();
	}
}

void AGameGridGenerator::FindHalfBridgeDimension(int32 Index, const FVector2D& Projection, float& HalfWidth, float& HalfLength)
{
	bool Ret = 0.f;
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	int32 ObjDirIndex = (HEX_RING_DIRECTION_START_INDEX + Data.BridgeDirection) % 6;
	Hex ObjDirection = Hex::Direction(ObjDirIndex);
	Hex ObjHex = Hex::Add(Hex::Scale(ObjDirection, Data.BridgeLevel), Hex(GetPointAxialCoord(Index)));
	FIntPoint Key = ObjHex.ToIntPoint();
	if (GameGridPointsIndices.Contains(Key))
	{
		int32 ObjDataIndex = GameGridPointsIndices[Key];
		FVector2D ObjVector2D = GetPointPosition2D(ObjDataIndex) - GetPointPosition2D(Index);
		HalfWidth = FVector2D::DotProduct(ObjVector2D, Projection);
		float Result = FMath::Square<float>(ObjVector2D.Length()) - FMath::Square<float>(HalfWidth);
		HalfLength = FMath::Sqrt(FMath::Max<float>(0.f, Result));
	}
}

void AGameGridGenerator::AddBridgeInstances()
{
	for (int32 i = 0; i < BridgeCenterIndices.Num(); i++)
	{
		AddBridgeInstanceByCenter(BridgeCenterIndices[i]);
	}

	float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
	UE_LOG(GameGridGenerator, Log, TEXT("AddBridgeInstances ExecTimeMs=%f"), ExecTimeMs);
	TmpExecTimeStart = FDateTime::UtcNow();

	FTimerHandle TimerHandle;
	WorkflowState = Enum_GameGridGeneratorState::SetGridAreaBlockLevel;
	GetWorldTimerManager().SetTimer(TimerHandle, WorkflowDelegate, DefaultTimerRate, false);
}

void AGameGridGenerator::AddBridgeInstanceByCenter(int32 Index)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	FStructBridgeRecord Record = {};
	int32 InstanceIndex = AddBridgeInstance(Index, Data, Record);
	if (InstanceIndex > 0)
	{
		AddBridgeInstanceData(Index, InstanceIndex, Record);
	}
}

int32 AGameGridGenerator::AddBridgeInstance(int32 Index, FStructGameGridPointData& Data, FStructBridgeRecord& Record)
{
	int32 Ret = -1;
	if (BridgeGenerator)
	{
		FVector2D BridgePoint2D = GetPointPosition2D(Index);
		Ret = BridgeGenerator->AddBridgeByBridgeLevel(Data.BridgeLevel, Record, FVector(BridgePoint2D, Data.PositionZOnWaterLv), 
			Data.HalfBridgeWidth, Data.HalfBridgeLength, Data.BridgeDirection);
		Data.BridgeRecord = Record;
	}
	
	return Ret;
}

void AGameGridGenerator::AddBridgeInstanceData(int32 PointIndex, int32 InstanceIndex, const FStructBridgeRecord& Record)
{
}

//bool AGameGridGenerator::CheckIsOnCoast(Hex& hex)
//{
//	FIntPoint Key = hex.ToIntPoint();
//	if (GameGridPointsIndices.Contains(Key))
//	{
//		int32 Index = GameGridPointsIndices[Key];
//		FStructGameGridPointData& CheckData = GameGridPointsData[Index];
//		if (CheckData.InTerrainRange && CheckData.PositionZ < CoastUpper && CheckData.PositionZ > CoastLower)
//		{
//			return true;
//		}
//	}
//	return false;
//}

//void AGameGridGenerator::FindBridgeLevelByNeighbors(int32 Index)
//{
//	FStructGameGridPointData& Data = GameGridPointsData[Index];
//	if (SetBridegLevel(Index, Index, 0))
//	{
//		return;
//	}
//	
//	for (int32 i = 0; i < GetPointNeighborNum(Index); i++)
//	{
//		if (FindBridgeLevelByNeighbor(Index, i)) {
//			return;
//		}
//	}
//	Data.BridgeLevel = BridgeLevelUpperLimit;
//	if (!BridgeLvNeedEx)
//	{
//		BridgeLevelMax = BridgeLevelUpperLimit;
//		BridgeLvNeedEx = true;
//	}
//}

//bool AGameGridGenerator::FindBridgeLevelByNeighbor(int32 Index, int32 NeighborRangeIndex)
//{
//	FStructGameGridPointData& Data = GameGridPointsData[Index];
//	FStructGridDataNeighbors& Neighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[NeighborRangeIndex];
//
//	int32 TileIndex;
//	for (int32 i = 0; i < Neighbors.Points.Num(); i++)
//	{
//		FIntPoint key = Neighbors.Points[i];
//		if (!GameGridPointsIndices.Contains(key)) {
//			continue;
//		}
//
//		TileIndex = GameGridPointsIndices[key];
//		if (SetBridegLevel(Index, TileIndex, Neighbors.Radius))
//		{
//			return true;
//		}
//	}
//	return false;
//
//}

//bool AGameGridGenerator::SetBridegLevel(int32 Index, int32 CheckIndex, int32 Level)
//{
//	
//	bool flag = CheckIsBridge(CheckIndex);
//	if (!flag)
//	{
//		FStructGameGridPointData& Data = GameGridPointsData[Index];
//		Data.BridgeLevel = Level;
//
//	}
//
//	return !flag;
//
//}

//bool AGameGridGenerator::CheckIsBridge(int32 CheckIndex)
//{
//	FStructGameGridPointData& CheckData = GameGridPointsData[CheckIndex];
//	if (CheckData.InTerrainRange && 
//		CheckData.PositionZ < BridgeDepthUpper && 
//		CheckData.PositionZ > BridgeDepthLower)
//	{
//		return true;
//	}
//
//	return false;
//
//}

//void AGameGridGenerator::FindAllBridgeLevelEx()
//{
//	while (!BridgeLvExFinished || BridgeLvNeedEx)
//	{
//		Enum_GameGridGeneratorState state = Enum_GameGridGeneratorState::FindAllBridgeLevelEx;
//		if (GameGridPointsLoopFunction([this]() { InitFindAllBridgeLevelEx(); },
//			[this](int32 i) { FindBridgeLevelExByNeighbors(i); },
//			FindAllBridgeLevelExLoopData, state))
//		{
//			if (!BridgeLvNeedEx)
//			{
//				WorkflowState = Enum_GameGridGeneratorState::FindAllBridgeCenter;
//				ProgressPassed += ProgressWeight_FindAllBridgeLevelEx;
//			}
//			
//			BridgeLvExFinished = true;
//			BridgeLvExTimes++;
//			if (BridgeLevelUpperLimitNeedRollBack)
//			{
//				BridgeLevelUpperLimit -= pGI->GameGridParam.NeighborRange;
//			}
//			UE_LOG(GameGridGenerator, Log, TEXT("Find all bridge level extension %d done!"), BridgeLvExTimes);
//
//			FlowControlUtility::InitLoopData(FindAllBridgeLevelExLoopData);
//		}
//		else {
//			BridgeLvExFinished = false;
//		}
//		return;
//	}
//
//	UE_LOG(GameGridGenerator, Log, TEXT("Find all bridge level extension done!"));
//
//	float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
//	UE_LOG(GameGridGenerator, Log, TEXT("FindAllBridgeLevelEx ExecTimeMs=%f"), ExecTimeMs);
//	TmpExecTimeStart = FDateTime::UtcNow();
//}

//void AGameGridGenerator::InitFindAllBridgeLevelEx()
//{
//	BridgeLevelUpperLimit += pGI->GameGridParam.NeighborRange;
//	BridgeLevelUpperLimitNeedRollBack = true;
//	BridgeLvNeedEx = false;
//}

//void AGameGridGenerator::FindBridgeLevelExByNeighbors(int32 Index)
//{
//	FStructGameGridPointData& Data = GameGridPointsData[Index];
//	if (Data.BridgeLevel == (BridgeLevelUpperLimit - pGI->GameGridParam.NeighborRange))
//	{
//		FStructGridDataNeighbors& OutSideNeighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[GetPointNeighborNum(Index) - 1];
//		int32 BridgeLvMin = BridgeLevelUpperLimit;
//		int32 CurrentBridgeLv = Data.BridgeLevel;
//		for (int32 i = 0; i < OutSideNeighbors.Count; i++)
//		{
//			CurrentBridgeLv = pGI->GameGridParam.NeighborRange + GameGridPointsData[GameGridPointsIndices[OutSideNeighbors.Points[i]]].BridgeLevel;
//			if (CurrentBridgeLv < BridgeLvMin)
//			{
//				BridgeLvMin = CurrentBridgeLv;
//			}
//		}
//
//		if (BridgeLvMin > Data.BridgeLevel && BridgeLevelUpperLimitNeedRollBack)
//		{
//			BridgeLevelUpperLimitNeedRollBack = false;
//		}
//		Data.BridgeLevel = BridgeLvMin;
//		
//		if (BridgeLevelMax < Data.BridgeLevel)
//		{
//			BridgeLevelMax = Data.BridgeLevel;
//		}
//		if (BridgeLevelMax == BridgeLevelUpperLimit && !BridgeLvNeedEx)
//		{
//			BridgeLvNeedEx = true;
//		}
//	}
//}

//void AGameGridGenerator::FindAllBridgeCenter()
//{
//	
//	if (GameGridPointsLoopFunction([this]() { InitFindAllBridgeCenter(); },
//		[this](int32 i) { SetBridgeCenter(i); },
//		FindAllBridgeCenterLoopData,
//		Enum_GameGridGeneratorState::SetGridAreaBlockLevel,
//		true, ProgressWeight_FindAllBridgeCenter)) {
//		UE_LOG(GameGridGenerator, Log, TEXT("FindAllBridgeCenter done!"));
//
//		float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
//		UE_LOG(GameGridGenerator, Log, TEXT("FindAllBridgeCenter ExecTimeMs=%f"), ExecTimeMs);
//		TmpExecTimeStart = FDateTime::UtcNow();
//	}
//}

//void AGameGridGenerator::InitFindAllBridgeCenter()
//{
//	BridgeCenterDepthUpper = pTG->GetBridgeCenterUpperRatio() * pTG->GetTileAltitudeMultiplier();
//	BridgeCenterDepthLower = pTG->GetBridgeCenterLowerRatio() * pTG->GetTileAltitudeMultiplier();
//
//	CoastUpper = pTG->GetMountainRatio() * pTG->GetTileAltitudeMultiplier();
//	CoastLower = pTG->GetBridgeUpperRatio() * pTG->GetTileAltitudeMultiplier();
//}

//void AGameGridGenerator::SetBridgeCenter(int32 Index)
//{
//	FStructGameGridPointData& Data = GameGridPointsData[Index];
//
//	if (IsBridgeCenterInDepthRange(Index) && IsLowerBridgeCenterByNeighbors(Index))
//	{
//		Data.IsBridgeCenter = true;
//	}
//}

//bool AGameGridGenerator::IsBridgeCenterInDepthRange(int32 Index)
//{
//	FStructGameGridPointData& Data = GameGridPointsData[Index];
//
//	if (Data.PositionZ > BridgeCenterDepthLower && Data.PositionZ < BridgeCenterDepthUpper)
//	{
//		return true;
//	}
//	return false;
//}

//bool AGameGridGenerator::IsLowerBridgeCenterByNeighbors(int32 Index)
//{
//	FStructGameGridPointData& Data = GameGridPointsData[Index];
//	FStructGridDataNeighbors& Neighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[0];
//
//	int32 NeighborIndex;
//	int32 count = 0;
//	for (int32 i = 0; i < Neighbors.Points.Num(); i++)
//	{
//		FIntPoint key = Neighbors.Points[i];
//		if (!GameGridPointsIndices.Contains(key)) {
//			continue;
//		}
//		NeighborIndex = GameGridPointsIndices[key];
//		if (Data.PositionZ > GameGridPointsData[NeighborIndex].PositionZ && 
//			Data.BridgeLevel < GameGridPointsData[NeighborIndex].BridgeLevel) {
//			count++;
//			if (count > 0)
//			{
//				return false;
//			}
//		}
//	}
//
//	return true;
//}

//bool AGameGridGenerator::IsBridgeCenterMatchLevel(int32 Index)
//{
//	FStructGameGridPointData& Data = GameGridPointsData[Index];
//	if (Data.BridgeLevel >= BridgeCenterMinLevel)
//	{
//		for (int32 i = 0; i < 3; i++)
//		{
//			if (IsBridgeEdgeOnCoast(Index, i) && IsBridgeEdgeOnCoast(Index, i + 3))
//			{
//				return true;
//			}
//		}
//	}
//	return false;
//}

//bool AGameGridGenerator::IsBridgeEdgeOnCoast(int32 DataIndex, int32 Index)
//{
//	FStructGameGridPointData& Data = GameGridPointsData[DataIndex];
//	int32 StartDirIndex = (HEX_RING_DIRECTION_START_INDEX + Index) % 6;
//	Hex StartDir = Hex::Direction(StartDirIndex);
//	Hex CheckHex = Hex::Add(Hex::Scale(StartDir, Data.BridgeLevel + 1), Hex(GetPointAxialCoord(DataIndex)));
//	int32 CheckDirIndex = (StartDirIndex + 2) % 6;
//
//	for (int32 i = 0; i < Data.BridgeLevel + 2; i++)
//	{
//		if (!CheckIsOnCoast(CheckHex))
//		{
//			return false;
//		}
//		CheckHex = Hex::Neighbor(CheckHex, CheckDirIndex);
//	}
//
//	return true;
//}

void AGameGridGenerator::SetGridAreaBlockLevel()
{
	if (GameGridPointsLoopFunction([this]() { InitSetGridAreaBlockLevel(); },
		[this](int32 i) { SetTileAreaBlockLevelByNeighbors(i); },
		SetGridAreaBlockLevelLoopData, 
		//Enum_GameGridGeneratorState::SetGridAreaBlockLevelEx,
		Enum_GameGridGeneratorState::CheckAreaConnection,
		true, ProgressWeight_SetGridAreaBlockLevel)) {
		UE_LOG(GameGridGenerator, Log, TEXT("SetGridAreaBlockLevel done!"));

		float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
		UE_LOG(GameGridGenerator, Log, TEXT("SetGridAreaBlockLevel ExecTimeMs=%f"), ExecTimeMs);
		TmpExecTimeStart = FDateTime::UtcNow();
	}
}

void AGameGridGenerator::InitSetGridAreaBlockLevel()
{
	AreaBlockLevelMax = TROOP_PASS_BLOCK_LEVEL_MAX;
	MaxAreaBlockTileIndices.Empty();
}

//void AGameGridGenerator::InitSetGridAreaBlockLevel()
//{
//	AreaBlockLevelMax = pGI->GameGridParam.NeighborRange + 1;
//}

bool AGameGridGenerator::CheckTileBlock(int32 CheckIndex, float UpperRatio, float LowerRatio, float SlopeRatio, bool UseBridge)
{
	FStructGameGridPointData& CheckData = GameGridPointsData[CheckIndex];
	if (!CheckData.InTerrainRange
		|| CheckData.PositionZ > UpperRatio * pTG->GetTileAltitudeMultiplier()
		|| CheckData.PositionZ < LowerRatio * pTG->GetTileAltitudeMultiplier()
		|| CheckData.AngleToUp > (PI * SlopeRatio / 2.0)) {
		if (UseBridge)
		{
			if (!CheckData.IsBridge || CheckData.IsBridgeBlock)
			{
				return true;
			}
		}
		else {
			return true;
		}
		
	}
	return false;
}

bool AGameGridGenerator::SetTileAreaBlock(int32 Index, int32 CheckIndex, int32 BlockLevel)
{
	bool flag = CheckTileBlock(CheckIndex,
		AreaBlockAltitudeUpperRatio, /*pTG->GetShallowWaterRatio(),*/ pTG->GetBridgeUpperRatio(), AreaBlockSlopeRatio, true);
	if (flag) {
		FStructGameGridPointData& Data = GameGridPointsData[Index];
		Data.AreaBlockLevel = BlockLevel;
	}
	return flag;
}

void AGameGridGenerator::SetTileAreaBlockLevelByNeighbors(int32 Index)
{
	if (GetPointNeighborNum(Index) < AreaBlockLevelMax - 1) {
		return;
	}

	FStructGameGridPointData& Data = GameGridPointsData[Index];
	Data.TroopBlockLevel = AreaBlockLevelMax;

	if (SetTileAreaBlock(Index, Index, 0)) {
		return;
	}

	for (int32 i = 0; i < AreaBlockLevelMax - 1; i++)
	{
		if (SetTileAreaBlockLevelByNeighbor(Index, i)) {
			return;
		}
	}
	Data.AreaBlockLevel = AreaBlockLevelMax;
	MaxAreaBlockTileIndices.Add(Index);
}

//void AGameGridGenerator::SetTileAreaBlockLevelByNeighbors(int32 Index)
//{
//	FStructGameGridPointData& Data = GameGridPointsData[Index];
//	Data.TroopBlockLevel = AreaBlockLevelMax;
//
//	if (SetTileAreaBlock(Index, Index, 0)) {
//		return;
//	}
//
//	for (int32 i = 0; i < GetPointNeighborNum(Index); i++)
//	{
//		if (SetTileAreaBlockLevelByNeighbor(Index, i)) {
//			return;
//		}
//	}
//	Data.AreaBlockLevel = AreaBlockLevelMax;
//
//	
//	if (Data.AreaBlockLevel == (pGI->GameGridParam.NeighborRange + 1)) {
//		MaxAreaBlockTileIndices.Add(Index);
//	}
//	/*if (Data.AreaBlockLevel == (pGI->GameGridParam.NeighborRange * (AreaBlockExTimes + 1) + 1)) {
//		MaxAreaBlockTileIndices.Add(Index);
//	}*/
//}

bool AGameGridGenerator::SetTileAreaBlockLevelByNeighbor(int32 Index, int32 NeighborRangeIndex)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	FStructGridDataNeighbors& Neighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[NeighborRangeIndex];

	int32 TileIndex;
	for (int32 i = 0; i < Neighbors.Points.Num(); i++)
	{
		FIntPoint key = Neighbors.Points[i];
		if (!GameGridPointsIndices.Contains(key)) {
			continue;
		}

		TileIndex = GameGridPointsIndices[key];
		if (SetTileAreaBlock(Index, TileIndex, Neighbors.Radius))
		{
			return true;
		}
	}
	return false;
}

//void AGameGridGenerator::SetGridAreaBlockLevelEx()
//{
//	if (AreaBlockExTimes == 0) {
//		ProgressPassed += ProgressWeight_SetGridAreaBlockLevelEx;
//		FTimerHandle TimerHandle;
//		WorkflowState = Enum_GameGridGeneratorState::CheckAreaConnection;
//		GetWorldTimerManager().SetTimer(TimerHandle, WorkflowDelegate, DefaultTimerRate, false);
//		UE_LOG(GameGridGenerator, Log, TEXT("Set grid area block level extension done!"));
//		return;
//	}
//
//	int32 i = SetGridAreaBlockLevelExLoopData.IndexSaved[0];
//	Enum_GameGridGeneratorState state = Enum_GameGridGeneratorState::SetGridAreaBlockLevelEx;
//	for (; i < AreaBlockExTimes;)
//	{
//		SetGridAreaBlockLevelExLoopData.IndexSaved[0] = i;
//		if (i == (AreaBlockExTimes - 1)) {
//			state = Enum_GameGridGeneratorState::CheckAreaConnection;
//		}
//		if (GameGridPointsLoopFunction([this]() { InitSetGridAreaBlockLevelEx(); },
//			[this](int32 i) { SetTileAreaBlockLevelByNeighborsEx(i); },
//			AreaBlockLevelExLoopDatas[i], state)) {
//			Progress = ProgressPassed + (float)(i + 1) / (float)AreaBlockExTimes * ProgressWeight_SetGridAreaBlockLevelEx;
//			UE_LOG(GameGridGenerator, Log, TEXT("Set grid area block level extension %d done!"), i + 1);
//			i++;
//			SetGridAreaBlockLevelExLoopData.IndexSaved[0] = i;
//			if (i == (AreaBlockExTimes - 1)) {
//				ProgressPassed += ProgressWeight_SetGridAreaBlockLevelEx;
//				break;
//			}
//		}
//		return;
//	}
//	UE_LOG(GameGridGenerator, Log, TEXT("Set grid area block level extension done!"));
//}

//void AGameGridGenerator::InitSetGridAreaBlockLevelEx()
//{
//	AreaBlockLevelMax += pGI->GameGridParam.NeighborRange;
//}

//void AGameGridGenerator::SetTileAreaBlockLevelByNeighborsEx(int32 Index)
//{
//	FStructGameGridPointData& Data = GameGridPointsData[Index];
//	if (Data.AreaBlockLevel == (AreaBlockLevelMax - pGI->GameGridParam.NeighborRange))
//	{
//		FStructGridDataNeighbors& OutSideNeighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[GetPointNeighborNum(Index) - 1];
//		int32 BlockLvMin = AreaBlockLevelMax;
//		int32 CurrentBlockLv = Data.AreaBlockLevel;
//		for (int32 i = 0; i < OutSideNeighbors.Count; i++)
//		{
//			CurrentBlockLv = pGI->GameGridParam.NeighborRange + GameGridPointsData[GameGridPointsIndices[OutSideNeighbors.Points[i]]].AreaBlockLevel;
//			if (CurrentBlockLv < BlockLvMin) {
//				BlockLvMin = CurrentBlockLv;
//			}
//		}
//		Data.AreaBlockLevel = BlockLvMin;
//		if (Data.AreaBlockLevel == (pGI->GameGridParam.NeighborRange * (AreaBlockExTimes + 1) + 1)) {
//			MaxAreaBlockTileIndices.Add(Index);
//		}
//	}
//}

void AGameGridGenerator::CheckAreaConnection()
{
	switch (WorkflowState)
	{
	case Enum_GameGridGeneratorState::CheckAreaConnection:
		WorkflowState = Enum_GameGridGeneratorState::InitCheckAreaConnection;
	case Enum_GameGridGeneratorState::InitCheckAreaConnection:
		InitCheckAreaConnection();
		WorkflowState = Enum_GameGridGeneratorState::BreakMABToChunk;
	case Enum_GameGridGeneratorState::BreakMABToChunk:
		BreakMABToChunk();
		break;
	case Enum_GameGridGeneratorState::CheckChunksAreaConnection:
		CheckChunksAreaConnection();
		break;
	default:
		break;
	}
}

void AGameGridGenerator::InitCheckAreaConnection()
{
	MaxAreaBlockTileChunks.Empty();
}

void AGameGridGenerator::BreakMABToChunk()
{
	FTimerHandle TimerHandle;
	auto InitFunc = [&]() {
		BreakMABToChunkData.Seed = MaxAreaBlockTileIndices;
		};
	TArray<int32> Indices = {};
	if (AStarUtility::BFSFCLoopFunction<int32>(this,
		BreakMABToChunkData,
		Indices,
		BreakMABToChunkLoopData,
		WorkflowDelegate,
		InitFunc,
		[this](const int32& Current, int32& Next, int32& Index) { return NextPoint(Current, Next, Index); },
		[this]() { AddMABChunk(); })) {

		MaxAreaBlockTileIndices.Empty();
		AStarUtility::ClearBFSData<int32>(BreakMABToChunkData);

		WorkflowState = Enum_GameGridGeneratorState::CheckChunksAreaConnection;
		GetWorldTimerManager().SetTimer(TimerHandle, WorkflowDelegate, BreakMABToChunkLoopData.Rate, false);
		UE_LOG(GameGridGenerator, Log, TEXT("BreakMABToChunk done."));

		float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
		UE_LOG(GameGridGenerator, Log, TEXT("BreakMABToChunk ExecTimeMs=%f"), ExecTimeMs);
		TmpExecTimeStart = FDateTime::UtcNow();
	}
}

bool AGameGridGenerator::NextPoint(const int32& Current, int32& Next, int32& Index)
{
	FStructGridDataNeighbors& Neighbors = pGI->GameGridPoints[GameGridPointsData[Current].GridDataIndex].Neighbors[0];
	if (Index < Neighbors.Points.Num()) {
		FIntPoint key = Neighbors.Points[Index];
		if (GameGridPointsIndices.Contains(key)) {
			Next = GameGridPointsIndices[key];
		}
		Index++;
		return true;
	}
	return false;
}

void AGameGridGenerator::AddMABChunk()
{
	MaxAreaBlockTileChunks.Add(BreakMABToChunkData.Reached);
}

void AGameGridGenerator::CheckChunksAreaConnection()
{
	FTimerHandle TimerHandle;
	if (MaxAreaBlockTileChunks.IsEmpty()) {
		UE_LOG(GameGridGenerator, Warning, TEXT("MaxAreaBlockTileChunks is empty!"));
		WorkflowState = Enum_GameGridGeneratorState::Error;
		GetWorldTimerManager().SetTimer(TimerHandle, WorkflowDelegate, DefaultTimerRate, false);

		float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
		UE_LOG(GameGridGenerator, Log, TEXT("CheckChunksAreaConnection ExecTimeMs=%f"), ExecTimeMs);
		TmpExecTimeStart = FDateTime::UtcNow();

		return;
	}

	MaxAreaBlockTileChunks.Sort([](const TSet<int32>& A, const TSet<int32>& B) {
		return A.Num() > B.Num();
		});

	for (int32 i = 1; i < MaxAreaBlockTileChunks.Num(); i++) {
		CheckAreaConnectionNotPass(i);
	}

	ReleaseArrayOfSetInt(MaxAreaBlockTileChunks);

	WorkflowState = Enum_GameGridGeneratorState::FindGridIsland;
	GetWorldTimerManager().SetTimer(TimerHandle, WorkflowDelegate, DefaultTimerRate, false);
	UE_LOG(GameGridGenerator, Log, TEXT("Check Chunks Area Connection done!"));
	UE_LOG(GameGridGenerator, Log, TEXT("Check Area Connection done!"));

	float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
	UE_LOG(GameGridGenerator, Log, TEXT("CheckChunksAreaConnection ExecTimeMs=%f"), ExecTimeMs);
	TmpExecTimeStart = FDateTime::UtcNow();
}

//void AGameGridGenerator::CheckChunksAreaConnection()
//{
//	FTimerHandle TimerHandle;
//	if (MaxAreaBlockTileChunks.IsEmpty()) {
//		UE_LOG(GameGridGenerator, Warning, TEXT("MaxAreaBlockTileChunks is empty!"));
//		WorkflowState = Enum_GameGridGeneratorState::Error;
//		GetWorldTimerManager().SetTimer(TimerHandle, WorkflowDelegate, DefaultTimerRate, false);
//
//		float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
//		UE_LOG(GameGridGenerator, Log, TEXT("CheckChunksAreaConnection ExecTimeMs=%f"), ExecTimeMs);
//		TmpExecTimeStart = FDateTime::UtcNow();
//
//		return;
//	}
//	
//	MaxAreaBlockTileChunks.Sort([](const TSet<int32>& A, const TSet<int32>& B) {
//		return A.Num() > B.Num();
//		});
//
//	TSet<int32> objChunk = MaxAreaBlockTileChunks[0];
//
//	for (int32 i = 1; i < MaxAreaBlockTileChunks.Num(); i++) {
//		if (!FindTwoChunksAreaConnection(i, 0)) {
//			CheckAreaConnectionNotPass(i);
//			continue;
//		}
//		objChunk.Append(MaxAreaBlockTileChunks[i]);
//	}
//	WorkflowState = Enum_GameGridGeneratorState::FindGridIsland;
//	GetWorldTimerManager().SetTimer(TimerHandle, WorkflowDelegate, DefaultTimerRate, false);
//	UE_LOG(GameGridGenerator, Log, TEXT("Check Chunks Area Connection done!"));
//	UE_LOG(GameGridGenerator, Log, TEXT("Check Area Connection done!"));
//
//	float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
//	UE_LOG(GameGridGenerator, Log, TEXT("CheckChunksAreaConnection ExecTimeMs=%f"), ExecTimeMs);
//	TmpExecTimeStart = FDateTime::UtcNow();
//}

//bool AGameGridGenerator::FindTwoChunksAreaConnection(int32 StartChunkIndex, int32 ObjChunkIndex)
//{
//	int32 StartIndex = MaxAreaBlockTileChunks[StartChunkIndex].Array()[0];
//	TSet<int32>& ObjChunk = MaxAreaBlockTileChunks[ObjChunkIndex];
//
//	TStructBFSData<int32> BFSData;
//	BFSData.Frontier.Enqueue(StartIndex);
//	BFSData.Reached.Add(StartIndex);
//	TFunction<bool(const int32& Current, bool& Res)> EEFunc = [ObjChunk](const int32& Current, bool& Res) {
//		if (ObjChunk.Contains(Current)) {
//			Res = true;
//			return true;
//		}
//		return false;
//	};
//
//	bool Result = AStarUtility::BFSEEFunction<int32>(BFSData, EEFunc,
//		[this](const int32& Current, int32& Next, int32& Index, TSet<int32>& Reached) { return NextPoint3Pass(Current, Next, Index, Reached); });
//
//	return Result;
//}

//bool AGameGridGenerator::NextPoint3Pass(const int32& Current, int32& Next, int32& Index, TSet<int32>& Reached)
//{
//	bool flag = NextPoint(Current, Next, Index);
//	if (flag && GameGridPointsData[Next].AreaBlockLevel < 3) {
//		if (!Reached.Contains(Next)) {
//			Reached.Add(Next);
//		}
//	}
//	return flag;
//}

void AGameGridGenerator::CheckAreaConnectionNotPass(int32 ChunkIndex)
{
	TSet<int32> Ck = MaxAreaBlockTileChunks[ChunkIndex];
	TArray<int32> CkArray = Ck.Array();
	for (int32 i : CkArray) {
		GameGridPointsData[i].AreaConnection = false;
		GameGridPointsData[i].FlyingConnection = false;
	}
}

void AGameGridGenerator::ReleaseArrayOfSetInt(TArray<TSet<int32>>& Chunk)
{
	for (int32 i = 0; i < Chunk.Num(); i++)
	{
		Chunk[i].Empty();
	}
	Chunk.Empty();
}

void AGameGridGenerator::FindGridIsland()
{
	if (GameGridPointsLoopFunction(nullptr,
		[this](int32 i) { FindTileIsLand(i); },
		FindGridIsLandLoopData, 
		Enum_GameGridGeneratorState::SetGridBuildingBlockLevel,
		true, ProgressWeight_FindGridIsland)) {
		UE_LOG(GameGridGenerator, Log, TEXT("FindGridIsland done!"));

		float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
		UE_LOG(GameGridGenerator, Log, TEXT("FindGridIsland ExecTimeMs=%f"), ExecTimeMs);
		TmpExecTimeStart = FDateTime::UtcNow();
	}
}

void AGameGridGenerator::FindTileIsLand(int32 Index)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	if (Data.AreaBlockLevel == AreaBlockLevelMax) {
		if (!Data.AreaConnection) {
			Data.IsLand = true;
		}
	}
	else if (Data.AreaBlockLevel >= 1) {
		for (int32 i = Data.AreaBlockLevel; i > 0; i--) {
			FStructGridDataNeighbors Neighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[2 - i];
			for (int32 j = 0; j < Neighbors.Points.Num(); j++) {
				FIntPoint key = Neighbors.Points[j];
				if (!GameGridPointsIndices.Contains(key)) {
					continue;
				}
				int32 NIndex = GameGridPointsIndices[key];
				if (GameGridPointsData[NIndex].AreaBlockLevel == AreaBlockLevelMax) {
					if (GameGridPointsData[NIndex].AreaConnection) {
						Data.IsLand = false;
						if (i < Data.AreaBlockLevel) {
							Data.AreaBlockLevel = i;
						}
						return;
					}
				}
			}
		}
		Data.IsLand = true;
	}
	else {
		Data.IsLand = true;
	}
}

//void AGameGridGenerator::FindTileIsLand(int32 Index)
//{
//	FStructGameGridPointData& Data = GameGridPointsData[Index];
//	if (Data.AreaBlockLevel == AreaBlockLevelMax) {
//		if (!Data.AreaConnection) {
//			Data.IsLand = true;
//		}
//	}
//	else if (Data.AreaBlockLevel >= 3) {
//		Data.IsLand = !Find_ABLM_By_ABL3(Index);
//	}
//	else if (Data.AreaBlockLevel >= 1) {
//		for (int32 i = Data.AreaBlockLevel; i > 0; i--) {
//			FStructGridDataNeighbors Neighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[2 - i];
//			for (int32 j = 0; j < Neighbors.Points.Num(); j++) {
//				FIntPoint key = Neighbors.Points[j];
//				if (!GameGridPointsIndices.Contains(key)) {
//					continue;
//				}
//				int32 NIndex = GameGridPointsIndices[key];
//				if (GameGridPointsData[NIndex].AreaBlockLevel == 3) {
//					if (Find_ABLM_By_ABL3(NIndex)) {
//						Data.IsLand = false;
//						if (i < Data.AreaBlockLevel) {
//							Data.AreaBlockLevel = i;
//						}
//						return;
//					}
//				}
//			}
//		}
//		Data.IsLand = true;
//	}
//	else {
//		Data.IsLand = true;
//	}
//}

/*Find AreaBlockLevelMax tile by AreaBlockLevel=3 tile*/
//bool AGameGridGenerator::Find_ABLM_By_ABL3(int32 Index)
//{
//	TStructBFSData<int32> BFSData;
//	BFSData.Frontier.Enqueue(Index);
//	BFSData.Reached.Add(Index);
//	TFunction<bool(const int32& Current, bool& Res)> EEFunc = [&](const int32& Current, bool& Res) {
//		if (GameGridPointsData[Current].AreaBlockLevel == AreaBlockLevelMax) {
//			if (GameGridPointsData[Current].AreaConnection) {
//				Res = true;
//			}
//			else {
//				Res = false;
//			}
//			return true;
//		}
//		return false;
//	};
//
//	bool Result = AStarUtility::BFSEEFunction<int32>(BFSData, EEFunc,
//		[this](const int32& Current, int32& Next, int32& Index, TSet<int32>& Reached) { return NextPoint3Pass(Current, Next, Index, Reached); });
//	return Result;
//}

void AGameGridGenerator::SetGridBuildingBlockLevel()
{
	if (GameGridPointsLoopFunction([this]() { InitSetGridBuildingBlockLevel(); },
		[this](int32 i) { SetTileBuildingBlockLevelByNeighbors(i); },
		SetGridBuildingBlockLevelLoopData, 
		Enum_GameGridGeneratorState::SetGridBuildingBlockLevelEx,
		true, ProgressWeight_SetGridBuildingBlockLevel)) {
		UE_LOG(GameGridGenerator, Log, TEXT("SetGridBuildingBlockLevel done!"));

		float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
		UE_LOG(GameGridGenerator, Log, TEXT("SetGridBuildingBlockLevel ExecTimeMs=%f"), ExecTimeMs);
		TmpExecTimeStart = FDateTime::UtcNow();
	}
}

void AGameGridGenerator::InitSetGridBuildingBlockLevel()
{
	BuildingBlockLevelMax = pGI->GameGridParam.NeighborRange + 1;
}

bool AGameGridGenerator::SetTileBuildingBlock(int32 Index, int32 CheckIndex, int32 BlockLevel)
{
	bool flag = CheckTileBlock(CheckIndex,
		BuildingBlockAltitudeUpperRatio, BuildingBlockAltitudeLowerRatio, BuildingBlockSlopeRatio);
	FStructGameGridPointData& CheckData = GameGridPointsData[CheckIndex];
	if (CheckData.TreeRecords.Num() > 0) {
		flag = true;
	}
	if (flag) {
		FStructGameGridPointData& Data = GameGridPointsData[Index];
		Data.BuildingBlockLevel = BlockLevel;
	}
	return flag;
}

void AGameGridGenerator::SetTileBuildingBlockLevelByNeighbors(int32 Index)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	if (SetTileBuildingBlock(Index, Index, 0)) {
		return;
	}

	for (int32 i = 0; i < GetPointNeighborNum(Index); i++)
	{
		if (SetTileBuildingBlockLevelByNeighbor(Index, i)) {
			return;
		}
	}
	Data.BuildingBlockLevel = BuildingBlockLevelMax;
}

bool AGameGridGenerator::SetTileBuildingBlockLevelByNeighbor(int32 Index, int32 NeighborRangeIndex)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	FStructGridDataNeighbors& Neighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[NeighborRangeIndex];

	int32 TileIndex;
	for (int32 i = 0; i < Neighbors.Points.Num(); i++)
	{
		FIntPoint key = Neighbors.Points[i];
		if (!GameGridPointsIndices.Contains(key)) {
			continue;
		}

		TileIndex = GameGridPointsIndices[key];
		if (SetTileBuildingBlock(Index, TileIndex, Neighbors.Radius))
		{
			return true;
		}
	}
	return false;
}

void AGameGridGenerator::SetGridBuildingBlockLevelEx()
{
	if (BuildingBlockExTimes == 0) {
		ProgressPassed += ProgressWeight_SetGridBuildingBlockLevelEx;
		FTimerHandle TimerHandle;
		WorkflowState = Enum_GameGridGeneratorState::SetGridFlyingBlockLevel;
		GetWorldTimerManager().SetTimer(TimerHandle, WorkflowDelegate, DefaultTimerRate, false);
		UE_LOG(GameGridGenerator, Log, TEXT("Set grid building block level extension done!"));
		return;
	}
	int32 i = SetGridBuildingBlockLevelExLoopData.IndexSaved[0];
	Enum_GameGridGeneratorState state = Enum_GameGridGeneratorState::SetGridBuildingBlockLevelEx;
	for (; i < BuildingBlockExTimes; )
	{
		SetGridBuildingBlockLevelExLoopData.IndexSaved[0] = i;
		if (i == (BuildingBlockExTimes - 1)) {
			state = Enum_GameGridGeneratorState::SetGridFlyingBlockLevel;
		}
		if (GameGridPointsLoopFunction([this]() { InitSetGridBuildingBlockLevelEx(); },
			[this](int32 i) { SetTileBuildingBlockLevelByNeighborsEx(i); },
			BuildingBlockLevelExLoopDatas[i], state)) {
			Progress = ProgressPassed + (float)(i + 1) / (float)BuildingBlockExTimes * ProgressWeight_SetGridBuildingBlockLevelEx;
			UE_LOG(GameGridGenerator, Log, TEXT("Set grid building block level extension %d done!"), i + 1);
			i++;
			SetGridBuildingBlockLevelExLoopData.IndexSaved[0] = i;
			if (i == BuildingBlockExTimes) {
				ProgressPassed += ProgressWeight_SetGridBuildingBlockLevelEx;
				break;
			}
		}
		return;
	}

	BuildingBlockLevelExLoopDatas.Empty();
	UE_LOG(GameGridGenerator, Log, TEXT("Set grid building block level extension done!"));

	float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
	UE_LOG(GameGridGenerator, Log, TEXT("SetGridBuildingBlockLevelEx ExecTimeMs=%f"), ExecTimeMs);
	TmpExecTimeStart = FDateTime::UtcNow();
}

void AGameGridGenerator::InitSetGridBuildingBlockLevelEx()
{
	BuildingBlockLevelMax += pGI->GameGridParam.NeighborRange;
}

void AGameGridGenerator::SetTileBuildingBlockLevelByNeighborsEx(int32 Index)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	if (Data.BuildingBlockLevel == (BuildingBlockLevelMax - pGI->GameGridParam.NeighborRange))
	{
		FStructGridDataNeighbors& OutSideNeighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[GetPointNeighborNum(Index) - 1];
		int32 BlockLvMin = BuildingBlockLevelMax;
		int32 CurrentBlockLv = Data.BuildingBlockLevel;
		for (int32 i = 0; i < OutSideNeighbors.Count; i++)
		{
			CurrentBlockLv = pGI->GameGridParam.NeighborRange + GameGridPointsData[GameGridPointsIndices[OutSideNeighbors.Points[i]]].BuildingBlockLevel;
			if (CurrentBlockLv < BlockLvMin) {
				BlockLvMin = CurrentBlockLv;
			}
		}
		Data.BuildingBlockLevel = BlockLvMin;
	}
}

void AGameGridGenerator::SetGridFlyingBlockLevel()
{
	if (GameGridPointsLoopFunction([this]() { InitSetGridFlyingBlockLevel(); },
		[this](int32 i) { SetTileFlyingBlockLevelByNeighbors(i); },
		SetGridFlyingBlockLevelLoopData, 
		//Enum_GameGridGeneratorState::SetGridFlyingBlockLevelEx,
		Enum_GameGridGeneratorState::FindGridFlyingIsland,
		true, ProgressWeight_SetGridFlyingBlockLevel)) {
		UE_LOG(GameGridGenerator, Log, TEXT("SetGridFlyingBlockLevel done!"));

		float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
		UE_LOG(GameGridGenerator, Log, TEXT("SetGridFlyingBlockLevel ExecTimeMs=%f"), ExecTimeMs);
		TmpExecTimeStart = FDateTime::UtcNow();
	}
}

void AGameGridGenerator::InitSetGridFlyingBlockLevel()
{
	FlyingBlockLevelMax = TROOP_PASS_BLOCK_LEVEL_MAX;
}

//void AGameGridGenerator::InitSetGridFlyingBlockLevel()
//{
//	FlyingBlockLevelMax = pGI->GameGridParam.NeighborRange + 1;
//}

bool AGameGridGenerator::SetTileFlyingBlock(int32 Index, int32 CheckIndex, int32 BlockLevel)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	FStructGameGridPointData& CheckData = GameGridPointsData[CheckIndex];
	if (!CheckData.InTerrainRange
		|| CheckData.PositionZ > FlyingBlockAltitudeRatio * pTG->GetTileAltitudeMultiplier()) {
		Data.FlyingBlockLevel = BlockLevel;
		return true;
	}
	return false;
}

void AGameGridGenerator::SetTileFlyingBlockLevelByNeighbors(int32 Index)
{
	if (GetPointNeighborNum(Index) < FlyingBlockLevelMax - 1) {
		return;
	}
	
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	if (SetTileFlyingBlock(Index, Index, 0)) {
		return;
	}

	for (int32 i = 0; i < FlyingBlockLevelMax - 1; i++)
	{
		if (SetTileFlyingBlockLevelByNeighbor(Index, i)) {
			return;
		}
	}
	Data.FlyingBlockLevel = FlyingBlockLevelMax;
}

//void AGameGridGenerator::SetTileFlyingBlockLevelByNeighbors(int32 Index)
//{
//	FStructGameGridPointData& Data = GameGridPointsData[Index];
//	if (SetTileFlyingBlock(Index, Index, 0)) {
//		return;
//	}
//
//	for (int32 i = 0; i < GetPointNeighborNum(Index); i++)
//	{
//		if (SetTileFlyingBlockLevelByNeighbor(Index, i)) {
//			return;
//		}
//	}
//	Data.FlyingBlockLevel = FlyingBlockLevelMax;
//}

bool AGameGridGenerator::SetTileFlyingBlockLevelByNeighbor(int32 Index, int32 NeighborRangeIndex)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	FStructGridDataNeighbors& Neighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[NeighborRangeIndex];

	int32 TileIndex;
	for (int32 i = 0; i < Neighbors.Points.Num(); i++)
	{
		FIntPoint key = Neighbors.Points[i];
		if (!GameGridPointsIndices.Contains(key)) {
			continue;
		}

		TileIndex = GameGridPointsIndices[key];
		if (SetTileFlyingBlock(Index, TileIndex, Neighbors.Radius))
		{
			return true;
		}
	}
	return false;
}

//void AGameGridGenerator::SetGridFlyingBlockLevelEx()
//{
//	if (FlyingBlockExTimes == 0) {
//		ProgressPassed += ProgressWeight_SetGridFlyingBlockLevelEx;
//		FTimerHandle TimerHandle;
//		WorkflowState = Enum_GameGridGeneratorState::FindGridFlyingIsland;
//		GetWorldTimerManager().SetTimer(TimerHandle, WorkflowDelegate, DefaultTimerRate, false);
//		UE_LOG(GameGridGenerator, Log, TEXT("Set grid flying block level extension done!"));
//		return;
//	}
//	int32 i = SetGridFlyingBlockLevelExLoopData.IndexSaved[0];
//	Enum_GameGridGeneratorState state = Enum_GameGridGeneratorState::SetGridFlyingBlockLevelEx;
//	for (; i < FlyingBlockExTimes;)
//	{
//		SetGridFlyingBlockLevelExLoopData.IndexSaved[0] = i;
//		if (i == (FlyingBlockExTimes - 1)) {
//			state = Enum_GameGridGeneratorState::FindGridFlyingIsland;
//		}
//		if (GameGridPointsLoopFunction([this]() { InitSetGridFlyingBlockLevelEx(); },
//			[this](int32 i) { SetTileFlyingBlockLevelByNeighborsEx(i); },
//			FlyingBlockLevelExLoopDatas[i], state)) {
//			Progress = ProgressPassed + (float)(i + 1) / (float)FlyingBlockExTimes * ProgressWeight_SetGridFlyingBlockLevelEx;
//			UE_LOG(GameGridGenerator, Log, TEXT("Set grid flying block level extension %d done!"), i + 1);
//			i++;
//			SetGridFlyingBlockLevelExLoopData.IndexSaved[0] = i;
//			if (i == (FlyingBlockExTimes - 1)) {
//				ProgressPassed += ProgressWeight_SetGridFlyingBlockLevelEx;
//				break;
//			}
//			
//		}
//		return;
//	}
//	UE_LOG(GameGridGenerator, Log, TEXT("Set grid flying block level extension done!"));
//}

//void AGameGridGenerator::InitSetGridFlyingBlockLevelEx()
//{
//	FlyingBlockLevelMax += pGI->GameGridParam.NeighborRange;
//}

//void AGameGridGenerator::SetTileFlyingBlockLevelByNeighborsEx(int32 Index)
//{
//	FStructGameGridPointData& Data = GameGridPointsData[Index];
//	if (Data.FlyingBlockLevel == (FlyingBlockLevelMax - pGI->GameGridParam.NeighborRange))
//	{
//		FStructGridDataNeighbors& OutSideNeighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[GetPointNeighborNum(Index) - 1];
//		int32 BlockLvMin = FlyingBlockLevelMax;
//		int32 CurrentBlockLv = Data.FlyingBlockLevel;
//		for (int32 i = 0; i < OutSideNeighbors.Count; i++)
//		{
//			CurrentBlockLv = pGI->GameGridParam.NeighborRange + GameGridPointsData[GameGridPointsIndices[OutSideNeighbors.Points[i]]].FlyingBlockLevel;
//			if (CurrentBlockLv < BlockLvMin) {
//				BlockLvMin = CurrentBlockLv;
//			}
//		}
//		Data.FlyingBlockLevel = BlockLvMin;
//	}
//}

void AGameGridGenerator::FindGridFlyingIsland()
{
	if (GameGridPointsLoopFunction(nullptr,
		[this](int32 i) { FindTileFlyingIsLand(i); },
		FindGridFlyingIsLandLoopData, 
		Enum_GameGridGeneratorState::SetGridMarksAndCosts,
		true, ProgressWeight_FindGridFlyingIsland)) {
		UE_LOG(GameGridGenerator, Log, TEXT("FindGridFlyingIsland done!"));

		float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
		UE_LOG(GameGridGenerator, Log, TEXT("FindGridFlyingIsland ExecTimeMs=%f"), ExecTimeMs);
		TmpExecTimeStart = FDateTime::UtcNow();
	}
}

void AGameGridGenerator::FindTileFlyingIsLand(int32 Index)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	if (Data.FlyingBlockLevel == FlyingBlockLevelMax) {
		if (!Data.FlyingConnection) {
			Data.FlyingIsLand = true;
		}
	}
	else if (Data.FlyingBlockLevel >= 1) {
		for (int32 i = Data.FlyingBlockLevel; i > 0; i--) {
			FStructGridDataNeighbors& Neighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[2 - i];
			for (int32 j = 0; j < Neighbors.Points.Num(); j++) {
				FIntPoint key = Neighbors.Points[j];
				if (!GameGridPointsIndices.Contains(key)) {
					continue;
				}
				int32 NIndex = GameGridPointsIndices[key];
				if (GameGridPointsData[NIndex].FlyingBlockLevel == FlyingBlockLevelMax) {
					if (GameGridPointsData[NIndex].FlyingConnection) {
						Data.FlyingIsLand = false;
						if (i < Data.FlyingBlockLevel) {
							Data.FlyingBlockLevel = i;
						}
						return;
					}
				}
			}
		}
		Data.FlyingIsLand = true;
	}
	else {
		Data.FlyingIsLand = true;
	}
}

//void AGameGridGenerator::FindTileFlyingIsLand(int32 Index)
//{
//	FStructGameGridPointData& Data = GameGridPointsData[Index];
//	if (Data.FlyingBlockLevel == FlyingBlockLevelMax) {
//		if (!Data.FlyingConnection) {
//			Data.FlyingIsLand = true;
//		}
//	}
//	else if (Data.FlyingBlockLevel >= 3) {
//		Data.FlyingIsLand = !Find_FBLM_By_FBL3(Index);
//	}
//	else if (Data.FlyingBlockLevel >= 1) {
//		for (int32 i = Data.FlyingBlockLevel; i > 0; i--) {
//			FStructGridDataNeighbors& Neighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[2 - i];
//			for (int32 j = 0; j < Neighbors.Points.Num(); j++) {
//				FIntPoint key = Neighbors.Points[j];
//				if (!GameGridPointsIndices.Contains(key)) {
//					continue;
//				}
//				int32 NIndex = GameGridPointsIndices[key];
//				if (GameGridPointsData[NIndex].FlyingBlockLevel == 3) {
//					if (Find_FBLM_By_FBL3(NIndex)) {
//						Data.FlyingIsLand = false;
//						if (i < Data.FlyingBlockLevel) {
//							Data.FlyingBlockLevel = i;
//						}
//						return;
//					}
//				}
//			}
//		}
//		Data.FlyingIsLand = true;
//	}
//	else {
//		Data.FlyingIsLand = true;
//	}
//}

/*Find FlyingBlockLevelMax tile by FlyingBlockLevel=3 tile*/
//bool AGameGridGenerator::Find_FBLM_By_FBL3(int32 Index)
//{
//	TStructBFSData<int32> BFSData;
//	BFSData.Frontier.Enqueue(Index);
//	BFSData.Reached.Add(Index);
//	TFunction<bool(const int32& Current, bool& Res)> EEFunc = [&](const int32& Current, bool& Res) {
//		if (GameGridPointsData[Current].FlyingBlockLevel == FlyingBlockLevelMax) {
//			if (GameGridPointsData[Current].FlyingConnection) {
//				Res = true;
//			}
//			else {
//				Res = false;
//			}
//			return true;
//		}
//		return false;
//		};
//
//	bool Result = AStarUtility::BFSEEFunction<int32>(BFSData, EEFunc,
//		[this](const int32& Current, int32& Next, int32& Index, TSet<int32>& Reached) { return NextPoint3PassFlying(Current, Next, Index, Reached); });
//	return Result;
//}

//bool AGameGridGenerator::NextPoint3PassFlying(const int32& Current, int32& Next, int32& Index, TSet<int32>& Reached)
//{
//	bool flag = NextPoint(Current, Next, Index);
//	if (flag && GameGridPointsData[Next].FlyingBlockLevel < 3) {
//		if (!Reached.Contains(Next)) {
//			Reached.Add(Next);
//		}
//	}
//	return flag;
//}

void AGameGridGenerator::SetGridMarksAndCosts()
{
	switch (WorkflowState)
	{
	case Enum_GameGridGeneratorState::SetGridMarksAndCosts:
		WorkflowState = Enum_GameGridGeneratorState::SetGridMarks;
	case Enum_GameGridGeneratorState::SetGridMarks:
		SetGridMarks();
		WorkflowState = Enum_GameGridGeneratorState::SetGridMarkCosts;
	case Enum_GameGridGeneratorState::SetGridMarkCosts:
		SetGridMarkCosts();
	default:
		break;
	}
}

void AGameGridGenerator::SetGridMarks()
{
	TArray<int32> MarkSeeds = {};
	InitFindingMarkSeeds(MarkSeeds);
	FindingMarkSeeds(MarkSeeds);
	UE_LOG(GameGridGenerator, Log, TEXT("SetGridMarks done."));

	float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
	UE_LOG(GameGridGenerator, Log, TEXT("SetGridMarks ExecTimeMs=%f"), ExecTimeMs);
	TmpExecTimeStart = FDateTime::UtcNow();
}

void AGameGridGenerator::InitFindingMarkSeeds(TArray<int32>& Seeds)
{
	for (int32 i = 0; i < GameGridPointsData.Num(); i++)
	{
		if (GameGridPointsData[i].AreaBlockLevel == AreaBlockLevelMax && !GameGridPointsData[i].IsLand)
		{
			Seeds.Add(i);
		}
	}
}

//void AGameGridGenerator::InitFindingMarkSeeds(TArray<int32>& Seeds)
//{
//	for (int32 i = 0; i < GameGridPointsData.Num(); i++)
//	{
//		if (GameGridPointsData[i].AreaBlockLevel >= 3 && !GameGridPointsData[i].IsLand)
//		{
//			Seeds.Add(i);
//		}
//	}
//}

void AGameGridGenerator::FindingMarkSeeds(TArray<int32>& Seeds)
{
	for (int32 i = 0; i < GridMarkNum; i++)
	{
		int32 SeedsNum = Seeds.Num();
		if (SeedsNum > 0)
		{
			FStructGameGridMark Mark;
			InitGridMark(Mark);
			int32 Index = GetRandomFromSeeds(Seeds);
			Mark.Index = Index;
			GameGridMarks.Add(Mark);
			ResetMarkSeeds(Seeds, Mark.Index);
		}
		else {
			break;
		}
	}
}

void AGameGridGenerator::InitGridMark(FStructGameGridMark& Mark)
{
}

int32 AGameGridGenerator::GetRandomFromSeeds(TArray<int32>& Seeds)
{
	float rand = FMath::FRand();
	int32 Num = Seeds.Num();
	int32 Index = FMath::Floor(rand * Num);
	return Seeds[Index];
}

void AGameGridGenerator::ResetMarkSeeds(TArray<int32>& Seeds, int32 Index)
{
	TArray<int32> OldSeeds = Seeds;
	Seeds.Empty();
	Hex HexMark(GetPointAxialCoord(Index));
	if (!pGI) {
		return;
	}
	int32 GridMarkMinDist = FMath::Floor(pGI->GameGridParam.GridRange * GridMarkMinDistRatio);

	for (int32 i = 0; i < OldSeeds.Num(); i++)
	{
		Hex HexObj(GetPointAxialCoord(OldSeeds[i]));
		if (Hex::Distance(HexMark, HexObj) >= GridMarkMinDist)
		{
			Seeds.Add(OldSeeds[i]);
		}
	}
}

void AGameGridGenerator::SetGridMarkCosts()
{
	TArray<int32> Indices = { 0, 0 };
	int32 i = SetGridMarkCostsLoopData.IndexSaved[0];
	int32 j = SetGridMarkCostsLoopData.IndexSaved[1];

	auto GridCost = [&](const int32& Current, const int32& Next) -> float {
		bool IsBlock = false;
		if (GameGridPointsData[Next].IsLand || GameGridPointsData[Next].AreaBlockLevel < j + 1)
		{
			IsBlock = true;
		}
		return pTG->GetTTBaseCost(IsBlock, GameGridPointsData[Next].TerrainType);
	};

	auto GridHeuristic = [&](const int32& Goal, const int32& Next) -> float {
		return 0.f;
	};

	int32 Total = GameGridMarks.Num() * 3;

	for (; i < GameGridMarks.Num(); i++)
	{
		Indices[0] = i;
		for (; j < 3; j++)
		{
			Indices[1] = j;

			if (!SetGridMarkCostsLoopData.HasInitialized)
			{
				SetGridMarkCostsLoopData.HasInitialized = true;
				AStarUtility::ClearAStarData<int32>(SetMarkCostsData);
				int32 Start = GameGridMarks[i].Index;
				SetMarkCostsData.Frontier.Push(Start, 0.0);
				SetMarkCostsData.CameFrom.Add(Start, -1);
				SetMarkCostsData.CostSoFar.Add(Start, 0.0);
				SetMarkCostsData.Goal = -1;
			}

			if (AStarUtility::AStarSearchLoopFunction<int32>(this,
				SetMarkCostsData,
				Indices,
				SetGridMarkCostsLoopData,
				WorkflowDelegate,
				nullptr,
				[this](const int32& Current, int32& Next, int32& Index) { return NextPoint(Current, Next, Index); },
				GridCost, GridHeuristic)) 
			{
				FStructGameGridMarkMinCosts Costs;
				Costs.MinCostToAllPoints = SetMarkCostsData.CostSoFar;
				Costs.AllPointsCameFrom = SetMarkCostsData.CameFrom;
				
				GameGridMarks[i].MinCosts.Add(Costs);
				SetGridMarkCostsLoopData.HasInitialized = false;
			}
			else
			{
				return;
			}

			Progress = ProgressPassed + (float)(i * 3 + j + 1) / (float)Total * ProgressWeight_SetGridMarkCosts;
		}
		j = 0;
	}
	ProgressPassed += ProgressWeight_SetGridMarkCosts;

	AStarUtility::ClearAStarData<int32>(SetMarkCostsData);

	FTimerHandle TimerHandle;
	WorkflowState = Enum_GameGridGeneratorState::AddGridInstances;
	GetWorldTimerManager().SetTimer(TimerHandle, WorkflowDelegate, DefaultTimerRate, false);
	UE_LOG(GameGridGenerator, Log, TEXT("SetGridMarkCosts done."));

	float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
	UE_LOG(GameGridGenerator, Log, TEXT("SetGridMarkCosts ExecTimeMs=%f"), ExecTimeMs);
	TmpExecTimeStart = FDateTime::UtcNow();
}

void AGameGridGenerator::AddGridInstances()
{
	if (!bShowDebugGrid) {
		InitAddGridInstances();
		FTimerHandle TimerHandle;
		WorkflowState = Enum_GameGridGeneratorState::Done;
		GetWorldTimerManager().SetTimer(TimerHandle, WorkflowDelegate, DefaultTimerRate, false);
		UE_LOG(GameGridGenerator, Log, TEXT("Don't show grid!"));

		float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
		UE_LOG(GameGridGenerator, Log, TEXT("AddGridInstances ExecTimeMs=%f"), ExecTimeMs);
		TmpExecTimeStart = FDateTime::UtcNow();

		return;
	}

	if (GameGridPointsLoopFunction([this]() { InitAddGridInstances(); }, 
		[this](int32 i) { AddTileInstanceInRange(i); },
		AddGridInstancesLoopData, 
		Enum_GameGridGeneratorState::Done,
		true, ProgressWeight_AddGridInstances)) {
		UE_LOG(GameGridGenerator, Log, TEXT("AddGridInstances done!"));

		float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(TmpExecTimeStart);
		UE_LOG(GameGridGenerator, Log, TEXT("AddGridInstances ExecTimeMs=%f"), ExecTimeMs);
		TmpExecTimeStart = FDateTime::UtcNow();
	}

}

void AGameGridGenerator::InitAddGridInstances()
{
	GridTileInstanceScale = pGI->GameGridParam.TileSize / GridTileInstMeshSize;
	GridInstMesh->NumCustomDataFloats = 3;
}

int32 AGameGridGenerator::AddTileInstance(int32 Index)
{
	return AddNormalRotISM(Index, GridInstMesh, GridInstMeshOffsetZ);
}

int32 AGameGridGenerator::AddNormalRotISM(int32 Index, UInstancedStaticMeshComponent* ISM,
	float ZOffset)
{
	if (ISM == nullptr) {
		return -1;
	}

	FStructGameGridPointData& Data = GameGridPointsData[Index];
	FVector Loc(GetPointPosition2D(Index).X, GetPointPosition2D(Index).Y, Data.PositionZOnWaterLv);
	Loc = Loc + Data.Normal * ZOffset;

	FVector Scale(GridTileInstanceScale * InstanceScaleMultiplier);
	
	FVector UpVec(0.f, 0.f, 1.0);

	FVector RotationAxis = FVector::CrossProduct(UpVec, Data.Normal);
	RotationAxis.Normalize();

	FQuat Quat = FQuat(RotationAxis, Data.AngleToUp);
	FQuat NewQuat = Quat * GridTileInstMeshRot.Quaternion();

	FTransform TileTransform(NewQuat.Rotator(), Loc, Scale);

	int32 InstanceIndex = ISM->AddInstance(TileTransform);
	return InstanceIndex;
}

void AGameGridGenerator::AddTileInstanceInRange(int32 Index)
{
	if (IsInMapRange(Index))
	{
		int32 InstanceIndex;
		if (GridShowMode == Enum_GridShowMode::TerrainType)
		{
			InstanceIndex = AddTileInstance(Index);
			if (InstanceIndex >= 0) {
				FStructGameGridPointData& Data = GameGridPointsData[Index];
				Data.InstanceIndex = InstanceIndex;
				AddTileInstanceDataTT(Index, InstanceIndex);
			}
		}
		else if (GridShowMode == Enum_GridShowMode::Bridge)
		{
			InstanceIndex = AddTileInstance(Index);
			if (InstanceIndex >= 0) {
				FStructGameGridPointData& Data = GameGridPointsData[Index];
				Data.InstanceIndex = InstanceIndex;
				AddTileInstanceDataBridge(Index, InstanceIndex);
			}
		}
		else {
			if (!bShowBlock && IsBlock(Index)) {
				return;
			}
			if (!bShowIsland && IsIsland(Index)) {
				return;
			}
			InstanceIndex = AddTileInstance(Index);
			if (InstanceIndex >= 0) {
				FStructGameGridPointData& Data = GameGridPointsData[Index];
				Data.InstanceIndex = InstanceIndex;
				AddTileInstanceDataBlock(Index, InstanceIndex);
			}
		}
	}
}

bool AGameGridGenerator::IsInMapRange(int32 Index)
{
	return GameGridPointsData[Index].InTerrainRange;
}

bool AGameGridGenerator::IsBlock(int32 Index)
{
	if (GridShowMode == Enum_GridShowMode::AreaBlock) {
		return GameGridPointsData[Index].AreaBlockLevel == 0;
	}
	else if (GridShowMode == Enum_GridShowMode::BuildingBlock) {
		return GameGridPointsData[Index].BuildingBlockLevel == 0;
	}
	else if (GridShowMode == Enum_GridShowMode::FlyingBlock) {
		return GameGridPointsData[Index].FlyingBlockLevel == 0;
	}
	return GameGridPointsData[Index].AreaBlockLevel == 0;
}

bool AGameGridGenerator::IsIsland(int32 Index)
{
	if (GridShowMode == Enum_GridShowMode::FlyingBlock) {
		return GameGridPointsData[Index].FlyingIsLand;
	}
	return GameGridPointsData[Index].IsLand;
}

//void AGameGridGenerator::AddTileInstanceData(int32 TileIndex, int32 InstanceIndex)
//{
//	if (GridShowMode == Enum_GridShowMode::TerrainType) {
//		AddTileInstanceDataTT(TileIndex, InstanceIndex);
//	}
//	else {
//		AddTileInstanceDataBlock(TileIndex, InstanceIndex);
//	}
//}

void AGameGridGenerator::AddTileInstanceDataBlock(int32 TileIndex, int32 InstanceIndex)
{
	float H = 0.0;
	int32 BlockLv = 0;
	FStructGameGridPointData& Data = GameGridPointsData[TileIndex];

	if (GridShowMode == Enum_GridShowMode::AreaBlock) {
		if (!GameGridPointsData[TileIndex].IsLand) {
			BlockLv = FMath::Min<int32>(Data.AreaBlockLevel, Data.TroopBlockLevel);
			H = 120.0f / float(AreaBlockLevelMax) * float(BlockLv);
		}
		else {
			H = 240.0;
		}
	}
	else if (GridShowMode == Enum_GridShowMode::BuildingBlock) {
		if (!GameGridPointsData[TileIndex].IsLand) {
			H = 120.0f / float(BuildingBlockLevelMax) * float(Data.BuildingBlockLevel);
		}
		else {
			H = 240.0;
		}
	}
	else if (GridShowMode == Enum_GridShowMode::FlyingBlock) {
		if (!GameGridPointsData[TileIndex].FlyingIsLand) {
			H = 120.0f / float(FlyingBlockLevelMax) * float(Data.FlyingBlockLevel);
		}
		else {
			H = 240.0;
		}

	}

	FLinearColor LinearColor = UKismetMathLibrary::HSVToRGB(H, 1.0, 1.0, 1.0);

	TArray<float> CustomData = { LinearColor.R, LinearColor.G, LinearColor.B };
	GridInstMesh->SetCustomData(InstanceIndex, CustomData, true);
}

void AGameGridGenerator::AddTileInstanceDataTT(int32 TileIndex, int32 InstanceIndex)
{
	FLinearColor LinearColor(0.0, 0.0, 0.0);
	switch (GameGridPointsData[TileIndex].TerrainType)
	{
	case Enum_TerrainType::Mountain:
		LinearColor = TT_Mountain_Color;
		break;
	case Enum_TerrainType::ShallowWater:
		LinearColor = TT_ShallowWater_Color;
		break;
	case Enum_TerrainType::DeepWater:
		LinearColor = TT_DeepWater_Color;
		break;
	case Enum_TerrainType::Lava:
		LinearColor = TT_Lava_Color;
		break;
	case Enum_TerrainType::DryGrass:
		LinearColor = TT_DryGrass_Color;
		break;
	case Enum_TerrainType::Swamp:
		LinearColor = TT_Swamp_Color;
		break;
	case Enum_TerrainType::Desert:
		LinearColor = TT_Desert_Color;
		break;
	case Enum_TerrainType::Grass:
		LinearColor = TT_Grass_Color;
		break;
	case Enum_TerrainType::Coast:
		LinearColor = TT_Coast_Color;
		break;
	case Enum_TerrainType::Gobi:
		LinearColor = TT_Gobi_Color;
		break;
	case Enum_TerrainType::Tundra:
		LinearColor = TT_Tundra_Color;
		break;
	case Enum_TerrainType::Snow:
		LinearColor = TT_Snow_Color;
		break;
	default:
		break;
	}
	TArray<float> CustomData = { LinearColor.R, LinearColor.G, LinearColor.B };
	GridInstMesh->SetCustomData(InstanceIndex, CustomData, true);
}

void AGameGridGenerator::AddTileInstanceDataBridge(int32 TileIndex, int32 InstanceIndex)
{
	FStructGameGridPointData& Data = GameGridPointsData[TileIndex];
	float H = 0.f;
	if (Data.IsBridgeCenter)
	{
		H = 240.f;
	}
	else if (Data.IsBridgeBlock)
	{
		H = 300.f;
	}
	else if (Data.IsBridge)
	{
		H = 180.f;
	}
	else {
		H = 120.0f / float(BridgeLevelMax) * float(Data.BridgeLevel);
	}
	//H = 120.0f / float(BridgeLevelMax) * float(Data.BridgeLevel);
	FLinearColor LinearColor = UKismetMathLibrary::HSVToRGB(H, 1.0, 1.0, 1.0);
	TArray<float> CustomData = { LinearColor.R, LinearColor.G, LinearColor.B };
	GridInstMesh->SetCustomData(InstanceIndex, CustomData, true);
	
	/*float H = 0.0;
	int32 BlockLv = 0;
	FStructGameGridPointData& Data = GameGridPointsData[TileIndex];

	if (GridShowMode == Enum_GridShowMode::AreaBlock) {
		if (!GameGridPointsData[TileIndex].IsLand) {
			BlockLv = FMath::Min<int32>(Data.AreaBlockLevel, Data.TroopBlockLevel);
			H = 120.0f / float(AreaBlockLevelMax) * float(BlockLv);
		}
		else {
			H = 240.0;
		}
	}
	else if (GridShowMode == Enum_GridShowMode::BuildingBlock) {
		if (!GameGridPointsData[TileIndex].IsLand) {
			H = 120.0f / float(BuildingBlockLevelMax) * float(Data.BuildingBlockLevel);
		}
		else {
			H = 240.0;
		}
	}
	else if (GridShowMode == Enum_GridShowMode::FlyingBlock) {
		if (!GameGridPointsData[TileIndex].FlyingIsLand) {
			H = 120.0f / float(FlyingBlockLevelMax) * float(Data.FlyingBlockLevel);
		}
		else {
			H = 240.0;
		}

	}

	FLinearColor LinearColor = UKismetMathLibrary::HSVToRGB(H, 1.0, 1.0, 1.0);

	TArray<float> CustomData = { LinearColor.R, LinearColor.G, LinearColor.B };
	GridInstMesh->SetCustomData(InstanceIndex, CustomData, true);*/
}



FVector2D AGameGridGenerator::GetPointPosition2D(int32 Index)
{
	return pGI->GameGridPoints[GameGridPointsData[Index].GridDataIndex].Position2D;
}

FVector AGameGridGenerator::GetPointPosition(int32 Index, bool OnWaterLv)
{
	FVector2D Pos2D = GetPointPosition2D(Index);
	float Z = GameGridPointsData[Index].PositionZ;
	if (OnWaterLv)
	{
		Z = GameGridPointsData[Index].PositionZOnWaterLv;
	}
	return FVector(Pos2D.X, Pos2D.Y, Z);
}

FVector2D AGameGridGenerator::GetTileVertexPosition2D(int32 PointIndex, int32 VertexIndex)
{
	TArray<FVector2D> VerticesPostion2D = pGI->GameGridPoints[GameGridPointsData[PointIndex].GridDataIndex].VerticesPostion2D;
	int32 Num = VerticesPostion2D.Num();
	if (VertexIndex >= 0 && VertexIndex < Num) {
		return VerticesPostion2D[VertexIndex];
	}
	return FVector2D();
}

FVector AGameGridGenerator::GetTileVertexPosition(int32 PointIndex, int32 VertexIndex)
{
	FVector2D Pos2D = GetTileVertexPosition2D(PointIndex, VertexIndex);
	float Z = GameGridPointsData[PointIndex].VerticesPositionZ[VertexIndex];
	return FVector(Pos2D.X, Pos2D.Y, Z);
}

int32 AGameGridGenerator::GetTileVerticesNum(int32 PointIndex)
{
	return pGI->GameGridPoints[GameGridPointsData[PointIndex].GridDataIndex].VerticesPostion2D.Num();
}

int32 AGameGridGenerator::GetPointNeighborNum(int32 Index)
{
	return pGI->GameGridPoints[GameGridPointsData[Index].GridDataIndex].Neighbors.Num();
}

FIntPoint AGameGridGenerator::GetPointAxialCoord(int32 Index)
{
	return pGI->GameGridPoints[GameGridPointsData[Index].GridDataIndex].AxialCoord;
}

void AGameGridGenerator::DoWorkflowDone()
{
	Progress = 1.0;

	if (pGI && !pGI->pGG)
	{
		pGI->pGG = this;
	}

	float ExecTimeMs = AGridDataLoader::DebugGetPrintExecTimeMs(ExecTimeStart);
	UE_LOG(GameGridGenerator, Log, TEXT("TotalExecTimeMs=%f"), ExecTimeMs);
}

void AGameGridGenerator::FindNeighborTilesByRadius(TArray<FIntPoint>& NeighborTiles, 
	int32 CenterIndex, int32 Radius)
{
	Hex center(GetPointAxialCoord(CenterIndex));
	Hex Current;
	for (int32 i = 1; i <= MouseOverShowRadius; i++)
	{
		Current.SetHex(Hex::Add(Hex::Scale(Hex::Direction(HEX_RING_DIRECTION_START_INDEX), i), center));
		for (int32 j = 0; j <= 5; j++)
		{
			for (int32 k = 0; k <= i - 1; k++)
			{
				NeighborTiles.Add(Current.ToIntPoint());
				Current.SetHex(Hex::Neighbor(Current, j));
			}
		}
	}
}

// Called every frame
void AGameGridGenerator::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

bool AGameGridGenerator::IsTroopCanReach(int32 Index, int32 MapSize)
{
	bool Ret = false;
	
	if (!GameGridPointsData[Index].IsLand && GameGridPointsData[Index].AreaBlockLevel >= MapSize && 
		GameGridPointsData[Index].TroopBlockLevel >= MapSize)
	{
		Ret = true;
	}
	return Ret;
}

bool AGameGridGenerator::GetPointDataByIndex(int32 Index, FStructGameGridPointData& Data)
{
	bool Flag = false;
	if (Index >= 0 && Index < GameGridPointsData.Num())
	{
		Data = GameGridPointsData[Index];
		Flag = true;
	}
	return Flag;
}

FVector AGameGridGenerator::GetGridNormalByIndex(int32 Index)
{
	return GameGridPointsData[Index].Normal;
}

int32 AGameGridGenerator::GetHexIndex(Hex& hex)
{
	int32 Ret = -1;
	FIntPoint Key = hex.ToIntPoint();
	if (GameGridPointsIndices.Contains(Key))
	{
		Ret = GameGridPointsIndices[Key];
	}
	return Ret;
}

int32 AGameGridGenerator::GetPointsDistance(int32 Index1, int32 Index2)
{
	Hex hex1(GetPointAxialCoord(Index1));
	Hex hex2(GetPointAxialCoord(Index2));
	return Hex::Distance(hex1, hex2);
}

float AGameGridGenerator::GetMarkCost(int32 MarkNum, int32 TroopSizeIndex, int32 GridIndex)
{
	float Cost = -1.0f;
	if (MarkNum < GameGridMarks.Num())
	{
		TMap<int32, float>& MarkCostMap = GameGridMarks[MarkNum].MinCosts[TroopSizeIndex].MinCostToAllPoints;
		if (MarkCostMap.Contains(GridIndex))
		{
			Cost = MarkCostMap[GridIndex];
		}
	}
	return Cost;
}

bool AGameGridGenerator::GetSpawnTroopHexPos(Hex& TroopHex, int32 TroopSize, FVector& Pos)
{
	int32 Index = GameGridPointsIndices[TroopHex.ToIntPoint()];
	FVector HexPos = GetPointPosition(Index);
	Pos.Set(HexPos.X, HexPos.Y, HexPos.Z);
	return IsFitTroopSize(Index, TroopSize);
}

void AGameGridGenerator::GetSpawnTroopHexNormal(Hex& TroopHex, FVector& Normal)
{
	int32 Index = GameGridPointsIndices[TroopHex.ToIntPoint()];
	FVector N = GameGridPointsData[Index].Normal;
	Normal.Set(N.X, N.Y, N.Z);
}

bool AGameGridGenerator::IsFitTroopSize(int32 Index, int32 TroopSize)
{
	int32 BlockLv = FMath::Min<int32>(GameGridPointsData[Index].AreaBlockLevel, GameGridPointsData[Index].TroopBlockLevel);
	return BlockLv >= TroopSize;
}

void AGameGridGenerator::AddTroopBlocks(int32 TroopIndex, int32 TroopSize)
{
	AddTroopBlocksL0(TroopIndex, TroopSize);
	AddOutSideTroopBlocks(TroopIndex, TroopSize);
}

void AGameGridGenerator::AddTroopBlocksL0(int32 Index, int32 TroopSize)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	Data.TroopBlockLevel = 0;
	AddTileInstanceDataBlock(Index, Data.InstanceIndex);

	if (TroopSize > 0)
	{
		for (int32 i = 0; i < TroopSize - 1; i++)
		{
			FStructGridDataNeighbors& Neighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[i];
			int32 TileIndex;
			for (int32 j = 0; j < Neighbors.Points.Num(); j++)
			{
				FIntPoint key = Neighbors.Points[j];
				if (!GameGridPointsIndices.Contains(key)) {
					continue;
				}
				TileIndex = GameGridPointsIndices[key];
				FStructGameGridPointData& NeighborData = GameGridPointsData[TileIndex];
				NeighborData.TroopBlockLevel = 0;
				AddTileInstanceDataBlock(TileIndex, NeighborData.InstanceIndex);
			}
		}
	}
}

void AGameGridGenerator::AddOutSideTroopBlocks(int32 TroopIndex, int32 TroopSize)
{
	FStructGameGridPointData& Data = GameGridPointsData[TroopIndex];
	if (pGI->GameGridPoints[Data.GridDataIndex].Neighbors.Num() < TroopSize + 1)
	{
		return;
	}

	for (int32 i = 0; i < 2; i++)
	{
		FStructGridDataNeighbors& OutSideNeighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[TroopSize - 1 + i];
		int32 TileIndex;
		for (int32 j = 0; j < OutSideNeighbors.Points.Num(); j++)
		{
			FIntPoint key = OutSideNeighbors.Points[j];
			if (!GameGridPointsIndices.Contains(key)) {
				continue;
			}
			TileIndex = GameGridPointsIndices[key];
			FStructGameGridPointData& NeighborData = GameGridPointsData[TileIndex];
			if (NeighborData.TroopBlockLevel > i + 1) {
				NeighborData.TroopBlockLevel = i + 1;
				AddTileInstanceDataBlock(TileIndex, NeighborData.InstanceIndex);
			}
		}
	}
}

//void AGameGridGenerator::AddOutSideTroopBlocks(Hex& TroopHex, int32 TroopSize)
//{
//	int32 Index = GameGridPointsIndices[TroopHex.ToIntPoint()];
//	AddOutSideRingTroopBlocks(Index, TroopSize);
//}

//void AGameGridGenerator::AddOutSideRingTroopBlocks(int32 Index, int32 TroopSize)
//{
//	FStructGameGridPointData& Data = GameGridPointsData[Index];
//	if (TroopSize > 1)
//	{
//		FStructGridDataNeighbors& OutSideNeighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[TroopSize - 2];
//		int32 TileIndex;
//		for (int32 i = 0; i < OutSideNeighbors.Points.Num(); i++)
//		{
//			FIntPoint key = OutSideNeighbors.Points[i];
//			if (!GameGridPointsIndices.Contains(key)) {
//				continue;
//			}
//			TileIndex = GameGridPointsIndices[key];
//			AddTroopBlockByNeighbors(TileIndex);
//		}
//	}
//	else if (TroopSize == 1)
//	{
//		AddTroopBlockByNeighbors(Index);
//	}
//}

//void AGameGridGenerator::AddTroopBlockByNeighbors(int32 Index)
//{
//	FStructGameGridPointData& Data = GameGridPointsData[Index];
//	for (int32 i = 0; i < pGI->GameGridParam.NeighborRange; i++)
//	{
//		FStructGridDataNeighbors& Neighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[i];
//		int32 TileIndex;
//		for (int32 j = 0; j < Neighbors.Points.Num(); j++)
//		{
//			FIntPoint key = Neighbors.Points[j];
//			if (!GameGridPointsIndices.Contains(key)) {
//				continue;
//			}
//			TileIndex = GameGridPointsIndices[key];
//			FStructGameGridPointData& NeighborData = GameGridPointsData[TileIndex];
//			if (NeighborData.TroopBlockLevel > i + 1) {
//				NeighborData.TroopBlockLevel = i + 1;
//				AddTileInstanceDataBlock(TileIndex, NeighborData.InstanceIndex);
//			}
//		}
//	}
//}

void AGameGridGenerator::RemoveTroopBlocks(int32 TroopIndex, int32 TroopSize)
{
	SetTroopBlocksMaxValue(TroopIndex, TroopSize);
	ResetTroopSizeBlocks(TroopIndex, TroopSize);
	ResetOutSideAffectedTroopBlocks(TroopIndex, TroopSize);
}

void AGameGridGenerator::SetTroopBlocksMaxValue(int32 Index, int32 TroopSize)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	Data.TroopBlockLevel = AreaBlockLevelMax;
	
	if (TroopSize > 0)
	{
		for (int32 i = 0; i < TroopSize - 1; i++)
		{
			FStructGridDataNeighbors& Neighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[i];
			int32 TileIndex;
			for (int32 j = 0; j < Neighbors.Points.Num(); j++)
			{
				FIntPoint key = Neighbors.Points[j];
				if (!GameGridPointsIndices.Contains(key)) {
					continue;
				}
				TileIndex = GameGridPointsIndices[key];
				FStructGameGridPointData& NeighborData = GameGridPointsData[TileIndex];
				NeighborData.TroopBlockLevel = AreaBlockLevelMax;
			}
		}
	}
}

void AGameGridGenerator::ResetTroopSizeBlocks(int32 Index, int32 TroopSize)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	ResetTroopBlockByNeighbor(Index);
	AddTileInstanceDataBlock(Index, Data.InstanceIndex);

	if (TroopSize > 0)
	{
		for (int32 i = 0; i < TroopSize - 1; i++)
		{
			FStructGridDataNeighbors& Neighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[i];
			int32 TileIndex;
			for (int32 j = 0; j < Neighbors.Points.Num(); j++)
			{
				FIntPoint key = Neighbors.Points[j];
				if (!GameGridPointsIndices.Contains(key)) {
					continue;
				}
				TileIndex = GameGridPointsIndices[key];
				FStructGameGridPointData& NeighborData = GameGridPointsData[TileIndex];
				ResetTroopBlockByNeighbor(TileIndex);
				AddTileInstanceDataBlock(TileIndex, NeighborData.InstanceIndex);
			}
		}
	}
}

void AGameGridGenerator::ResetTroopBlockByNeighbor(int32 Index)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	if (Data.TroopBlockLevel > 0)
	{
		for (int32 i = 0; i < AreaBlockLevelMax - 1; i++)
		{
			if (ResetTroopBlockByRangeNeighbor(Index, i))
			{
				return;
			}
		}
		Data.TroopBlockLevel = AreaBlockLevelMax;
	}
}

//void AGameGridGenerator::ResetTroopBlockByNeighbor(int32 Index)
//{
//	FStructGameGridPointData& Data = GameGridPointsData[Index];
//	if (Data.TroopBlockLevel > 0)
//	{
//		for (int32 i = 0; i < pGI->GameGridParam.NeighborRange; i++)
//		{
//			if (ResetTroopBlockByRangeNeighbor(Index, i))
//			{
//				return;
//			}
//		}
//		Data.TroopBlockLevel = AreaBlockLevelMax;
//	}
//}

bool AGameGridGenerator::ResetTroopBlockByRangeNeighbor(int32 Index, int32 NeighborRangeIndex)
{
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	FStructGridDataNeighbors& Neighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[NeighborRangeIndex];

	int32 TileIndex;
	for (int32 i = 0; i < Neighbors.Points.Num(); i++)
	{
		FIntPoint key = Neighbors.Points[i];
		if (!GameGridPointsIndices.Contains(key)) {
			continue;
		}
		TileIndex = GameGridPointsIndices[key];
		FStructGameGridPointData& CheckData = GameGridPointsData[TileIndex];
		if (CheckData.TroopBlockLevel == 0)
		{
			Data.TroopBlockLevel = Neighbors.Radius;
			return true;
		}
	}
	return false;
}

void AGameGridGenerator::ResetOutSideAffectedTroopBlocks(int32 TroopIndex, int32 TroopSize)
{
	FStructGameGridPointData& Data = GameGridPointsData[TroopIndex];
	if (pGI->GameGridPoints[Data.GridDataIndex].Neighbors.Num() < TroopSize + 1)
	{
		return;
	}
	for (int32 i = 0; i < 2; i++)
	{
		FStructGridDataNeighbors& OutSideNeighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[TroopSize - 1 + i];
		int32 TileIndex;
		for (int32 j = 0; j < OutSideNeighbors.Points.Num(); j++)
		{
			FIntPoint key = OutSideNeighbors.Points[j];
			if (!GameGridPointsIndices.Contains(key)) {
				continue;
			}
			TileIndex = GameGridPointsIndices[key];
			FStructGameGridPointData& NeighborData = GameGridPointsData[TileIndex];
			ResetTroopBlockByNeighbor(TileIndex);
			AddTileInstanceDataBlock(TileIndex, NeighborData.InstanceIndex);
		}
	}
	/*int32 Index = GameGridPointsIndices[TroopHex.ToIntPoint()];
	FStructGameGridPointData& Data = GameGridPointsData[Index];
	if (pGI->GameGridPoints[Data.GridDataIndex].Neighbors.Num() < TroopSize + 1)
	{
		return;
	}

	for (int32 i = 0; i < 2; i++)
	{
		FStructGridDataNeighbors& OutSideNeighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[TroopSize - 1 + i];
		int32 TileIndex;
		for (int32 j = 0; j < OutSideNeighbors.Points.Num(); j++)
		{
			FIntPoint key = OutSideNeighbors.Points[j];
			if (!GameGridPointsIndices.Contains(key)) {
				continue;
			}
			TileIndex = GameGridPointsIndices[key];
			FStructGameGridPointData& NeighborData = GameGridPointsData[TileIndex];
			if (NeighborData.TroopBlockLevel > i + 1) {
				NeighborData.TroopBlockLevel = i + 1;
				AddTileInstanceDataBlock(TileIndex, NeighborData.InstanceIndex);
			}
		}
	}*/
}

//void AGameGridGenerator::ResetOutSideAffectedTroopBlocks(int32 TroopIndex, int32 TroopSize)
//{
//	ResetOutSideRingAffectedTroopBlocks(TroopIndex, TroopSize);
//}

//void AGameGridGenerator::ResetOutSideRingAffectedTroopBlocks(int32 Index, int32 TroopSize)
//{
//	FStructGameGridPointData& Data = GameGridPointsData[Index];
//	if (TroopSize > 1)
//	{
//		FStructGridDataNeighbors& OutSideNeighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[TroopSize - 2];
//		int32 TileIndex;
//		for (int32 i = 0; i < OutSideNeighbors.Points.Num(); i++)
//		{
//			FIntPoint key = OutSideNeighbors.Points[i];
//			if (!GameGridPointsIndices.Contains(key)) {
//				continue;
//			}
//			TileIndex = GameGridPointsIndices[key];
//			ResetPointAffectedTroopBlocks(TileIndex);
//		}
//	}
//	else if (TroopSize == 1)
//	{
//		ResetPointAffectedTroopBlocks(Index);
//	}
//	
//}

//void AGameGridGenerator::ResetPointAffectedTroopBlocks(int32 Index)
//{
//	FStructGameGridPointData& Data = GameGridPointsData[Index];
//	for (int32 i = 0; i < pGI->GameGridParam.NeighborRange; i++)
//	{
//		FStructGridDataNeighbors& Neighbors = pGI->GameGridPoints[Data.GridDataIndex].Neighbors[i];
//		int32 TileIndex;
//		for (int32 j = 0; j < Neighbors.Points.Num(); j++)
//		{
//			FIntPoint key = Neighbors.Points[j];
//			if (!GameGridPointsIndices.Contains(key)) {
//				continue;
//			}
//			TileIndex = GameGridPointsIndices[key];
//			FStructGameGridPointData& NeighborData = GameGridPointsData[TileIndex];
//			ResetTroopBlockByNeighbor(TileIndex);
//			AddTileInstanceDataBlock(TileIndex, NeighborData.InstanceIndex);
//		}
//	}
//}

void AGameGridGenerator::ShowHideGameGrid()
{
	if (GridMesh)
	{
		IsGameGridVisible = !IsGameGridVisible;
		float value = IsGameGridVisible ? 1.f : 0.f;
		UKismetMaterialLibrary::SetScalarParameterValue(this, GameGridMPC, TEXT("IsVisible"), value);

	}
}

void AGameGridGenerator::DebugGetGridMarkPoints(TArray<FVector>& Points)
{
	for (int32 i = 0; i < GameGridMarks.Num(); i++)
	{
		Points.Add(GetPointPosition(GameGridMarks[i].Index));
	}
}

void AGameGridGenerator::PrintMarkCostToMouseOver(Hex& OverHex, int32 MarkIndex, int32 BlockLv)
{
	int32 Index = GameGridPointsIndices[OverHex.ToIntPoint()];
	if (GameGridMarks.Num() > MarkIndex)
	{
		if (BlockLv >= 1 && GameGridMarks[MarkIndex].MinCosts.Num() >= BlockLv)
		{
			TMap<int32, float> CostMap = GameGridMarks[MarkIndex].MinCosts[BlockLv - 1].MinCostToAllPoints;
			if (CostMap.Contains(Index))
			{
				float Cost = CostMap[Index];
				UE_LOG(GameGridGenerator, Warning, TEXT("MarkIndex=%d BlockLv=%d Cost=%f"), MarkIndex, BlockLv, Cost);
			}
		}
		
	}
}

void AGameGridGenerator::DebugPrintMouseOverPosZ(Hex& OverHex)
{
	int32 Index = GameGridPointsIndices[OverHex.ToIntPoint()];
	float PosZ = GameGridPointsData[Index].PositionZ;
	UE_LOG(GameGridGenerator, Warning, TEXT("PositionZ=%f"), PosZ);
}


