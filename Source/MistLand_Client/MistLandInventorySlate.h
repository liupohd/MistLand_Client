#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "MistLandInventoryComponent.h"

class SMistLandInventory : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMistLandInventory) {}
		SLATE_ARGUMENT(UMistLandInventoryComponent*, Inventory)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void Refresh();

private:
	UMistLandInventoryComponent* Inventory = nullptr;
	TSharedPtr<class SVerticalBox> ItemList;
	TSharedPtr<class STextBlock> GoldText;

	FReply OnCloseClicked();
	void RebuildList();
};
