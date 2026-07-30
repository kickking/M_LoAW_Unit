// Fill out your copyright notice in the Description page of Project Settings.


#include "TroopMovingPath.h"
#include "M_LoAW_Terrain/Public/AStarUtility.h"
#include "M_LoAW_GameGrid/Public/GameGridGenerator.h"
#include "M_LoAW_GridData/Public/GridDataGameInstance.h"
#include "ProceduralMeshComponent.h"
#include "M_LoAW_GridData/Public/StencilValueDefine.h"

#include <Kismet/KismetMaterialLibrary.h>

DEFINE_LOG_CATEGORY(TroopMovingPath);

// Sets default values
ATroopMovingPath::ATroopMovingPath()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

}

bool ATroopMovingPath::GetGameInstance()
{
	UWorld* world = GetWorld();
	if (world) {
		pGI = Cast<UGridDataGameInstance>(world->GetGameInstance());
		if (pGI) {
			return true;
		}
	}
	return false;
}

bool ATroopMovingPath::CheckMaterials()
{
	bool Flag = false;
	if (PathMaterialIns && GoalArrowMaterialIns && GrayPathMaterialIns && GrayGoalArrowMaterialIns && UnitMPC)
	{
		Flag = true;
	}
	return Flag;

}

void ATroopMovingPath::InitMPC()
{
	float StencilValue = STENCIL_VALUE_MOVING_PATH;
	UKismetMaterialLibrary::SetScalarParameterValue(this, UnitMPC, TEXT("StencilValuePath"), StencilValue);

	StencilValue = STENCIL_VALUE_MOVING_PATH_ARROW;
	UKismetMaterialLibrary::SetScalarParameterValue(this, UnitMPC, TEXT("StencilValueArrow"), StencilValue);

	StencilValue = STENCIL_VALUE_MOVING_PATH_GRAY;
	UKismetMaterialLibrary::SetScalarParameterValue(this, UnitMPC, TEXT("StencilValueGray"), StencilValue);
}

// Called when the game starts or when spawned
void ATroopMovingPath::BeginPlay()
{
	Super::BeginPlay();

	if (!GetGameInstance() || !CheckMaterials())
	{
		UE_LOG(TroopMovingPath, Warning, TEXT("TroopMovingPath::BeginPlay() Error!"));
	}
	
	InitMPC();

}

// Called every frame
void ATroopMovingPath::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (pGI && pGI->IsGameLoaded)
	{
		RotateGoalArrow(DeltaTime);
	}
}

//void ATroopMovingPath::DrawPath(int32 Goal, int32 Start, const TMap<int32, int32>& CameFrom)
//{
//	TArray<int32> Path;
//	AStarUtility::ReconstructPath<int32>(Goal, Start, CameFrom, Path);
//	PathRender.ResetRender();
//	if (!Path.IsEmpty())
//	{
//		SetPathAllLineDatas(Path);
//		PathRender.SetMaterialIns(PathMaterialIns);
//		PathRender.CreateMeshAndDraw(this);
//	}
//}

void ATroopMovingPath::DrawPath(const TArray<int32> Path, bool IsGray, bool IsDrawArrow)
{
	ResetRenders();
	if (!Path.IsEmpty())
	{
		SetPathAllLineDatas(Path, IsGray);
		if (IsGray) {
			PathRender.SetMaterialIns(GrayPathMaterialIns);
			PathRender.SetPostPorcess(true, STENCIL_VALUE_MOVING_PATH_GRAY);
		}
		else {
			PathRender.SetMaterialIns(PathMaterialIns);
			PathRender.SetPostPorcess(true, STENCIL_VALUE_MOVING_PATH);
		}
		PathRender.CreateMeshAndDraw(this);

		if (IsDrawArrow)
		{
			SetGoalArrowData(Path[Path.Num() - 1], IsGray);
			if (IsGray) {
				GoalArrowRender.SetMaterialIns(GrayGoalArrowMaterialIns);
				GoalArrowRender.SetPostPorcess(true, STENCIL_VALUE_MOVING_PATH_GRAY);
			}
			else {
				GoalArrowRender.SetMaterialIns(GoalArrowMaterialIns);
				GoalArrowRender.SetPostPorcess(true, STENCIL_VALUE_MOVING_PATH_ARROW);
			}
			GoalArrowRender.CreateMeshAndDraw(this);
		}
	}
}

