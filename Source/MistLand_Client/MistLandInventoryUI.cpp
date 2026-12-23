#include "MistLandInventoryUI.h"
#include "Components/VerticalBox.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"

void UMistLandInventoryUI::NativeConstruct()
{
	Super::NativeConstruct();
	if (CloseButton)
	{
		CloseButton->OnClicked.AddDynamic(this, &UMistLandInventoryUI::OnCloseClicked);
	}
}

void UMistLandInventoryUI::SetInventory(UMistLandInventoryComponent* InInventory)
{
	Inventory = InInventory;
	Refresh();
}

void UMistLandInventoryUI::Refresh()
{
	if (!Inventory || !ItemList) return;

	ItemList->ClearChildren();

	if (GoldText)
	{
		GoldText->SetText(FText::FromString(FString::Printf(TEXT("Gold: %lld | Coin: %lld"), Inventory->Gold, Inventory->Coin)));
	}

	for (int32 i = 0; i < Inventory->BagSlots.Num(); ++i)
	{
		const FInventoryItem& Item = Inventory->BagSlots[i];
		if (Item.IsValid())
		{
			AddItemButton(i, Item);
		}
	}
}

void UMistLandInventoryUI::AddItemButton(int32 SlotIndex, const FInventoryItem& Item)
{
	UButton* Btn = NewObject<UButton>(this);
	UTextBlock* Label = NewObject<UTextBlock>(this);

	FString BindStr = Item.bBind ? TEXT(" [B]") : TEXT("");
	Label->SetText(FText::FromString(FString::Printf(TEXT("[%d] Item %d x%d%s"), SlotIndex, Item.ItemId, Item.Count, *BindStr)));
	Btn->AddChild(Label);

	ItemList->AddChild(Btn);
}

void UMistLandInventoryUI::OnCloseClicked()
{
	RemoveFromParent();
}
