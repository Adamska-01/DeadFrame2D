#pragma once
#include <cstdint>
#pragma once
#include <nlohmann/json.hpp>


namespace DF2D::Models
{
	enum class ControllerAxisCode : int8_t
	{
		INVALID = -1,

		LEFT_STICK_X,

		LEFT_STICK_Y,

		RIGHT_STICK_X,

		RIGHT_STICK_Y,

		LEFT_TRIGGER,

		RIGHT_TRIGGER,

		// Half axes: one direction of a stick, from 0 at rest to 1 at full tilt, the other direction reading 0.
		// They are derived from the stick axes, so a pair of them can feed a composite binding (for instance
		// up/down/left/right on Composite2D) the way four keys would. "Up" is away from the player, as it is for
		// W, so the stick's raw y, which grows downwards, is flipped for it.
		LEFT_STICK_UP,

		LEFT_STICK_DOWN,

		LEFT_STICK_LEFT,

		LEFT_STICK_RIGHT,

		RIGHT_STICK_UP,

		RIGHT_STICK_DOWN,

		RIGHT_STICK_LEFT,

		RIGHT_STICK_RIGHT,

		COUNT_MAX
	};


	NLOHMANN_JSON_SERIALIZE_ENUM(ControllerAxisCode,
	{
		{ ControllerAxisCode::LEFT_STICK_X, "LeftStickX" },
		{ ControllerAxisCode::LEFT_STICK_Y, "LeftStickY" },
		{ ControllerAxisCode::RIGHT_STICK_X, "RightStickX" },
		{ ControllerAxisCode::RIGHT_STICK_Y, "RightStickY" },
		{ ControllerAxisCode::LEFT_TRIGGER, "LeftTrigger" },
		{ ControllerAxisCode::RIGHT_TRIGGER, "RightTrigger" },
		{ ControllerAxisCode::LEFT_STICK_UP, "LeftStickUp" },
		{ ControllerAxisCode::LEFT_STICK_DOWN, "LeftStickDown" },
		{ ControllerAxisCode::LEFT_STICK_LEFT, "LeftStickLeft" },
		{ ControllerAxisCode::LEFT_STICK_RIGHT, "LeftStickRight" },
		{ ControllerAxisCode::RIGHT_STICK_UP, "RightStickUp" },
		{ ControllerAxisCode::RIGHT_STICK_DOWN, "RightStickDown" },
		{ ControllerAxisCode::RIGHT_STICK_LEFT, "RightStickLeft" },
		{ ControllerAxisCode::RIGHT_STICK_RIGHT, "RightStickRight" }
	});
}