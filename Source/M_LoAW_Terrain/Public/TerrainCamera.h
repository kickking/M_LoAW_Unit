// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "TerrainCamera.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(TerrainCamera, Log, All);

UCLASS(MinimalAPI)
class ATerrainCamera : public APawn
{
	GENERATED_BODY()

private:
	FTimerDynamicDelegate TerrainInputDelegate;
	FTimerDynamicDelegate TerrainInfoDelegate;
	FTimerDynamicDelegate TerrainMeshDoneDelegate;

	TObjectPtr<class ATerrainInput> pTI;
	TObjectPtr<class ATerrainGenerator> pTG;
	TObjectPtr<class UGridDataGameInstance> pGI;

	TObjectPtr<APlayerController> PlayerController;

	FVector BoundaryMin;
	FVector BoundaryMax;

	float AltitudeMultiplier = 0.f;

	float TargetArmLength = -1.f;

	bool SpringArmIsChanging = false;
	bool AdjustCameraFlag = false;

	float CurrentPosZ = 0.f;
	FVector PreCameraPos = FVector(0.f);

protected:
	//Component
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
	class USpringArmComponent* CameraSpringArm;
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly)
	class UCameraComponent* Camera;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Input")
	class UInputAction* CameraMoveAction;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Input")
	class UInputAction* CameraKeyMoveAction;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Input")
	class UInputAction* CameraRotateAction;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Input")
	class UInputAction* CameraKeyRotateAction;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Input")
	class UInputAction* CameraZoomInAction;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Input")
	class UInputAction* CameraZoomOutAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Timer")
	float TimingForWaitTerrain = 0.1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Timer")
	float TimingForWaitTerrainMesh = 1.0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Timer")
	float TimingForScrollScreen = 0.03;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|TerrainInfo")
	float BoundaryScalar = 0.55;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|ScrollScreen")
	float ScrollScalar = 1.5;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|ScrollScreen")
	float ScrollSpeedRatio = 0.7;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|ScrollScreen")
	float ScrollLeftLimitation = 0.005;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|ScrollScreen")
	float ScrollRightLimitation = 0.995;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|ScrollScreen")
	float ScrollUpLimitation = 0.005;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|ScrollScreen")
	float ScrollDownLimitation = 0.99;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Camera")
	float MoveScalar = 2.5;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Camera")
	float KeyMoveScalar = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Camera")
	float RotateSpeed = 1.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Camera")
	float KeyRotateSpeed = 0.2;
	
	/*UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Camera")
	float ZoomHeightDiffMin = 2000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Camera")
	float ZoomHeightDiffMax = 12000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Camera")
	float ZoomHeightStep = 1000.f;*/

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Camera")
	float CameraVDistMin = 2000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Camera")
	float CameraVDistMax = 12000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Camera")
	float VerticalZoomStep = 1000.f;

	/*UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Camera")
	float CameraHDistMin = 2000.f;*/

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Camera")
	float CameraLagSpeed = 10.0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Camera")
	float CameraZoomSpeed = 10.0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Camera")
	float ViewPitchMax = -20.0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Camera")
	float ViewPitchMin = -80.0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Camera")
	float AdjustPitch = -80.0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Camera")
	float AdjustPitchStep = -10.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Custom|Camera")
	float InitCameraPosZ = 10000.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custom|Camera")
	float InitPitchDegree = -50.0;

public:
	// Sets default values for this pawn's properties
	ATerrainCamera();

private:
	void BindDelegate();

	bool InitGameInstance();
	bool InitCamera();

	void SetCamerPitchDegree(float Degree);
	float GetCameraPitchDegree();

	UFUNCTION()
	void OnCameraMove(const FInputActionValue& Value);
	UFUNCTION()
	void OnCameraKeyMove(const FInputActionValue& Value);
	UFUNCTION()
	void OnCameraRotate(const FInputActionValue& Value);
	UFUNCTION()
	void OnCameraKeyRotate(const FInputActionValue& Value);
	UFUNCTION()
	void OnCameraZoomIn(const FInputActionValue& Value);
	UFUNCTION()
	void OnCameraZoomOut(const FInputActionValue& Value);

	UFUNCTION()
	void OnTerrainInput();
	UFUNCTION()
	void OnTerrainInfo();
	void FindActors(TSubclassOf<AActor> ActorClass, TArray<AActor*>& Actors);
	UFUNCTION()
	void OnTerrainMeshDone();

	UFUNCTION()
	void OnScrollScreen();

	bool Scroll();
	bool ScrollLeft();
	bool ScrollRight();
	bool ScrollUp();
	bool ScrollDown();

	void Move(FVector2D MouseMov);
	void KeyMove(FVector2D KeyMov);
	void OffsetByVector(FVector offset, float scalar);

	void ChangeSpringArm(float DeltaTime);
	void AdjustCameraPitch(float& PitchValue);
	void AdjustCamera(float OffsetZ = 0.f);

	void GetCameraNoLagPosition(FVector& Pos);
	float GetPitchScale();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

};
