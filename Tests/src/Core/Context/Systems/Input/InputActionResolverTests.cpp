#include "Core/Context/Systems/Input/Actions/InputActionResolver.h"
#include "Mocks/Context/Systems/Input/MockInputActionHandler.h"
#include "Mocks/Context/Systems/Input/MockInputCaptureState.h"
#include "Mocks/Context/Systems/Input/MockInputDevice.h"
#include "Mocks/Context/Systems/Input/MockUserDevicePairings.h"
#include "Models/Input/ActionMap/InputActionMapBucket.h"
#include <doctest.h>


using namespace DF2D::Core;
using namespace DF2D::Data;
using namespace DF2D::Models;


namespace
{
	constexpr InputUserID USER = 7;

	constexpr InputDeviceID DEVICE = -1;

	constexpr int JUMP_KEY = static_cast<int>(KeyboardKeyCode::SPACE);

	constexpr int LEFT_KEY = static_cast<int>(KeyboardKeyCode::A);

	constexpr int RIGHT_KEY = static_cast<int>(KeyboardKeyCode::D);

	constexpr int UP_KEY = static_cast<int>(KeyboardKeyCode::W);

	constexpr int DOWN_KEY = static_cast<int>(KeyboardKeyCode::S);

	constexpr int FIRE_BUTTON = static_cast<int>(MouseButtonCode::LEFT);

	constexpr int MENU_BUTTON = static_cast<int>(ControllerButtonCode::START);

	constexpr int STICK_X = static_cast<int>(ControllerAxisCode::RIGHT_STICK_X);

	constexpr int STICK_Y = static_cast<int>(ControllerAxisCode::RIGHT_STICK_Y);

	constexpr int STICK_UP = static_cast<int>(ControllerAxisCode::LEFT_STICK_UP);

	constexpr int STICK_DOWN = static_cast<int>(ControllerAxisCode::LEFT_STICK_DOWN);

	constexpr int STICK_LEFT = static_cast<int>(ControllerAxisCode::LEFT_STICK_LEFT);

	constexpr int STICK_RIGHT = static_cast<int>(ControllerAxisCode::LEFT_STICK_RIGHT);


