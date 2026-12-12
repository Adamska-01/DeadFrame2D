#include <doctest.h>
#include "Core/Context/Systems/Input/Devices/DeviceTypes/ControllerInputDevice.h"
#include "Mocks/Context/Systems/Input/MockInputActionHandler.h"


using namespace DF2D::Core;
using namespace DF2D::Data;
using namespace DF2D::Models;


TEST_SUITE_BEGIN("ControllerInputDevice");


TEST_CASE("Identity reflects constructor arguments")
{
	MockInputActionHandler handler;
	ControllerInputDevice controller(3, "Test Pad", &handler);

	CHECK(controller.Type() == InputDeviceType::CONTROLLER);
	CHECK(controller.ID() == 3);
	CHECK(controller.Name() == "Test Pad");
}


TEST_CASE("Button press and release follow the pressed/held/released cycle")
{
	MockInputActionHandler handler;
	ControllerInputDevice controller(3, "Test Pad", &handler);
	InputDevice& device = controller;

	CHECK(device.HandleEvent(ControllerButtonEvent{ 3, ControllerButtonCode::A, true }) == true);

	auto state = controller.GetButtonState(ControllerButtonCode::A);
	CHECK(state.pressed == true);
	CHECK(state.value == doctest::Approx(1.0f));

	device.BeginFrame();

	state = controller.GetButtonState(ControllerButtonCode::A);
	CHECK(state.held == true);
	CHECK(state.pressed == false);

	device.HandleEvent(ControllerButtonEvent{ 3, ControllerButtonCode::A, false });

	state = controller.GetButtonState(ControllerButtonCode::A);
	CHECK(state.released == true);

	device.BeginFrame();

	state = controller.GetButtonState(ControllerButtonCode::A);
	CHECK(state.released == false);
	CHECK(state.value == doctest::Approx(0.0f));
}


TEST_CASE("Axis motion above the threshold counts as pressed then held")
{
	MockInputActionHandler handler;
	ControllerInputDevice controller(3, "Test Pad", &handler);
	InputDevice& device = controller;

	device.HandleEvent(ControllerAxisEvent{ 3, ControllerAxisCode::LEFT_STICK_X, 0.75f });

	auto state = controller.GetAxisState(ControllerAxisCode::LEFT_STICK_X);
	CHECK(state.pressed == true);
	CHECK(state.held == true);
	CHECK(state.value == doctest::Approx(0.75f));

	device.HandleEvent(ControllerAxisEvent{ 3, ControllerAxisCode::LEFT_STICK_X, 0.8f });

	state = controller.GetAxisState(ControllerAxisCode::LEFT_STICK_X);
	CHECK(state.pressed == false);
	CHECK(state.held == true);
}


TEST_CASE("Axis returning to rest is released")
{
	MockInputActionHandler handler;
	ControllerInputDevice controller(3, "Test Pad", &handler);
	InputDevice& device = controller;

	device.HandleEvent(ControllerAxisEvent{ 3, ControllerAxisCode::LEFT_STICK_X, 0.75f });
	device.HandleEvent(ControllerAxisEvent{ 3, ControllerAxisCode::LEFT_STICK_X, 0.0f });

	auto state = controller.GetAxisState(ControllerAxisCode::LEFT_STICK_X);
	CHECK(state.released == true);
	CHECK(state.held == false);
}


TEST_CASE("A stick axis also drives its two half axes")
{
	MockInputActionHandler handler;
	ControllerInputDevice controller(3, "Test Pad", &handler);
	InputDevice& device = controller;

	// Raw y grows downwards, so pushing the stick up is a negative value
	device.HandleEvent(ControllerAxisEvent{ 3, ControllerAxisCode::LEFT_STICK_Y, -0.6f });

	auto up = controller.GetAxisState(ControllerAxisCode::LEFT_STICK_UP);
	auto down = controller.GetAxisState(ControllerAxisCode::LEFT_STICK_DOWN);

	CHECK(up.value == doctest::Approx(0.6f));
	CHECK(up.pressed == true);
	CHECK(down.value == doctest::Approx(0.0f));
	CHECK(down.held == false);

	device.HandleEvent(ControllerAxisEvent{ 3, ControllerAxisCode::LEFT_STICK_X, 0.5f });

	CHECK(controller.GetAxisState(ControllerAxisCode::LEFT_STICK_RIGHT).value == doctest::Approx(0.5f));
	CHECK(controller.GetAxisState(ControllerAxisCode::LEFT_STICK_LEFT).value == doctest::Approx(0.0f));

	// The right stick has its own halves, untouched by the left
	CHECK(controller.GetAxisState(ControllerAxisCode::RIGHT_STICK_UP).value == doctest::Approx(0.0f));
	CHECK(controller.GetAxisState(ControllerAxisCode::RIGHT_STICK_RIGHT).value == doctest::Approx(0.0f));
}


