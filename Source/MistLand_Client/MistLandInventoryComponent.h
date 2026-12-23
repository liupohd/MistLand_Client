#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MistLandInventoryComponent.generated.h"

/** Original MistLand item slot. Matches the old ItemGridData structure. */
USTRUCT(BlueprintType)
struct FMistLandItemSlot
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 ItemId = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 Count = 0;

    /** 0 = unbound, 1 = bound. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 Bind = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 HasParam = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int64 InvalidTime = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 GoldPrice = 0;

    bool IsEmpty() const { return ItemId <= 0 || Count <= 0; }
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMistLandInventoryChanged);

/**
 * Inventory matching the original MistLand knapsack layout.
 * Bag: 100 default / 750 max
 * Storage: 20 default / 750 max
 * Equipment: 11 slots
 */
UCLASS(ClassGroup=(MistLand), meta=(BlueprintSpawnableComponent))
class MISTLAND_CLIENT_API UMistLandInventoryComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UMistLandInventoryComponent();

    // --- Bag (backpack) ---
    UFUNCTION(BlueprintCallable, Category = "MistLand|Inventory|Bag")
    bool AddToBag(int32 ItemId, int32 Amount = 1, int32 Bind = 0);

    UFUNCTION(BlueprintCallable, Category = "MistLand|Inventory|Bag")
    bool RemoveFromBag(int32 ItemId, int32 Amount = 1);

    UFUNCTION(BlueprintPure, Category = "MistLand|Inventory|Bag")
    int32 GetBagItemCount(int32 ItemId) const;

    UFUNCTION(BlueprintPure, Category = "MistLand|Inventory|Bag")
    const TArray<FMistLandItemSlot>& GetBag() const { return Bag; }

    // --- Storage (warehouse) ---
    UFUNCTION(BlueprintCallable, Category = "MistLand|Inventory|Storage")
    bool MoveBagToStorage(int32 BagIndex);

    UFUNCTION(BlueprintCallable, Category = "MistLand|Inventory|Storage")
    bool MoveStorageToBag(int32 StorageIndex);

    UFUNCTION(BlueprintPure, Category = "MistLand|Inventory|Storage")
    const TArray<FMistLandItemSlot>& GetStorage() const { return Storage; }

    UPROPERTY(BlueprintAssignable, Category = "MistLand|Inventory")
    FMistLandInventoryChanged OnInventoryChanged;

protected:
    /** Original defaults: bag 100, storage 20. Max 750 each. */
    UPROPERTY(EditDefaultsOnly, Category = "MistLand|Inventory")
    int32 BagMaxSlots = 100;

    UPROPERTY(EditDefaultsOnly, Category = "MistLand|Inventory")
    int32 StorageMaxSlots = 20;

    UPROPERTY(ReplicatedUsing = OnRep_Bag)
    TArray<FMistLandItemSlot> Bag;

    UPROPERTY(ReplicatedUsing = OnRep_Storage)
    TArray<FMistLandItemSlot> Storage;

    UFUNCTION()
    void OnRep_Bag();

    UFUNCTION()
    void OnRep_Storage();

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    int32 FindBagSlot(int32 ItemId, int32 Bind) const;
    int32 FindEmptyBagSlot() const;
    int32 FindEmptyStorageSlot() const;
};
