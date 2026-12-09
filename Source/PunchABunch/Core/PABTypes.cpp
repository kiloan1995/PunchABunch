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

	const TArray<FPABArenaInfo>& GetArenas()
	{
		static const TArray<FPABArenaInfo> Arenas = {
			{ TEXT("/Game/PAB/Maps/L_Greenhouse"), TEXT("Sunflower Greenhouse") },
			{ TEXT("/Game/PAB/Maps/L_Clocktower"), TEXT("Moonlit Clocktower") },
			{ TEXT("/Game/PAB/Maps/L_CastleCourtyard"), TEXT("Castle Courtyard") },
			{ TEXT("/Game/PAB/L_CustomCastle"), TEXT("Floating Ruins") },
		};
		return Arenas;
	}

	FString GetArenaNameForMap(const FString& Map)
	{
		for (const FPABArenaInfo& Arena : GetArenas())
		{
			if (Arena.Map.Equals(Map, ESearchCase::IgnoreCase))
			{
				return Arena.Name;
			}
		}
		return FString();
	}

	const TArray<float>& GetSpeedOptions()
	{
		static const TArray<float> Options = { 0.5f, 0.75f, 1.f, 1.25f, 1.5f, 2.f };
		return Options;
	}

	int32 GetSpeedOptionIndex(float Multiplier)
	{
		const TArray<float>& Options = GetSpeedOptions();
		int32 Best = 0;
		for (int32 i = 1; i < Options.Num(); ++i)
		{
			if (FMath::Abs(Options[i] - Multiplier) < FMath::Abs(Options[Best] - Multiplier))
			{
				Best = i;
			}
		}
		return Best;
	}

	FString GetSpeedName(float Multiplier)
	{
		return FString::Printf(TEXT("%sx"), *FString::SanitizeFloat(Multiplier, 0));
	}

	FString GetPlaceName(int32 Place)
	{
		if (Place <= 0)
		{
			return TEXT("-");
		}
		const int32 Mod100 = Place % 100;
		const TCHAR* Suffix = TEXT("th");
		if (Mod100 < 11 || Mod100 > 13)
		{
			switch (Place % 10)
			{
			case 1: Suffix = TEXT("st"); break;
			case 2: Suffix = TEXT("nd"); break;
			case 3: Suffix = TEXT("rd"); break;
			default: break;
			}
		}
		return FString::Printf(TEXT("%d%s"), Place, Suffix);
	}
}
