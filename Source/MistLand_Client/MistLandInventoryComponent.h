#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MistLandInventoryComponent.generated.h"

UENUM(BlueprintType)
enum class EItemTab : uint8
{
	All,
	Equipment,
	Consumable,
	Material
};

USTRUCT(BlueprintType)
struct FInventoryItem
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ItemId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Count = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bBind = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bHasParam = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int64 InvalidTime = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 GoldPrice = 0;

	bool IsValid() const { return ItemId > 0 && Count > 0; }
	bool IsEmpty() const { return !IsValid(); }
};

UCLASS(ClassGroup=(MistLand), meta=(BlueprintSpawnableComponent))
class MISTLAND_CLIENT_API UMistLandInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMistLandInventoryComponent();

	UPROPERTY(Replicated, BlueprintReadOnly, Category="Inventory")
	TArray<FInventoryItem> BagSlots;

	UPROPERTY(Replicated, BlueprintReadOnly, Category="Inventory")
	TArray<FInventoryItem> StorageSlots;

	UPROPERTY(Replicated, BlueprintReadOnly, Category="Inventory")
	TArray<FInventoryItem> EquipmentSlots;

	UPROPERTY(Replicated, BlueprintReadOnly, Category="Inventory")
	int64 Gold = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category="Inventory")
	int64 GoldBind = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category="Inventory")
	int64 Coin = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category="Inventory")
	int64 CoinBind = 0;

	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool AddToBag(int32 ItemId, int32 Count, bool bBind = false);

	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool RemoveFromBag(int32 SlotIndex, int32 Count);

	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool MoveBagToStorage(int32 BagIndex);

	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool MoveStorageToBag(int32 StorageIndex);

	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool EquipItem(int32 BagIndex, int32 EquipSlot);

	UFUNCTION(BlueprintCallable, Category="Inventory")
	bool UnequipItem(int32 EquipSlot);

	UFUNCTION(BlueprintCallable, Category="Inventory")
	TArray<FInventoryItem> GetItemsByTab(EItemTab Tab) const;

	UFUNCTION(BlueprintCallable, Category="Inventory")
	int32 FindEmptyBagSlot() const;

	UFUNCTION(BlueprintCallable, Category="Inventory")
	int32 FindStackableSlot(int32 ItemId, bool bBind) const;

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

private:
	static constexpr int32 DefaultBagSlots = 100;
	static constexpr int32 DefaultStorageSlots = 20;
	static constexpr int32 EquipmentSlotCount = 11;
	static constexpr int32 MaxSlots = 750;
};
