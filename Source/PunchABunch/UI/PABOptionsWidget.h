// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PABOptionsWidget.generated.h"

class UPABButton;
class UPABSelector;
class UPABSlider;
class UTextBlock;
class UWidgetSwitcher;

/**
 * Graphics & audio settings (WBP_PAB_Options). Used by the main menu, the lobby and the pause menu.
 * The tabs switch the Pages switcher: 0 Video, 1 Quality, 2 Audio, 3 Controls (WBP_PAB_KeyBinding rows).
 */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABOptionsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Called when the player presses Back (settings are already saved). */
	TFunction<void()> OnBack;

	/** Re-read the current settings into the controls (call when showing the screen). */
	void Refresh();

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UWidgetSwitcher> Pages;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABButton> TabVideo;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABButton> TabQuality;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABButton> TabAudio;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABButton> TabControls;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UTextBlock> Status;

	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABSelector> WindowMode;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABSelector> Resolution;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABSelector> VSync;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABSelector> FrameLimit;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABSelector> AntiAliasing;
	/** TAA upsampling; only enabled while TAA is the selected method. */
	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABSelector> Upsampling;

	/** Overall preset: Low..Cinematic, or Custom when the groups below differ. */
	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABSelector> Quality;
	/** View distance and foliage scalability groups (mesh LOD, Nanite detail, draw distances). */
	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABSelector> MeshQuality;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABSelector> TextureQuality;
	/** Shading plus global illumination (Lumen), reflections, post processing and effects groups. */
	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABSelector> ShadingQuality;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABSelector> ShadowQuality;

	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABSlider> MasterVolume;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABSlider> MusicVolume;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABSlider> SfxVolume;

	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABButton> BackButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABButton> ResetButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Options", meta = (BindWidget)) TObjectPtr<UPABButton> ApplyButton;

private:
	void ShowTab(int32 Tab);
	void ApplyGraphics();
	void ResetDefaults();
	void UpdateUpsamplingEnabled();
	/** Sets the preset selector to the common level of the groups, or Custom. */
	void SyncPresetFromGroups();

	TArray<FIntPoint> Resolutions;
	float LastSfxPreview = 0.f;
};
