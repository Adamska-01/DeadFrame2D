#include <doctest.h>
#include "Models/Input/ActionMap/Processors/InputProcessor.h"
#include <nlohmann/json.hpp>


using namespace DF2D::Models;


TEST_SUITE_BEGIN("InputProcessor");


TEST_CASE("Deadzone processor round-trips through JSON")
{
	InputProcessor processor;
	processor.kind = ProcessorType::DEADZONE;
	processor.settings = DeadzoneProcessorSettings{ 0.25f };

	nlohmann::json j = processor;
	InputProcessor parsed = j.get<InputProcessor>();

	CHECK(parsed.kind == ProcessorType::DEADZONE);
	REQUIRE(std::holds_alternative<DeadzoneProcessorSettings>(parsed.settings));
	CHECK(std::get<DeadzoneProcessorSettings>(parsed.settings).threshold == doctest::Approx(0.25f));
}


TEST_CASE("Scale processor round-trips through JSON")
{
	InputProcessor processor;
	processor.kind = ProcessorType::SCALE;
	processor.settings = ScaleProcessorSettings{ 2.0f };

	nlohmann::json j = processor;
	InputProcessor parsed = j.get<InputProcessor>();

	CHECK(parsed.kind == ProcessorType::SCALE);
	REQUIRE(std::holds_alternative<ScaleProcessorSettings>(parsed.settings));
	CHECK(std::get<ScaleProcessorSettings>(parsed.settings).factor == doctest::Approx(2.0f));
}


TEST_CASE("Clamp processor round-trips through JSON")
{
	InputProcessor processor;
	processor.kind = ProcessorType::CLAMP;
	processor.settings = ClampProcessorSettings{ -1.0f, 1.0f };

	nlohmann::json j = processor;
	InputProcessor parsed = j.get<InputProcessor>();

	CHECK(parsed.kind == ProcessorType::CLAMP);
	REQUIRE(std::holds_alternative<ClampProcessorSettings>(parsed.settings));

	auto settings = std::get<ClampProcessorSettings>(parsed.settings);

	CHECK(settings.min == doctest::Approx(-1.0f));
	CHECK(settings.max == doctest::Approx(1.0f));
}


TEST_CASE("Invert processor round-trips through JSON with empty settings")
{
	InputProcessor processor;
	processor.kind = ProcessorType::INVERT;
	processor.settings = InvertProcessorSettings{};

	nlohmann::json j = processor;
	InputProcessor parsed = j.get<InputProcessor>();

	CHECK(parsed.kind == ProcessorType::INVERT);
	CHECK(std::holds_alternative<InvertProcessorSettings>(parsed.settings));
}


TEST_CASE("Invert processor keeps its per-axis flags through JSON")
{
	InputProcessor processor;
	processor.kind = ProcessorType::INVERT;
	processor.settings = InvertProcessorSettings{ .invertX = false, .invertY = true };

	nlohmann::json j = processor;
	InputProcessor parsed = j.get<InputProcessor>();

	REQUIRE(std::holds_alternative<InvertProcessorSettings>(parsed.settings));

	auto settings = std::get<InvertProcessorSettings>(parsed.settings);

	CHECK(settings.invertX == false);
	CHECK(settings.invertY == true);
}


TEST_CASE("A bare Invert in JSON still flips everything")
{
	auto j = nlohmann::json::parse(R"({ "kind": "Invert" })");
	InputProcessor parsed = j.get<InputProcessor>();

	REQUIRE(std::holds_alternative<InvertProcessorSettings>(parsed.settings));
	CHECK(std::get<InvertProcessorSettings>(parsed.settings).invertX == true);
	CHECK(std::get<InvertProcessorSettings>(parsed.settings).invertY == true);
}


TEST_CASE("Invert settings with only invertY leave invertX on")
{
	auto j = nlohmann::json::parse(R"({ "kind": "Invert", "settings": { "invertX": false } })");
	InputProcessor parsed = j.get<InputProcessor>();

	auto settings = std::get<InvertProcessorSettings>(parsed.settings);

	CHECK(settings.invertX == false);
	CHECK(settings.invertY == true);
}


TEST_CASE("ClampMagnitude processor round-trips through JSON")
{
	InputProcessor processor;
	processor.kind = ProcessorType::CLAMP_MAGNITUDE;
	processor.settings = ClampMagnitudeProcessorSettings{ 2.5f };

	nlohmann::json j = processor;

	CHECK(j["kind"] == "ClampMagnitude");

	InputProcessor parsed = j.get<InputProcessor>();

	REQUIRE(std::holds_alternative<ClampMagnitudeProcessorSettings>(parsed.settings));
	CHECK(std::get<ClampMagnitudeProcessorSettings>(parsed.settings).max == doctest::Approx(2.5f));
}


TEST_CASE("A bare ClampMagnitude in JSON limits to length 1")
{
	auto j = nlohmann::json::parse(R"({ "kind": "ClampMagnitude" })");
	InputProcessor parsed = j.get<InputProcessor>();

	REQUIRE(std::holds_alternative<ClampMagnitudeProcessorSettings>(parsed.settings));
	CHECK(std::get<ClampMagnitudeProcessorSettings>(parsed.settings).max == doctest::Approx(1.0f));
}


TEST_CASE("Normalize processor round-trips through JSON with empty settings")
{
	InputProcessor processor;
	processor.kind = ProcessorType::NORMALIZE;
	processor.settings = NormalizeProcessorSettings{};

	nlohmann::json j = processor;
	InputProcessor parsed = j.get<InputProcessor>();

	CHECK(parsed.kind == ProcessorType::NORMALIZE);
	CHECK(std::holds_alternative<NormalizeProcessorSettings>(parsed.settings));
}


TEST_SUITE_END();