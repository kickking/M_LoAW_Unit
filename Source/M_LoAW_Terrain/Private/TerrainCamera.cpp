// Fill out your copyright notice in the Description page of Project Settings.


#include "TerrainCamera.h"
#include "TerrainInput.h"
#include "TerrainGenerator.h"
#include "M_LoAW_GridData/Public/GridDataGameInstance.h"

#include <GameFramework/SpringArmComponent.h>
#include <Camera/CameraComponent.h>
#include <EnhancedInputComponent.h>
#include <Kismet/KismetMathLibrary.h>
#include <Kismet/GameplayStatics.h>
#include <EnhancedInputSubsystems.h>
#include <Kismet/KismetMaterialLibrary.h>
#include <Math/UnrealMathUtility.h>

DEFINE_LOG_CATEGORY(TerrainCamera);

// Sets default values
ATerrainCamera::ATerrainCamera()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	CameraSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraSpringArm"));
	CameraSpringArm->SetupAttachment(GetRootComponent());
	CameraSpringArm->bDoCollisionTest = 0;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraSpringArm);

	//AutoPossessPlayer = EAutoReceiveInput::Player0;
	BindDelegate();
}

void ATerrainCamera::BindDelegate()
{
	TerrainInputDelegate.BindUFunction(Cast<UObject>(this), TEXT("OnTerrainInput"));
	TerrainInfoDelegate.BindUFunction(Cast<UObject>(this), TEXT("OnTerrainInfo"));
	TerrainMeshDoneDelegate.BindUFunction(Cast<UObject>(this), TEXT("OnTerrainMeshDone"));
}

bool ATerrainCamera::InitGameInstance()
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

bool ATerrainCamera::InitCamera()
{
	if (PlayerController) {

		CameraSpringArm->bUsePawnControlRotation = true;
		CameraSpringArm->bEnableCameraLag = true;
		CameraSpringArm->bEnableCameraRotationLag = true;
		CameraSpringArm->CameraLagSpeed = CameraLagSpeed;

		SetCamerPitchDegree(InitPitchDegree);

		PlayerController->PlayerCameraManager->ViewPitchMax = ViewPitchMax;
		PlayerController->PlayerCameraManager->ViewPitchMin = ViewPitchMin;

		return true;
	}
	UE_LOG(TerrainCamera, Warning, TEXT("InitCamera error!"));
	return false;
}

void ATerrainCamera::SetCamerPitchDegree(float Degree)
{
	if (PlayerController) {
		FRotator NewRotation = PlayerController->GetControlRotation();
		NewRotation.Pitch = Degree;
		CameraSpringArm->bEnableCameraRotationLag = false;
		PlayerController->SetControlRotation(NewRotation);
		CameraSpringArm->bEnableCameraRotationLag = true;
	}
}

float ATerrainCamera::GetCameraPitchDegree()
{
	float Pitch = 0.0;
	if (PlayerController) {
		FRotator Rotation = PlayerController->GetControlRotation();
		Pitch = Rotation.Pitch;
		Pitch = Pitch > 0 ? Pitch - 360.f : Pitch;
	}
	return Pitch;
}


void ATerrainCamera::OnCameraMove(const FInputActionValue& Value)
{
	if (pGI && pGI->IsGameLoaded)
	{
		if (pTI && pTI->IsLeftHold() && !pTI->IsMouseMoveBlock()) {
			if (!SpringArmIsChanging && !AdjustCameraFlag) {
				Move(Value.Get<FVector2D>());
				AdjustCamera();
			}
		}
	}
}

void ATerrainCamera::OnCameraKeyMove(const FInputActionValue& Value)
{
	if (pGI && pGI->IsGameLoaded)
	{
		if (!SpringArmIsChanging && !AdjustCameraFlag) {
			KeyMove(Value.Get<FVector2D>());
			AdjustCamera();
		}
	}
}

void ATerrainCamera::OnCameraRotate(const FInputActionValue& Value)
{
	if (pGI && pGI->IsGameLoaded)
	{
		if (pTI && pTI->IsRightHold() && !pTI->IsMouseMoveBlock()) {
			if (!SpringArmIsChanging && !AdjustCameraFlag) {
				FVector2D Axis2D = Value.Get<FVector2D>();
				AddControllerYawInput(Axis2D.X * RotateSpeed);
				float PitchValue = -Axis2D.Y * RotateSpeed;
				AdjustCameraPitch(PitchValue);
				AddControllerPitchInput(PitchValue);
				AdjustCamera();
			}
		}
	}
	
}

