#include <doctest.h>
#include "Models/Input/ActionMap/InputActionMapBucket.h"
#include <stdexcept>
#include <string>


using namespace DF2D::Models;


TEST_SUITE_BEGIN("InputActionMapBucket");


namespace
{
	InputAction ActionOf(const std::string& name, ValueType valueType = ValueType::BOOL)
	{
		return InputAction{ .name = name, .valueType = valueType };
	}

	Binding SimpleBinding(const std::string& name, const std::string& action, int control = 0)
	{
		auto binding = Binding{ .name = name, .action = action };

		binding.input.inputDeviceType = InputDeviceType::KEYBOARD;
		binding.input.bindingType = BindingType::SIMPLE;
		binding.input.controlType = InputControlType::DIGITAL;
		binding.input.value = control;

		return binding;
	}

	Binding BindingOfType(const std::string& name, const std::string& action, BindingType type)
	{
		auto binding = SimpleBinding(name, action);

		binding.input.bindingType = type;

		if (type == BindingType::COMPOSITE_1D)
			binding.input.value = Composite1D{};
		else if (type == BindingType::COMPOSITE_2D)
			binding.input.value = Composite2D{};
		else if (type == BindingType::AXIS_2D)
			binding.input.value = Axis2D{};

		return binding;
	}

	InputActionMap MapOf(const std::string& name, std::vector<InputAction> actions, std::vector<Binding> bindings)
	{
		return InputActionMap{ .name = name, .actions = std::move(actions), .bindings = std::move(bindings) };
	}

	InputActionMapBucket BucketOf(std::vector<InputActionMap> maps)
	{
		return InputActionMapBucket{ .actionMaps = std::move(maps) };
	}

	/** @brief A small valid bucket: one map with a Move (Vector2) and a Jump (Bool) action. */
	InputActionMapBucket DefaultBucket()
	{
		return BucketOf(
			{
				MapOf(
					"Default",
					{ ActionOf("Move", ValueType::VECTOR2), ActionOf("Jump") },
					{ BindingOfType("Move_Keys", "Move", BindingType::COMPOSITE_2D), SimpleBinding("Jump_Space", "Jump", 1) })
			});
	}
}


// ---------- Merge ----------


TEST_CASE("Merge adds a map that does not exist yet after the existing ones")
{
	auto bucket = DefaultBucket();

	bucket.Merge(BucketOf({ MapOf("Playground", { ActionOf("Fire") }, { SimpleBinding("Fire_Click", "Fire") }) }));

	REQUIRE(bucket.actionMaps.size() == 2);
	CHECK(bucket.actionMaps[0].name == "Default");
	CHECK(bucket.actionMaps[1].name == "Playground");
}


TEST_CASE("Merge of an empty bucket changes nothing")
{
	auto bucket = DefaultBucket();

	bucket.Merge(InputActionMapBucket());

	CHECK(bucket.actionMaps.size() == 1);
	CHECK(bucket.actionMaps[0].actions.size() == 2);
}


TEST_CASE("Merge into an existing map adds new actions and bindings to it")
{
	auto bucket = DefaultBucket();

	bucket.Merge(BucketOf({ MapOf("Default", { ActionOf("Dash") }, { SimpleBinding("Dash_Shift", "Dash", 5) }) }));

	REQUIRE(bucket.actionMaps.size() == 1);

	const auto& map = bucket.actionMaps[0];

	REQUIRE(map.actions.size() == 3);
	CHECK(map.actions[2].name == "Dash");
	REQUIRE(map.bindings.size() == 3);
	CHECK(map.bindings[2].name == "Dash_Shift");
}


TEST_CASE("Merge adds a binding to an action that already exists and keeps the others")
{
	auto bucket = DefaultBucket();

	bucket.Merge(BucketOf({ MapOf("Default", { ActionOf("Jump") }, { SimpleBinding("Jump_Pad", "Jump", 9) }) }));

	const auto& map = bucket.actionMaps[0];

	CHECK(map.actions.size() == 2);
	REQUIRE(map.bindings.size() == 3);
	CHECK(map.bindings[1].name == "Jump_Space");
	CHECK(map.bindings[2].name == "Jump_Pad");
}


TEST_CASE("Merge replaces a binding of the same name in place")
{
	auto bucket = DefaultBucket();

	bucket.Merge(BucketOf({ MapOf("Default", { ActionOf("Jump") }, { SimpleBinding("Jump_Space", "Jump", 42) }) }));

	const auto& map = bucket.actionMaps[0];

	REQUIRE(map.bindings.size() == 2);
	CHECK(map.bindings[1].name == "Jump_Space");
	CHECK(std::get<int>(map.bindings[1].input.value) == 42);
}


