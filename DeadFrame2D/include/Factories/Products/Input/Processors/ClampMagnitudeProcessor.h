#pragma once
#include "Factories/Products/Input/Processors/Abstractions/IInputProcessor.h"


namespace DF2D::Factories
{
	/**
	 * @brief Shortens a value that is longer than a limit and leaves shorter ones alone.
	 *
	 * Unlike Normalize, which always stretches a direction to length 1, this keeps how far a stick is pushed.
	 * It is what stops a diagonal key press from being faster than a straight one without flattening an
	 * analog stick.
	 */
	class DF2D_API ClampMagnitudeProcessor final : public IInputProcessor
	{
	private:
		float max;


	public:
		ClampMagnitudeProcessor(float max = 1.0f);


		Models::ProcessorType GetType() const override;

		void Process(float& value) const override;

		void Process(Core::Vector2F& value) const override;

		float GetMax() const;

		void SetMax(float max);
	};
}
