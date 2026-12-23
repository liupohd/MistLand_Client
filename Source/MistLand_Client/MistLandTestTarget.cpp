#include "MistLandTestTarget.h"
#include "MistLandHealthComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "TimerManager.h"

AMistLandTestTarget::AMistLandTestTarget()
{
    PrimaryActorTick.bCanEverTick = false;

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

    if (Mesh)
    {
        DynMaterial = Mesh->CreateAndSetMaterialInstanceDynamic(0);
        if (DynMaterial)
        {
            DynMaterial->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor::Gray);
        }
    }

    if (Health)
    {
        Health->OnHealthChanged.AddDynamic(this, &AMistLandTestTarget::OnDamaged);
    }
}

void AMistLandTestTarget::OnDamaged(float NewHealth, float MaxHealth, float Delta)
{
    if (DynMaterial)
    {
        DynMaterial->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor::Red);
        GetWorld()->GetTimerManager().SetTimer(FlashTimer, this, &AMistLandTestTarget::ResetColor, 0.15f, false);
    }
}

void AMistLandTestTarget::ResetColor()
{
    if (DynMaterial)
    {
        DynMaterial->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor::Gray);
    }
}