TEST_CASE("Merge replaces an action of the same name in place, so its processors can change")
{
	auto bucket = DefaultBucket();
	auto replacement = ActionOf("Move", ValueType::VECTOR2);

	replacement.processors.push_back(InputProcessor{ .kind = ProcessorType::NORMALIZE, .settings = NormalizeProcessorSettings{} });

	bucket.Merge(BucketOf({ MapOf("Default", { replacement }, {}) }));

	const auto& map = bucket.actionMaps[0];

	REQUIRE(map.actions.size() == 2);
	CHECK(map.actions[0].name == "Move");
	CHECK(map.actions[0].processors.size() == 1);
	CHECK(map.bindings.size() == 2);
}


TEST_CASE("Merge refuses to replace an action with one of a different value type")
{
	auto bucket = DefaultBucket();

	CHECK_THROWS_AS(bucket.Merge(BucketOf({ MapOf("Default", { ActionOf("Move", ValueType::FLOAT) }, {}) })), std::runtime_error);
}


TEST_CASE("Merge changes nothing when it throws")
{
	auto bucket = DefaultBucket();

	CHECK_THROWS(bucket.Merge(BucketOf(
		{
			MapOf("Extra", { ActionOf("Fire") }, { SimpleBinding("Fire_Click", "Fire") }),
			MapOf("Default", { ActionOf("Move", ValueType::FLOAT) }, {})
		})));

	CHECK(bucket.actionMaps.size() == 1);
	CHECK(bucket.actionMaps[0].actions[0].valueType == ValueType::VECTOR2);
}


TEST_CASE("Merge throws when the other bucket repeats a name within itself")
{
	auto bucket = DefaultBucket();

	SUBCASE("map")
	{
		CHECK_THROWS_AS(bucket.Merge(BucketOf({ MapOf("Extra", {}, {}), MapOf("Extra", {}, {}) })), std::runtime_error);
	}

	SUBCASE("action")
	{
		CHECK_THROWS_AS(bucket.Merge(BucketOf({ MapOf("Extra", { ActionOf("Fire"), ActionOf("Fire") }, {}) })), std::runtime_error);
	}

	SUBCASE("binding")
	{
		CHECK_THROWS_AS(
			bucket.Merge(BucketOf({ MapOf("Extra", { ActionOf("Fire") }, { SimpleBinding("Click", "Fire"), SimpleBinding("Click", "Fire") }) })),
			std::runtime_error);
	}
}


TEST_CASE("Layers stack: a later layer replaces what an earlier one added")
{
	auto bucket = DefaultBucket();

	bucket.Merge(BucketOf({ MapOf("Default", { ActionOf("Dash") }, { SimpleBinding("Dash_Shift", "Dash", 5) }) }));
	bucket.Merge(BucketOf({ MapOf("Default", { ActionOf("Dash") }, { SimpleBinding("Dash_Shift", "Dash", 6) }) }));

	const auto& map = bucket.actionMaps[0];

	REQUIRE(map.bindings.size() == 3);
	CHECK(std::get<int>(map.bindings[2].input.value) == 6);
}


// ---------- Validate ----------


TEST_CASE("Validate accepts a well-formed bucket")
{
	CHECK_NOTHROW(DefaultBucket().Validate());
}


TEST_CASE("Validate accepts an empty bucket")
{
	CHECK_NOTHROW(InputActionMapBucket().Validate());
}


TEST_CASE("Validate rejects duplicate names")
{
	SUBCASE("maps")
	{
		auto bucket = BucketOf({ MapOf("A", {}, {}), MapOf("A", {}, {}) });

		CHECK_THROWS_AS(bucket.Validate(), std::runtime_error);
	}

	SUBCASE("actions in a map")
	{
		auto bucket = BucketOf({ MapOf("A", { ActionOf("X"), ActionOf("X") }, { SimpleBinding("B", "X") }) });

		CHECK_THROWS_AS(bucket.Validate(), std::runtime_error);
	}

	SUBCASE("bindings in a map")
	{
		auto bucket = BucketOf({ MapOf("A", { ActionOf("X") }, { SimpleBinding("B", "X"), SimpleBinding("B", "X") }) });

		CHECK_THROWS_AS(bucket.Validate(), std::runtime_error);
	}

	SUBCASE("the same name in different maps is fine")
	{
		auto bucket = BucketOf(
			{
				MapOf("A", { ActionOf("X") }, { SimpleBinding("B", "X") }),
				MapOf("C", { ActionOf("X") }, { SimpleBinding("B", "X") })
			});

		CHECK_NOTHROW(bucket.Validate());
	}
}


