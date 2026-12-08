// Copyright Punch A Bunch.
#include "FX/PABBurstActor.h"

#include "Engine/World.h"
#include "FX/PABParticles.h"

APABBurstActor::APABBurstActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	InitialLifeSpan = 2.5f;
}

void APABBurstActor::Spawn(UWorld* World, const FVector& Location, const TArray<FLinearColor>& Colors, int32 CountPerColor,
	float Speed, float Size, float Life, float Gravity)
{
	if (!World || World->GetNetMode() == NM_DedicatedServer || Colors.Num() == 0)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	APABBurstActor* Actor = World->SpawnActor<APABBurstActor>(APABBurstActor::StaticClass(), FTransform(Location), Params);
	if (!Actor)
	{
		return;
	}
	Actor->InitialLifeSpan = Life * 1.5f + 0.5f;
	Actor->SetLifeSpan(Actor->InitialLifeSpan);
	for (const FLinearColor& Color : Colors)
	{
		UPABParticles* P = NewObject<UPABParticles>(Actor);
		P->Mode = EPABParticleMode::Stream;
		P->bEmitting = false;
		P->SpawnRate = 0.f;
		P->Color = Color;
		P->GlowStrength = 10.f;
		P->Size = Size;
		P->EndSizeScale = 0.f;
		P->Lifetime = Life;
		P->Velocity = FVector::ZeroVector;
		P->VelocitySpread = Speed * 0.3f;
		P->Acceleration = FVector(0, 0, Gravity);
		P->Extent = FVector(20.f);
		P->MaxParticles = CountPerColor;
		P->SetupAttachment(Actor->GetRootComponent());
		P->RegisterComponent();
		P->Burst(CountPerColor, Speed);
		Actor->Emitters.Add(P);
	}
}
