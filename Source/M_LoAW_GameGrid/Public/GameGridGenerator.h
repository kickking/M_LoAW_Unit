// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "M_LoAW_GridData/Public/GridDataStructDefine.h"
#include "GameGridStructDefine.h"
#include "M_LoAW_Terrain/Public/AStarUtility.h"
#include "M_LoAW_GridData/Public/Hex.h"
#include "M_LoAW_Terrain/Public/TerrainGenerator.h"

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameGridGenerator.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(GameGridGenerator, Log, All);

UENUM(BlueprintType)
enum class Enum_GameGridGeneratorState : uint8
{
	InitWorkflow,
	CreateGridPoints,
	WaitTerrain,
	SetGridPosZ,
	CalGridNormal,

	CreateVertices,
	CreateTriangles,
	CreateNormals,
	CreateGridMesh,

	SetGridTT,
	SetGridTTEdge,
	AddTreeInstances,

	SetBridge,
	FindAllBridgeLevel,
	FindBridgeCenter,
	FindBridge,
	AddBridgeInstances,
	/*FindAllBridgeLevelEx,
	FindAllBridgeCenter,*/

	SetGridAreaBlockLevel,
	//SetGridAreaBlockLevelEx,

	CheckAreaConnection,
	InitCheckAreaConnection,
	BreakMABToChunk,
	CheckChunksAreaConnection,

	FindGridIsland,

	SetGridBuildingBlockLevel,
	SetGridBuildingBlockLevelEx,

	SetGridFlyingBlockLevel,
	//SetGridFlyingBlockLevelEx,

	FindGridFlyingIsland,

	SetGridMarksAndCosts,
	SetGridMarks,
	SetGridMarkCosts,

	AddGridInstances,
	
	Done,
	Error
};

UENUM(BlueprintType)
enum class Enum_GridShowMode : uint8
{
	BuildingBlock,
	AreaBlock,
	FlyingBlock,
	TerrainType,
	Bridge,
};

#define TROOP_PASS_BLOCK_LEVEL_MAX	3

UCLASS()
class M_LOAW_GAMEGRID_API AGameGridGenerator : public AActor
{
	GENERATED_BODY()

private:
	//Delegate
	FTimerDynamicDelegate WorkflowDelegate;

	TObjectPtr<class UGridDataGameInstance> pGI;

	Enum_GameGridGeneratorState WorkflowState = Enum_GameGridGeneratorState::InitWorkflow;

	TObjectPtr<class ATerrainGenerator> pTG;

	int32 TTEdgeLevelMax = 1;

	int32 StepTotalCount = MAX_int32;
	float ProgressPassed = 0.f;
	float Progress = 0.f;

	//Area Block data
	int32 AreaBlockLevelMax = 0;
	UPROPERTY()
	TSet<int32> MaxAreaBlockTileIndices = {};
	/*UPROPERTY()
	TArray<FStructLoopData> AreaBlockLevelExLoopDatas = {};*/

	//Check area connection data
	TArray<TSet<int32>> MaxAreaBlockTileChunks = {};
	TStructBFSData<int32> BreakMABToChunkData = {};// MAB=MaxAreaBlock

	//Building Block data
	int32 BuildingBlockLevelMax = 0;
	UPROPERTY()
	TArray<FStructLoopData> BuildingBlockLevelExLoopDatas = {};

	//Flying Block data
	int32 FlyingBlockLevelMax = 0;
	/*UPROPERTY()
	TArray<FStructLoopData> FlyingBlockLevelExLoopDatas = {};*/

	float GridTileInstanceScale = 1.0;

	int32 MouseOverShowRadius = 2;

	TStructAStarData<int32> SetMarkCostsData = {};

	FDateTime ExecTimeStart;
	FDateTime TmpExecTimeStart;

	bool IsGameGridVisible = false;

	UPROPERTY()
	TArray<FVector> Vertices = {};
	UPROPERTY()
	TArray<FVector2D> UVs = {};
	UPROPERTY()
	TArray<int32> Triangles = {};
	UPROPERTY()
	TArray<FVector> Normals = {};

