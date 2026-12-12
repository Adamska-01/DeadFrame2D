#include "Factories/Products/Input/Processors/ClampMagnitudeProcessor.h"
#include <doctest.h>


using namespace DF2D::Core;
using namespace DF2D::Factories;
using namespace DF2D::Models;


TEST_SUITE_BEGIN("ClampMagnitudeProcessor");


TEST_CASE("GetType returns CLAMP_MAGNITUDE")
{
	auto processor = ClampMagnitudeProcessor();

	CHECK(processor.GetType() == ProcessorType::CLAMP_MAGNITUDE);
}


TEST_CASE("Process shortens a vector that is too long and keeps its direction")
{
	auto processor = ClampMagnitudeProcessor(1.0f);
	auto value = Vector2F(3.0f, 4.0f);

	processor.Process(value);

	CHECK(value.Magnitude() == doctest::Approx(1.0f));
	CHECK(value.x == doctest::Approx(0.6f));
	CHECK(value.y == doctest::Approx(0.8f));
}


TEST_CASE("Process leaves a shorter vector alone, unlike Normalize")
{
	auto processor = ClampMagnitudeProcessor(1.0f);
	auto value = Vector2F(0.3f, 0.4f);

	processor.Process(value);

	CHECK(value == Vector2F(0.3f, 0.4f));
}


TEST_CASE("Process leaves a zero vector alone")
{
	auto processor = ClampMagnitudeProcessor(1.0f);
	auto value = Vector2F(0.0f, 0.0f);

	processor.Process(value);

	CHECK(value == Vector2F::Zero);
}


TEST_CASE("Process stops a diagonal from being longer than a straight push")
{
	auto processor = ClampMagnitudeProcessor(1.0f);
	auto diagonal = Vector2F(1.0f, 1.0f);

	processor.Process(diagonal);

	CHECK(diagonal.Magnitude() == doctest::Approx(1.0f));
}


TEST_CASE("Process clamps a float to the limit on either side")
{
	auto processor = ClampMagnitudeProcessor(2.0f);
	auto high = 5.0f;
	auto low = -5.0f;
	auto inside = 1.5f;

	processor.Process(high);
	processor.Process(low);
	processor.Process(inside);

	CHECK(high == doctest::Approx(2.0f));
	CHECK(low == doctest::Approx(-2.0f));
	CHECK(inside == doctest::Approx(1.5f));
}


TEST_CASE("A negative limit is treated as zero")
{
	auto processor = ClampMagnitudeProcessor(-1.0f);

	CHECK(processor.GetMax() == doctest::Approx(0.0f));
}


TEST_CASE("SetMax changes the limit")
{
	auto processor = ClampMagnitudeProcessor(1.0f);

	processor.SetMax(3.0f);

	auto value = Vector2F(0.0f, 5.0f);

	processor.Process(value);

	CHECK(value.y == doctest::Approx(3.0f));
}


TEST_SUITE_END();