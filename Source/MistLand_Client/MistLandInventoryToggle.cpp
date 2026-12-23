#include "MistLandInventoryToggle.h"
#include "MistLandInventorySlate.h"
#include "MistLandInventoryComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Engine.h"

UMistLandInventoryToggle::UMistLandInventoryToggle()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMistLandInventoryToggle::BeginPlay()
{
	Super::BeginPlay();
	GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UMistLandInventoryToggle::BindKey);
}

void UMistLandInventoryToggle::BindKey()
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn) return;

	APlayerController* PC = Cast<APlayerController>(Pawn->GetController());
	if (!PC || !PC->InputComponent)
	{
		GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UMistLandInventoryToggle::BindKey);
		return;
	}

	PC->InputComponent->BindKey(EKeys::I, IE_Pressed, this, &UMistLandInventoryToggle::Toggle);
	UE_LOG(LogTemp, Log, TEXT("Inventory toggle bound to I"));
}

void UMistLandInventoryToggle::Toggle()
{
	if (bOpen) HideInventory();
	else ShowInventory();
}

void UMistLandInventoryToggle::ShowInventory()
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn) return;

	UMistLandInventoryComponent* Inv = Pawn->FindComponentByClass<UMistLandInventoryComponent>();
	if (!Inv) return;

	bool bHas = false;
	for (const auto& Item : Inv->BagSlots) { if (Item.IsValid()) { bHas = true; break; } }
	if (!bHas)
	{
		Inv->AddToBag(1001, 10);
		Inv->AddToBag(1002, 5, true);
		Inv->Gold = 1000;
	}

	if (!Widget.IsValid())
	{
		Widget = SNew(SMistLandInventory).Inventory(Inv);
	}
	else
	{
		Widget->Refresh();
	}

	if (GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->AddViewportWidgetContent(Widget.ToSharedRef());
	}

	if (APlayerController* PC = Cast<APlayerController>(Pawn->GetController()))
	{
		PC->SetShowMouseCursor(true);
		PC->SetInputMode(FInputModeGameAndUI());
	}

	bOpen = true;
	UE_LOG(LogTemp, Log, TEXT("Inventory opened"));
}

void UMistLandInventoryToggle::HideInventory()
{
	if (Widget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Widget.ToSharedRef());
	}

	if (APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		if (APlayerController* PC = Cast<APlayerController>(Pawn->GetController()))
		{
			PC->SetShowMouseCursor(false);
			PC->SetInputMode(FInputModeGameOnly());
		}
	}

	bOpen = false;
	UE_LOG(LogTemp, Log, TEXT("Inventory closed"));
}