	//int32 BridgeLevelMax = 0;
	//int32 BridgeLevelUpperLimit = 0;
	/*bool BridgeLevelUpperLimitNeedRollBack = true;
	bool BridgeLvNeedEx = false;
	bool BridgeLvExFinished = true;
	int32 BridgeLvExTimes = 0;*/
	float BridgeDepthUpper = 0.f;
	float BridgeDepthLower = 0.f;
	/*float BridgeCenterDepthUpper = 0.f;
	float BridgeCenterDepthLower = 0.f;
	float CoastUpper = 0.f;
	float CoastLower = 0.f;*/
	float MountainLine = 0.f;

	UPROPERTY()
	TSet<int32> BridgePointIndices = {};

	UPROPERTY()
	TArray<int32> BridgeCenterIndices = {};

protected:
	//Mesh
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Custom|Mesh")
	TObjectPtr<class UProceduralMeshComponent> GridMesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Custom|MeshData")
	TArray<FStructGameGridPointData> GameGridPointsData = {};
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Custom|MeshData")
	TMap<FIntPoint, int32> GameGridPointsIndices = {};


	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Custom|InstMesh")
	class UInstancedStaticMeshComponent* GridInstMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Material")
	TObjectPtr<UMaterialInstance> GridMaterialIns;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Material")
	TObjectPtr<class UMaterialParameterCollection> GameGridMPC;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Timer")
	float DefaultTimerRate = 0.01f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Timer")
	float WaitTerrainTimerRate = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData CreateGridPointsLoopData;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData SetGridPosZLoopData;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData CalGridNormalLoopData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData CreateVerticesLoopData;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData CreateTrianglesLoopData;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData CreateNormalsLoopData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData SetGridTTLoopData;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData SetGridTTEdgeLoopData;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData AddTreeInstancesLoopData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData FindAllBridgeLevelLoopData;
	/*UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData FindAllBridgeLevelExLoopData;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData FindAllBridgeCenterLoopData;*/

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData SetGridAreaBlockLevelLoopData;
	/*UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData SetGridAreaBlockLevelExLoopData;*/
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData BreakMABToChunkLoopData;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData FindGridIsLandLoopData;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData SetGridBuildingBlockLevelLoopData;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData SetGridBuildingBlockLevelExLoopData;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData SetGridFlyingBlockLevelLoopData;
	/*UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData SetGridFlyingBlockLevelExLoopData;*/
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData FindGridFlyingIsLandLoopData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData SetGridMarkCostsLoopData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Loop")
	FStructLoopData AddGridInstancesLoopData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Common")
	bool bShowDebugGrid = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Common")
	bool bShowBlock = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Common")
	bool bShowIsland = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Common")
	bool bShowTree = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Common")
	Enum_GridShowMode GridShowMode = Enum_GridShowMode::AreaBlock;


	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Params|Grid", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float GridEdgeThickRatio = 0.03;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Params|Grid")
	float GridMeshOffset = 30.0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Params|GridInst")
	float GridTileInstMeshSize = 100.0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Params|GridInst")
	FRotator GridTileInstMeshRot = FRotator(0.0, 30.0, 0.0);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Params|GridInst")
	float GridInstMeshOffsetZ = 50.0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Params|GridInst", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float InstanceScaleMultiplier = 0.5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Bridge")
	int32 BridgePointMinLevel = 5;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Bridge")
	int32 BridgeLevelMax = 15;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Bridge", meta = (ClampMin = "1"))
	int32 CheckBridgeBehindRange = 3;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Bridge", meta = (ClampMin = "1"))
	int32 MinDistBetweenBridges = 50;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Bridge")
	TObjectPtr<class AGameGridBridgeGenerator> BridgeGenerator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Block|Area", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float AreaBlockAltitudeUpperRatio = 0.3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Block|Area", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AreaBlockSlopeRatio = 0.3;
	/*UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Block|Area", meta = (ClampMin = "0"))
	int32 AreaBlockExTimes = 0;*/

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Block|Building", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float BuildingBlockAltitudeUpperRatio = 0.3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Block|Building", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float BuildingBlockAltitudeLowerRatio = 0.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Block|Building", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BuildingBlockSlopeRatio = 0.1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Block|Building", meta = (ClampMin = "0"))
	int32 BuildingBlockExTimes = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Block|Flying", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float FlyingBlockAltitudeRatio = 0.5;
	/*UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Block|Flying", meta = (ClampMin = "0"))
	int32 FlyingBlockExTimes = 0;*/

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|TerrainType")
	FLinearColor TT_Mountain_Color = FLinearColor(0.55, 0.47, 0.32);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|TerrainType")
	FLinearColor TT_ShallowWater_Color = FLinearColor(0.5, 0.8, 0.8);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|TerrainType")
	FLinearColor TT_DeepWater_Color = FLinearColor(0.02, 0.04, 0.06);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|TerrainType")
	FLinearColor TT_Lava_Color = FLinearColor(1.0, 0.15, 0.07);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|TerrainType")
	FLinearColor TT_DryGrass_Color = FLinearColor(0.17, 0.13, 0.1);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|TerrainType")
	FLinearColor TT_Swamp_Color = FLinearColor(0.04, 0.06, 0.02);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|TerrainType")
	FLinearColor TT_Desert_Color = FLinearColor(0.4, 0.2, 0.1);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|TerrainType")
	FLinearColor TT_Grass_Color = FLinearColor(0.3, 0.3, 0.1);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|TerrainType")
	FLinearColor TT_Coast_Color = FLinearColor(0.38, 0.38, 0.2);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|TerrainType")
	FLinearColor TT_Gobi_Color = FLinearColor(0.34, 0.34, 0.29);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|TerrainType")
	FLinearColor TT_Tundra_Color = FLinearColor(0.04, 0.03, 0.02);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|TerrainType")
	FLinearColor TT_Snow_Color = FLinearColor(0.76, 0.76, 0.76);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Tree")
	TObjectPtr<class AGameGridTreeGenerator> TreeGenerator;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Tree", meta = (ClampMin = "0.0"))
	float TTEdgeLevelOnTreeNum = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Pathfinding", meta = (ClampMin = "0"))
	int32 GridMarkNum = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Pathfinding", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float GridMarkMinDistRatio = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_CreateGridPoints = 0.06f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_SetGridPosZ = 0.06f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_CalGridNormal = 0.06f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_CreateVertices = 0.06f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_CreateTriangles = 0.03f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_CreateNormals = 0.03f;


	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_SetGridTT = 0.04f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_SetGridTTEdge = 0.04f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_AddTreeInstances = 0.01f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_FindAllBridgeLevel = 0.05;
	/*UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_FindAllBridgeLevelEx = 0.01;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_FindAllBridgeCenter = 0.03;*/
	

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_SetGridAreaBlockLevel = 0.05f;
	/*UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_SetGridAreaBlockLevelEx = 0.00f;*/
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_FindGridIsland = 0.05f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_SetGridBuildingBlockLevel = 0.05f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_SetGridBuildingBlockLevelEx = 0.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_SetGridFlyingBlockLevel = 0.05f;
	/*UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_SetGridFlyingBlockLevelEx = 0.00f;*/
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_FindGridFlyingIsland = 0.05f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_SetGridMarkCosts = 0.2f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Progress", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ProgressWeight_AddGridInstances = 0.01f;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "Custom|Mark")
	TArray<FStructGameGridMark> GameGridMarks = {};

