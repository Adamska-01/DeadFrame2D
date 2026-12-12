#include "Factories/Products/Input/Processors/InvertProcessor.h"


namespace DF2D::Factories
{
	using namespace DF2D::Core;
	using namespace DF2D::Models;


	InvertProcessor::InvertProcessor(const bool invertX, const bool invertY)
		: invertX(invertX),
		invertY(invertY)
	{
	}


	ProcessorType InvertProcessor::GetType() const
	{
		return ProcessorType::INVERT;
	}

	void InvertProcessor::Process(float& value) const
	{
		value = -value;
	}

	void InvertProcessor::Process(Vector2F& value) const
	{
		if (invertX)
		{
			value.x = -value.x;
		}

		if (invertY)
		{
			value.y = -value.y;
		}
	}
}