	InputActionMapBucket MakeBucket()
	{
		auto map = InputActionMap
		{
			.name = "Default",
			.actions =
			{
				InputAction{ .name = "Jump", .valueType = ValueType::BOOL },
				InputAction{ .name = "Move", .valueType = ValueType::FLOAT },
				InputAction{ .name = "Look", .valueType = ValueType::VECTOR2 },
				InputAction{ .name = "Fire", .valueType = ValueType::BOOL },
				InputAction{ .name = "Menu", .valueType = ValueType::BOOL },
				InputAction{ .name = "Aim", .valueType = ValueType::VECTOR2 },
				InputAction{ .name = "Steer", .valueType = ValueType::VECTOR2 }
			},
			.bindings =
			{
				Binding
				{
					.name = "JumpKey",
					.action = "Jump",
					.input = InputBinding
					{
						.inputDeviceType = InputDeviceType::KEYBOARD,
						.bindingType = BindingType::SIMPLE,
						.controlType = InputControlType::DIGITAL,
						.value = JUMP_KEY
					}
				},
				Binding
				{
					.name = "MoveKeys",
					.action = "Move",
					.input = InputBinding
					{
						.inputDeviceType = InputDeviceType::KEYBOARD,
						.bindingType = BindingType::COMPOSITE_1D,
						.controlType = InputControlType::DIGITAL,
						.value = Composite1D{ .negative = LEFT_KEY, .positive = RIGHT_KEY }
					}
				},
				Binding
				{
					.name = "LookKeys",
					.action = "Look",
					.input = InputBinding
					{
						.inputDeviceType = InputDeviceType::KEYBOARD,
						.bindingType = BindingType::COMPOSITE_2D,
						.controlType = InputControlType::DIGITAL,
						.value = Composite2D{ .up = UP_KEY, .down = DOWN_KEY, .left = LEFT_KEY, .right = RIGHT_KEY }
					}
				},
				Binding
				{
					.name = "FireMouse",
					.action = "Fire",
					.input = InputBinding
					{
						.inputDeviceType = InputDeviceType::MOUSE,
						.bindingType = BindingType::SIMPLE,
						.controlType = InputControlType::DIGITAL,
						.value = FIRE_BUTTON
					}
				},
				Binding
				{
					.name = "MenuPad",
					.action = "Menu",
					.input = InputBinding
					{
						.inputDeviceType = InputDeviceType::CONTROLLER,
						.bindingType = BindingType::SIMPLE,
						.controlType = InputControlType::DIGITAL,
						.value = MENU_BUTTON
					}
				},
				Binding
				{
					.name = "AimStick",
					.action = "Aim",
					.input = InputBinding
					{
						.inputDeviceType = InputDeviceType::CONTROLLER,
						.bindingType = BindingType::AXIS_2D,
						.controlType = InputControlType::ANALOG,
						.value = Axis2D{ .x = STICK_X, .y = STICK_Y }
					}
				},
				Binding
				{
					.name = "SteerHalfAxes",
					.action = "Steer",
					.input = InputBinding
					{
						.inputDeviceType = InputDeviceType::CONTROLLER,
						.bindingType = BindingType::COMPOSITE_2D,
						.controlType = InputControlType::ANALOG,
						.value = Composite2D{ .up = STICK_UP, .down = STICK_DOWN, .left = STICK_LEFT, .right = STICK_RIGHT }
					}
				}
			}
		};

		return InputActionMapBucket{ .actionMaps = { map } };
	}


	struct ResolverFixture
	{
		MockUserDevicePairings pairings;

		MockInputActionHandler deviceHandler;

		MockInputDevice device{ &deviceHandler };

		MockInputCaptureState captureState;

		InputActionResolver resolver{ MakeBucket(), pairings, &captureState };


		ResolverFixture()
		{
			pairings.pairings[DEVICE] = USER;

			resolver.AddUser(USER);
			resolver.EnableActionMap(USER, "Default");
		}


		// The same for axes: the controls named are reported as analog
		void AnalogFrame(const std::vector<int>& activeControls)
		{
			IInputFrameLifecycle& lifecycle = resolver;
			IInputActionHandler& handler = resolver;

			lifecycle.BeginFrame();

			for (auto control : activeControls)
			{
				handler.ProcessBinding(device, InputControlType::ANALOG, control);
			}

			lifecycle.PreUpdate();
		}


		// Simulates one engine frame: begin, feed active controls, resolve
		void Frame(const std::vector<int>& activeControls)
		{
			IInputFrameLifecycle& lifecycle = resolver;
			IInputActionHandler& handler = resolver;

			lifecycle.BeginFrame();

			for (auto control : activeControls)
			{
				handler.ProcessBinding(device, InputControlType::DIGITAL, control);
			}

			lifecycle.PreUpdate();
		}
	};
}


TEST_SUITE_BEGIN("InputActionResolver");


TEST_CASE("Simple bool action starts on press")
{
	ResolverFixture fx;

	fx.device.SetButton(JUMP_KEY, 1.0f);
	fx.Frame({ JUMP_KEY });

	auto view = fx.resolver.GetActionState(USER, "Jump");

	REQUIRE(view.has_value());
	CHECK(view->IsStarted());
	CHECK(view->ReadValue<bool>() == true);
}