public:	
	// Sets default values for this actor's properties
	AGameGridGenerator();

	UFUNCTION(BlueprintCallable)
	FORCEINLINE void GetProgress(float& Out_Progress)
	{
		Out_Progress = Progress;
	}

	UFUNCTION(BlueprintCallable)
	FORCEINLINE bool IsLoadingCompleted()
	{
		return WorkflowState == Enum_GameGridGeneratorState::Done;
	}

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

private:
	//Timer delegate
	void BindDelegate();


	UFUNCTION()
	void DoWorkFlow();

	void InitWorkflow();
	bool GetGameInstance();
	bool InitTree();
	bool InitBridge();
	bool CheckMaterial();

	void InitMesh();
	void InitProgress();
	void InitLoopData();
	void InitExLoopDatas(int32 ExTimes, const FStructLoopData& Data, 
		TArray<FStructLoopData>& Datas);

	bool GameGridPointsLoopFunction(TFunction<void()> InitFunc,
		TFunction<void(int32 LoopIndex)> LoopFunc,
		FStructLoopData& LoopData,
		Enum_GameGridGeneratorState State,
		bool bProgress = false, float ProgressWeight = 0.f);

	void CreateGridPoints();
	void AddPointData(int32 Index);

	void WaitTerrain();

	void SetGridPosZ();
	void SetTilePosZ(int32 Index);
	void SetTileCenterPosZ(int32 Index);
	void SetTileVerticesPosZ(int32 Index);

	void CalGridNormal();
	void CalTileNormal(int32 Index);

	void CreateVertices();
	void CreateVerticesPerPoint(int32 Index);
	//void ReleaseGameGridVertexDatas();

	void CreateTriangles();
	void CreateTrianglesPerPoint(int32 Index);

	void CreateNormals();
	void CreateNormalsPerPoint(int32 Index);

	void CreateGridMesh();
	void ReleaseGridMeshRender();
	void SetGridMeshMaterial();

	void SetGridTT();
	void SetTileTT(int32 Index);

	void SetGridTTEdge();
	void InitSetGridTTEdge();
	void SetTileTTEdgeByNeighbors(int32 Index);
	bool SetTileTTEdgeByNeighbor(int32 Index, int32 NeighborRangeIndex);
	bool SetTileTTEdgeLevel(int32 Index, int32 CheckIndex, int32 Level);
	bool CheckTileTTEdge(int32 Index, int32 CheckIndex);

	void AddTreeInstances();
	void InitAddTreeInstances();
	void AddTileTreeInstanceInRange(int32 Index);
	int32 AddTreeInstance(int32 Index, FStructGameGridPointData& Data, struct FStructTreeRecord& Record);
	int32 GetTreeNum(const FStructGameGridPointData& Data);
	void AddTreeInstanceData(int32 PointIndex, int32 InstanceIndex, const struct FStructTreeRecord& Record);

	void SetBridge();
	void FindAllBridgeLevel();
	void InitFindAllBridgeLevel();
	void FindBridgeLevelByIndex(int32 Index);
	bool FindBridgeLevelByRange(int32 DataIndex, int32 DirIndex, int32 Range, int32& Level);
	//bool CheckIsOnCoast(Hex& hex);
	int32 CheckBridgeHex(Hex& hex);
	bool CheckBridgeBehind(int32 DataIndex, int32 DirIndex, int32 Range);

	void FindBridgeCenter();

	void FindBridge();
	void FindBridgeSpiral(int32 Index, const FVector2D& Projection, float HalfBridgeWidth);
	bool SetBridgeHex(int32 Index, Hex& Checkhex, const FVector2D& Projection, float HalfBridgeWidth);
	void FindBridgeWidthProjection(int32 Index, FVector2D& Projection);
	void FindHalfBridgeDimension(int32 Index, const FVector2D& Projection, float& HalfWidth, float& HalfLength);
	
	void AddBridgeInstances();
	void AddBridgeInstanceByCenter(int32 Index);
	int32 AddBridgeInstance(int32 Index, FStructGameGridPointData& Data, struct FStructBridgeRecord& Record);
	void AddBridgeInstanceData(int32 PointIndex, int32 InstanceIndex, const struct FStructBridgeRecord& Record);

	/*void FindBridgeLevelByNeighbors(int32 Index);
	bool FindBridgeLevelByNeighbor(int32 Index, int32 NeighborRangeIndex);
	bool SetBridegLevel(int32 Index, int32 CheckIndex, int32 Level);
	bool CheckIsBridge(int32 CheckIndex);*/

	/*void FindAllBridgeLevelEx();
	void InitFindAllBridgeLevelEx();
	void FindBridgeLevelExByNeighbors(int32 Index);*/

	/*void FindAllBridgeCenter();
	void InitFindAllBridgeCenter();
	void SetBridgeCenter(int32 Index);
	bool IsBridgeCenterInDepthRange(int32 Index);
	bool IsLowerBridgeCenterByNeighbors(int32 Index);

	bool IsBridgeCenterMatchLevel(int32 Index);
	bool IsBridgeEdgeOnCoast(int32 DataIndex, int32 Index);*/

	void SetGridAreaBlockLevel();
	void InitSetGridAreaBlockLevel();
	bool CheckTileBlock(int32 CheckIndex, float UpperRatio, float LowerRatio, float SlopeRatio, bool UseBridge = false);
	bool SetTileAreaBlock(int32 Index, int32 CheckIndex, int32 BlockLevel);
	void SetTileAreaBlockLevelByNeighbors(int32 Index);
	bool SetTileAreaBlockLevelByNeighbor(int32 Index, int32 NeighborRangeIndex);

	//Set Area block level extension
	/*void SetGridAreaBlockLevelEx();
	void InitSetGridAreaBlockLevelEx();
	void SetTileAreaBlockLevelByNeighborsEx(int32 Index);*/

	void CheckAreaConnection();
	void InitCheckAreaConnection();
	void BreakMABToChunk();

