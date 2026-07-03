// Fill out your copyright notice in the Description page of Project Settings.


#include "TestSpawnTroops.h"
#include "TroopBase.h"
#include "EnhancedInputComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "M_LoAW_GameGrid/Public/GameGridGenerator.h"
#include "M_LoAW_Terrain/Public/TerrainInput.h"
#include "M_LoAW_GridData/Public/GridDataGameInstance.h"
#include "UnitStructDefine.h"

DEFINE_LOG_CATEGORY(TestSpawnTroops);

// Sets default values
ATestSpawnTroops::ATestSpawnTroops()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	AutoReceiveInput = EAutoReceiveInput::Player0;

}

bool ATestSpawnTroops::EnablePlayer()
{
	APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (PlayerController) {
		EnableInput(PlayerController);
		Controller = PlayerController;
		return true;
	}
	UE_LOG(TestSpawnTroops, Warning, TEXT("EnablePlayer Error!"));
	return false;
}

bool ATestSpawnTroops::BindEnchancedInputAction()
{
	if (InputComponent) {
		if (SpawnTroopsAction) {
			UEnhancedInputComponent* EnhancedInputComp = Cast<UEnhancedInputComponent>(InputComponent);
			EnhancedInputComp->BindAction(SpawnTroopsAction, ETriggerEvent::Completed, this,
				&ATestSpawnTroops::OnSpawnTroop);
			return true;
		}
		else {
			UE_LOG(TestSpawnTroops, Warning, TEXT("No setting Input Action."));
		}
	}
	UE_LOG(TestSpawnTroops, Warning, TEXT("BindEnchancedInputAction error."));
	return false;
}

bool ATestSpawnTroops::GetGameInstance()
{
	UWorld* world = GetWorld();
	if (world) {
		pGI = Cast<UGridDataGameInstance>(world->GetGameInstance());
		if (pGI) {
			return true;
		}
	}
	UE_LOG(TestSpawnTroops, Warning, TEXT("GetGameInstance Error!"));
	return false;
}

bool ATestSpawnTroops::GetGameGridGenerator()
{
	UWorld* World = GetWorld();
	TArray<AActor*> Actors;
	if (World) {
		UGameplayStatics::GetAllActorsOfClass(World, AGameGridGenerator::StaticClass(), Actors);
		if (Actors.Num() == 1) {
			pGG = Cast<AGameGridGenerator>(Actors[0]);
			return true;
		}
	}
	UE_LOG(TestSpawnTroops, Warning, TEXT("GetGameGridGenerator Error!"));
	return false;
}

bool ATestSpawnTroops::GetTerrainInput()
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
	UE_LOG(TestSpawnTroops, Warning, TEXT("GetTerrainInput Error!"));
	return false;
}

void ATestSpawnTroops::OnSpawnTroop(const FInputActionValue& Value)
{
	if (pGG && pGG->IsLoadingCompleted()) {
		FVector MousePos = pTI->GetMousePosition();
		FVector2D Pos2D(MousePos.X, MousePos.Y);
		SpawnTroopAt(Pos2D);
	}
}

void ATestSpawnTroops::SpawnTroopAt(const FVector2D& MousePos)
{
	Hex hex = Hex::PosToHex(MousePos, pGI->GameGridParam.TileSize);
	if (TroopClass && pGG)
	{
		ATroopBase* Troop = Cast<ATroopBase>(GetWorld()->SpawnActor(TroopClass));
		FVector TroopPos;
		if (pGG->GetSpawnTroopHexPos(hex, Troop->GetTroopAttributes()->MapSize, TroopPos))
		{
			Troop->SetActorLocation(TroopPos);
			Troop->SetOGGIndex(pGG->GetHexIndex(hex));

			FVector Forward = Troop->GetActorForwardVector();
			FVector HexNormal;
			pGG->GetSpawnTroopHexNormal(hex, HexNormal);
			FRotator NewRot = UKismetMathLibrary::MakeRotFromZX(HexNormal, Forward);
			Troop->SetActorRotation(NewRot);
			AddTroopQueue(Troop, hex);
		}
		else {
			Troop->Destroy();
		}
	}
}

void ATestSpawnTroops::AddTroopQueue(ATroopBase* pTroop, Hex& hex)
{
	if (pGG)
	{
		if (CurrentSpawnedSize < SpawnedMaxSize)
		{
			CurrentSpawnedSize++;
		}
		else
		{
			TObjectPtr<ATroopBase> Removed;
			if (SpawnedTroops.Dequeue(Removed))
			{
				pGG->RemoveTroopBlocks(Removed->GetOGGIndex(), Removed->GetTroopAttributes()->MapSize);
				//pGG->ResetOutSideAffectedTroopBlocks(Removed->GetOGGIndex(), Removed->GetTroopAttributes()->MapSize);
				Removed->Destroy();
			}
		}

		int32 TroopIndex = pGG->GetHexIndex(hex);
		SpawnedTroops.Enqueue(pTroop);
		pGG->AddTroopBlocks(TroopIndex, pTroop->GetTroopAttributes()->MapSize);
		//pGG->AddOutSideTroopBlocks(hex, pTroop->GetTroopAttributes()->MapSize);
	}
	
}

// Called when the game starts or when spawned
void ATestSpawnTroops::BeginPlay()
{
	Super::BeginPlay();
	
	if (!GetGameInstance() || !GetGameGridGenerator() || !GetTerrainInput() ||
		!EnablePlayer() || !BindEnchancedInputAction()) {
		UE_LOG(TestSpawnTroops, Warning, TEXT("ATestSpawnTroops::BeginPlay() Error!"));
	}

}

// Called every frame
void ATestSpawnTroops::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

