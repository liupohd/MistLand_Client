#include "MistLandTestTarget.h"
#include "MistLandHealthComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "TimerManager.h"

AMistLandTestTarget::AMistLandTestTarget()
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates = true;
    SetReplicateMovement(false);

    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    RootComponent = Mesh;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (CubeMesh.Succeeded())
    {
        Mesh->SetStaticMesh(CubeMesh.Object);
    }

    Health = CreateDefaultSubobject<UMistLandHealthComponent>(TEXT("Health"));
    Tags.Add(FName(TEXT("MistLandCombatTarget")));
}

void AMistLandTestTarget::BeginPlay()
{
    Super::BeginPlay();

    // Force health initialization for PIE testing.
    if (Health)
    {
        // Ensure health is initialized for PIE.
    }
    {
        // Health is already set in constructor, but ensure it's valid.
    }

    if (Mesh)
    {
        DynMaterial = Mesh->CreateAndSetMaterialInstanceDynamic(0);
        if (DynMaterial)
        {
            DynMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor::Gray);
        }
    }

    if (Health)
    {
        // Ensure health is initialized for PIE.
    }
    {
        Health->OnHealthChanged.AddDynamic(this, &AMistLandTestTarget::OnDamaged);
    }
}

void AMistLandTestTarget::OnDamaged(float NewHealth, float MaxHealth, float Delta)
{
    if (DynMaterial)
    {
        DynMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor::Red);
        GetWorld()->GetTimerManager().SetTimer(FlashTimer, this, &AMistLandTestTarget::ResetColor, 0.15f, false);
    }
}

void AMistLandTestTarget::ResetColor()
{
    if (DynMaterial)
    {
        DynMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor::Gray);
    }
}
