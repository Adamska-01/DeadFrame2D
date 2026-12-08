#pragma once
#include "Core/Math/Vector2.h"
#include "Data/Components/UI/Layout/UIAnchor.h"
#include "DF2D_API.h"
#include "Engine/ECS/Component/UI/Button.h"
#include "Engine/ECS/Component/UI/RectTransform.h"
#include "Engine/ECS/Component/UI/Text.h"
#include "Engine/ECS/Entity/Object/Core/GameObject.h"
#include <string>


namespace DF2D::Engine
{
	/**
	* @brief A button with a caption, spawned in one call.
	*
	* This object holds the RectTransform, the Button and a VerticalLayoutGroup; a child object holds
	* the caption's Text. The group lets the stylesheet's justify-content centre the caption at any
	* button height and font size. The caption inherits its look from the button until set otherwise.
	*/
	class DF2D_API ButtonBlueprint : public GameObject
	{
	private:
		ComponentHandle<Button> button;

		ComponentHandle<Text> label;


	public:
		ButtonBlueprint(
			const std::string& text,
			Data::UIAnchor anchor,
			const Core::Vector2F& anchoredPosition,
			const Core::Vector2F& size = { 200.0f, 56.0f });


		ComponentHandle<Button> GetButton() const;

		/** @brief The caption, for changing its words, alignment or look. */
		ComponentHandle<Text> GetLabel() const;
	};
}
