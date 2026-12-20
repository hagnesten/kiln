#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "assets/wav/wav.h"
#include "render/typeface/typeface.h"

namespace assets {

	enum class strip_kind : int32_t {

		IMAGE,
		SEQUENCE,
		COLOR,
		SOUND,
		TEXT,
		VIDEO

	};

	constexpr int32_t strip_kind_count = 6;

	constexpr int32_t seq_glyph_count = 50;

	extern const wchar_t* const seq_glyph_letters;

	extern const uint8_t seq_glyphs [ seq_glyph_count ] [ 7 ];

	constexpr int32_t strip_limit = 256;

	constexpr int32_t seq_channel_count = 8;

	extern const wchar_t* const strip_kind_names [ strip_kind_count ];

	extern const wchar_t* const strip_blend_names [ 3 ];

	struct seq_strip {

		strip_kind kind = strip_kind::COLOR;
		base::text path;
		int32_t channel = 0;
		int32_t start = 0;
		int32_t length = 30;
		int32_t offset = 0;
		float color [ 3 ] = { 0.1f, 0.1f, 0.12f };
		float opacity = 1.0f;
		int32_t fade_in = 0;
		int32_t fade_out = 0;
		int32_t blend = 0;
		bool muted = false;
		float place [ 2 ] = { };
		float scale = 1.0f;
		int32_t wipe = 0;
		float turn = 0.0f;
		float crop [ 4 ] = { };
		base::text font;
		float text_size = 0.0f;
		float volume = 1.0f;

	};

	constexpr float seq_crop_most = 0.49f;

	constexpr float seq_text_size_default = 8.0f;

	constexpr int32_t seq_text_side_limit = 4096;

	extern const wchar_t* const strip_wipe_names [ 3 ];

	float seq_strip_reveal ( const seq_strip& strip, int32_t frame );

	struct seq_image {

		int32_t width = 0;
		int32_t height = 0;
		const uint8_t* bgra = nullptr;

	};

	typedef bool ( *seq_fetch ) ( void* context, const wchar_t* path, seq_image& out );

	typedef const wav_sound* ( *seq_fetch_sound ) ( void* context, const wchar_t* path );

	typedef const render::typeface* ( *seq_fetch_font ) ( void* context, const wchar_t* path );

	struct seq_picture {

		int32_t width = 0;
		int32_t height = 0;
		base::list < uint8_t > bgra;

	};

	constexpr int32_t seq_audio_rate = 48000;

	struct seq_project {

		int32_t width = 1280;
		int32_t height = 720;
		int32_t fps = 30;
		base::list < seq_strip > strips;

	};

	int32_t seq_find_kind ( const wchar_t* name );

	int32_t seq_length ( const seq_project& project );

	float seq_strip_weight ( const seq_strip& strip, int32_t frame );

	void seq_frame_path ( const wchar_t* pattern, int32_t number, base::text& out );

	void seq_frame ( const seq_project& project, int32_t frame, seq_fetch fetch, void* context, base::list < float >& rgb, seq_fetch_font fonts = nullptr );

	int32_t seq_text_width ( const wchar_t* text );

	void seq_text_picture ( const seq_project& project, const seq_strip& strip, const render::typeface* face, seq_picture& out );

	bool seq_has_sound ( const seq_project& project );

	bool seq_mix_audio ( const seq_project& project, seq_fetch_sound fetch, void* context, base::list < int16_t >& out );

	void seq_to_bgra ( const base::list < float >& rgb, base::list < uint8_t >& bgra );

}