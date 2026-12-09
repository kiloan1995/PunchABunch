// Copyright Punch A Bunch.
#include "Core/PABTypes.h"

namespace PAB
{
	FLinearColor GetHouseColor(int32 Index)
	{
		static const FLinearColor Colors[NumHouses] = {
			FLinearColor(0.95f, 0.12f, 0.08f), // Ember
			FLinearColor(0.05f, 0.35f, 1.00f), // Tide
			FLinearColor(0.15f, 0.80f, 0.10f), // Moss
			FLinearColor(1.00f, 0.75f, 0.02f), // Honey
			FLinearColor(0.55f, 0.12f, 0.90f), // Plum
			FLinearColor(1.00f, 0.35f, 0.60f), // Peach
			FLinearColor(0.02f, 0.85f, 0.80f), // Mint
			FLinearColor(1.00f, 0.45f, 0.02f), // Pumpkin
		};
		return Colors[FMath::Abs(Index) % NumHouses];
	}

	FString GetHouseName(int32 Index)
	{
		static const TCHAR* Names[NumHouses] = {
			TEXT("Ember"), TEXT("Tide"), TEXT("Moss"), TEXT("Honey"),
			TEXT("Plum"), TEXT("Peach"), TEXT("Mint"), TEXT("Pumpkin") };
		return Names[FMath::Abs(Index) % NumHouses];
	}

	FString GetGadgetName(EPABGadget Gadget)
	{
		switch (Gadget)
		{
		case EPABGadget::Magnet: return TEXT("Lodestone Charm");
		case EPABGadget::Glove:  return TEXT("Bonk Glove");
		case EPABGadget::Lance:  return TEXT("Unicorn Lance");
		default:                 return TEXT("?");
		}
	}

	FString GetGadgetHint(EPABGadget Gadget)
	{
		switch (Gadget)
		{
		case EPABGadget::Magnet: return TEXT("LMB hold: Pull    RMB: Push wave");
		case EPABGadget::Glove:  return TEXT("LMB: Jab    RMB hold: Charge haymaker");
		case EPABGadget::Lance:  return TEXT("LMB: Thrust    RMB hold: Lower lance (fast, stiff)");
		default:                 return FString();
		}
	}

	FString GetArenaName(EPABArenaTheme Arena)
	{
		return Arena == EPABArenaTheme::Greenhouse ? TEXT("Sunflower Greenhouse") : TEXT("Moonlit Clocktower");
	}

	FString GetRotationName(EPABArenaRotation Rotation)
	{
		switch (Rotation)
		{
		case EPABArenaRotation::Alternate:      return TEXT("Alternate arenas");
		case EPABArenaRotation::GreenhouseOnly: return TEXT("Greenhouse only");
		case EPABArenaRotation::ClocktowerOnly: return TEXT("Clocktower only");
		default:                                return TEXT("?");
		}
	}
}
