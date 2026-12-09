#pragma once

#include "M_LoAW_Terrain/Public/TerrainGenerator.h"
#include "GameGridStructDefine.generated.h"

USTRUCT(BlueprintType)
struct FStructTreeRecord
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int32 SampleIndex = 0;

	UPROPERTY(BlueprintReadOnly)
	float ZScale = 1.0f;

	UPROPERTY(BlueprintReadOnly)
	float XYScale = 1.0f;

	UPROPERTY(BlueprintReadOnly)
	FVector Loc = FVector(0.0f);

	UPROPERTY(BlueprintReadOnly)
	float AngleRotZ = 0.0f;
};

USTRUCT(BlueprintType)
struct FStructBridgeRecord
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int32 SampleIndex = 0;

	UPROPERTY(BlueprintReadOnly)
	float XScale = 1.0f;

	UPROPERTY(BlueprintReadOnly)
	float YScale = 1.0f;

	UPROPERTY(BlueprintReadOnly)
	float ZScale = 1.0f;

	UPROPERTY(BlueprintReadOnly)
	FVector Loc = FVector(0.0f);

	UPROPERTY(BlueprintReadOnly)
	float AngleRotZ = 0.0f;
};

USTRUCT(BlueprintType)
struct FStructGameGridPointData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int32 GridDataIndex = 0;

	UPROPERTY(BlueprintReadOnly)
	float PositionZ = 0.0;

	UPROPERTY(BlueprintReadOnly)
	float PositionZOnWaterLv = 0.0;

	UPROPERTY(BlueprintReadOnly)
	float AvgPositionZ = 0.0;

	UPROPERTY(BlueprintReadOnly)
	float PositionZRatio = 0.0;

	UPROPERTY(BlueprintReadOnly)
	TArray<float> VerticesPositionZ;

	UPROPERTY(BlueprintReadOnly)
	FVector Normal = FVector();

	UPROPERTY(BlueprintReadOnly)
	float AngleToUp = 0.0;

	UPROPERTY(BlueprintReadOnly)
	bool InTerrainRange = false;

	UPROPERTY(BlueprintReadOnly)
	int32 AreaBlockLevel = 0;

	UPROPERTY(BlueprintReadOnly)
	bool AreaConnection = true;

	UPROPERTY(BlueprintReadOnly)
	bool FlyingConnection = true;

	UPROPERTY(BlueprintReadOnly)
	bool IsLand = false;

	UPROPERTY(BlueprintReadOnly)
	bool FlyingIsLand = false;

	UPROPERTY(BlueprintReadOnly)
	int32 BuildingBlockLevel = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 FlyingBlockLevel = 0;

	UPROPERTY(BlueprintReadOnly)
	Enum_TerrainType TerrainType = Enum_TerrainType::None;

	//0.0 ~ 1.0, lower means near terrain type edge.
	UPROPERTY(BlueprintReadOnly)
	float TerrainTypeEdgeRatio = 1.0;

	UPROPERTY(BlueprintReadOnly)
	TArray<FStructTreeRecord> TreeRecords = {};

	UPROPERTY(BlueprintReadOnly)
	int32 InstanceIndex = -1;

	UPROPERTY(BlueprintReadOnly)
	int32 TroopBlockLevel = -1;

	UPROPERTY(BlueprintReadOnly)
	int32 BridgeLevel = -1;

	UPROPERTY(BlueprintReadOnly)
	int32 BridgeDirection = -1;

	UPROPERTY(BlueprintReadOnly)
	bool IsBridgeCenter = false;

	UPROPERTY(BlueprintReadOnly)
	bool IsBridge = false;

	UPROPERTY(BlueprintReadOnly)
	bool IsBridgeBlock = false;

	UPROPERTY(BlueprintReadOnly)
	float HalfBridgeWidth = 0.f;

	UPROPERTY(BlueprintReadOnly)
	float HalfBridgeLength = 0.f;

	UPROPERTY(BlueprintReadOnly)
	FStructBridgeRecord BridgeRecord = {};
};

USTRUCT(BlueprintType)
struct FStructGameGridMarkMinCosts
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	TMap<int32, float> MinCostToAllPoints = {};

	UPROPERTY(BlueprintReadOnly)
	TMap<int32, int32> AllPointsCameFrom = {};
	
};

USTRUCT(BlueprintType)
struct FStructGameGridMark
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	int32 Index = 0;

	UPROPERTY(BlueprintReadOnly)
	TArray<FStructGameGridMarkMinCosts> MinCosts = {};
};