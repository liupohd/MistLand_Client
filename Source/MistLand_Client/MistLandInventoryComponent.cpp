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
    DOREPLIFETIME(UMistLandInventoryComponent, Bag);
    DOREPLIFETIME(UMistLandInventoryComponent, Storage);
    DOREPLIFETIME(UMistLandInventoryComponent, Equipment);
    DOREPLIFETIME(UMistLandInventoryComponent, Currencies);
}

bool UMistLandInventoryComponent::AddToBag(int32 ItemId, int32 Amount, int32 Bind)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || ItemId <= 0 || Amount <= 0)
    {
        return false;
    }

    // Try to stack into an existing slot with the same bind state.
    const int32 Existing = FindBagSlot(ItemId, Bind);
    if (Existing != INDEX_NONE)
    {
        Bag[Existing].Count += Amount;
        OnInventoryChanged.Broadcast();
        return true;
    }

    // New slot.
    const int32 Empty = FindEmptyBagSlot();
    if (Empty == INDEX_NONE)
    {
        return false;
    }

    FMistLandItemSlot NewSlot;
    NewSlot.ItemId = ItemId;
    NewSlot.Count = Amount;
    NewSlot.Bind = Bind;
    Bag.Add(NewSlot);
    OnInventoryChanged.Broadcast();
    return true;
}

bool UMistLandInventoryComponent::RemoveFromBag(int32 ItemId, int32 Amount)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || ItemId <= 0 || Amount <= 0)
    {
        return false;
    }

    int32 Remaining = Amount;
    for (int32 Index = Bag.Num() - 1; Index >= 0 && Remaining > 0; --Index)
    {
        FMistLandItemSlot& Slot = Bag[Index];
        if (Slot.ItemId == ItemId)
        {
            const int32 Take = FMath::Min(Slot.Count, Remaining);
            Slot.Count -= Take;
            Remaining -= Take;
            if (Slot.Count <= 0)
            {
                Bag.RemoveAt(Index);
            }
        }
    }

    if (Remaining < Amount)
    {
        OnInventoryChanged.Broadcast();
        return Remaining == 0;
    }
    return false;
}

int32 UMistLandInventoryComponent::GetBagItemCount(int32 ItemId) const
{
    int32 Total = 0;
    for (const FMistLandItemSlot& Slot : Bag)
    {
        if (Slot.ItemId == ItemId)
        {
            Total += Slot.Count;
        }
    }
    return Total;
}

bool UMistLandInventoryComponent::MoveBagToStorage(int32 BagIndex)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || !Bag.IsValidIndex(BagIndex))
    {
        return false;
    }
    if (Storage.Num() >= StorageMaxSlots)
    {
        return false;
    }

    Storage.Add(Bag[BagIndex]);
    Bag.RemoveAt(BagIndex);
    OnInventoryChanged.Broadcast();
    return true;
}

bool UMistLandInventoryComponent::MoveStorageToBag(int32 StorageIndex)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || !Storage.IsValidIndex(StorageIndex))
    {
        return false;
    }
    if (Bag.Num() >= BagMaxSlots)
    {
        return false;
    }

    Bag.Add(Storage[StorageIndex]);
    Storage.RemoveAt(StorageIndex);
    OnInventoryChanged.Broadcast();
    return true;
}

bool UMistLandInventoryComponent::EquipItem(int32 BagIndex, int32 EquipSlot)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || !Bag.IsValidIndex(BagIndex) || EquipSlot < 0 || EquipSlot >= 11)
    {
        return false;
    }

    // Ensure equipment array is sized.
    if (Equipment.Num() < 11)
    {
        Equipment.SetNum(11);
    }

    // Swap if slot is occupied.
    FMistLandItemSlot Temp = Equipment[EquipSlot];
    Equipment[EquipSlot] = Bag[BagIndex];
    if (Temp.IsEmpty())
    {
        Bag.RemoveAt(BagIndex);
    }
    else
    {
        Bag[BagIndex] = Temp;
    }
    OnInventoryChanged.Broadcast();
    return true;
}

bool UMistLandInventoryComponent::UnequipItem(int32 EquipSlot)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || EquipSlot < 0 || EquipSlot >= Equipment.Num())
    {
        return false;
    }
    if (Equipment[EquipSlot].IsEmpty() || Bag.Num() >= BagMaxSlots)
    {
        return false;
    }

    Bag.Add(Equipment[EquipSlot]);
    Equipment[EquipSlot] = FMistLandItemSlot();
    OnInventoryChanged.Broadcast();
    return true;
}

void UMistLandInventoryComponent::AddCurrency(int32 Type, int64 Amount)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || Type < 0 || Type > 3 || Amount == 0)
    {
        return;
    }
    if (Currencies.Num() < 4)
    {
        Currencies.SetNum(4);
    }
    Currencies[Type] = FMath::Max(0LL, Currencies[Type] + Amount);
    OnInventoryChanged.Broadcast();
}

int64 UMistLandInventoryComponent::GetCurrency(int32 Type) const
{
    if (Type < 0 || Type >= Currencies.Num())
    {
        return 0;
    }
    return Currencies[Type];
}

void UMistLandInventoryComponent::OnRep_Equipment()
{
    OnInventoryChanged.Broadcast();
}

void UMistLandInventoryComponent::OnRep_Currencies()
{
    OnInventoryChanged.Broadcast();
}

int32 UMistLandInventoryComponent::FindBagSlot(int32 ItemId, int32 Bind) const
{
    for (int32 Index = 0; Index < Bag.Num(); ++Index)
    {
        if (Bag[Index].ItemId == ItemId && Bag[Index].Bind == Bind)
        {
            return Index;
        }
    }
    return INDEX_NONE;
}

int32 UMistLandInventoryComponent::FindEmptyBagSlot() const
{
    return Bag.Num() < BagMaxSlots ? Bag.Num() : INDEX_NONE;
}

int32 UMistLandInventoryComponent::FindEmptyStorageSlot() const
{
    return Storage.Num() < StorageMaxSlots ? Storage.Num() : INDEX_NONE;
}

void UMistLandInventoryComponent::OnRep_Bag()
{
    OnInventoryChanged.Broadcast();
}

void UMistLandInventoryComponent::OnRep_Storage()
{
    OnInventoryChanged.Broadcast();
}
