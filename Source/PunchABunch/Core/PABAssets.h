// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/DeveloperSettings.h"
#include "FX/PABAudio.h"
#include "FX/PABMusic.h"
#include "Subsystems/EngineSubsystem.h"
#include "PABAssets.generated.h"

class UPABDialogWidget;
class UPABHUDWidget;
class UPABLoadingScreenWidget;
class UPABLobbyWidget;
class UPABMainMenuWidget;
class UPABOptionsWidget;
class UMaterialInterface;
class USoundBase;
class UStaticMesh;
class UTexture2D;
class UWorld;

/** One playable arena map. */
USTRUCT(BlueprintType)
struct FPABArenaEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena")
	TSoftObjectPtr<UWorld> Map;

	/** Name shown in the lobby. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena")
	FString Name;

	/** 16:9 preview for the lobby's arena card. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena")
	TObjectPtr<UTexture2D> Thumbnail;
};

/**
 * Every asset the code uses, in one place. Code never loads assets by path: it asks
 * UPABAssetSubsystem::Get() for them. Packaging cooks this asset (Asset Manager rule in DefaultGame.ini)
 * and, through it, everything it references, and nothing else that code would need.
 * Assets are hard references (always loaded); maps are soft references (loaded by travel, still cooked).
 *
 * Lives at /Game/PAB/Data/DA_PAB_Assets; Scripts/Content/make_asset_library.py (re)fills it.
 */
UCLASS(BlueprintType)
class PUNCHABUNCH_API UPABAssetLibrary : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	static const FPrimaryAssetType AssetType;
	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(AssetType, GetFName()); }

	// ---- Maps
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Maps")
	TSoftObjectPtr<UWorld> MenuMap;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Maps")
	TSoftObjectPtr<UWorld> LobbyMap;

	/** Arenas in lobby order. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Maps")
	TArray<FPABArenaEntry> Arenas;

	// ---- Audio
	/** Sound per effect. Effects without one are silent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TMap<EPABSfx, TObjectPtr<USoundBase>> Sfx;

	/** Main menu, lobby and scoreboards. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Music")
	FPABMusicLoop MusicCalm;

	/** Regular play. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Music")
	FPABMusicLoop MusicMedium;

	/** Action moments. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Music")
	FPABMusicLoop MusicQuick;

	// ---- Visuals (FX/PABVisuals)
	/** Lit toon surface with Color / Emissive parameters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UMaterialInterface> ToonMaterial;

	/** Unlit glow with Color / Emissive parameters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UMaterialInterface> GlowMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UStaticMesh> SphereMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UStaticMesh> CylinderMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UStaticMesh> ConeMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UStaticMesh> CubeMesh;

	// ---- UI (the look of every screen lives in these Widget Blueprints, under /Game/PAB/UI/Widgets)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UPABMainMenuWidget> MainMenuWidget;

	/** Lobby screen of the host (rules, Start) and of the guests (Ready); the lobby controller opens the one for its role. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UPABLobbyWidget> LobbyHostWidget;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UPABLobbyWidget> LobbyClientWidget;

	/** Settings menu, shared by the main menu, the lobby and the pause menu. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UPABOptionsWidget> OptionsWidget;

	/** Info dialog (title, message, OK) shown over every menu. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UPABDialogWidget> DialogWidget;

	/** In-game HUD; its PauseMenuClass is the pause menu. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UPABHUDWidget> HUDWidget;

	/** Loading screen shown during every map travel (UPABLoadingScreenSubsystem). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UPABLoadingScreenWidget> LoadingScreenWidget;

	const FPABMusicLoop& GetMusicLoop(EPABMusicMood Mood) const;
};

/** Project Settings > Game > Punch A Bunch Assets: which asset library the game uses. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Punch A Bunch Assets"))
class PUNCHABUNCH_API UPABAssetSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPABAssetSettings();
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	UPROPERTY(Config, EditAnywhere, Category = "Assets")
	TSoftObjectPtr<UPABAssetLibrary> Library;
};

/**
 * Holds the asset library for the whole program run (editor and game), so its assets stay loaded.
 * Get() works anywhere, also in actor constructors that run before the engine exists.
 */
UCLASS()
class PUNCHABUNCH_API UPABAssetSubsystem : public UEngineSubsystem
{
	GENERATED_BODY()

public:
	/** The asset library, or null (logged) if it is missing. */
	static const UPABAssetLibrary* Get();

	/** Long package name of a map, e.g. /Game/PAB/Maps/L_Lobby. Empty if unset. */
	static FString GetMapName(const TSoftObjectPtr<UWorld>& Map);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

private:
	static UPABAssetLibrary* LoadLibrary();

	UPROPERTY(Transient)
	TObjectPtr<UPABAssetLibrary> Library;
};
