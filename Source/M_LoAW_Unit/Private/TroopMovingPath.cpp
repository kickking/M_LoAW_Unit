// Fill out your copyright notice in the Description page of Project Settings.


#include "TroopMovingPath.h"
#include "M_LoAW_Terrain/Public/AStarUtility.h"
#include "M_LoAW_GameGrid/Public/GameGridGenerator.h"
#include "M_LoAW_GridData/Public/GridDataGameInstance.h"

DEFINE_LOG_CATEGORY(TroopMovingPath);

// Sets default values
ATroopMovingPath::ATroopMovingPath()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

}

// Called when the game starts or when spawned
void ATroopMovingPath::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ATroopMovingPath::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ATroopMovingPath::DrawPath(int32 Goal, int32 Start, const TMap<int32, int32>& CameFrom)
{
	TArray<int32> Path;
	AStarUtility::ReconstructPath<int32>(Goal, Start, CameFrom, Path);
	PathRender.ResetRender();
	SetPathAllLineDatas(Path);
	PathRender.SetMaterialIns(PathMaterialIns);
	PathRender.CreateMeshAndDraw(this);
}

void ATroopMovingPath::DrawPath(const TArray<int32> Path)
{
	PathRender.ResetRender();
	SetPathAllLineDatas(Path);
	PathRender.SetMaterialIns(PathMaterialIns);
	PathRender.CreateMeshAndDraw(this);
}

void ATroopMovingPath::SetPathAllLineDatas(const TArray<int32>& Path)
{
	int32 Num = Path.Num();
	for (int32 i = 0; i < Num; i++)
	{
		if (i < Num - 1)
		{
			if (i == Num - 2) {
				SetLineData(Path[i], Path[i + 1], -1, i);
			}
			else {
				SetLineData(Path[i], Path[i + 1], Path[i + 2], i);
			}
			
		}
	}
}

void ATroopMovingPath::SetLineData(int32 Start, int32 End, int32 Next, int32 LoopIndex)
{
	if (pGG && pGI)
	{
		FVector StartPos = pGG->GetPointPositionByIndex(Start);
		if (StartPos.Z < 0.f) {
			StartPos.Z = 0.f;
		}
		StartPos.Z += PathZOffset;

		FVector EndPos = pGG->GetPointPositionByIndex(End);
		if (EndPos.Z < 0.f) {
			EndPos.Z = 0.f;
		}
		EndPos.Z += PathZOffset;

		FVector Normal = pGG->GetGridNormalByIndex(Start);
		FVector NormalEnd = pGG->GetGridNormalByIndex(End);
		FVector S2E = EndPos - StartPos;
		S2E.Normalize();

		FVector HAxis = FVector::CrossProduct(S2E, Normal);
		HAxis.Normalize();
		FVector P0;
		FVector P1;
		if (LoopIndex > 0)
		{
			int32 Num = PathRender.VerticesNum();
			P0 = PathRender.GetVertex(Num - 2);
			P1 = PathRender.GetVertex(Num - 1);
		}
		else 
		{
			P0 = StartPos + HAxis * PathRadius;
			P1 = StartPos - HAxis * PathRadius;
		}

		FVector VAxis = FVector::CrossProduct(Normal, HAxis);
		VAxis.Normalize();
		float DotValue = FVector::DotProduct(S2E, VAxis);
		if (DotValue < 0.f)
		{
			VAxis = -VAxis;
		}
		FVector M = StartPos + VAxis * pGI->GameGridParam.TileSize * FMath::Sqrt(3.f) / 2.0;
		FVector M0 = M + HAxis * PathRadius;
		FVector M1 = M - HAxis * PathRadius;

		FVector P2;
		FVector P3;
		if (Next == -1) {
			P2 = EndPos + HAxis * PathRadius;
			P3 = EndPos - HAxis * PathRadius;
		}
		else {
			FVector NextPos = pGG->GetPointPositionByIndex(Next);
			if (NextPos.Z < 0.f) {
				NextPos.Z = 0.f;
			}
			NextPos.Z += PathZOffset;

			FVector E2N = NextPos - EndPos;
			E2N.Normalize();

			FVector NHAxis = FVector::CrossProduct(E2N, NormalEnd);
			NHAxis.Normalize();

			float RotateRadian = GetSignedRadianBetweenVectors(HAxis, NHAxis, NormalEnd);
			RotateRadian /= 2.f;
			float RatateAngle = FMath::RadiansToDegrees(RotateRadian);
			FVector Rotated = HAxis.RotateAngleAxis(RatateAngle, NormalEnd);

			float NRadius = PathRadius / FMath::Cos(RotateRadian);
			P2 = EndPos + Rotated * NRadius;
			P3 = EndPos - Rotated * NRadius;
		}
		

		PathRender.AddVertex(P0);
		PathRender.AddVertex(P1);
		PathRender.AddVertex(M0);
		PathRender.AddVertex(M1);
		PathRender.AddVertex(P2);
		PathRender.AddVertex(P3);

		PathRender.AddUV(FVector2D(LoopIndex, 0.0));
		PathRender.AddUV(FVector2D(LoopIndex, 1.0));
		PathRender.AddUV(FVector2D(LoopIndex + 0.5, 0.0));
		PathRender.AddUV(FVector2D(LoopIndex + 0.5, 1.0));
		PathRender.AddUV(FVector2D(LoopIndex + 1.0, 0.0));
		PathRender.AddUV(FVector2D(LoopIndex + 1.0, 1.0));

		PathRender.AddTriangleIndex(LoopIndex * 6);
		PathRender.AddTriangleIndex(LoopIndex * 6 + 1);
		PathRender.AddTriangleIndex(LoopIndex * 6 + 2);
		PathRender.AddTriangleIndex(LoopIndex * 6 + 2);
		PathRender.AddTriangleIndex(LoopIndex * 6 + 1);
		PathRender.AddTriangleIndex(LoopIndex * 6 + 3);

		PathRender.AddTriangleIndex(LoopIndex * 6 + 2);
		PathRender.AddTriangleIndex(LoopIndex * 6 + 3);
		PathRender.AddTriangleIndex(LoopIndex * 6 + 4);
		PathRender.AddTriangleIndex(LoopIndex * 6 + 4);
		PathRender.AddTriangleIndex(LoopIndex * 6 + 3);
		PathRender.AddTriangleIndex(LoopIndex * 6 + 5);

		PathRender.AddNormal(Normal);
		PathRender.AddNormal(Normal);
		FVector MNormal = Normal + NormalEnd;
		MNormal.Normalize();
		PathRender.AddNormal(MNormal);
		PathRender.AddNormal(MNormal);
		PathRender.AddNormal(NormalEnd);
		PathRender.AddNormal(NormalEnd);

	}
}

float ATroopMovingPath::GetSignedRadianBetweenVectors(FVector VecA, FVector VecB, FVector VxisRef)
{
	VecA.Normalize();
	VecB.Normalize();

	float Angle = FMath::Acos(FVector::DotProduct(VecA, VecB));
	FVector Axis = FVector::CrossProduct(VecA, VecB);
	float Sign = FVector::DotProduct(Axis, VxisRef);
	if (Sign < 0.0f)
	{
		Angle *= -1.0f;
	}
	
	return Angle;
}

