// Fill out your copyright notice in the Description page of Project Settings.


#include "GameGridInput.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "GameGridGenerator.h"
#include "Kismet/GameplayStatics.h"
#include "M_LoAW_Terrain/Public/TerrainInput.h"
#include "M_LoAW_GridData/Public/GridDataGameInstance.h"

DEFINE_LOG_CATEGORY(GameGridInput);

// Sets default values
AGameGridInput::AGameGridInput()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	AutoReceiveInput = EAutoReceiveInput::Player0;

	BindDelegate();
}

void AGameGridInput::BindDelegate()
{
	CheckMouseOverDelegate.BindUFunction(Cast<UObject>(this), TEXT("CheckMouseOver"));
}

bool AGameGridInput::EnablePlayer()
{
	APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (PlayerController) {
		EnableInput(PlayerController);
		Controller = PlayerController;
		return true;
	}
	UE_LOG(GameGridInput, Warning, TEXT("EnablePlayer Error!"));
	return false;
}

bool AGameGridInput::BindEnchancedInputAction()
{
	if (InputComponent) {
		if (ShowHideGridMeshAction) {
			UEnhancedInputComponent* EnhancedInputComp = Cast<UEnhancedInputComponent>(InputComponent);
			EnhancedInputComp->BindAction(ShowHideGridMeshAction, ETriggerEvent::Completed, this,
				&AGameGridInput::OnShowHideGameGrid);
			return true;
		}
		else {
			UE_LOG(GameGridInput, Warning, TEXT("No setting for input action."));
		}
	}
	UE_LOG(GameGridInput, Warning, TEXT("BindEnchancedInputAction error."));
	return false;
}

bool AGameGridInput::GetGameInstance()
{
	UWorld* world = GetWorld();
	if (world) {
		pGI = Cast<UGridDataGameInstance>(world->GetGameInstance());
		if (pGI && pGI->IsGameGridLoaded) {
			return true;
		}
	}
	UE_LOG(GameGridInput, Warning, TEXT("GetGameInstance Error!"));
	return false;
}

bool AGameGridInput::GetGameGridGenerator()
{
	TArray<AActor*> FoundActors;
	FindActorsByClass(AGameGridGenerator::StaticClass(), FoundActors);
	if (FoundActors.Num() == 1) {
		pGG = Cast<AGameGridGenerator>(FoundActors[0]);
		return true;
	}
	UE_LOG(GameGridInput, Warning, TEXT("AGameGridInput::GetGameGridGenerator() Error!"));
	return false;

}

bool AGameGridInput::GetTerrainInput()
{
	UWorld* World = GetWorld();
	TArray<AActor*> Actors;
	if (World) {
		UGameplayStatics::GetAllActorsOfClass(World, ATerrainInput::StaticClass(), Actors);
		if (Actors.Num() == 1) {
			pTI = Cast<ATerrainInput>(Actors[0]);
			return true;
		}
	}
	UE_LOG(GameGridInput, Warning, TEXT("GetTerrainInput Error!"));
	return false;
}

void AGameGridInput::CheckMouseOver()
{
	if (pGG->IsLoadingCompleted()) {
		FVector MousePos = pTI->GetMousePosition();
		FVector2D Pos2D(MousePos.X, MousePos.Y);
		MouseOverGrid(Pos2D);
	}
}

void AGameGridInput::MouseOverGrid(const FVector2D& MousePos)
{
	Hex hex = Hex::PosToHex(MousePos, pGI->GameGridParam.TileSize);
	if (hex == CheckHex)
	{
		return;
	}
	else {
		int32 Index = pGG->GetHexIndex(hex);
		UE_LOG(GameGridInput, Warning, TEXT("Index=%d Q=%d R=%d"), Index, hex.ToIntPoint().X, hex.ToIntPoint().Y);
		CheckHex = hex;
		pGG->DebugPrintMouseOverPosZ(hex);
	}
}

void AGameGridInput::OnShowHideGameGrid(const FInputActionValue& Value)
{
	pGG->ShowHideGameGrid();
}

void AGameGridInput::FindActorsByClass(TSubclassOf<AActor> ActorClass, TArray<AActor*>& Actors)
{
	UWorld* World = GetWorld();
	if (World) {
		UGameplayStatics::GetAllActorsOfClass(World, ActorClass, Actors);
	}
}

// Called when the game starts or when spawned
void AGameGridInput::BeginPlay()
{
	Super::BeginPlay();
	if (!EnablePlayer() || !BindEnchancedInputAction() || !GetGameInstance() || !GetGameGridGenerator() || !GetTerrainInput()) {
		UE_LOG(GameGridInput, Warning, TEXT("AGameGridInput::BeginPlay() Error!"));
	}
	//StartCheckMouseOver();
}

// Called every frame
void AGameGridInput::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AGameGridInput::StartCheckMouseOver()
{
	GetWorldTimerManager().SetTimer(CheckTimerHandle, CheckMouseOverDelegate, CheckTimerRate, true);
	UE_LOG(GameGridInput, Log, TEXT("Start checking mouse over grid!"));
}

void AGameGridInput::StopCheckMouseOver()
{
	GetWorldTimerManager().ClearTimer(CheckTimerHandle);
	UE_LOG(GameGridInput, Log, TEXT("Stop checking mouse over grid!"));
}

