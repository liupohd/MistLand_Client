#include "MistLandTestTarget.h"
#include "MistLandHealthComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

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
}
