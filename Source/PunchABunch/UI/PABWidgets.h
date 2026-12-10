// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/PABGameUserSettings.h"
#include "Framework/Commands/InputChord.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "PABWidgets.generated.h"

class UButton;
class UInputKeySelector;
class UImage;
class UProgressBar;
class USizeBox;
class USlider;
class UTextBlock;
class UTexture2D;
class UWidgetAnimation;

/**
 * Reusable UI parts. The look of each part lives in its Widget Blueprint under /Game/PAB/UI/Widgets
 * (WBP_PAB_Button, WBP_PAB_IconButton, WBP_PAB_ArrowLeft/Right, WBP_PAB_Tab, WBP_PAB_HoldButton,
 * WBP_PAB_Slider, WBP_PAB_Selector, WBP_PAB_Plaque). These classes hold only the behaviour: they fill the
 * designer's named widgets (BindWidget) and apply the per-instance properties (caption, icon, kind).
 */

/** Which of a button's two looks to show. Caption buttons: Primary = violet/gold, Secondary = plum/bronze. Tabs: Primary = selected. */
UENUM(BlueprintType)
enum class EPABButtonKind : uint8
{
	Primary,
	Secondary,
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPABButtonClickedSignature);
DECLARE_MULTICAST_DELEGATE(FPABButtonClickedNative);

/**
 * Button with a caption, an optional icon, two looks (Kind) and the click / hover sounds.
 * Designer widgets: Button (required); Label, IconImage, IconBalance, NubLeft, NubRight, SparkleLeft,
 * SparkleRight, Progress (optional). Animations: Twinkle (optional, loops while sparkles are shown).
 */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABButton : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Text on the button (Label). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Button")
	FText Caption;

	/** Caption size; 0 keeps the size designed on Label. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Button", meta = (ClampMin = 0))
	int32 FontSize = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Button")
	EPABButtonKind Kind = EPABButtonKind::Secondary;

	/** Icon left of the caption (IconImage). None hides it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Button")
	TObjectPtr<UTexture2D> Icon;

	/** Icon edge length; IconBalance gets the same width so the caption stays centred. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Button", meta = (ClampMin = 0))
	float IconSize = 40.f;

	/** Twinkling sparkles on the button's tips (hero buttons). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Button")
	bool bSparkles = false;

	/** The two looks. Set them in the button Blueprint's Class Defaults; left empty on a placed instance, the class's look is used. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Button|Look")
	FButtonStyle PrimaryStyle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Button|Look")
	FButtonStyle SecondaryStyle;

	/** Side nubs per look (left, right). Left empty, the nubs keep the brush set in the designer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Button|Look")
	FSlateBrush PrimaryNubLeft;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Button|Look")
	FSlateBrush PrimaryNubRight;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Button|Look")
	FSlateBrush SecondaryNubLeft;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Button|Look")
	FSlateBrush SecondaryNubRight;

	UPROPERTY(BlueprintAssignable, Category = "PAB Button")
	FPABButtonClickedSignature OnClicked;

	/** Same as OnClicked, for code (lambdas). */
	FPABButtonClickedNative OnClickedNative;

	UFUNCTION(BlueprintCallable, Category = "PAB Button")
	void SetCaption(const FText& InCaption);
	void SetCaption(const FString& InCaption) { SetCaption(FText::FromString(InCaption)); }

	UFUNCTION(BlueprintCallable, Category = "PAB Button")
	void SetKind(EPABButtonKind InKind);

	UFUNCTION(BlueprintCallable, Category = "PAB Button")
	void SetButtonEnabled(bool bEnabled);

	/** Fill of the Progress bar (hold-to-confirm buttons). */
	UFUNCTION(BlueprintCallable, Category = "PAB Button")
	void SetProgress(float Percent);

	UFUNCTION(BlueprintPure, Category = "PAB Button")
	bool IsPressed() const;

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

	UPROPERTY(BlueprintReadOnly, Category = "PAB Button", meta = (BindWidget))
	TObjectPtr<UButton> Button;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Button", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Label;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Button", meta = (BindWidgetOptional))
	TObjectPtr<UImage> IconImage;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Button", meta = (BindWidgetOptional))
	TObjectPtr<USizeBox> IconBalance;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Button", meta = (BindWidgetOptional))
	TObjectPtr<UImage> NubLeft;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Button", meta = (BindWidgetOptional))
	TObjectPtr<UImage> NubRight;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Button", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> SparkleLeft;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Button", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> SparkleRight;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Button", meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> Progress;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "PAB Button", meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Twinkle;

