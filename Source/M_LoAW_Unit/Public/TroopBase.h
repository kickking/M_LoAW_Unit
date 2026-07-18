// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "UnitEnumDefine.h"
#include "UnitSelectableInterface.h"
#include "M_LoAW_Terrain/Public/TerrainGenerator.h"

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "TroopBase.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(TroopBase, Log, All);

#define COLLISION_UNITSELECT ECC_GameTraceChannel1

UCLASS()
class M_LOAW_UNIT_API ATroopBase : public APawn, public IUnitSelectableInterface
{
	GENERATED_BODY()
private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Custom|Collision", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class USphereComponent> TroopSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Custom|Mesh", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class USkeletalMeshComponent> TroopMesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Custom|Mesh", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class USkeletalMeshComponent> TroopSelectionMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Material", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UMaterialInterface> TroopMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Material", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UMaterialInterface> TroopSelectionMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Material", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UMaterialParameterCollection> TroopMPC;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Custom|Selection", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UDecalComponent> SelectedIndicatorDecal;

	//UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Selection", meta = (AllowPrivateAccess = "true"))
	//int32 StencilValueForTroopOutLine = 1;

	/*TArray<FVector> SelectedIndicatorVertices;
	TArray<FVector2D> SelectedIndicatorUVs;
	TArray<int32> SelectedIndicatorTriangles;
	TArray<FVector> SelectedIndicatorNormals;*/

	TObjectPtr<class UGridDataGameInstance> pGI;
	TObjectPtr<class AGameGridGenerator> pGG;
	TObjectPtr<class ATerrainGenerator> pTG;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Data", meta = (AllowPrivateAccess = "true"))
	ETroopTypes TroopType = ETroopTypes::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Data", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UDataTable> TroopAttributeTable;

	TObjectPtr<struct FStructTroopAttributes> TroopAttributes;

	bool IsSelected = false;

	int32 OccGameGridIndex = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|MovingPath", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<class ATroopMovingPath> MovingPathClass;

	TObjectPtr<class ATroopMovingPath> MovingPath;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Param")
	float TroopScale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Param")
	int32 PathMaxNumSeg = 5;

public:
	// Sets default values for this pawn's properties
	ATroopBase();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

private:
	void Init();
	bool GetGameInstance();
	bool GetGameGridGenerator();
	bool GetTerrainGenerator();

	bool InitTroopAttributes();
	void InitTroopSphere();
	void InitTroopMesh();
	void InitTroopMaterial();
	void InitIndicatorDecal();

	bool CreateMovingPath();
	bool CheckMaterials();

	float CalGridCenterDist();
	float CalGridSideLength();

	bool GetTroopTypesAsFName(const ETroopTypes Type, FName& Name);

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

public:
	void SelectUnit(const bool Select) override;
	//FORCEINLINE bool IsSelectUnit() override { return IsSelected; }

	FORCEINLINE TObjectPtr<struct FStructTroopAttributes> GetTroopAttributes()
	{
		return TroopAttributes;
	}

	FORCEINLINE void SetOGGIndex(int32 Index)
	{
		OccGameGridIndex = Index;
	}

	FORCEINLINE int32 GetOGGIndex()
	{
		return OccGameGridIndex;
	}

public:
	void FindPath(int32 StartIndex, int32 GoalIndex, TArray<int32>& Path);
	bool FindValidGoalPath(int32 StartIndex, int32 GoalIndex, int32& FindGoal);

	void AddPathGroup(class ATroopMovingPathGroup* pGroup);
	void DrawPath(bool IsGray = false);
	void ResetPathRenders();

private:
	float GetMoveCostForTT(Enum_TerrainType TT, bool IsBlock);

public:
	void SetTroopMaterial();
	void SetTroopSelectionMaterial();

public:
	void UpdateTroopSelectionMesh(class Hex& TroopHex, bool IsBlock);

};
