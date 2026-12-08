// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PABBurstActor.generated.h"

class UPABParticles;

/** Fire-and-forget local glowing burst (poofs, sparks, confetti). Not replicated. */
UCLASS(NotPlaceable)
class PUNCHABUNCH_API APABBurstActor : public AActor
{
	GENERATED_BODY()

public:
	APABBurstActor();

	/** Spawn a burst locally. Colors cycle through the given list (confetti if several). */
	static void Spawn(UWorld* World, const FVector& Location, const TArray<FLinearColor>& Colors, int32 CountPerColor = 14,
		float Speed = 500.f, float Size = 18.f, float Life = 0.8f, float Gravity = -300.f);

private:
	UPROPERTY() TArray<TObjectPtr<UPABParticles>> Emitters;
};