TEST_CASE("Validate rejects a binding that names an action the map does not have")
{
	auto bucket = BucketOf({ MapOf("A", { ActionOf("X") }, { SimpleBinding("B", "X"), SimpleBinding("Typo", "Y") }) });

	CHECK_THROWS_AS(bucket.Validate(), std::runtime_error);
}


TEST_CASE("Validate rejects an action without bindings")
{
	auto bucket = BucketOf({ MapOf("A", { ActionOf("X"), ActionOf("Lonely") }, { SimpleBinding("B", "X") }) });

	CHECK_THROWS_AS(bucket.Validate(), std::runtime_error);
}


TEST_CASE("Validate rejects a binding whose value the action cannot hold")
{
	SUBCASE("a Simple binding on a Vector2 action")
	{
		auto bucket = BucketOf({ MapOf("A", { ActionOf("X", ValueType::VECTOR2) }, { SimpleBinding("B", "X") }) });

		CHECK_THROWS_AS(bucket.Validate(), std::runtime_error);
	}

	SUBCASE("a Composite2D binding on a float action")
	{
		auto bucket = BucketOf({ MapOf("A", { ActionOf("X", ValueType::FLOAT) }, { BindingOfType("B", "X", BindingType::COMPOSITE_2D) }) });

		CHECK_THROWS_AS(bucket.Validate(), std::runtime_error);
	}

	SUBCASE("an Axis2D binding on a bool action")
	{
		auto bucket = BucketOf({ MapOf("A", { ActionOf("X", ValueType::BOOL) }, { BindingOfType("B", "X", BindingType::AXIS_2D) }) });

		CHECK_THROWS_AS(bucket.Validate(), std::runtime_error);
	}

	SUBCASE("a Composite1D binding on a Vector2 action")
	{
		auto bucket = BucketOf({ MapOf("A", { ActionOf("X", ValueType::VECTOR2) }, { BindingOfType("B", "X", BindingType::COMPOSITE_1D) }) });

		CHECK_THROWS_AS(bucket.Validate(), std::runtime_error);
	}
}


TEST_CASE("Validate accepts every pairing that fits")
{
	auto bucket = BucketOf(
		{
			MapOf(
				"A",
				{
					ActionOf("Flag", ValueType::BOOL),
					ActionOf("Amount", ValueType::FLOAT),
					ActionOf("Axis1", ValueType::FLOAT),
					ActionOf("Dir", ValueType::VECTOR2),
					ActionOf("Stick", ValueType::VECTOR2)
				},
				{
					SimpleBinding("B1", "Flag"),
					SimpleBinding("B2", "Amount"),
					BindingOfType("B3", "Axis1", BindingType::COMPOSITE_1D),
					BindingOfType("B4", "Dir", BindingType::COMPOSITE_2D),
					BindingOfType("B5", "Stick", BindingType::AXIS_2D)
				})
		});

	CHECK_NOTHROW(bucket.Validate());
}


TEST_CASE("Validate lets an action of type Any take every binding")
{
	auto bucket = BucketOf(
		{
			MapOf(
				"A",
				{ ActionOf("X", ValueType::ANY) },
				{ SimpleBinding("B1", "X"), BindingOfType("B2", "X", BindingType::COMPOSITE_2D), BindingOfType("B3", "X", BindingType::AXIS_2D) })
		});

	CHECK_NOTHROW(bucket.Validate());
}


TEST_CASE("Validate reports every problem, not only the first")
{
	auto bucket = BucketOf(
		{
			MapOf(
				"A",
				{ ActionOf("X"), ActionOf("Lonely") },
				{ SimpleBinding("B", "X"), SimpleBinding("Typo", "Nope") })
		});

	try
	{
		bucket.Validate();
		FAIL("Validate should have thrown");
	}
	catch (const std::runtime_error& error)
	{
		auto message = std::string(error.what());

		CHECK(message.find("A/Typo") != std::string::npos);
		CHECK(message.find("A/Lonely") != std::string::npos);
	}
}


TEST_CASE("A merge of two valid layers stays valid")
{
	auto bucket = DefaultBucket();

	bucket.Merge(BucketOf(
		{
			MapOf("Default", { ActionOf("Dash") }, { SimpleBinding("Dash_Shift", "Dash", 5), SimpleBinding("Jump_Pad", "Jump", 9) }),
			MapOf("Playground", { ActionOf("Fire") }, { SimpleBinding("Fire_Click", "Fire") })
		}));

	CHECK_NOTHROW(bucket.Validate());
}


TEST_SUITE_END();