public:
	bool NextPoint(const int32& Current, int32& Next, int32& Index);

private:	
	void AddMABChunk();
	void CheckChunksAreaConnection();
	//bool FindTwoChunksAreaConnection(int32 StartChunkIndex, int32 ObjChunkIndex);
	//bool NextPoint3Pass(const int32& Current, int32& Next, int32& Index, TSet<int32>& Reached);
	void CheckAreaConnectionNotPass(int32 ChunkIndex);
	void ReleaseArrayOfSetInt(TArray<TSet<int32>>& Chunk);

	void FindGridIsland();
	void FindTileIsLand(int32 Index);
	//bool Find_ABLM_By_ABL3(int32 Index);

	void SetGridBuildingBlockLevel();
	void InitSetGridBuildingBlockLevel();
	bool SetTileBuildingBlock(int32 Index, int32 CheckIndex, int32 BlockLevel);
	void SetTileBuildingBlockLevelByNeighbors(int32 Index);
	bool SetTileBuildingBlockLevelByNeighbor(int32 Index, int32 NeighborRangeIndex);

	void SetGridBuildingBlockLevelEx();
	void InitSetGridBuildingBlockLevelEx();
	void SetTileBuildingBlockLevelByNeighborsEx(int32 Index);

	void SetGridFlyingBlockLevel();
	void InitSetGridFlyingBlockLevel();
	bool SetTileFlyingBlock(int32 Index, int32 CheckIndex, int32 BlockLevel);
	void SetTileFlyingBlockLevelByNeighbors(int32 Index);
	bool SetTileFlyingBlockLevelByNeighbor(int32 Index, int32 NeighborRangeIndex);

	/*void SetGridFlyingBlockLevelEx();
	void InitSetGridFlyingBlockLevelEx();
	void SetTileFlyingBlockLevelByNeighborsEx(int32 Index);*/

	void FindGridFlyingIsland();
	void FindTileFlyingIsLand(int32 Index);
	//bool Find_FBLM_By_FBL3(int32 Index);
	//bool NextPoint3PassFlying(const int32& Current, int32& Next, int32& Index, TSet<int32>& Reached);

	void SetGridMarksAndCosts();
	void SetGridMarks();
	void InitFindingMarkSeeds(TArray<int32>& Seeds);
	void FindingMarkSeeds(TArray<int32>& Seeds);
	void InitGridMark(FStructGameGridMark& Mark);
	int32 GetRandomFromSeeds(TArray<int32>& Seeds);
	void ResetMarkSeeds(TArray<int32>& Seeds, int32 Index);
	void SetGridMarkCosts();


	void AddGridInstances();
	void InitAddGridInstances();
	int32 AddTileInstance(int32 Index);
	int32 AddNormalRotISM(int32 Index, class UInstancedStaticMeshComponent* ISM, float ZOffset = 0.f);
	void AddTileInstanceInRange(int32 Index);
	bool IsInMapRange(int32 Index);
	bool IsBlock(int32 Index);
	bool IsIsland(int32 Index);
	//void AddTileInstanceData(int32 TileIndex, int32 InstanceIndex);
	void AddTileInstanceDataBlock(int32 TileIndex, int32 InstanceIndex);
	void AddTileInstanceDataTT(int32 TileIndex, int32 InstanceIndex);
	void AddTileInstanceDataBridge(int32 TileIndex, int32 InstanceIndex);

	FVector2D GetPointPosition2D(int32 Index);
	FVector GetPointPosition(int32 Index, bool OnWaterLv = false);
	FVector2D GetTileVertexPosition2D(int32 PointIndex, int32 VertexIndex);
	FVector GetTileVertexPosition(int32 PointIndex, int32 VertexIndex);
	int32 GetTileVerticesNum(int32 PointIndex);
	int32 GetPointNeighborNum(int32 Index);
	FIntPoint GetPointAxialCoord(int32 Index);

	void DoWorkflowDone();

	void FindNeighborTilesByRadius(TArray<FIntPoint>& NeighborTiles, 
		int32 CenterIndex, int32 Radius);

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

