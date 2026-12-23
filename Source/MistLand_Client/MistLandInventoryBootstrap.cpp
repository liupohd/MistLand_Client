#include "MistLandInventoryBootstrap.h"
#include "MistLandInventoryToggle.h"
#include "MistLandInventoryComponent.h"
#include "Kismet/GameplayStatics.h"

AMistLandInventoryBootstrap::AMistLandInventoryBootstrap()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AMistLandInventoryBootstrap::BeginPlay()
{
	Super::BeginPlay();

	APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Pawn) return;

	if (!Pawn->FindComponentByClass<UMistLandInventoryComponent>())
	{
		UMistLandInventoryComponent* Inv = NewObject<UMistLandInventoryComponent>(Pawn);
		Inv->RegisterComponent();
		Pawn->AddInstanceComponent(Inv);
	}

	if (!Pawn->FindComponentByClass<UMistLandInventoryToggle>())
	{
		UMistLandInventoryToggle* Toggle = NewObject<UMistLandInventoryToggle>(Pawn);
		Toggle->RegisterComponent();
		Pawn->AddInstanceComponent(Toggle);
	}

	UE_LOG(LogTemp, Log, TEXT("Inventory bootstrap complete. Press I."));
}
