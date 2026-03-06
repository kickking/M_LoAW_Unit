// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "UnitEnumDefine.h"
#include "M_LoAW_Terrain/Public/TerrainGenerator.h"
#include "CoreMinimal.h"
#include "UnitStructDefine.generated.h"

USTRUCT(BlueprintType)
struct FStructTroopAttributes : public FTableRowBase
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ETroopTypes TroopType = ETroopTypes::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MapSize = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TMap<Enum_TerrainType, float> MoveCosts;
};
