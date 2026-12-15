#include "MistLandHealthComponent.h"
#include "Net/UnrealNetwork.h"

UMistLandHealthComponent::UMistLandHealthComponent()
{
    SetIsReplicatedByDefault(true);
    PrimaryComponentTick.bCanEverTick = false;
    CurrentHealth = MaxHealth;
}

void UMistLandHealthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UMistLandHealthComponent, CurrentHealth);
}

float UMistLandHealthComponent::ApplyDamage(float Amount, AActor* DamageCauser)
{
    if (Amount <= 0.0f || CurrentHealth <= 0.0f)
    {
        return 0.0f;
    }

    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return 0.0f;
    }

    const float Previous = CurrentHealth;
    CurrentHealth = FMath::Max(0.0f, CurrentHealth - Amount);
    const float Dealt = Previous - CurrentHealth;

    OnHealthChanged.Broadcast(CurrentHealth, MaxHealth, -Dealt);

    if (CurrentHealth <= 0.0f && Previous > 0.0f)
    {
        OnDeath.Broadcast();
    }

    return Dealt;
}

void UMistLandHealthComponent::OnRep_CurrentHealth(float PreviousHealth)
{
    const float Delta = CurrentHealth - PreviousHealth;
    OnHealthChanged.Broadcast(CurrentHealth, MaxHealth, Delta);

    if (CurrentHealth <= 0.0f && PreviousHealth > 0.0f)
    {
        OnDeath.Broadcast();
    }
}