void ATerrainCamera::OnCameraKeyRotate(const FInputActionValue& Value)
{
	if (pGI && pGI->IsGameLoaded)
	{
		if (!SpringArmIsChanging && !AdjustCameraFlag) {
			float Axis = Value.Get<float>();
			AddControllerYawInput(Axis * KeyRotateSpeed);
			AdjustCamera();
		}
	}
}

void ATerrainCamera::OnCameraZoomIn(const FInputActionValue& Value)
{
	if (pGI && pGI->IsGameLoaded)
	{
		if (!SpringArmIsChanging && !AdjustCameraFlag) {
			float PitchScale = GetPitchScale();
			AdjustCamera(-VerticalZoomStep * PitchScale);
		}
	}
}

void ATerrainCamera::OnCameraZoomOut(const FInputActionValue& Value)
{
	if (pGI && pGI->IsGameLoaded)
	{
		if (!SpringArmIsChanging && !AdjustCameraFlag) {
			float PitchScale = GetPitchScale();
			AdjustCamera(VerticalZoomStep * PitchScale);
		}
	}
}

void ATerrainCamera::OnTerrainInput()
{
	TArray<AActor*> FoundActors;
	FindActors(ATerrainInput::StaticClass(), FoundActors);
	if (FoundActors.Num() == 1) {
		pTI = Cast<ATerrainInput>(FoundActors[0]);
	}
	else {
		FTimerHandle TimerHandle;
		GetWorldTimerManager().SetTimer(TimerHandle, TerrainInputDelegate, TimingForWaitTerrain, false);
	}
}

void ATerrainCamera::OnTerrainInfo()
{
	TArray<AActor*> FoundActors;
	FindActors(ATerrainGenerator::StaticClass(), FoundActors);
	if (FoundActors.Num() == 1) {
		pTG = Cast<ATerrainGenerator>(FoundActors[0]);
		if (pTG && pTG->IsWorkFlowStepDone(Enum_TerrainGeneratorState::InitWorkflow)) {
			BoundaryMin.Set(-BoundaryScalar * pTG->GetSize(), -BoundaryScalar * pTG->GetSize(), -1);
			BoundaryMax.Set(BoundaryScalar * pTG->GetSize(), BoundaryScalar * pTG->GetSize(), 1);
			AltitudeMultiplier = pTG->GetTileAltitudeMultiplier();

			CameraVDistMin = AltitudeMultiplier * CameraVDistMinRatio;
			CameraVDistMax = AltitudeMultiplier * CameraVDistMaxRatio;
			VerticalZoomStep = VerticalZoomStepRatio * (CameraVDistMax - CameraVDistMin);
			CameraSpringArm->TargetArmLength = (CameraVDistMin + CameraVDistMax) / 2.0;
			

			FTimerHandle TimerHandleTM;
			GetWorldTimerManager().SetTimer(TimerHandleTM, TerrainMeshDoneDelegate, TimingForWaitTerrainMesh, false);
		}
		else {
			FTimerHandle TimerHandle;
			GetWorldTimerManager().SetTimer(TimerHandle, TerrainInfoDelegate, TimingForWaitTerrain, false);
		}
	}
	else {
		FTimerHandle TimerHandle;
		GetWorldTimerManager().SetTimer(TimerHandle, TerrainInfoDelegate, TimingForWaitTerrain, false);
	}
}

void ATerrainCamera::FindActors(TSubclassOf<AActor> ActorClass, TArray<AActor*>& Actors)
{
	UWorld* World = GetWorld();
	if (World) {
		UGameplayStatics::GetAllActorsOfClass(World, ActorClass, Actors);
	}
}

