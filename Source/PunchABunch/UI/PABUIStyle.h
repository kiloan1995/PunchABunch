// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "Components/Slider.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "PABUIStyle.generated.h"

class UWidgetTree;
class UTextBlock;
class UBorder;
class UHorizontalBox;
class UPanelWidget;
class UEditableTextBox;

/**
 * Starry-night look shared by all widgets: deep indigo panels with warm gold trim and cream text
 * (matches Artboard/styles_01). Change the palette here to restyle every screen.
 */
namespace PABUI
{
	extern PUNCHABUNCH_API const FLinearColor Parchment;     // panel fill
	extern PUNCHABUNCH_API const FLinearColor ParchmentDark; // panel trim
	extern PUNCHABUNCH_API const FLinearColor Ink;           // body text
	extern PUNCHABUNCH_API const FLinearColor InkSoft;       // secondary text
	extern PUNCHABUNCH_API const FLinearColor Gold;
	extern PUNCHABUNCH_API const FLinearColor WaxRed;
	extern PUNCHABUNCH_API const FLinearColor Night;
	extern PUNCHABUNCH_API const FLinearColor ButtonBlue;
	extern PUNCHABUNCH_API const FLinearColor ButtonGreen;
	extern PUNCHABUNCH_API const FLinearColor ButtonPurple;

	PUNCHABUNCH_API FSlateFontInfo Font(int32 Size, bool bBold = true);
	PUNCHABUNCH_API FSlateBrush RoundedBrush(const FLinearColor& Fill, float Radius, const FLinearColor& Outline = FLinearColor::Transparent, float OutlineWidth = 0.f);
	PUNCHABUNCH_API FButtonStyle ButtonStyle(const FLinearColor& Fill);
	PUNCHABUNCH_API UTextBlock* Text(UWidgetTree* Tree, const FString& Content, int32 Size, const FLinearColor& Color = Ink, bool bShadow = false);
	PUNCHABUNCH_API UBorder* Panel(UWidgetTree* Tree, const FLinearColor& Fill = Parchment, float Radius = 18.f, float Padding = 18.f);
	/** Fixed-size wrapper (0 = unconstrained). */
	PUNCHABUNCH_API UWidget* Sized(UWidgetTree* Tree, UWidget* Content, float Width, float Height = 0.f);
	PUNCHABUNCH_API UWidget* Spacer(UWidgetTree* Tree, float Height);
	/** Dark rounded text field with gold focus ring and cream text. */
	PUNCHABUNCH_API UEditableTextBox* TextField(UWidgetTree* Tree, const FString& InitialText, const FString& Hint);
}

/** Button with a native click callback, click/hover sounds and the shared style. */
UCLASS()
class PUNCHABUNCH_API UPABButton : public UButton
{
	GENERATED_BODY()
public:
	TFunction<void()> OnClickedNative;
	UTextBlock* Label = nullptr;

	static UPABButton* Make(UWidgetTree* Tree, const FString& Caption, int32 FontSize, const FLinearColor& Fill, TFunction<void()> OnClick);
	void SetCaption(const FString& Caption);

	UFUNCTION() void HandleClicked();
	UFUNCTION() void HandleHovered();
};

/** Slider with a native value callback and the shared style. */
UCLASS()
class PUNCHABUNCH_API UPABSlider : public USlider
{
	GENERATED_BODY()
public:
	TFunction<void(float)> OnChangedNative;

	static UPABSlider* Make(UWidgetTree* Tree, float Value, TFunction<void(float)> OnChanged);

	UFUNCTION() void HandleChanged(float NewValue);
};

/** "◀ value ▶" picker made of two small buttons around a label. */
struct PUNCHABUNCH_API FPABSelector
{
	TArray<FString> Options;
	int32 Index = 0;
	TFunction<void(int32)> OnChanged;
	/** If set, arrow presses call this with -1/+1 instead of changing the index locally (server-driven values). */
	TFunction<void(int32)> OnStep;
	UTextBlock* Value = nullptr;
	UPABButton* Left = nullptr;
	UPABButton* Right = nullptr;
	UHorizontalBox* Root = nullptr;

	/** Builds the widgets; the selector must outlive them (keep it in a TSharedPtr). */
	static TSharedRef<FPABSelector> Make(UWidgetTree* Tree, const TArray<FString>& InOptions, int32 InIndex, float ValueWidth, TFunction<void(int32)> InOnChanged);
	void Step(int32 Dir);
	void SetIndex(int32 NewIndex, bool bNotify);
	void SetEnabled(bool bEnabled);
};
