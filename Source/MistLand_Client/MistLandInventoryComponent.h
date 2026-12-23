#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MistLandInventoryComponent.generated.h"

USTRUCT(BlueprintType)
struct FMistLandItemStack
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FName ItemId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 Count = 0;

    bool IsEmpty() const { return ItemId.IsNone() || Count <= 0; }
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMistLandInventoryChanged);

UCLASS(ClassGroup=(MistLand), meta=(BlueprintSpawnableComponent))
class MISTLAND_CLIENT_API UMistLandInventoryComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UMistLandInventoryComponent();

    UFUNCTION(BlueprintCallable, Category = "MistLand|Inventory")
    bool AddItem(FName ItemId, int32 Amount = 1);

    UFUNCTION(BlueprintCallable, Category = "MistLand|Inventory")
    bool RemoveItem(FName ItemId, int32 Amount = 1);

    UFUNCTION(BlueprintPure, Category = "MistLand|Inventory")
    int32 GetItemCount(FName ItemId) const;

    UFUNCTION(BlueprintPure, Category = "MistLand|Inventory")
    const TArray<FMistLandItemStack>& GetItems() const { return Items; }

    UPROPERTY(BlueprintAssignable, Category = "MistLand|Inventory")
    FMistLandInventoryChanged OnInventoryChanged;

protected:
    UPROPERTY(EditDefaultsOnly, Category = "MistLand|Inventory")
    int32 MaxSlots = 30;

    UPROPERTY(ReplicatedUsing = OnRep_Items)
    TArray<FMistLandItemStack> Items;

    UFUNCTION()
    void OnRep_Items();

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