public:
	FORCEINLINE int32 GetBuildingBlockExTimes()
	{
		return BuildingBlockExTimes;
	}

	FORCEINLINE FVector GetPointPositionByIndex(int32 Index)
	{
		return GetPointPosition(Index);
	}

	FORCEINLINE FVector GetTileVertexPositionByIndex(int32 PointIndex, int32 VertexIndex)
	{
		return GetTileVertexPosition(PointIndex, VertexIndex);
	}

public:
	bool IsTroopCanReach(int32 Index, int32 MapSize);

public:
	bool GetPointDataByIndex(int32 Index, FStructGameGridPointData& Data);

public:
	FVector GetGridNormalByIndex(int32 Index);

public:
	int32 GetHexIndex(Hex& hex);

public:
	int32 GetPointsDistance(int32 Index1, int32 Index2);
	FORCEINLINE int32 GetGridMarkNum()
	{
		return GridMarkNum;
	}
	float GetMarkCost(int32 MarkNum, int32 TroopSizeIndex, int32 GridIndex);

public:
	bool GetSpawnTroopHexPos(Hex& TroopHex, int32 TroopSize, FVector& Pos);
	void GetSpawnTroopHexNormal(Hex& TroopHex, FVector& Normal);
private:
	bool IsFitTroopSize(int32 Index, int32 TroopSize);

