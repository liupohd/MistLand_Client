#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MistLandInventoryComponent.h"
#include "MistLandInventoryUI.generated.h"

class UVerticalBox;
class UTextBlock;
class UButton;

UCLASS()
class MISTLAND_CLIENT_API UMistLandInventoryUI : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="Inventory")
	void SetInventory(UMistLandInventoryComponent* InInventory);

	UFUNCTION(BlueprintCallable, Category="Inventory")
	void Refresh();

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta=(BindWidget))
	UVerticalBox* ItemList;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* GoldText;

	UPROPERTY(meta=(BindWidget))
	UButton* CloseButton;

private:
	UPROPERTY()
	UMistLandInventoryComponent* Inventory;

	UFUNCTION()
	void OnCloseClicked();

	void AddItemButton(int32 SlotIndex, const FInventoryItem& Item);
};
