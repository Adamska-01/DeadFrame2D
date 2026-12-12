#pragma once
#include <nlohmann/json.hpp>


namespace DF2D::Models
{
	struct InvertProcessorSettings
	{
		/** @brief Flip the x component of a vector. A plain float is always flipped. */
		bool invertX = true;

		/** @brief Flip the y component of a vector. A plain float is always flipped. */
		bool invertY = true;
	};


	inline void to_json(nlohmann::json& j, const InvertProcessorSettings& settings)
	{
		j = nlohmann::json
		{ 
			{ "invertX", settings.invertX },
			{ "invertY", settings.invertY }
		};
	}

	inline void from_json(const nlohmann::json& j, InvertProcessorSettings& settings)
	{
		settings.invertX = j.value("invertX", true);
		settings.invertY = j.value("invertY", true);
	}
}