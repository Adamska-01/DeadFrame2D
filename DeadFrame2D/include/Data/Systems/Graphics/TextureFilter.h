#pragma once


namespace DF2D::Data
{
	/** @brief How a texture is sampled when drawn at a size other than its own. */
	enum class TextureFilter
	{
		/** @brief Takes the closest pixel: hard edges, right for pixel art. The default. */
		NEAREST,

		/** @brief Blends neighbouring pixels: smooth edges, right for logos and other soft artwork. */
		LINEAR
	};
}
