#pragma once

#include "base/list/list.h"
#include "base/text/text.h"

namespace assets {

	enum class pencil_mod_kind : int32_t {

		SMOOTH,
		SUBDIVIDE,
		SIMPLIFY,
		NOISE,
		THICKNESS,
		TINT,
		OFFSET,
		ARRAY,
		MIRROR,
		BUILD,
		SHADOW,
		GLOW,
		OUTLINE,
		COUNT

	};

	constexpr int32_t pencil_mod_count = static_cast < int32_t > ( pencil_mod_kind::COUNT );

	constexpr int32_t pencil_mod_values = 4;

	constexpr int32_t pencil_mod_limit = 32;

	constexpr int32_t pencil_line_limit = 20000;

	constexpr int32_t pencil_line_points = 65536;

	struct pencil_mod_info {

		const wchar_t* name;
		const wchar_t* values [ pencil_mod_values ];
		float defaults [ pencil_mod_values ];
		bool effect;
		const wchar_t* about;

	};

	extern const pencil_mod_info pencil_mod_infos [ pencil_mod_count ];

	struct pencil_mod {

		pencil_mod_kind kind = pencil_mod_kind::SMOOTH;
		base::text layer;
		float values [ pencil_mod_values ] = { };
		bool enabled = true;

	};

	struct pencil_line {

		base::text layer;
		base::list < float > points;
		float color [ 3 ] = { };
		float thickness = 0.4f;
		float glow = 0.0f;
		float push = 0.0f;
		bool filled = false;
		int32_t fill_style = 0;
		float fill_second [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float fill_angle = 0.0f;
		base::text fill_picture;

	};

	bool pencil_fill ( const base::list < float >& points, base::list < uint32_t >& triangles );

	int32_t pencil_rub ( const base::list < float >& points, const float* center, float radius, base::list < base::list < float > >& pieces );

	int32_t pencil_mod_find ( const wchar_t* name );

	bool apply_pencil_mod ( const pencil_mod& mod, float frame, base::list < pencil_line >& lines );

	float pencil_line_length ( const pencil_line& line );

	float pencil_hash ( int32_t a, int32_t b, int32_t c );

	float pencil_wave ( float t, int32_t channel, int32_t seed );

	void pencil_simplify ( base::list < float >& points, float tolerance );

	void pencil_chaikin ( base::list < float >& points );

}