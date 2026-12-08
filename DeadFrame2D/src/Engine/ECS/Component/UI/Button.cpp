#include "Engine/ECS/Component/UI/Button.h"


namespace DF2D::Engine
{
	using namespace DF2D::Core;
	using namespace DF2D::Data;


	Button::Button()
	{
	}


	UIElementType Button::GetElementType() const
	{
		return UIElementType::BUTTON;
	}
}