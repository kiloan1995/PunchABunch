// Copyright Punch A Bunch.
#include "UI/PABUIStyle.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Engine/Font.h"
#include "FX/PABAudio.h"
#include "Styling/CoreStyle.h"

namespace PABUI
{
	const FLinearColor Parchment(0.045f, 0.03f, 0.16f, 0.93f);
	const FLinearColor ParchmentDark(0.95f, 0.68f, 0.22f, 1.f);
	const FLinearColor Ink(1.f, 0.94f, 0.82f, 1.f);
	const FLinearColor InkSoft(0.75f, 0.7f, 0.9f, 1.f);
	const FLinearColor Gold(1.f, 0.78f, 0.15f, 1.f);
	const FLinearColor WaxRed(0.8f, 0.12f, 0.2f, 1.f);
	const FLinearColor Night(0.03f, 0.02f, 0.1f, 0.85f);
	const FLinearColor ButtonBlue(0.12f, 0.22f, 0.75f, 1.f);
	const FLinearColor ButtonGreen(0.1f, 0.5f, 0.25f, 1.f);
	const FLinearColor ButtonPurple(0.38f, 0.14f, 0.65f, 1.f);

	FSlateFontInfo Font(int32 Size, bool bBold)
	{
		// Optional custom rounded font: import e.g. an OFL font as /Game/PAB/UI/F_PAB.
		if (const UObject* Custom = LoadObject<UFont>(nullptr, TEXT("/Game/PAB/UI/F_PAB.F_PAB"), nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			return FSlateFontInfo(Custom, Size, bBold ? FName(TEXT("Bold")) : FName(TEXT("Regular")));
		}
		return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
	}

	FSlateBrush RoundedBrush(const FLinearColor& Fill, float Radius, const FLinearColor& Outline, float OutlineWidth)
	{
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		Brush.TintColor = FSlateColor(Fill);
		Brush.OutlineSettings = FSlateBrushOutlineSettings(FVector4(Radius, Radius, Radius, Radius), FSlateColor(Outline), OutlineWidth);
		Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		return Brush;
	}

	FButtonStyle ButtonStyle(const FLinearColor& Fill)
	{
		FButtonStyle Style;
		const FLinearColor Hover = FLinearColor(FMath::Min(Fill.R * 1.35f + 0.05f, 1.f), FMath::Min(Fill.G * 1.35f + 0.05f, 1.f), FMath::Min(Fill.B * 1.35f + 0.05f, 1.f), 1.f);
		const FLinearColor Pressed(Fill.R * 0.7f, Fill.G * 0.7f, Fill.B * 0.7f, 1.f);
		const FLinearColor Trim(0.55f, 0.4f, 0.15f, 1.f);
		Style.SetNormal(RoundedBrush(Fill, 14.f, Trim, 2.5f));
		Style.SetHovered(RoundedBrush(Hover, 14.f, Gold, 3.5f));
		Style.SetPressed(RoundedBrush(Pressed, 14.f, Gold, 3.5f));
		Style.SetDisabled(RoundedBrush(FLinearColor(0.2f, 0.18f, 0.3f, 0.7f), 14.f, FLinearColor(0.3f, 0.28f, 0.4f, 1.f), 2.f));
		Style.SetNormalPadding(FMargin(16.f, 8.f));
		Style.SetPressedPadding(FMargin(16.f, 10.f, 16.f, 6.f));
		return Style;
	}

	UTextBlock* Text(UWidgetTree* Tree, const FString& Content, int32 Size, const FLinearColor& Color, bool bShadow)
	{
		UTextBlock* T = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		T->SetText(FText::FromString(Content));
		T->SetFont(Font(Size));
		T->SetColorAndOpacity(FSlateColor(Color));
		if (bShadow)
		{
			T->SetShadowOffset(FVector2D(2.f, 3.f));
			T->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.05f, 0.75f));
		}
		return T;
	}

	UBorder* Panel(UWidgetTree* Tree, const FLinearColor& Fill, float Radius, float Padding)
	{
		UBorder* B = Tree->ConstructWidget<UBorder>(UBorder::StaticClass());
		B->SetBrush(RoundedBrush(Fill, Radius, ParchmentDark, 3.f));
		B->SetPadding(FMargin(Padding));
		return B;
	}

	UWidget* Sized(UWidgetTree* Tree, UWidget* Content, float Width, float Height)
	{
		USizeBox* Box = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		if (Width > 0.f) { Box->SetWidthOverride(Width); }
		if (Height > 0.f) { Box->SetHeightOverride(Height); }
		Box->SetContent(Content);
		return Box;
	}

	UEditableTextBox* TextField(UWidgetTree* Tree, const FString& InitialText, const FString& Hint)
	{
		UEditableTextBox* Box = Tree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());
		FEditableTextBoxStyle Style = Box->GetWidgetStyle();
		Style.SetBackgroundImageNormal(RoundedBrush(FLinearColor(0.02f, 0.015f, 0.08f, 1.f), 10.f, FLinearColor(0.45f, 0.35f, 0.7f, 1.f), 2.f));
		Style.SetBackgroundImageHovered(RoundedBrush(FLinearColor(0.04f, 0.03f, 0.12f, 1.f), 10.f, FLinearColor(0.7f, 0.55f, 0.25f, 1.f), 2.f));
		Style.SetBackgroundImageFocused(RoundedBrush(FLinearColor(0.04f, 0.03f, 0.12f, 1.f), 10.f, Gold, 2.5f));
		Style.SetBackgroundImageReadOnly(RoundedBrush(FLinearColor(0.1f, 0.1f, 0.15f, 1.f), 10.f));
		Style.SetFont(Font(18, false));
		Style.SetForegroundColor(FSlateColor(Ink));
		Style.SetPadding(FMargin(12.f, 8.f));
		Box->SetWidgetStyle(Style);
		Box->SetText(FText::FromString(InitialText));
		Box->SetHintText(FText::FromString(Hint));
		return Box;
	}

	UWidget* Spacer(UWidgetTree* Tree, float Height)
	{
		USpacer* S = Tree->ConstructWidget<USpacer>(USpacer::StaticClass());
		S->SetSize(FVector2D(1.f, Height));
		return S;
	}
}