TEST_CASE("Held action transitions to performed, release cancels")
{
	ResolverFixture fx;

	fx.device.SetButton(JUMP_KEY, 1.0f);
	fx.Frame({ JUMP_KEY });
	fx.Frame({ JUMP_KEY });

	auto view = fx.resolver.GetActionState(USER, "Jump");
	REQUIRE(view.has_value());
	CHECK(view->IsPerformed());

	fx.device.SetButton(JUMP_KEY, 0.0f);
	fx.Frame({ JUMP_KEY });

	view = fx.resolver.GetActionState(USER, "Jump");
	REQUIRE(view.has_value());
	CHECK(view->IsCancelled());
}


TEST_CASE("Idle action stays waiting")
{
	ResolverFixture fx;

	fx.Frame({});

	auto view = fx.resolver.GetActionState(USER, "Jump");

	REQUIRE(view.has_value());
	CHECK(view->IsWaiting());
	CHECK(view->ReadValue<bool>() == false);
}


TEST_CASE("Composite 1D resolves positive minus negative")
{
	ResolverFixture fx;

	fx.device.SetButton(RIGHT_KEY, 1.0f);
	fx.Frame({ RIGHT_KEY });

	auto view = fx.resolver.GetActionState(USER, "Move");

	REQUIRE(view.has_value());
	CHECK(view->ReadValue<float>() == doctest::Approx(1.0f));

	fx.device.SetButton(RIGHT_KEY, 0.0f);
	fx.device.SetButton(LEFT_KEY, 1.0f);
	fx.Frame({ LEFT_KEY });

	view = fx.resolver.GetActionState(USER, "Move");

	REQUIRE(view.has_value());
	CHECK(view->ReadValue<float>() == doctest::Approx(-1.0f));
}


TEST_CASE("Composite 2D resolves a direction vector")
{
	ResolverFixture fx;

	fx.device.SetButton(RIGHT_KEY, 1.0f);
	fx.device.SetButton(UP_KEY, 1.0f);
	fx.Frame({ RIGHT_KEY, UP_KEY });

	auto view = fx.resolver.GetActionState(USER, "Look");

	REQUIRE(view.has_value());

	auto value = view->ReadValue<Vector2F>();

	CHECK(value.x == doctest::Approx(1.0f));
	CHECK(value.y == doctest::Approx(1.0f));
}


TEST_CASE("Disabled action maps ignore bindings")
{
	ResolverFixture fx;

	fx.resolver.DisableActionMap(USER, "Default");

	fx.device.SetButton(JUMP_KEY, 1.0f);
	fx.Frame({ JUMP_KEY });

	auto view = fx.resolver.GetActionState(USER, "Jump");

	REQUIRE(view.has_value());
	CHECK(view->IsWaiting());
}


TEST_CASE("SwitchToActionMap enables the target and disables the rest")
{
	ResolverFixture fx;

	CHECK(fx.resolver.SwitchToActionMap(USER, "Default") == true);

	fx.device.SetButton(JUMP_KEY, 1.0f);
	fx.Frame({ JUMP_KEY });

	auto view = fx.resolver.GetActionState(USER, "Jump");

	REQUIRE(view.has_value());
	CHECK(view->IsStarted());
}


TEST_CASE("Unknown users and maps are rejected")
{
	ResolverFixture fx;

	CHECK(fx.resolver.EnableActionMap(99, "Default") == false);
	CHECK(fx.resolver.EnableActionMap(USER, "Nope") == false);
	CHECK_FALSE(fx.resolver.GetActionState(99, "Jump").has_value());
}


TEST_CASE("Events from unpaired devices are ignored")
{
	ResolverFixture fx;

	fx.device.id = 55; // not paired to anyone

	fx.device.SetButton(JUMP_KEY, 1.0f);
	fx.Frame({ JUMP_KEY });

	auto view = fx.resolver.GetActionState(USER, "Jump");

	REQUIRE(view.has_value());
	CHECK(view->IsWaiting());
}


TEST_CASE("Bindings for other device types are ignored")
{
	ResolverFixture fx;

	fx.device.type = InputDeviceType::CONTROLLER;

	fx.device.SetButton(JUMP_KEY, 1.0f);
	fx.Frame({ JUMP_KEY });

	auto view = fx.resolver.GetActionState(USER, "Jump");

	REQUIRE(view.has_value());
	CHECK(view->IsWaiting());
}


