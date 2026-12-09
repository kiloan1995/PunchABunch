// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "PABTypes.generated.h"

/** Trace channel used to detect whether a rider hovers above solid arena floor. */
#define ECC_ArenaFloor ECC_GameTraceChannel1

UENUM(BlueprintType)
enum class EPABGadget : uint8
{
	Magnet,
	Glove,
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

UENUM(BlueprintType)
enum class EPABArenaRotation : uint8
{
	Alternate,
	GreenhouseOnly,
	ClocktowerOnly
};

/** Host-chosen match rules, set in the lobby and carried across arena travel by the GameInstance. */
USTRUCT(BlueprintType)
struct FPABMatchSettings
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite) int32 RoundsToWin = 3;
	UPROPERTY(BlueprintReadWrite) int32 LivesPerRound = 3;
	UPROPERTY(BlueprintReadWrite) EPABArenaTheme FirstArena = EPABArenaTheme::Greenhouse;
	UPROPERTY(BlueprintReadWrite) EPABArenaRotation Rotation = EPABArenaRotation::Alternate;
};

namespace PAB
{
	PUNCHABUNCH_API FString GetArenaName(EPABArenaTheme Arena);
	PUNCHABUNCH_API FString GetRotationName(EPABArenaRotation Rotation);
	PUNCHABUNCH_API FLinearColor GetHouseColor(int32 Index);
	PUNCHABUNCH_API FString GetHouseName(int32 Index);
	PUNCHABUNCH_API FString GetGadgetName(EPABGadget Gadget);
	PUNCHABUNCH_API FString GetGadgetHint(EPABGadget Gadget);
	constexpr int32 NumHouses = 8;
}
