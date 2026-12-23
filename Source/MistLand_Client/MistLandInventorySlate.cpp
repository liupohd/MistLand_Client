#include "MistLandInventorySlate.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"

void SMistLandInventory::Construct(const FArguments& InArgs)
{
	Inventory = InArgs._Inventory;

	ChildSlot
	[
		SNew(SBorder)
		.Padding(10)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SAssignNew(GoldText, STextBlock)
				.Text(FText::FromString(TEXT("Gold: 0")))
			]
			+ SVerticalBox::Slot().FillHeight(1)
			[
				SAssignNew(ItemList, SVerticalBox)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SButton)
				.Text(FText::FromString(TEXT("Close")))
				.OnClicked(this, &SMistLandInventory::OnCloseClicked)
			]
		]
	];

	Refresh();
}

void SMistLandInventory::Refresh()
{
	if (!Inventory) return;

	if (GoldText.IsValid())
	{
		GoldText->SetText(FText::FromString(FString::Printf(TEXT("Gold: %lld | Coin: %lld"), Inventory->Gold, Inventory->Coin)));
	}

	RebuildList();
}

void SMistLandInventory::RebuildList()
{
	if (!ItemList.IsValid() || !Inventory) return;

	ItemList->ClearChildren();

	for (int32 i = 0; i < Inventory->BagSlots.Num(); ++i)
	{
		const FInventoryItem& Item = Inventory->BagSlots[i];
		if (!Item.IsValid()) continue;

		FString BindStr = Item.bBind ? TEXT(" [B]") : TEXT("");
		FString Text = FString::Printf(TEXT("[%d] Item %d x%d%s"), i, Item.ItemId, Item.Count, *BindStr);

		ItemList->AddSlot().AutoHeight()
		[
			SNew(STextBlock).Text(FText::FromString(Text))
		];
	}
}

FReply SMistLandInventory::OnCloseClicked()
{
	return FReply::Handled();
}