void ATerrainCamera::OnTerrainMeshDone()
{
	if (pTG) {
		if (pTG->IsWorkFlowStepDone(Enum_TerrainGeneratorState::DrawLandMesh)) {
			AdjustCamera();
		}
		else {
			FTimerHandle TimerHandle;
			GetWorldTimerManager().SetTimer(TimerHandle, TerrainMeshDoneDelegate, TimingForWaitTerrainMesh, false);
		}
	}
	else {
		UE_LOG(TerrainCamera, Warning, TEXT("Get terrain generator error!"));
	}
}

void ATerrainCamera::OnScrollScreen()
{
	if (pGI && pGI->IsGameLoaded)
	{
		if (pTI && !pTI->IsLeftHold() && !pTI->IsRightHold())
		{
			if (!SpringArmIsChanging && !AdjustCameraFlag) {
				if (Scroll()) {
					AdjustCamera();
				}
			}
		}
	}
}

bool ATerrainCamera::Scroll()
{
	bool ret = false;
	if (ScrollLeft() || ScrollRight() || ScrollUp() || ScrollDown())
	{
		ret = true;
	}
	return ret;
}

bool ATerrainCamera::ScrollLeft()
{
	bool ret = false;
	if (ULocalPlayer* LocalPlayer = Cast<APlayerController>(GetController())->GetLocalPlayer()) {
		FVector2D MousePos;
		if (LocalPlayer->ViewportClient->GetMousePosition(MousePos)) {
			FVector2D size;
			LocalPlayer->ViewportClient->GetViewportSize(size);
			float value = UKismetMathLibrary::NormalizeToRange(MousePos.X, 0.f, size.X * ScrollLeftLimitation);
			value = UKismetMathLibrary::FClamp(value, 0.f, 1.f);
			value = 1.f - value;
			if (value > 0.f) {
				OffsetByVector(FVector(0.f, size.X / size.Y * -ScrollSpeedRatio, 0.f), ScrollScalar);
				ret = true;
			}
		}
	}
	return ret;
}

bool ATerrainCamera::ScrollRight()
{
	bool ret = false;
	if (ULocalPlayer* LocalPlayer = Cast<APlayerController>(GetController())->GetLocalPlayer()) {
		FVector2D MousePos;
		if (LocalPlayer->ViewportClient->GetMousePosition(MousePos)) {
			FVector2D size;
			LocalPlayer->ViewportClient->GetViewportSize(size);
			float value = UKismetMathLibrary::NormalizeToRange(MousePos.X, size.X * ScrollRightLimitation, size.X);
			value = UKismetMathLibrary::FClamp(value, 0.f, 1.f);
			if (value > 0.f) {
				OffsetByVector(FVector(0.f, size.X / size.Y * ScrollSpeedRatio, 0.f), ScrollScalar);
				ret = true;
			}
		}
	}
	return ret;
}

bool ATerrainCamera::ScrollUp()
{
	bool ret = false;
	if (ULocalPlayer* LocalPlayer = Cast<APlayerController>(GetController())->GetLocalPlayer()) {
		FVector2D MousePos;
		if (LocalPlayer->ViewportClient->GetMousePosition(MousePos)) {
			FVector2D size;
			LocalPlayer->ViewportClient->GetViewportSize(size);
			float value = UKismetMathLibrary::NormalizeToRange(MousePos.Y, 0.f, size.Y * ScrollUpLimitation);
			value = UKismetMathLibrary::FClamp(value, 0.f, 1.f);
			value = 1.f - value;
			if (value > 0.f) {
				OffsetByVector(FVector(1.f, 0.f, 0.f), ScrollScalar);
				ret = true;
			}
		}
	}
	return ret;
}

bool ATerrainCamera::ScrollDown()
{
	bool ret = false;
	if (ULocalPlayer* LocalPlayer = Cast<APlayerController>(GetController())->GetLocalPlayer()) {
		FVector2D MousePos;
		if (LocalPlayer->ViewportClient->GetMousePosition(MousePos)) {
			FVector2D size;
			LocalPlayer->ViewportClient->GetViewportSize(size);
			float value = UKismetMathLibrary::NormalizeToRange(MousePos.Y, size.Y * ScrollDownLimitation, size.Y);
			value = UKismetMathLibrary::FClamp(value, 0.f, 1.f);
			if (value > 0.f) {
				OffsetByVector(FVector(-1.f, 0.f, 0.f), ScrollScalar);
				ret = true;
			}
		}
	}
	return ret;
}