// ------------------------------------------------------------------------------- Button

UPABButton* UPABButton::Make(UWidgetTree* Tree, const FString& Caption, int32 FontSize, const FLinearColor& Fill, TFunction<void()> OnClick)
{
	UPABButton* Button = Tree->ConstructWidget<UPABButton>(UPABButton::StaticClass());
	Button->SetStyle(PABUI::ButtonStyle(Fill));
	Button->OnClickedNative = MoveTemp(OnClick);
	Button->OnClicked.AddUniqueDynamic(Button, &UPABButton::HandleClicked);
	Button->OnHovered.AddUniqueDynamic(Button, &UPABButton::HandleHovered);
	Button->Label = PABUI::Text(Tree, Caption, FontSize, FLinearColor::White, true);
	Button->Label->SetJustification(ETextJustify::Center);
	Button->SetContent(Button->Label);
	return Button;
}

void UPABButton::SetCaption(const FString& Caption)
{
	if (Label)
	{
		Label->SetText(FText::FromString(Caption));
	}
}

void UPABButton::HandleClicked()
{
	PABAudio::Play(this, EPABSfx::Click, 0.8f, 0.03f);
	if (OnClickedNative)
	{
		OnClickedNative();
	}
}

void UPABButton::HandleHovered()
{
	if (GetIsEnabled())
	{
		PABAudio::Play(this, EPABSfx::Hover, 0.35f, 0.05f);
	}
}

// ------------------------------------------------------------------------------- Slider