void ATroopMovingPath::Draw(bool IsGray, bool IsDrawArrow)
{
	CancelDelay();
	DrawPath(PathIndices, IsGray, IsDrawArrow);
}

void ATroopMovingPath::ResetRenders()
{
	CancelDelay();

	PathRender.ResetRender();
	GoalArrowRender.ResetRender();
}

void ATroopMovingPath::DelayDraw(bool IsGray, bool IsDrawArrow)
{
	CancelDelay();
	FTimerDelegate TimerDelegate;
	TimerDelegate.BindUObject(this, &ATroopMovingPath::Draw, IsGray, IsDrawArrow);

	GetWorldTimerManager().SetTimer(DelayHandle, TimerDelegate, DelayTimerRate, false);
}

void ATroopMovingPath::DelayResetRenders()
{
	CancelDelay();
	GetWorldTimerManager().SetTimer(DelayHandle, this, &ATroopMovingPath::ResetRenders, DelayTimerRate, false);
}

void ATroopMovingPath::CancelDelay()
{
	if (GetWorldTimerManager().IsTimerActive(DelayHandle))
	{
		GetWorldTimerManager().ClearTimer(DelayHandle);
	}
}

void ATroopMovingPath::SetPathAllLineDatas(const TArray<int32>& Path, bool IsGray)
{
	int32 Num = Path.Num();
	for (int32 i = 0; i < Num; i++)
	{
		if (i < Num - 1)
		{
			if (i == Num - 2) {
				SetLineData(Path[i], Path[i + 1], -1, i, IsGray);
			}
			else {
				SetLineData(Path[i], Path[i + 1], Path[i + 2], i, IsGray);
			}
			
		}
		else
		{
			SetGoalData(Path[i], IsGray);
			SetGoalData(Path[0], IsGray);
		}
	}
}