TEST_CASE("Crossing the centre hands a half axis over to its opposite")
{
	MockInputActionHandler handler;
	ControllerInputDevice controller(3, "Test Pad", &handler);
	InputDevice& device = controller;

	device.HandleEvent(ControllerAxisEvent{ 3, ControllerAxisCode::RIGHT_STICK_X, 0.8f });
	device.HandleEvent(ControllerAxisEvent{ 3, ControllerAxisCode::RIGHT_STICK_X, -0.4f });

	auto right = controller.GetAxisState(ControllerAxisCode::RIGHT_STICK_RIGHT);
	auto left = controller.GetAxisState(ControllerAxisCode::RIGHT_STICK_LEFT);

	CHECK(right.released == true);
	CHECK(right.value == doctest::Approx(0.0f));
	CHECK(left.pressed == true);
	CHECK(left.value == doctest::Approx(0.4f));
}


TEST_CASE("Half axes are derived, so an event naming one is ignored")
{
	MockInputActionHandler handler;
	ControllerInputDevice controller(3, "Test Pad", &handler);
	InputDevice& device = controller;

	device.HandleEvent(ControllerAxisEvent{ 3, ControllerAxisCode::LEFT_STICK_UP, 1.0f });

	CHECK(controller.GetAxisState(ControllerAxisCode::LEFT_STICK_UP).value == doctest::Approx(0.0f));
}


TEST_CASE("Events for other device ids are not consumed")
{
	MockInputActionHandler handler;
	ControllerInputDevice controller(3, "Test Pad", &handler);
	InputDevice& device = controller;

	CHECK(device.HandleEvent(ControllerButtonEvent{ 9, ControllerButtonCode::A, true }) == false);
	CHECK(device.HandleEvent(ControllerAxisEvent{ 9, ControllerAxisCode::LEFT_STICK_X, 0.5f }) == false);

	CHECK(controller.GetButtonState(ControllerButtonCode::A).pressed == false);
	CHECK(handler.calls.empty());
}


TEST_CASE("Non-controller events are not consumed")
{
	MockInputActionHandler handler;
	ControllerInputDevice controller(3, "Test Pad", &handler);
	InputDevice& device = controller;

	CHECK(device.HandleEvent(KeyEvent{ KeyboardKeyCode::SPACE, true }) == false);

	CHECK(handler.calls.empty());
}


TEST_CASE("Notifies the action handler for buttons and axes")
{
	MockInputActionHandler handler;
	ControllerInputDevice controller(3, "Test Pad", &handler);
	InputDevice& device = controller;

	device.HandleEvent(ControllerButtonEvent{ 3, ControllerButtonCode::A, true });
	device.HandleEvent(ControllerAxisEvent{ 3, ControllerAxisCode::LEFT_TRIGGER, 0.5f });

	REQUIRE(handler.calls.size() == 2);
	CHECK(handler.calls[0].controlType == InputControlType::DIGITAL);
	CHECK(handler.calls[1].controlType == InputControlType::ANALOG);
	CHECK(handler.calls[1].deviceID == 3);
}


TEST_CASE("A stick axis notifies the action handler for the axis and for each half")
{
	MockInputActionHandler handler;
	ControllerInputDevice controller(3, "Test Pad", &handler);
	InputDevice& device = controller;

	device.HandleEvent(ControllerAxisEvent{ 3, ControllerAxisCode::LEFT_STICK_X, 0.5f });

	REQUIRE(handler.calls.size() == 3);

	for (const auto& call : handler.calls)
	{
		CHECK(call.controlType == InputControlType::ANALOG);
	}

	CHECK(handler.calls[0].controlID == static_cast<int>(ControllerAxisCode::LEFT_STICK_X));
	CHECK(handler.calls[1].controlID == static_cast<int>(ControllerAxisCode::LEFT_STICK_LEFT));
	CHECK(handler.calls[2].controlID == static_cast<int>(ControllerAxisCode::LEFT_STICK_RIGHT));
}


TEST_SUITE_END();