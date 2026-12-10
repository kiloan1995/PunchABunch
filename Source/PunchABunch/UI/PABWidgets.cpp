// Copyright Punch A Bunch.
#include "UI/PABWidgets.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/InputKeySelector.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "FX/PABAudio.h"

namespace
{
	bool HasResource(const FSlateBrush& Brush)
	{
		return Brush.GetResourceObject() != nullptr;
	}

	void SetFontSize(UTextBlock* Text, int32 Size)
	{
		if (Text && Size > 0)
		{
			FSlateFontInfo Font = Text->GetFont();
			Font.Size = Size;
			Text->SetFont(Font);
		}
	}
}

// ------------------------------------------------------------------------------- Button

void UPABButton::NativePreConstruct()
{
	Super::NativePreConstruct();
	if (Label)
	{
		Label->SetText(Caption);
		SetFontSize(Label, FontSize);
	}
	if (IconImage)
	{
		IconImage->SetVisibility(Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (Icon)
		{
			IconImage->SetBrushFromTexture(Icon);
			IconImage->SetDesiredSizeOverride(FVector2D(IconSize, IconSize));
		}
	}
	if (IconBalance)
	{
		IconBalance->SetVisibility(Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		IconBalance->SetWidthOverride(IconSize);
	}
	for (UWidget* Sparkle : { SparkleLeft.Get(), SparkleRight.Get() })
	{
		if (Sparkle)
		{
			Sparkle->SetVisibility(bSparkles ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
	}
	ApplyLook();
}

void UPABButton::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	Button->OnClicked.AddUniqueDynamic(this, &UPABButton::HandleClicked);
	Button->OnHovered.AddUniqueDynamic(this, &UPABButton::HandleHovered);
}

void UPABButton::NativeConstruct()
{
	Super::NativeConstruct();
	if (bSparkles && Twinkle)
	{
		PlayAnimation(Twinkle, 0.f, 0); // 0 = loop forever
	}
}

void UPABButton::ApplyLook()
{
	// A look left empty on an instance means "the Blueprint's look": instances placed in other Widget Blueprints
	// don't reliably inherit the Blueprint's class defaults, so read them from the class default object.
	const UPABButton* Defaults = GetClass()->GetDefaultObject<UPABButton>();
	auto PickStyle = [](const FButtonStyle& Mine, const FButtonStyle& Def) -> const FButtonStyle&
	{
		return HasResource(Mine.Normal) ? Mine : Def;
	};
	auto PickBrush = [](const FSlateBrush& Mine, const FSlateBrush& Def) -> const FSlateBrush&
	{
		return HasResource(Mine) ? Mine : Def;
	};
	const bool bPrimary = Kind == EPABButtonKind::Primary;
	if (Button)
	{
		Button->SetStyle(bPrimary ? PickStyle(PrimaryStyle, Defaults->PrimaryStyle) : PickStyle(SecondaryStyle, Defaults->SecondaryStyle));
	}
	const FSlateBrush& L = bPrimary ? PickBrush(PrimaryNubLeft, Defaults->PrimaryNubLeft) : PickBrush(SecondaryNubLeft, Defaults->SecondaryNubLeft);
	const FSlateBrush& R = bPrimary ? PickBrush(PrimaryNubRight, Defaults->PrimaryNubRight) : PickBrush(SecondaryNubRight, Defaults->SecondaryNubRight);
	if (NubLeft && HasResource(L))
	{
		NubLeft->SetBrush(L);
	}
	if (NubRight && HasResource(R))
	{
		NubRight->SetBrush(R);
	}
}

void UPABButton::SetCaption(const FText& InCaption)
{
	Caption = InCaption;
	if (Label)
	{
		Label->SetText(Caption);
	}
}

void UPABButton::SetKind(EPABButtonKind InKind)
{
	if (Kind != InKind)
	{
		Kind = InKind;
		ApplyLook();
	}
}

void UPABButton::SetButtonEnabled(bool bEnabled)
{
	Button->SetIsEnabled(bEnabled);
}

void UPABButton::SetProgress(float Percent)
{
	if (Progress)
	{
		Progress->SetPercent(Percent);
	}
}

bool UPABButton::IsPressed() const
{
	return Button && Button->IsPressed();
}

void UPABButton::HandleClicked()
{
	PABAudio::Play(this, EPABSfx::Click, 0.8f, 0.03f);
	OnClicked.Broadcast();
	OnClickedNative.Broadcast();
}

void UPABButton::HandleHovered()
{
	if (Button->GetIsEnabled())
	{
		PABAudio::Play(this, EPABSfx::Hover, 0.35f, 0.05f);
	}
}

// ------------------------------------------------------------------------------- Slider

void UPABSlider::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	Slider->OnValueChanged.AddUniqueDynamic(this, &UPABSlider::HandleChanged);
}

void UPABSlider::SetValue(float NewValue)
{
	Slider->SetValue(NewValue); // does not fire OnValueChanged
	UpdateReadout(NewValue);
}

float UPABSlider::GetValue() const
{
	return Slider->GetValue();
}

void UPABSlider::UpdateReadout(float NewValue)
{
	Fill->SetPercent(NewValue);
	if (ValueText)
	{
		ValueText->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(NewValue * 100.f))));
	}
}

