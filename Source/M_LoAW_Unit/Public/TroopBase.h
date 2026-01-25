// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "UnitEnumDefine.h"

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "TroopBase.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(TroopBase, Log, All);

UCLASS()
class M_LOAW_UNIT_API ATroopBase : public APawn
{
	GENERATED_BODY()
private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Custom|Mesh", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class USkeletalMeshComponent> TroopMesh;

	/*UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Custom|Mesh", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UProceduralMeshComponent> SelectedIndicatorMesh;*/

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Custom|Selection", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UDecalComponent> SelectedIndicatorDecal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Selection", meta = (AllowPrivateAccess = "true"))
	int32 StencilValueForTroopOutLine = 1;

	TArray<FVector> SelectedIndicatorVertices;
	TArray<FVector2D> SelectedIndicatorUVs;
	TArray<int32> SelectedIndicatorTriangles;
	TArray<FVector> SelectedIndicatorNormals;

	TObjectPtr<class UGridDataGameInstance> pGI;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Data", meta = (AllowPrivateAccess = "true"))
	ETroopTypes TroopType = ETroopTypes::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Data", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UDataTable> TroopAttributeTable;

	TObjectPtr<struct FStructTroopAttributes> TroopAttribute;

public:
	// Sets default values for this pawn's properties
	ATroopBase();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

private:
	void Init();
	bool GetGameInstance();
	bool InitTroopAttribute();
	void InitTroopMesh();
	void InitIndicatorDecal();

	/*void CreateIndicatorPlane();
	void CreateIndicatorVerticesAndUVs();
	void CreateIndicatorTriangles();
	void CreateIndicatorNormals();
	void CreateIndicatorMesh();
	void SetIndicatorMaterial();*/

	bool GetTroopTypesAsFName(const ETroopTypes Type, FName& Name);

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

};