TEST_CASE("RemoveUser drops the user's runtime state")
{
	ResolverFixture fx;

	fx.resolver.RemoveUser(USER);

	CHECK_FALSE(fx.resolver.GetActionState(USER, "Jump").has_value());
	CHECK(fx.resolver.EnableActionMap(USER, "Default") == false);
}


TEST_CASE("Axis2D resolves two axes into one vector exactly as the device reports them")
{
	ResolverFixture fx;
	fx.device.type = InputDeviceType::CONTROLLER;

	// Pushed right and up: raw y is negative for up, and the binding does not change that
	fx.device.SetAxis(STICK_X, 0.5f);
	fx.device.SetAxis(STICK_Y, -0.75f);
	fx.AnalogFrame({ STICK_X, STICK_Y });

	auto view = fx.resolver.GetActionState(USER, "Aim");

	REQUIRE(view.has_value());

	auto value = view->ReadValue<Vector2F>();

	CHECK(value.x == doctest::Approx(0.5f));
	CHECK(value.y == doctest::Approx(-0.75f));
	CHECK(view->IsStarted());
}


TEST_CASE("Axis2D keeps the stick's magnitude and cancels at rest")
{
	ResolverFixture fx;
	fx.device.type = InputDeviceType::CONTROLLER;

	fx.device.SetAxis(STICK_X, 0.2f);
	fx.AnalogFrame({ STICK_X });

	auto view = fx.resolver.GetActionState(USER, "Aim");

	REQUIRE(view.has_value());
	CHECK(view->ReadValue<Vector2F>().Magnitude() == doctest::Approx(0.2f));

	fx.device.SetAxis(STICK_X, 0.0f);
	fx.AnalogFrame({ STICK_X });

	view = fx.resolver.GetActionState(USER, "Aim");

	REQUIRE(view.has_value());
	CHECK(view->IsCancelled());
}


TEST_CASE("An action started by a single report keeps its value while nothing new comes in")
{
	ResolverFixture fx;
	fx.device.type = InputDeviceType::CONTROLLER;

	// A device only reports a change: the stick is pushed once and then simply stays there
	fx.device.SetAxis(STICK_X, 0.6f);
	fx.AnalogFrame({ STICK_X });

	auto view = fx.resolver.GetActionState(USER, "Aim");

	REQUIRE(view.has_value());
	CHECK(view->IsStarted());

	for (auto frame = 0; frame < 3; ++frame)
	{
		fx.AnalogFrame({});

		view = fx.resolver.GetActionState(USER, "Aim");

		REQUIRE(view.has_value());
		CHECK(view->IsPerformed());
		CHECK(view->ReadValue<Vector2F>().x == doctest::Approx(0.6f));
	}
}


TEST_CASE("An action that kept its value is still cancelled by a report of rest")
{
	ResolverFixture fx;
	fx.device.type = InputDeviceType::CONTROLLER;

	fx.device.SetAxis(STICK_X, 0.6f);
	fx.AnalogFrame({ STICK_X });
	fx.AnalogFrame({});

	fx.device.SetAxis(STICK_X, 0.0f);
	fx.AnalogFrame({ STICK_X });

	auto view = fx.resolver.GetActionState(USER, "Aim");

	REQUIRE(view.has_value());
	CHECK(view->IsCancelled());
}


TEST_CASE("Half axes feed a composite the way keys do")
{
	ResolverFixture fx;
	fx.device.type = InputDeviceType::CONTROLLER;

	// Stick pushed up-left: the half axes for those two sides read, the others read 0
	fx.device.SetAxis(STICK_UP, 0.5f);
	fx.device.SetAxis(STICK_LEFT, 0.25f);
	fx.AnalogFrame({ STICK_UP, STICK_LEFT });

	auto view = fx.resolver.GetActionState(USER, "Steer");

	REQUIRE(view.has_value());

	auto value = view->ReadValue<Vector2F>();

	CHECK(value.x == doctest::Approx(-0.25f));
	CHECK(value.y == doctest::Approx(0.5f));
}


