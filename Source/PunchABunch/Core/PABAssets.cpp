// Copyright Punch A Bunch.
#include "Core/PABAssets.h"

#include "Engine/Engine.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogPABAssets, Log, All);

const FPrimaryAssetType UPABAssetLibrary::AssetType(TEXT("PABAssetLibrary"));

const FPABMusicLoop& UPABAssetLibrary::GetMusicLoop(EPABMusicMood Mood) const
{
	switch (Mood)
	{
	case EPABMusicMood::Medium: return MusicMedium;
	case EPABMusicMood::Quick:  return MusicQuick;
	default:                    return MusicCalm;
	}
}

UPABAssetSettings::UPABAssetSettings()
{
	Library = TSoftObjectPtr<UPABAssetLibrary>(FSoftObjectPath(TEXT("/Game/PAB/Data/DA_PAB_Assets.DA_PAB_Assets")));
}

UPABAssetLibrary* UPABAssetSubsystem::LoadLibrary()
{
	// A failed load is not retried: Get() runs in hot paths (every sound, every UI brush).
	static bool bMissing = false;
	if (bMissing)
	{
		return nullptr;
	}
	const TSoftObjectPtr<UPABAssetLibrary>& Soft = GetDefault<UPABAssetSettings>()->Library;
	UPABAssetLibrary* Loaded = Soft.IsNull() ? nullptr : Soft.LoadSynchronous();
	if (!Loaded)
	{
		bMissing = true;
		UE_LOG(LogPABAssets, Error, TEXT("Asset library '%s' is missing: no sounds, materials or UI art. Run Scripts/Content/make_asset_library.py or set it in Project Settings > Punch A Bunch Assets."), *Soft.ToString());
	}
	return Loaded;
}

void UPABAssetSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Library = LoadLibrary();
}

const UPABAssetLibrary* UPABAssetSubsystem::Get()
{
	if (GEngine)
	{
		if (UPABAssetSubsystem* Subsystem = GEngine->GetEngineSubsystem<UPABAssetSubsystem>())
		{
			if (!Subsystem->Library)
			{
				Subsystem->Library = LoadLibrary();
			}
			return Subsystem->Library;
		}
	}
	// Before the engine exists (class default objects built at module load): load directly.
	return LoadLibrary();
}

FString UPABAssetSubsystem::GetMapName(const TSoftObjectPtr<UWorld>& Map)
{
	return Map.IsNull() ? FString() : Map.ToSoftObjectPath().GetLongPackageName();
}
