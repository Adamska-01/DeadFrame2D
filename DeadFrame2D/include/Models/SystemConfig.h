#pragma once
#include "Constants/Paths/ResourcePaths.h"
#include "Models/Audio/AudioConfig.h"
#include "Models/Input/ActionMap/InputActionMapBucket.h"
#include "Models/Rendering/RendererConfig.h"
#include "Models/Window/WindowConfig.h"
#include "Physics/PhysicsConfig.h"
#include "Utilities/IO/Serialization/JsonSerializer.h"


namespace DF2D::Models
{
	struct SystemConfig
	{
		WindowConfig window;

		RendererConfig rendering;

		AudioConfig audio;

		PhysicsConfig physics;

		InputActionMapBucket inputActionMaps;


		static SystemConfig LoadEngineDefaults()
		{
			using namespace DF2D::Constants;
			using namespace DF2D::Utilities;


			return SystemConfig
			{
				.window = JsonSerializer::DeserializeFromFile<WindowConfig>(Paths::Files::WINDOW_CONFIGURATION),
				.rendering = JsonSerializer::DeserializeFromFile<RendererConfig>(Paths::Files::RENDER_CONFIGURATION),
				.audio = JsonSerializer::DeserializeFromFile<AudioConfig>(Paths::Files::AUDIO_CONFIGURATION),
				.physics = JsonSerializer::DeserializeFromFile<PhysicsConfig>(Paths::Files::PHYSICS_CONFIGURATION),
				.inputActionMaps = JsonSerializer::DeserializeFromFile<InputActionMapBucket>(Paths::Files::INPUT_CONTROLS)
			};
		}
	};
}