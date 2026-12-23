#include "MistLandInventoryComponent.h"
#include "Net/UnrealNetwork.h"

UMistLandInventoryComponent::UMistLandInventoryComponent()
{
    SetIsReplicatedByDefault(true);
    PrimaryComponentTick.bCanEverTick = false;
}

void UMistLandInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UMistLandInventoryComponent, Items);
}

bool UMistLandInventoryComponent::AddItem(FName ItemId, int32 Amount)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || ItemId.IsNone() || Amount <= 0)
    {
        return false;
    }

    // Try to stack into an existing slot.
    for (FMistLandItemStack& Stack : Items)
    {
        if (Stack.ItemId == ItemId)
        {
            Stack.Count += Amount;
            OnInventoryChanged.Broadcast();
            return true;
        }
    }

    // New slot if space available.
    if (Items.Num() >= MaxSlots)
    {
        return false;
    }

    FMistLandItemStack NewStack;
    NewStack.ItemId = ItemId;
    NewStack.Count = Amount;
    Items.Add(NewStack);
    OnInventoryChanged.Broadcast();
    return true;
}

bool UMistLandInventoryComponent::RemoveItem(FName ItemId, int32 Amount)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || ItemId.IsNone() || Amount <= 0)
    {
        return false;
    }

    for (int32 Index = 0; Index < Items.Num(); ++Index)
    {
        FMistLandItemStack& Stack = Items[Index];
        if (Stack.ItemId == ItemId)
        {
            if (Stack.Count < Amount)
            {
                return false;
            }
            Stack.Count -= Amount;
            if (Stack.Count <= 0)
            {
                Items.RemoveAt(Index);
            }
            OnInventoryChanged.Broadcast();
            return true;
        }
    }
    return false;
}

int32 UMistLandInventoryComponent::GetItemCount(FName ItemId) const
{
    for (const FMistLandItemStack& Stack : Items)
    {
        if (Stack.ItemId == ItemId)
        {
            return Stack.Count;
        }
    }
    return 0;
}

void UMistLandInventoryComponent::OnRep_Items()
{
    OnInventoryChanged.Broadcast();
}
