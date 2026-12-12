#pragma once
#include <nlohmann/json.hpp>


namespace DF2D::Models
{
	struct ClampMagnitudeProcessorSettings
	{
		/** @brief The longest a value may get. Anything beyond it is shortened to this, keeping its direction. */
		float max = 1.0f;


		NLOHMANN_DEFINE_TYPE_INTRUSIVE(ClampMagnitudeProcessorSettings, max);
	};
}
