#include "Gimmick/RailwayGimmick.h"
#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ARailwayGimmick::ARailwayGimmick()
{
    TrainRoot = CreateDefaultSubobject<USceneComponent>(TEXT("TrainRoot"));
    TrainRoot->SetupAttachment(RootComponent);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere"));
    auto Material = [](const TCHAR* Name)
    {
        ConstructorHelpers::FObjectFinder<UMaterialInterface> Asset(*(FString(TEXT("/Game/Streets/MI_")) + Name));
        return Asset.Object.Get();
    };
    auto Group = [this](const TCHAR* Name, USceneComponent* Parent, UStaticMesh* Mesh, UMaterialInterface* Surface)
    {
        auto* Parts = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
        Parts->SetupAttachment(Parent);
        Parts->SetStaticMesh(Mesh);
        Parts->SetMaterial(0, Surface);
        Parts->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Parts->SetGenerateOverlapEvents(false);
        Parts->SetCanEverAffectNavigation(false);
        return Parts;
    };
    Yellow = Material(TEXT("Gold"));
    Red = Material(TEXT("Red"));
    Steel = Group(TEXT("RailsAndPosts"), RootComponent, Cube.Object, Material(TEXT("Iron")));
    Wood = Group(TEXT("Sleepers"), RootComponent, Cube.Object, Material(TEXT("Bark")));
    Paint = Group(TEXT("CoachBodies"), TrainRoot, Cube.Object, Red);
    Trim = Group(TEXT("RoofsAndStripes"), TrainRoot, Cube.Object, Material(TEXT("Ivory")));
    Glass = Group(TEXT("Windows"), TrainRoot, Cube.Object, Material(TEXT("Glass")));
    Wheels = Group(TEXT("Wheels"), TrainRoot, Cylinder.Object, Material(TEXT("Trim")));
    Lenses = Group(TEXT("SignalLenses"), RootComponent, Sphere.Object, Yellow);
    for (int32 Side : {-1, 1})
    {
        auto* Light = CreateDefaultSubobject<UPointLightComponent>(Side < 0 ? TEXT("SignalLeft") : TEXT("SignalRight"));
        Light->SetupAttachment(RootComponent);
        Light->SetRelativeLocation(FVector(-490, Side*720, 350));
        Light->SetIntensity(45000.f);
        Light->SetAttenuationRadius(480.f);
        Light->SetCastShadows(false);
        Lights.Add(Light);
    }
    Bell = CreateDefaultSubobject<UAudioComponent>(TEXT("WarningBell"));
    Bell->SetupAttachment(RootComponent);
    Bell->bAutoActivate = false;
    Bell->bOverrideAttenuation = true;
    Bell->AttenuationOverrides.AttenuationShapeExtents = FVector(1200,0,0);
    Bell->AttenuationOverrides.FalloffDistance = 5800.f;
}

void ARailwayGimmick::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    for (auto* Group : {Steel.Get(), Wood.Get(), Paint.Get(), Trim.Get(), Glass.Get(), Wheels.Get(), Lenses.Get()})
        Group->ClearInstances();
    auto Part = [](UInstancedStaticMeshComponent* Group, FVector Center, FVector Dimensions,
                   FRotator Rotation = FRotator::ZeroRotator)
    {
        Group->AddInstance(FTransform(Rotation, Center, Dimensions / 100.0));
    };
    for (int32 Side : {-1,1})
    {
        Part(Steel, {Side*95.,0,10}, {15,TrackLength,12});
        Part(Steel, {-390,Side*720.,180}, {20,20,360});
        Part(Steel, {-390,Side*720.,350}, {45,130,130});
        Part(Lenses, {-420,Side*720.,350}, {54,94,94});
    }
    for (float Y = -TrackLength/2+50; Y < TrackLength/2; Y += 100)
        Part(Wood, {0,Y,5}, {295,28,5});

    const double Car = TrainLength / 4.;
    for (int32 I = 0; I < 4; ++I)
    {
        const double Y = TrainLength/2 - (I + 0.5)*Car;
        Part(Paint, {0,Y,193}, {300,Car-32,262});
        Part(Trim, {0,Y,331}, {308,Car-24,16});
        Part(Trim, {0,Y,165}, {304,Car-30,28});
        if (I == 0) Part(Glass, {0,Y+Car/2-14,254}, {265,10,92});
        for (int32 Side : {-1,1})
        {
            const double X = Side*150.;
            for (int32 J = -2; J <= 2; ++J)
                Part(Glass, {X,Y+J*Car*.17,249}, {8,Car*.13,90});
            for (int32 Axle : {-1,1})
                Part(Wheels, {X*.85,Y+Axle*Car*.32,62}, {94,94,26}, FRotator(90,0,0));
        }
    }
}

void ARailwayGimmick::OnActivationChanged()
{
    Bell->Stop();
    LastPulse = INDEX_NONE;
    Phase = ERailwayPhase::Safe;
    Elapsed = bRandomStartTime ? FMath::FRand() * SafeDuration : 0;
    TrainRoot->SetVisibility(false, true);
    Lenses->SetVisibility(false);
    for (UPointLightComponent* Light : Lights) Light->SetVisibility(false);
}

void ARailwayGimmick::UpdateGimmick(float DeltaSeconds)
{
    const double Safe = FMath::Max(SafeDuration, 0.1f);
    const double Warning = FMath::Max(WarningDuration, 0.1f);
    const double Distance = TrackLength + TrainLength;
    const double PassTime = Distance / FMath::Max(TrainSpeed, 1.f);
    Elapsed = FMath::Fmod(Elapsed + DeltaSeconds, Safe + Warning + PassTime);
    const double PassingTime = Elapsed - Safe - Warning;
    const ERailwayPhase Next = Elapsed < Safe ? ERailwayPhase::Safe :
        PassingTime < 0 ? ERailwayPhase::Warning : ERailwayPhase::Passing;
    const bool bPassing = Next == ERailwayPhase::Passing;
    if (bPassing)
        TrainRoot->SetRelativeLocation(FVector(0, Distance * (PassingTime / PassTime - 0.5), 0));
    if (Next != Phase)
    {
        Phase = Next;
        LastPulse = INDEX_NONE;
        TrainRoot->SetVisibility(bPassing, true);
        Lenses->SetMaterial(0, bPassing ? Red : Yellow);
        for (UPointLightComponent* Light : Lights)
            Light->SetLightColor(bPassing ? FLinearColor::Red : FLinearColor::Yellow);
        if (Phase != ERailwayPhase::Warning) Bell->Stop();
    }
    const int32 Pulse = FMath::FloorToInt((Elapsed - Safe) * 4.0);
    const bool bOn = bPassing || (Phase == ERailwayPhase::Warning && Pulse % 2 == 0);
    if (Phase == ERailwayPhase::Warning && bOn && Pulse != LastPulse && Bell->Sound)
        Bell->Play();
    LastPulse = Pulse;
    Lenses->SetVisibility(bOn);
    for (UPointLightComponent* Light : Lights) Light->SetVisibility(bOn);
}
