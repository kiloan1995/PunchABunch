// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "PABAudio.generated.h"

class USoundBase;

UENUM(BlueprintType)
enum class EPABSfx : uint8
{
	Click,
	Hover,
	Boost,
	Jab,
	Haymaker,
	Hit,
	Poof,
	Push,
	Thrust,
	Clash,
	Portal,
	Prick,
	Boing,
	Countdown,
	Go,
	RoundWin,
	Ready,
	Ignite,
	Sizzle,
	Explosion,
	MAX UMETA(Hidden)
};

/**
 * Sound effects are fire-and-forget 2D sounds scaled by the SFX volume setting.
 * The sound for each effect comes from the asset library (UPABAssetLibrary::Sfx, see Core/PABAssets.h).
 * Effects without a sound are simply silent. Music lives in FX/PABMusic.h.
 */
namespace PABAudio
{
	PUNCHABUNCH_API void Play(const UObject* WorldContext, EPABSfx Sfx, float Volume = 1.f, float PitchJitter = 0.06f);
}
