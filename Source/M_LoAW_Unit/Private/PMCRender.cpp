// Fill out your copyright notice in the Description page of Project Settings.


#include "PMCRender.h"
#include "ProceduralMeshComponent.h"
#include "M_LoAW_GridData/Public/StencilValueDefine.h"

PMCRender::PMCRender()
{
}

PMCRender::~PMCRender()
{
}

void PMCRender::ReleaseRenderData()
{
	Vertices.Empty();
	Triangles.Empty();
	Normals.Empty();
	UVs.Empty();
}

void PMCRender::ResetRender()
{
	if (MeshComp)
	{
		MeshComp->UnregisterComponent();
		MeshComp->DestroyComponent();
		MeshComp = nullptr;
	}

	ReleaseRenderData();

	UsePostProcess = false;
	StencilValue = STENCIL_VALUE_NOT_SET;
	RelativeLoc = FVector(0.f);
}

void PMCRender::CreateMeshAndDraw(AActor* Outer)
{
	MeshComp = NewObject<UProceduralMeshComponent>(Outer);
	
	if (MeshComp)
	{
		Outer->SetRootComponent(MeshComp);
		MeshComp->RegisterComponent();
		MeshComp->SetRelativeLocation(RelativeLoc);
		if (UsePostProcess)
		{
			MeshComp->bRenderCustomDepth = true;
			MeshComp->SetCustomDepthStencilValue(StencilValue);
		}
		MeshComp->SetCastShadow(IsCastShadow);
		MeshComp->SetReceivesDecals(IsReceivesDecals);

		MeshComp->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, 
			TArray<FLinearColor>(), TArray<FProcMeshTangent>(), false);
		if (MaterialIns)
		{
			MeshComp->SetMaterial(0, MaterialIns);
		}
		ReleaseRenderData();
	}

}

void PMCRender::AddVertex(const FVector Vertex)
{
	Vertices.Add(Vertex);
}

void PMCRender::AddUV(const FVector2D UV)
{
	UVs.Add(UV);
}

void PMCRender::AddTriangleIndex(int32 Index)
{
	Triangles.Add(Index);
}

void PMCRender::AddNormal(const FVector Normal)
{
	Normals.Add(Normal);
}

FVector PMCRender::GetVertex(int32 Index)
{
	if (Index < Vertices.Num() && Index >= 0)
	{
		return Vertices[Index];
	}
	return FVector();
}

void PMCRender::SetMaterialIns(UMaterialInstance* Ins)
{
	if (Ins)
	{
		MaterialIns = Ins;
	}
}