void ATroopMovingPath::SetLineData(int32 Start, int32 End, int32 Next, int32 LoopIndex, bool IsGray)
{
	if (pGI && pGI->pGG)
	{
		float ZOffset = IsGray ? PathZOffsetGray : PathZOffset;
		FVector StartPos = pGI->pGG->GetPointPositionByIndex(Start);
		if (StartPos.Z < 0.f) {
			StartPos.Z = 0.f;
		}
		StartPos.Z += ZOffset;

		FVector EndPos = pGI->pGG->GetPointPositionByIndex(End);
		if (EndPos.Z < 0.f) {
			EndPos.Z = 0.f;
		}
		EndPos.Z += ZOffset;

		FVector Normal = pGI->pGG->GetGridNormalByIndex(Start);
		FVector NormalEnd = pGI->pGG->GetGridNormalByIndex(End);
		FVector S2E = EndPos - StartPos;
		S2E.Normalize();

		FVector HAxis = FVector::CrossProduct(S2E, Normal);
		HAxis.Normalize();
		FVector P0;
		FVector P1;
		float PathRadius = pGI->GameGridParam.TileSize * PathRadiusRatio;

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
		if (Next == -1 || Next == Start) {
			P2 = EndPos + HAxis * PathRadius;
			P3 = EndPos - HAxis * PathRadius;
		}
		else {
			FVector NextPos = pGI->pGG->GetPointPositionByIndex(Next);
			if (NextPos.Z < 0.f) {
				NextPos.Z = 0.f;
			}
			NextPos.Z += ZOffset;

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

void ATroopMovingPath::SetGoalData(int32 GoalIndex, bool IsGray)
{
	if (pGI && pGI->pGG)
	{
		int32 GoalStart = PathRender.VerticesNum();

		float ZOffset = IsGray ? GoalZOffsetGray : GoalZOffset;
		FVector GoalPos = pGI->pGG->GetPointPositionByIndex(GoalIndex);
		GoalPos.Z += ZOffset;
		PathRender.AddVertex(GoalPos);
		PathRender.AddUV(FVector2D(0.5f, 0.5f));
		FVector GoalNormal = pGI->pGG->GetGridNormalByIndex(GoalIndex);
		PathRender.AddNormal(GoalNormal);
		FVector TileVertexPos = pGI->pGG->GetTileVertexPositionByIndex(GoalIndex, 0);
		TileVertexPos.Z += ZOffset;
		FVector G2V = TileVertexPos - GoalPos;
		G2V.Normalize();

		float GoalRadius = pGI->GameGridParam.TileSize * GoalRadiusRatio;
		FVector P = GoalPos + GoalRadius * G2V;
		PathRender.AddVertex(P);
		PathRender.AddUV(FVector2D(0.f, 1.f));
		PathRender.AddNormal(GoalNormal);
		float RotAngle = 360.f / (float)GoalParts;

		for (int32 i = 0; i < GoalParts; i++)
		{
			G2V = G2V.RotateAngleAxis(RotAngle, GoalNormal);
			P = GoalPos + GoalRadius * G2V;
			PathRender.AddVertex(P);

			PathRender.AddTriangleIndex(GoalStart);
			PathRender.AddTriangleIndex(GoalStart + i + 2);
			PathRender.AddTriangleIndex(GoalStart + i + 1);

			PathRender.AddUV(FVector2D((float)(i + 1) * 1.f / (float)GoalParts, 1.f));

			PathRender.AddNormal(GoalNormal);
		}
	}
}



void ATroopMovingPath::SetGoalArrowData(int32 GoalIndex, bool IsGray)
{
	if (pGI && pGI->pGG)
	{
		FVector GoalPos = pGI->pGG->GetPointPositionByIndex(GoalIndex);
		GoalArrowRender.SetRelativeLocation(GoalPos);
		GoalArrowRender.AddVertex(FVector(0.f));
		FVector GoalNormal = pGI->pGG->GetGridNormalByIndex(GoalIndex);
		FVector TileVertexPos = pGI->pGG->GetTileVertexPositionByIndex(GoalIndex, 0);
		FVector G2V = TileVertexPos - GoalPos;
		G2V.Normalize();

		FVector Rotated = GoalNormal.RotateAngleAxis(GoalArrowHalfAngle, G2V);
		Rotated.Normalize();
		FVector P = pGI->GameGridParam.TileSize * GoalArrowEdgeRatio * Rotated;
		GoalArrowRender.AddVertex(P);
		P = pGI->GameGridParam.TileSize * GoalArrowCenterRatio * GoalNormal;
		GoalArrowRender.AddVertex(P);
		Rotated = GoalNormal.RotateAngleAxis(-GoalArrowHalfAngle, G2V);
		P = pGI->GameGridParam.TileSize * GoalArrowEdgeRatio * Rotated;
		GoalArrowRender.AddVertex(P);

		GoalArrowRender.AddUV(FVector2D(0.5, 0.f));
		GoalArrowRender.AddUV(FVector2D(0.f, 1.f));
		GoalArrowRender.AddUV(FVector2D(0.5, 1.f));
		GoalArrowRender.AddUV(FVector2D(1.f, 1.f));

		GoalArrowRender.AddTriangleIndex(0);
		GoalArrowRender.AddTriangleIndex(1);
		GoalArrowRender.AddTriangleIndex(2);

		GoalArrowRender.AddTriangleIndex(0);
		GoalArrowRender.AddTriangleIndex(2);
		GoalArrowRender.AddTriangleIndex(3);

	}
}

void ATroopMovingPath::RotateGoalArrow(float DeltaTime)
{
	UProceduralMeshComponent* MeshComp = GoalArrowRender.GetMesh();
	if (MeshComp)
	{
		FRotator Rot(0.f, GoalArrowRotationSpeed * DeltaTime, 0.f);
		MeshComp->AddRelativeRotation(Rot);
	}
}

int32 ATroopMovingPath::GetGoalIndex()
{
	int32 Index = -1;
	int32 Num = PathIndices.Num();
	if (Num > 0)
	{
		Index = PathIndices[Num - 1];
	}
	return Index;
}

