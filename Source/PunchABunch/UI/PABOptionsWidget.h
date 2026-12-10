// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/PABUIStyle.h"
#include "PABOptionsWidget.generated.h"

class UTextBlock;
class UWidgetSwitcher;

/** Graphics & audio options. Used by the main menu and the in-game pause menu. */
UCLASS()
class PUNCHABUNCH_API UPABOptionsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override;

	/** Called when the player presses Back (settings are already saved). */
	TFunction<void()> OnBack;

	/** Re-read the current settings into the controls (call when showing the screen). */
	void Refresh();

private:
	void Build();
	void ShowTab(int32 Tab);
	void ApplyGraphics();
	void ResetDefaults();
	UWidget* Row(const FString& Label, UWidget* Control);

	UPROPERTY(Transient) TObjectPtr<UWidgetSwitcher> Pages;
	UPROPERTY(Transient) TObjectPtr<UPABButton> TabGraphics;
	UPROPERTY(Transient) TObjectPtr<UPABButton> TabQuality;
	UPROPERTY(Transient) TObjectPtr<UPABButton> TabAudio;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> Status;
	UPROPERTY(Transient) TObjectPtr<UPABSlider> MasterSlider;
	UPROPERTY(Transient) TObjectPtr<UPABSlider> MusicSlider;
	UPROPERTY(Transient) TObjectPtr<UPABSlider> SfxSlider;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> MasterValue;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> MusicValue;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> SfxValue;

	TSharedPtr<FPABSelector> WindowMode;
	TSharedPtr<FPABSelector> Resolution;
	/** Overall preset: Low..Cinematic, or Custom when the groups below differ. */
	TSharedPtr<FPABSelector> Quality;
	TSharedPtr<FPABSelector> MeshQuality;    // view distance scalability group (mesh LOD and draw distances)
	TSharedPtr<FPABSelector> TextureQuality;
	TSharedPtr<FPABSelector> ShadingQuality;
	TSharedPtr<FPABSelector> ShadowQuality;
	TSharedPtr<FPABSelector> AntiAliasing;
	/** TAA upsampling; only enabled while TAA is the selected method. */
	TSharedPtr<FPABSelector> Upsampling;
	void UpdateUpsamplingEnabled();
	/** Sets the preset selector to the common level of the groups, or Custom. */
	void SyncPresetFromGroups();
	TSharedPtr<FPABSelector> VSync;
	TSharedPtr<FPABSelector> FrameLimit;

	TArray<FIntPoint> Resolutions;
	float LastSfxPreview = 0.f;
};
