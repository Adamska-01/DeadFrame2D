#pragma once
#include <nlohmann/json.hpp>


namespace DF2D::Models
{
	/**
	 * @brief Two axes read together as one vector, for something like a stick or the pointer position.
	 *
	 * The result is (x, y) exactly as the device reports them, so a stick's y grows downwards and a
	 * pointer's y grows downwards too. Add an Invert processor with invertY to the action when "up" should
	 * be positive, as it is for a direction made from keys.
	 */
	struct Axis2D
	{
		int x = -1;

		int y = -1;


		NLOHMANN_DEFINE_TYPE_INTRUSIVE(Axis2D, x, y)
	};
}