// A scene change destroys its user while the key that caused it is often still down
TEST_CASE("RemoveUser while an action is held leaves nothing to call on later frames")
{
	ResolverFixture fx;

	fx.device.SetButton(JUMP_KEY, 1.0f);
	fx.Frame({ JUMP_KEY });

	// A held key reports nothing new, so the action is no longer among this frame's active ones
	fx.Frame({});

	fx.resolver.RemoveUser(USER);

	fx.Frame({});

	CHECK_FALSE(fx.resolver.GetActionState(USER, "Jump").has_value());
}


TEST_CASE("Registering with an invalid listener handle is rejected")
{
	ResolverFixture fx;

	auto id = fx.resolver.RegisterAction(USER, "Default", "Jump", DF2D::Engine::ComponentHandleBase{}, [](const InputActionView&) {});

	CHECK(id == -1);
}


TEST_CASE("A keyboard action still fires while the UI only owns the pointer")
{
	ResolverFixture fx;

	fx.captureState.capturesPointer = true;

	fx.device.SetButton(JUMP_KEY, 1.0f);
	fx.Frame({ JUMP_KEY });

	// Hovering a panel must not disable the keyboard.
	auto view = fx.resolver.GetActionState(USER, "Jump");

	REQUIRE(view.has_value());
	CHECK(view->IsStarted());
}


TEST_CASE("A keyboard action is suppressed while a UI element is taking typed input")
{
	ResolverFixture fx;

	fx.captureState.capturesKeyboard = true;

	fx.device.SetButton(JUMP_KEY, 1.0f);
	fx.Frame({ JUMP_KEY });

	// Typing a "w" into a text field must not also drive the player. The action still exists, it
	// simply never leaves its resting phase.
	auto view = fx.resolver.GetActionState(USER, "Jump");

	REQUIRE(view.has_value());
	CHECK_FALSE(view->IsStarted());
}


TEST_CASE("A mouse action is suppressed while the pointer is over the UI")
{
	ResolverFixture fx;

	fx.device.type = InputDeviceType::MOUSE;
	fx.captureState.capturesPointer = true;

	fx.device.SetButton(FIRE_BUTTON, 1.0f);
	fx.Frame({ FIRE_BUTTON });

	auto view = fx.resolver.GetActionState(USER, "Fire");

	REQUIRE(view.has_value());
	CHECK_FALSE(view->IsStarted());
}


TEST_CASE("A mouse action still fires while the UI only owns the keyboard")
{
	ResolverFixture fx;

	fx.device.type = InputDeviceType::MOUSE;
	fx.captureState.capturesKeyboard = true;

	fx.device.SetButton(FIRE_BUTTON, 1.0f);
	fx.Frame({ FIRE_BUTTON });

	auto view = fx.resolver.GetActionState(USER, "Fire");

	REQUIRE(view.has_value());
	CHECK(view->IsStarted());
}


TEST_CASE("Controller actions are never suppressed by the UI")
{
	ResolverFixture fx;

	fx.device.type = InputDeviceType::CONTROLLER;
	fx.captureState.capturesPointer = true;
	fx.captureState.capturesKeyboard = true;

	fx.device.SetButton(MENU_BUTTON, 1.0f);
	fx.Frame({ MENU_BUTTON });

	// Menu navigation is driven through actions, so blocking the controller would disable the very
	// inputs that move focus around a menu.
	auto view = fx.resolver.GetActionState(USER, "Menu");

	REQUIRE(view.has_value());
	CHECK(view->IsStarted());
}


TEST_SUITE_END();