public:
	void AddTroopBlocks(int32 TroopIndex, int32 TroopSize);
private:
	void AddTroopBlocksL0(int32 Index, int32 TroopSize);
	void AddOutSideTroopBlocks(int32 TroopIndex, int32 TroopSize);
//private:
//	void AddOutSideRingTroopBlocks(int32 Index, int32 TroopSize);
//	void AddTroopBlockByNeighbors(int32 Index);

public:
	void RemoveTroopBlocks(int32 TroopIndex, int32 TroopSize);
private:
	void SetTroopBlocksMaxValue(int32 Index, int32 TroopSize);
	void ResetTroopSizeBlocks(int32 Index, int32 TroopSize);

	void ResetTroopBlockByNeighbor(int32 Index);
	bool ResetTroopBlockByRangeNeighbor(int32 Index, int32 NeighborRangeIndex);

	void ResetOutSideAffectedTroopBlocks(int32 TroopIndex, int32 TroopSize);
//private:
//	void ResetOutSideRingAffectedTroopBlocks(int32 Index, int32 TroopSize);
//	void ResetPointAffectedTroopBlocks(int32 Index);

public:
	void ShowHideGameGrid();

public:
	UFUNCTION(BlueprintCallable)
	void DebugGetGridMarkPoints(TArray<FVector>& Points);

public:
	void PrintMarkCostToMouseOver(Hex& OverHex, int32 MarkIndex = 0, int32 BlockLv = 1);

public:
	void DebugPrintMouseOverPosZ(Hex& OverHex);
};
