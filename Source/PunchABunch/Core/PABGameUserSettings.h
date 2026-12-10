// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "InputCoreTypes.h"
#include "SceneUtils.h"
#include "PABGameUserSettings.generated.h"

/** Player actions whose key can be remapped in the settings (Controls tab). */
UENUM(BlueprintType)
enum class EPABKeyAction : uint8
{
	Fly,
	Gadget,
	GadgetAlt,
	Scoreboard,
	StartMatch,
	Count UMETA(Hidden),
};

/**
 * One remapped key (stored as (Action=Fly,Key=F): struct fields parse back reliably from the ini). An entry whose
 * action no longer exists (e.g. the removed SparkBurst) loads as Count and is ignored.
 */
USTRUCT()
struct FPABKeyBinding
{
	GENERATED_BODY()

	UPROPERTY() EPABKeyAction Action = EPABKeyAction::Count;
	UPROPERTY() FKey Key;
};

/** Graphics settings come from UGameUserSettings; this adds audio volumes and key bindings. Saved in GameUserSettings.ini. */
UCLASS(Config = GameUserSettings, ConfigDoNotCheckDefaults)
class PUNCHABUNCH_API UPABGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	UPABGameUserSettings(const FObjectInitializer& ObjectInitializer);

	static UPABGameUserSettings* Get();

	/** Frame limit for new installs and "Reset to Defaults". */
	static constexpr float DefaultFrameRateLimit = 60.f;

	virtual void SetToDefaults() override;
	virtual void ApplyNonResolutionSettings() override;

	/**
	 * Drives r.AntiAliasingMethod. MSAA only works with forward shading and this project renders deferred,
	 * so it is never offered (a saved AAM_MSAA falls back to TAA). Defaults to the project setting.
	 */
	UPROPERTY(Config) TEnumAsByte<EAntiAliasingMethod> AntiAliasingMethod = AAM_None;

	/** Returns the method, or TAA when it is unknown or not supported by the deferred renderer (MSAA). */
	static EAntiAliasingMethod SanitizeAntiAliasing(int32 Method);
	/** r.TemporalAA.Upsampling: only used with TAA (TSR always upsamples, the others never do). */
	UPROPERTY(Config) bool bTemporalUpsampling = true;

	UPROPERTY(Config) float MasterVolume = 1.f;
	UPROPERTY(Config) float MusicVolume = 0.6f;
	UPROPERTY(Config) float SfxVolume = 0.9f;

	/** Pushes master volume to the audio device and music volume to the running music track. */
	void ApplyAudio(const UObject* WorldContext) const;

	/** The player's key for an action, or its default. */
	FKey GetKey(EPABKeyAction Action) const;
	static FKey GetDefaultKey(EPABKeyAction Action);
	/**
	 * Binds Key to Action and saves. An action that already used Key gets Action's old key (swap), so no
	 * two actions share a key. Fires OnKeyBindingsChanged.
	 */
	void SetKey(EPABKeyAction Action, const FKey& Key);
	/** Fired when key bindings change (SetKey, SetToDefaults): controllers re-map, help texts update. */
	static FSimpleMulticastDelegate OnKeyBindingsChanged;

	/** Remapped keys; actions not listed use GetDefaultKey. */
	UPROPERTY(Config) TArray<FPABKeyBinding> KeyBindings;

private:
	void StoreKey(EPABKeyAction Action, const FKey& Key);
};
