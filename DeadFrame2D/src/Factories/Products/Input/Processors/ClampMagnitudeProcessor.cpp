#include "Factories/Products/Input/Processors/ClampMagnitudeProcessor.h"
#include <algorithm>


namespace DF2D::Factories
{
	using namespace DF2D::Core;
	using namespace DF2D::Models;


	ClampMagnitudeProcessor::ClampMagnitudeProcessor(const float max)
		: max(std::max(max, 0.0f))
	{
	}


	ProcessorType ClampMagnitudeProcessor::GetType() const
	{
		return ProcessorType::CLAMP_MAGNITUDE;
	}

	void ClampMagnitudeProcessor::Process(float& value) const
	{
		value = std::clamp(value, -max, max);
	}

	void ClampMagnitudeProcessor::Process(Vector2F& value) const
	{
		auto length = value.Magnitude();

		if (length > max && length > 0.0f)
		{
			value = value * (max / length);
		}
	}

	float ClampMagnitudeProcessor::GetMax() const
	{
		return max;
	}

	void ClampMagnitudeProcessor::SetMax(const float max)
	{
		this->max = std::max(max, 0.0f);
	}
}
