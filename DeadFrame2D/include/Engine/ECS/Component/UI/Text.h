#pragma once
#include "Core/Math/Color.h"
#include "Core/Math/Vector2.h"
#include "Data/Components/UI/Text/FontStyle.h"
#include "Data/Components/UI/Text/TextAlignment.h"
#include "DF2D_API.h"
#include "Engine/ECS/Entity/Component/Core/UI/UIComponent.h"
#include <optional>
#include <string>
#include <string_view>


namespace DF2D::Engine
{
	/**
	 * @brief Draws a run of text in a UI element.
	 *
	 * Font size, weight and style are element properties rather than part of loading a font, so a
	 * single loaded face serves every size in the game and changing size costs nothing but a restyle.
	 *
	 * Anything not set here is inherited from the stylesheet and the parent element.
	 */
	class DF2D_API Text : public UIComponent
	{
		TYPE_INFO(Text, UIComponent);


	private:
		std::string text;

		std::string fontFamily;

		// Empty until set. Component styles are inline and beat every stylesheet rule, so writing a
		// default would stop the text inheriting from what it sits in, such as a button's hover colour.
		std::optional<float> fontSize;

		std::optional<Core::Color> color;

		std::optional<Data::FontStyle> fontStyle;

		std::optional<Data::TextAlignment> alignment;

		std::optional<bool> wordWrap;


		void ApplyTextStyle();


	protected:
		void OnElementCreated() override;


	public:
		Text();

		virtual ~Text() override = default;


		void SetText(std::string_view value);

		/** @brief Selects a loaded font by family name. Empty means inherit from the stylesheet. */
		void SetFontFamily(std::string_view family);

		void SetFontSize(float size);

		void SetColor(const Core::Color& color);

		void SetFontStyle(Data::FontStyle style);

		void SetAlignment(Data::TextAlignment value);

		void SetWordWrap(bool enabled);


		const std::string& GetText() const;

		/** @brief The size set on this component, or empty when it comes from the stylesheet. */
		std::optional<float> GetFontSize() const;

		/** @brief The colour set on this component, or empty when it comes from the stylesheet. */
		std::optional<Core::Color> GetColor() const;

		/** @brief The size this text wants, for sizing an element to fit its content. */
		Core::Vector2F GetPreferredSize() const;
	};
}