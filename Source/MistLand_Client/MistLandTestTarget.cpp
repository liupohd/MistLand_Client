#include "MistLandTestTarget.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

AMistLandTestTarget::AMistLandTestTarget()
{
    PrimaryActorTick.bCanEverTick = false;

    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    RootComponent = Mesh;

    // Use the engine cube as a simple visual.
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (CubeMesh.Succeeded())
    {
        Mesh->SetStaticMesh(CubeMesh.Object);
    }

    // Tag required for the combat lock system.
    Tags.Add(FName(TEXT("MistLandCombatTarget")));
}

void AMistLandTestTarget::BeginPlay()
{
    Super::BeginPlay();
}