void UPABSlider::HandleChanged(float NewValue)
{
	UpdateReadout(NewValue);
	OnValueChangedNative.Broadcast(NewValue);
}

// ------------------------------------------------------------------------------- Selector

void UPABSelector::NativePreConstruct()
{
	Super::NativePreConstruct();
	if (ValueBox)
	{
		if (ValueWidth > 0.f) { ValueBox->SetWidthOverride(ValueWidth); }
		if (ValueHeight > 0.f) { ValueBox->SetHeightOverride(ValueHeight); }
	}
}

void UPABSelector::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	Left->OnClickedNative.AddWeakLambda(this, [this]() { Step(-1); });
	Right->OnClickedNative.AddWeakLambda(this, [this]() { Step(1); });
}

void UPABSelector::SetOptions(const TArray<FString>& InOptions, int32 InIndex)
{
	Options = InOptions;
	Index = -1;
	SetIndex(FMath::Clamp(InIndex, 0, FMath::Max(0, Options.Num() - 1)), false);
}

void UPABSelector::SetIndex(int32 NewIndex, bool bNotify)
{
	if (!Options.IsValidIndex(NewIndex))
	{
		return;
	}
	Index = NewIndex;
	ValueText->SetText(FText::FromString(Options[Index]));
	if (bNotify && OnChanged)
	{
		OnChanged(Index);
	}
}

void UPABSelector::Step(int32 Dir)
{
	if (OnStep)
	{
		OnStep(Dir);
		return;
	}
	if (Options.Num() > 0)
	{
		SetIndex((Index + Dir + Options.Num()) % Options.Num(), true);
	}
}

void UPABSelector::SetArrowsEnabled(bool bEnabled)
{
	Left->SetButtonEnabled(bEnabled);
	Right->SetButtonEnabled(bEnabled);
}

// ------------------------------------------------------------------------------- Plaque

void UPABPlaque::NativePreConstruct()
{
	Super::NativePreConstruct();
	Label->SetText(Caption);
	SetFontSize(Label, FontSize);
}

void UPABPlaque::SetCaption(const FText& InCaption)
{
	Caption = InCaption;
	Label->SetText(Caption);
}

// ------------------------------------------------------------------------------- Key binding

void UPABKeyBindingRow::NativePreConstruct()
{
	Super::NativePreConstruct();
	if (CaptionText)
	{
		CaptionText->SetText(Caption);
	}
	if (IsDesignTime())
	{
		TGuardValue<bool> Guard(bShowingKey, true);
		KeySelector->SetSelectedKey(FInputChord(UPABGameUserSettings::GetDefaultKey(Action)));
	}
}

void UPABKeyBindingRow::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	KeySelector->OnKeySelected.AddUniqueDynamic(this, &UPABKeyBindingRow::HandleKeySelected);
}

void UPABKeyBindingRow::NativeConstruct()
{
	Super::NativeConstruct();
	BindingsHandle = UPABGameUserSettings::OnKeyBindingsChanged.AddUObject(this, &UPABKeyBindingRow::Refresh);
	Refresh();
}

void UPABKeyBindingRow::NativeDestruct()
{
	UPABGameUserSettings::OnKeyBindingsChanged.Remove(BindingsHandle);
	Super::NativeDestruct();
}

void UPABKeyBindingRow::Refresh()
{
	if (const UPABGameUserSettings* S = UPABGameUserSettings::Get())
	{
		// SetSelectedKey fires OnKeySelected too: don't treat showing the key as the player choosing it.
		TGuardValue<bool> Guard(bShowingKey, true);
		KeySelector->SetSelectedKey(FInputChord(S->GetKey(Action)));
	}
}

void UPABKeyBindingRow::HandleKeySelected(FInputChord SelectedKey)
{
	if (bShowingKey)
	{
		return;
	}
	UPABGameUserSettings* S = UPABGameUserSettings::Get();
	const FKey& Key = SelectedKey.Key;
	// Buttons only: no axes (mouse movement, wheel as axis) and not the menu key.
	const bool bUsable = Key.IsValid() && !Key.IsAxis1D() && !Key.IsAxis2D() && !Key.IsAxis3D() && Key != EKeys::Escape;
	if (S && bUsable && Key != S->GetKey(Action))
	{
		PABAudio::Play(this, EPABSfx::Click, 0.8f, 0.03f);
		S->SetKey(Action, Key); // broadcasts: every row (this one too) refreshes
		return;
	}
	Refresh();
}
