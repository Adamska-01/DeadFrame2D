#include "Engine/Blueprints/UI/ButtonBlueprint.h"
#include "Engine/ECS/Component/UI/Layout/VerticalLayoutGroup.h"


namespace DF2D::Engine
{
	using namespace DF2D::Core;
	using namespace DF2D::Data;


	ButtonBlueprint::ButtonBlueprint(
		const std::string& text,
		UIAnchor anchor,
		const Vector2F& anchoredPosition,
		const Vector2F& size)
	{
		auto rectTransform = AddComponent<RectTransform>();
		rectTransform->SetAnchorPreset(anchor);
		rectTransform->SetAnchoredPosition(anchoredPosition);
		rectTransform->SetSizeDelta(size);

		button = AddComponent<Button>();

		AddComponent<VerticalLayoutGroup>();

		auto labelObject = GameObject::Instantiate<GameObject>();
		labelObject->SetParent(GetObjectHandle());

		// Stretched on both axes: inside a layout group that means as wide as the button, so alignment
		// has room to work, and as tall as the text, so it can be centred.
		auto labelRect = labelObject->AddComponent<RectTransform>();
		labelRect->SetAnchorMin(Vector2F::Zero);
		labelRect->SetAnchorMax(Vector2F::One);

		label = labelObject->AddComponent<Text>();
		label->SetText(text);
	}

	ComponentHandle<Button> ButtonBlueprint::GetButton() const
	{
		return button;
	}

	ComponentHandle<Text> ButtonBlueprint::GetLabel() const
	{
		return label;
	}
}