void ATerrainCamera::Move(FVector2D MouseMov)
{
	OffsetByVector(FVector(MouseMov.Y, MouseMov.X, 0.0), MoveScalar);
}

void ATerrainCamera::KeyMove(FVector2D KeyMov)
{
	OffsetByVector(FVector(KeyMov.Y, KeyMov.X, 0.0), KeyMoveScalar);
}

void ATerrainCamera::OffsetByVector(FVector offset, float scalar)
{
	FVector RotateVec = (MoveBase + CameraSpringArm->TargetArmLength * scalar) * offset;
	FRotator Rotator = FRotator(0.0, Camera->GetComponentRotation().Yaw, 0.0);
	FVector DeltaLoc = Rotator.RotateVector(RotateVec);
	AddActorLocalOffset(DeltaLoc);
	SetActorLocation(UKismetMathLibrary::Vector_BoundedToBox(GetActorLocation(), BoundaryMin, BoundaryMax));
}

void ATerrainCamera::ChangeSpringArm(float DeltaTime)
{
	if (TargetArmLength > 0.f)
	{
		if (!FMath::IsNearlyEqual(CameraSpringArm->TargetArmLength, TargetArmLength, 1.f))
		{
			float tmpArmLength = CameraSpringArm->TargetArmLength;
			CameraSpringArm->TargetArmLength = FMath::FInterpTo(CameraSpringArm->TargetArmLength,
				TargetArmLength,
				DeltaTime,
				CameraZoomSpeed);

			if (FMath::IsNearlyEqual(tmpArmLength, CameraSpringArm->TargetArmLength, 0.1f))
			{
				CameraSpringArm->TargetArmLength = TargetArmLength;
				SpringArmIsChanging = false;
			}
			else {
				SpringArmIsChanging = true;
			}
		}
		else {
			CameraSpringArm->TargetArmLength = TargetArmLength;
			SpringArmIsChanging = false;
		}
		
	}
	else {
		SpringArmIsChanging = false;
	}
}

void ATerrainCamera::AdjustCameraPitch(float& PitchValue)
{
	if (pTG && !SpringArmIsChanging)
	{
		FVector CameraPos;
		GetCameraNoLagPosition(CameraPos, PitchValue);
		FVector2D Pos2D(CameraPos.X, CameraPos.Y);
		FVector LocV;
		float PitchScale = GetPitchScale(PitchValue);
		if (pTG->GetTerrainPointBy2DPos(Pos2D, Pos2D, LocV))
		{
			float VZ = FMath::Max<float>(LocV.Z, 0.f);
			float Dist = CameraPos.Z - VZ;
			if (Dist < CameraVDistMin * PitchScale * 0.95)
			{
				PitchValue = 0.f;
			}
		}
	}
}

void ATerrainCamera::AdjustCamera(float OffsetZ)
{
	AdjustCameraFlag = true;
	if (pTG && !SpringArmIsChanging) {
		FVector CameraPos;
		GetCameraNoLagPosition(CameraPos);
		FVector2D Pos2D(CameraPos.X, CameraPos.Y);
		FVector LocV;
		float PitchScale = GetPitchScale();
		if (pTG->GetTerrainPointBy2DPos(Pos2D, Pos2D, LocV))
		{
			float VZ = LocV.Z > 0.f ? LocV.Z : 0.f;
			float Dist = CameraPos.Z - VZ;
			float DistNew = Dist + OffsetZ;
			float PitchDegree = GetCameraPitchDegree();
			if (DistNew < CameraVDistMin * PitchScale && FMath::IsNearlyEqual(OffsetZ, 0.f, 0.01) && 
				PitchDegree > AdjustPitch && VZ > AdjustPitchStartZ)
			{
				PitchDegree += AdjustPitchStep;
				PitchDegree = PitchDegree > AdjustPitch ? PitchDegree : AdjustPitch;
				SetCamerPitchDegree(PitchDegree);
				GetCameraNoLagPosition(CameraPos);
				Pos2D.Set(CameraPos.X, CameraPos.Y);
				if (pTG->GetTerrainPointBy2DPos(Pos2D, Pos2D, LocV)) {
					VZ = LocV.Z > 0.f ? LocV.Z : 0.f;
				}
				PitchScale = GetPitchScale();
				Dist = CameraPos.Z - VZ;
				DistNew = Dist;
			}
			DistNew = FMath::Clamp<float>(DistNew, CameraVDistMin * PitchScale, CameraVDistMax * PitchScale);
			if (FMath::Abs<float>(Dist - DistNew) > 1.0) {
				TargetArmLength = (DistNew + VZ) / PitchScale;
				if (FMath::IsNearlyEqual(OffsetZ, 0.f, 0.01)) {
					CameraSpringArm->TargetArmLength = TargetArmLength;
				}
			}
		}
	}
	AdjustCameraFlag = false;
}