UPABSlider* UPABSlider::Make(UWidgetTree* Tree, float Value, TFunction<void(float)> OnChanged)
{
	UPABSlider* Slider = Tree->ConstructWidget<UPABSlider>(UPABSlider::StaticClass());
	FSliderStyle Style;
	const FSlateBrush Bar = PABUI::RoundedBrush(FLinearColor(0.2f, 0.15f, 0.4f, 1.f), 4.f);
	Style.SetNormalBarImage(Bar);
	Style.SetHoveredBarImage(Bar);
	Style.SetDisabledBarImage(Bar);
	FSlateBrush Thumb = PABUI::RoundedBrush(PABUI::Gold, 10.f, FLinearColor(0.5f, 0.3f, 0.05f, 1.f), 2.f);
	Thumb.ImageSize = FVector2D(22.f, 22.f);
	Style.SetNormalThumbImage(Thumb);
	FSlateBrush ThumbHover = PABUI::RoundedBrush(FLinearColor(1.f, 0.9f, 0.45f, 1.f), 10.f, FLinearColor::White, 2.f);
	ThumbHover.ImageSize = FVector2D(24.f, 24.f);
	Style.SetHoveredThumbImage(ThumbHover);
	Style.SetDisabledThumbImage(Thumb);
	Style.SetBarThickness(8.f);
	Slider->SetWidgetStyle(Style);
	Slider->SetValue(Value);
	Slider->SetStepSize(0.05f);
	Slider->OnChangedNative = MoveTemp(OnChanged);
	Slider->OnValueChanged.AddUniqueDynamic(Slider, &UPABSlider::HandleChanged);
	return Slider;
}

void UPABSlider::HandleChanged(float NewValue)
{
	if (OnChangedNative)
	{
		OnChangedNative(NewValue);
	}
}

// ------------------------------------------------------------------------------- Selector

TSharedRef<FPABSelector> FPABSelector::Make(UWidgetTree* Tree, const TArray<FString>& InOptions, int32 InIndex, float ValueWidth, TFunction<void(int32)> InOnChanged)
{
	TSharedRef<FPABSelector> Sel = MakeShared<FPABSelector>();
	Sel->Options = InOptions;
	Sel->Index = FMath::Clamp(InIndex, 0, FMath::Max(0, InOptions.Num() - 1));
	Sel->OnChanged = MoveTemp(InOnChanged);

	TWeakPtr<FPABSelector> Weak = Sel;
	Sel->Root = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Sel->Left = UPABButton::Make(Tree, TEXT("<"), 18, PABUI::ButtonPurple, [Weak]() { if (auto S = Weak.Pin()) { S->Step(-1); } });
	Sel->Right = UPABButton::Make(Tree, TEXT(">"), 18, PABUI::ButtonPurple, [Weak]() { if (auto S = Weak.Pin()) { S->Step(1); } });
	Sel->Value = PABUI::Text(Tree, Sel->Options.IsValidIndex(Sel->Index) ? Sel->Options[Sel->Index] : FString(), 18, PABUI::Ink);
	Sel->Value->SetJustification(ETextJustify::Center);

	Sel->Root->AddChildToHorizontalBox(PABUI::Sized(Tree, Sel->Left, 48.f))->SetVerticalAlignment(VAlign_Center);
	UHorizontalBoxSlot* ValueSlot = Sel->Root->AddChildToHorizontalBox(PABUI::Sized(Tree, Sel->Value, ValueWidth));
	ValueSlot->SetVerticalAlignment(VAlign_Center);
	ValueSlot->SetPadding(FMargin(8.f, 0.f));
	Sel->Root->AddChildToHorizontalBox(PABUI::Sized(Tree, Sel->Right, 48.f))->SetVerticalAlignment(VAlign_Center);
	return Sel;
}

void FPABSelector::Step(int32 Dir)
{
	if (OnStep)
	{
		OnStep(Dir);
		return;
	}
	if (Options.Num() == 0)
	{
		return;
	}
	SetIndex((Index + Dir + Options.Num()) % Options.Num(), true);
}

void FPABSelector::SetIndex(int32 NewIndex, bool bNotify)
{
	if (!Options.IsValidIndex(NewIndex))
	{
		return;
	}
	Index = NewIndex;
	if (Value)
	{
		Value->SetText(FText::FromString(Options[Index]));
	}
	if (bNotify && OnChanged)
	{
		OnChanged(Index);
	}
}

void FPABSelector::SetEnabled(bool bEnabled)
{
	if (Left) { Left->SetIsEnabled(bEnabled); }
	if (Right) { Right->SetIsEnabled(bEnabled); }
}
