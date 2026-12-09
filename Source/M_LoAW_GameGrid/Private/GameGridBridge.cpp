// Fill out your copyright notice in the Description page of Project Settings.


#include "GameGridBridge.h"

#include <Components/HierarchicalInstancedStaticMeshComponent.h>
//#include <Math/UnrealMathUtility.h>

DEFINE_LOG_CATEGORY(GameGridBridge);

// Sets default values
AGameGridBridge::AGameGridBridge()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

}

void AGameGridBridge::CreateHISMCForSamples()
{
	if (!IsInitHISMC)
	{
		HISMCs.Empty();
		UHierarchicalInstancedStaticMeshComponent* HISMC;
		for (int32 i = 0; i < Bridges.Num(); i++)
		{
			HISMC = NewObject<UHierarchicalInstancedStaticMeshComponent>(this, TEXT("HISMC"));
			HISMC->SetMobility(EComponentMobility::Static);
			HISMC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			HISMC->SetStaticMesh(Bridges[i].BridgeMesh);
			HISMC->RegisterComponent();
			HISMCs.Add(HISMC);
		}

		if (Bridges.Num() > 0)
		{
			IsInitHISMC = true;
		}
	}
}

int32 AGameGridBridge::AddBridgeInstance(FStructBridgeRecord& OutRecord, const FVector& Loc, float Width, float Length, int32 Dir)
{
	if (!IsInitHISMC) {
		return -1;
	}
	
	int32 SampleIndex = GetRandomSampleIndex();
	if (SampleIndex < 0) {
		return -1;
	}
	OutRecord.SampleIndex = SampleIndex;


	const FBox LocalBox = Bridges[SampleIndex].BridgeMesh->GetBoundingBox();
	FVector Extent = LocalBox.GetExtent();
	const float MinZ = LocalBox.Min.Z;
	float SampleWidth = FMath::Min<float>(Extent.X, Extent.Y);
	float SampleLength = FMath::Max<float>(Extent.X, Extent.Y);
	float ScaleWidth = Width / SampleWidth;
	float ScaleLength = Length / SampleLength;
	float ScaleHeight = FMath::Min<float>(ScaleWidth, ScaleLength);

	
	OutRecord.XScale = ScaleLength;
	OutRecord.YScale = ScaleWidth;
	OutRecord.ZScale = ScaleHeight;

	float OffsetHeight = MinZ * (1.0 - ScaleHeight);

	OutRecord.Loc = FVector(Loc.X, Loc.Y, Loc.Z + OffsetHeight);

	float DirValue = (float)((Dir + 1) % 3);
	OutRecord.AngleRotZ = -DirValue * PI / 3.0;

	return AddBridgeInstanceByRecord(OutRecord);

}

int32 AGameGridBridge::AddBridgeInstanceByRecord(const FStructBridgeRecord& InRecord)
{
	if (!IsInitHISMC) {
		return -1;
	}
	

	FVector Scale(InRecord.XScale, InRecord.YScale, InRecord.ZScale);
	
	FVector ZAxis(0.f, 0.f, 1.0);
	FQuat Quat = FQuat(ZAxis, InRecord.AngleRotZ);

	FTransform TreeTransform(Quat.Rotator(), InRecord.Loc, Scale);

	int32 InstanceIndex = HISMCs[InRecord.SampleIndex]->AddInstance(TreeTransform);

	return InstanceIndex;
}

int32 AGameGridBridge::GetRandomSampleIndex()
{
	float Prop = FMath::FRand();
	int32 Index = -1;
	for (int32 i = 0; i < Bridges.Num(); i++)
	{
		Index = i;
		if (Prop < Bridges[i].PropOfAll) {
			break;
		}
		else {
			Prop -= Bridges[i].PropOfAll;
		}
	}
	return Index;
}

// Called when the game starts or when spawned
void AGameGridBridge::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AGameGridBridge::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