void ATerrainCamera::GetCameraNoLagPosition(FVector& Pos, float PitchOffset)
{
	FRotator Rot = GetControlRotation();
	Rot.Pitch -= FMath::RadiansToDegrees(PitchOffset);
	FVector ArmDir = FRotationMatrix(Rot).GetScaledAxis(EAxis::X);
	FVector PawnLoc = GetActorLocation();
	Pos = PawnLoc - ArmDir * CameraSpringArm->TargetArmLength;
}

float ATerrainCamera::GetPitchScale(float Offset)
{
	float PicthRadian = -(FMath::DegreesToRadians(GetControlRotation().Pitch) - Offset);
	return FMath::Sin(PicthRadian);
}

// Called when the game starts or when spawned
void ATerrainCamera::BeginPlay()
{
	Super::BeginPlay();

	if (InitGameInstance()) {
		if (!pGI->IsGridDataLoaded) {
			return;
		}
	}
	else {
		UE_LOG(TerrainCamera, Warning, TEXT("Get game instance error!"));
		return;
	}

	PlayerController = GetWorld()->GetFirstPlayerController();
	if (!PlayerController) {
		UE_LOG(TerrainCamera, Warning, TEXT("AutoReceiveInput disabled."));
		return;
	}
	PlayerController->SetViewTargetWithBlend(this);

	if (!InitCamera()) {
		UE_LOG(TerrainCamera, Warning, TEXT("InitCamera error!"));
		return;
	}

	FTimerHandle TimerHandleTI;
	GetWorldTimerManager().SetTimer(TimerHandleTI, TerrainInputDelegate, TimingForWaitTerrain, false);
	FTimerHandle TimerHandleTG;
	GetWorldTimerManager().SetTimer(TimerHandleTG, TerrainInfoDelegate, TimingForWaitTerrain, false);
}

// Called every frame
void ATerrainCamera::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	ChangeSpringArm(DeltaTime);
	OnScrollScreen();
}

// Called to bind functionality to input
void ATerrainCamera::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (CameraMoveAction != nullptr && CameraKeyMoveAction != nullptr && 
			CameraRotateAction != nullptr && CameraKeyRotateAction != nullptr && 
			CameraZoomInAction != nullptr && CameraZoomOutAction != nullptr) {
			UEnhancedInputComponent* EnhancedInputComp = Cast<UEnhancedInputComponent>(InputComponent);
			EnhancedInputComp->BindAction(CameraMoveAction, ETriggerEvent::Triggered, this,
				&ATerrainCamera::OnCameraMove);
			EnhancedInputComp->BindAction(CameraKeyMoveAction, ETriggerEvent::Triggered, this,
				&ATerrainCamera::OnCameraKeyMove);
			EnhancedInputComp->BindAction(CameraRotateAction, ETriggerEvent::Triggered, this,
				&ATerrainCamera::OnCameraRotate);
			EnhancedInputComp->BindAction(CameraKeyRotateAction, ETriggerEvent::Triggered, this,
				&ATerrainCamera::OnCameraKeyRotate);
			EnhancedInputComp->BindAction(CameraZoomInAction, ETriggerEvent::Triggered, this,
				&ATerrainCamera::OnCameraZoomIn);
			EnhancedInputComp->BindAction(CameraZoomOutAction, ETriggerEvent::Triggered, this,
				&ATerrainCamera::OnCameraZoomOut);
		}
		else {
			UE_LOG(TerrainCamera, Warning, TEXT("Pls setting Input Action first!"));
		}
	}
}