private:
	void ApplyLook();
	UFUNCTION() void HandleClicked();
	UFUNCTION() void HandleHovered();
};

DECLARE_MULTICAST_DELEGATE_OneParam(FPABSliderChangedNative, float);

/** Volume slider: invisible slider over a progress bar that shows the fill; optional percent readout. */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABSlider : public UUserWidget
{
	GENERATED_BODY()

public:
	FPABSliderChangedNative OnValueChangedNative;

	/** Sets the value and the fill without notifying. */
	UFUNCTION(BlueprintCallable, Category = "PAB Slider")
	void SetValue(float NewValue);

	UFUNCTION(BlueprintPure, Category = "PAB Slider")
	float GetValue() const;

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(BlueprintReadOnly, Category = "PAB Slider", meta = (BindWidget))
	TObjectPtr<USlider> Slider;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Slider", meta = (BindWidget))
	TObjectPtr<UProgressBar> Fill;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Slider", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ValueText;

private:
	void UpdateReadout(float NewValue);
	UFUNCTION() void HandleChanged(float NewValue);
};

/** "◀ value ▶" picker. Designer widgets: Left, Right (PAB buttons), ValueText; optional ValueBox sized by ValueWidth / ValueHeight. */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABSelector : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Width of the value field (0 keeps the designed size). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Selector", meta = (ClampMin = 0))
	float ValueWidth = 0.f;

	/** Height of the value field (0 keeps the designed size). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Selector", meta = (ClampMin = 0))
	float ValueHeight = 0.f;

	/** Called with the new index after an arrow press changed it locally. */
	TFunction<void(int32)> OnChanged;
	/** If set, arrow presses call this with -1/+1 instead of changing the index (server-driven values). */
	TFunction<void(int32)> OnStep;

	void SetOptions(const TArray<FString>& InOptions, int32 InIndex);
	void SetIndex(int32 NewIndex, bool bNotify = false);
	int32 GetIndex() const { return Index; }
	void SetArrowsEnabled(bool bEnabled);

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeOnInitialized() override;

	UPROPERTY(BlueprintReadOnly, Category = "PAB Selector", meta = (BindWidget))
	TObjectPtr<UPABButton> Left;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Selector", meta = (BindWidget))
	TObjectPtr<UPABButton> Right;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Selector", meta = (BindWidget))
	TObjectPtr<UTextBlock> ValueText;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Selector", meta = (BindWidgetOptional))
	TObjectPtr<USizeBox> ValueBox;

private:
	void Step(int32 Dir);

	TArray<FString> Options;
	int32 Index = 0;
};

/** Winged title plaque. Designer widget: Label. */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABPlaque : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Plaque")
	FText Caption;

	/** Caption size; 0 keeps the size designed on Label. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Plaque", meta = (ClampMin = 0))
	int32 FontSize = 0;

	UFUNCTION(BlueprintCallable, Category = "PAB Plaque")
	void SetCaption(const FText& InCaption);
	void SetCaption(const FString& InCaption) { SetCaption(FText::FromString(InCaption)); }

protected:
	virtual void NativePreConstruct() override;

	UPROPERTY(BlueprintReadOnly, Category = "PAB Plaque", meta = (BindWidget))
	TObjectPtr<UTextBlock> Label;
};

/**
 * One remappable action of the Controls tab (WBP_PAB_KeyBinding): a caption and a key selector. Clicking the
 * selector waits for the next key or mouse button (Escape cancels); the choice is saved at once, and an action
 * that had that key gets this action's old one. Designer widgets: KeySelector; CaptionText (optional).
 */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABKeyBindingRow : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Key Binding")
	EPABKeyAction Action = EPABKeyAction::Fly;

	/** Shown in CaptionText. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Key Binding")
	FText Caption;

	/** Shows the current key. */
	void Refresh();

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, Category = "PAB Key Binding", meta = (BindWidget))
	TObjectPtr<UInputKeySelector> KeySelector;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Key Binding", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CaptionText;

private:
	UFUNCTION() void HandleKeySelected(FInputChord SelectedKey);

	FDelegateHandle BindingsHandle;
	/** Set while the code shows a key on KeySelector (which fires OnKeySelected as well). */
	bool bShowingKey = false;
};
