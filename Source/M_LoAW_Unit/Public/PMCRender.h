// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"


class UProceduralMeshComponent;
/**
 * 
 */
class M_LOAW_UNIT_API PMCRender
{
private:
	TObjectPtr<UProceduralMeshComponent> MeshComp = nullptr;

	TObjectPtr<UMaterialInstance> MaterialIns = nullptr;

	TArray<FVector> Vertices;
	TArray<FVector2D> UVs;
	TArray<int32> Triangles;
	TArray<FVector> Normals;

	bool UsePostProcess = false;
	int32 StencilValue = -1;

	bool IsCastShadow = false;
	bool IsReceivesDecals = false;

	FVector RelativeLoc = FVector(0.f);

public:
	PMCRender();
	~PMCRender();

	void ReleaseRenderData();

public:
	void ResetRender();
	void CreateMeshAndDraw(AActor* Outer);

	void AddVertex(const FVector Vertex);
	void AddUV(const FVector2D UV);
	void AddTriangleIndex(int32 Index);
	void AddNormal(const FVector Normal);
	FVector GetVertex(int32 Index);

	FORCEINLINE int32 VerticesNum()
	{
		return Vertices.Num();
	}

	void SetMaterialIns(UMaterialInstance* Ins);

	FORCEINLINE void SetPostPorcess(bool UseFlag, int32 StValue = -1)
	{
		UsePostProcess = UseFlag;
		StencilValue = StValue;
	}

	FORCEINLINE void SetCastShadow(bool Flag)
	{
		IsCastShadow = Flag;
	}

	FORCEINLINE void SetRelativeLocation(FVector Loc)
	{
		RelativeLoc = Loc;
	}

	FORCEINLINE UProceduralMeshComponent* GetMesh()
	{
		return MeshComp;
	}
};
