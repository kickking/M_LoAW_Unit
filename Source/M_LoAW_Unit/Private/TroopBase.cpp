// Fill out your copyright notice in the Description page of Project Settings.


#include "TroopBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "M_LoAW_GridData/Public/GridDataGameInstance.h"
#include "UnitStructDefine.h"
#include "Components/DecalComponent.h"

DEFINE_LOG_CATEGORY(TroopBase);

// Sets default values
ATroopBase::ATroopBase()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	TroopMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("TroopMesh"));
	this->SetRootComponent(TroopMesh);
	TroopMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TroopMesh->SetReceivesDecals(false);
	TroopMesh->bRenderCustomDepth = true;
	TroopMesh->CustomDepthStencilValue = StencilValueForTroopOutLine;

	/*SelectedIndicatorMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("SelectedIndicatorMesh"));
	SelectedIndicatorMesh->SetupAttachment(TroopMesh);
	SelectedIndicatorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SelectedIndicatorMesh->SetRelativeLocation(FVector(0.0, 0.0, 0.0));
	SelectedIndicatorMesh->SetAbsolute(false, false, true);
	SelectedIndicatorMesh->SetReceivesDecals(true);*/

	SelectedIndicatorDecal = CreateDefaultSubobject<UDecalComponent>(TEXT("SelectedIndicatorDecal"));
	SelectedIndicatorDecal->SetupAttachment(TroopMesh);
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
		return;
	}
	
	if (!InitTroopAttribute()) {
		return;
	}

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

bool ATroopBase::InitTroopAttribute()
{
	if (TroopAttributeTable)
	{
		if (TroopType > ETroopTypes::None)
		{
			FName RowName;
			if (GetTroopTypesAsFName(TroopType, RowName))
			{
				TroopAttribute = TroopAttributeTable->FindRow<FStructTroopAttributes>(RowName, TEXT(""));
				return true;
			}
		}
	}
	return false;
}

void ATroopBase::InitTroopMesh()
{
	FVector Extent = TroopMesh->Bounds.GetBox().GetExtent();
	float LongSide = FMath::Max(Extent.X, Extent.Y);

	int32 Size = TroopAttribute->MapSize;
	int32 TileSize = pGI->GameGridParam.TileSize;

	float SideLength = (FMath::Sqrt(3.0) / 2.0 + (float)(Size - 1) * FMath::Sqrt(3.0)) * TileSize;
	float Scale = SideLength / LongSide;

	TroopMesh->SetWorldScale3D(FVector(Scale));

}

void ATroopBase::InitIndicatorDecal()
{
	FVector Extent = SelectedIndicatorDecal->Bounds.GetBox().GetExtent();

	int32 Size = TroopAttribute->MapSize;
	int32 TileSize = pGI->GameGridParam.TileSize;

	float SideLength = (FMath::Sqrt(3.0) / 2.0 + (float)(Size - 1) * FMath::Sqrt(3.0)) * TileSize;
	FVector Scale(SideLength / Extent.X, SideLength / Extent.Y, SideLength / Extent.Z);

	SelectedIndicatorDecal->SetWorldScale3D(Scale);
	SelectedIndicatorDecal->SetRelativeRotation(FRotator(90.0, 0.0, 0.0));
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
//	int32 Size = TroopAttribute->MapSize;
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

