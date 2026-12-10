// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "PABTypes.generated.h"

/** Trace channel used to detect whether a rider hovers above solid arena floor. */
#define ECC_ArenaFloor ECC_GameTraceChannel1

/** The per-round weapons. Add new ones before MAX (see UPABGadgetComponent). */
UENUM(BlueprintType)
enum class EPABGadget : uint8
{
	Lance,
	MAX UMETA(Hidden)
};

UENUM(BlueprintType)
enum class EPABPhase : uint8
{
	Lobby,
	Countdown,
	Playing,
	RoundEnd,
	MatchEnd
};

UENUM(BlueprintType)
enum class EPABDeathCause : uint8
{
	OutOfBounds,
	Lance,
	Bramble,
	Barrel,
	Other
};

UENUM(BlueprintType)
enum class EPABArenaTheme : uint8
{
	Greenhouse,
	Clocktower
};

/** Host-chosen match rules, set in the lobby and carried across arena travel by the GameInstance. */
USTRUCT(BlueprintType)
struct FPABMatchSettings
{
	GENERATED_BODY()

	/** Rounds in one tournament (not exposed in the lobby; from tuning or -PABRounds=N). */
	UPROPERTY(BlueprintReadWrite) int32 Rounds = 3;
	UPROPERTY(BlueprintReadWrite) int32 LivesPerRound = 3;
	/** Scales broom top speed, acceleration and braking. */
	UPROPERTY(BlueprintReadWrite) float SpeedMultiplier = 1.f;
	/** Index into PAB::GetArenas() played every round, or INDEX_NONE for a random order. */
	UPROPERTY(BlueprintReadWrite) int32 ArenaIndex = INDEX_NONE;
};

/** One playable arena map. */
struct FPABArenaInfo
{
	FString Map;
	FString Name;
	/** 16:9 preview (owned by the asset library), or null. */
	class UTexture2D* Thumbnail = nullptr;
};

namespace PAB
{
	/** Every arena the tournament can visit, from the asset library (UPABAssetLibrary::Arenas). Add new arena maps there. */
	PUNCHABUNCH_API TArray<FPABArenaInfo> GetArenas();
	/** Display name for an arena map path (long package name), empty if unknown. */
	PUNCHABUNCH_API FString GetArenaNameForMap(const FString& Map);
	/** Speed multipliers the lobby offers. */
	PUNCHABUNCH_API const TArray<float>& GetSpeedOptions();
	PUNCHABUNCH_API int32 GetSpeedOptionIndex(float Multiplier);
	PUNCHABUNCH_API FString GetSpeedName(float Multiplier);
	/** "1st", "2nd", ... */
	PUNCHABUNCH_API FString GetPlaceName(int32 Place);
	PUNCHABUNCH_API FLinearColor GetHouseColor(int32 Index);
	PUNCHABUNCH_API FString GetHouseName(int32 Index);
	PUNCHABUNCH_API FString GetGadgetName(EPABGadget Gadget);
	PUNCHABUNCH_API FString GetGadgetHint(EPABGadget Gadget);
	constexpr int32 NumHouses = 10;
}
