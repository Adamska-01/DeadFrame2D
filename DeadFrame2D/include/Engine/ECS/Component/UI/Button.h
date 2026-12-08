#pragma once
#include "DF2D_API.h"
#include "Engine/ECS/Entity/Component/Core/UI/Abstractions/IInteractableUI.h"


namespace DF2D::Engine
{
	/**
	 * @brief A clickable button.
	 *
	 * Carries no visual state of its own. Hovered, pressed and disabled looks come from the stylesheet
	 * selecting on the element's own states, so restyling a button never means recompiling.
	 *
	 * Draws no caption either: that is a Text on a child object, which ButtonBlueprint sets up.
	 */
	class DF2D_API Button : public IInteractableUI
	{
		TYPE_INFO(Button, IInteractableUI);


	protected:
		Data::UIElementType GetElementType() const override;


	public:
		Button();

		virtual ~Button() override = default;
	};
}