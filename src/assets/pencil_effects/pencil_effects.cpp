#include "assets/pencil_effects/pencil_effects.h"
#include "base/strings/strings.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

const assets::pencil_mod_info assets::pencil_mod_infos [ pencil_mod_count ] = {
	{ L"smooth", { L"strength", L"passes", L"", L"" }, { 0.5f, 4.0f, 0.0f, 0.0f }, false, L"Evens out shaky lines; the ends stay put." },
	{ L"subdivide", { L"levels", L"", L"", L"" }, { 2.0f, 0.0f, 0.0f, 0.0f }, false, L"Rounds corners by cutting each one in two, once per level." },
	{ L"simplify", { L"tolerance", L"", L"", L"" }, { 0.5f, 0.0f, 0.0f, 0.0f }, false, L"Drops points that sit within the tolerance of a straight line." },
	{ L"noise", { L"amount", L"scale", L"seed", L"speed" }, { 0.6f, 6.0f, 1.0f, 0.0f }, false, L"Makes lines wobble like a hand-drawn sketch; speed above zero makes it boil over frames." },
	{ L"thickness", { L"factor", L"", L"", L"" }, { 2.0f, 0.0f, 0.0f, 0.0f }, false, L"Scales the width of every line." },
	{ L"tint", { L"r", L"g", L"b", L"amount" }, { 0.9f, 0.2f, 0.1f, 0.5f }, false, L"Mixes a color into the lines." },
	{ L"offset", { L"x", L"y", L"z", L"" }, { 0.0f, 0.0f, 5.0f, 0.0f }, false, L"Moves the lines in scene units." },
	{ L"array", { L"count", L"x", L"y", L"z" }, { 3.0f, 10.0f, 0.0f, 0.0f }, false, L"Repeats the lines, each copy one step further along." },
	{ L"mirror", { L"axis", L"center", L"", L"" }, { 0.0f, 0.0f, 0.0f, 0.0f }, false, L"Adds a mirrored copy across x (0), y (1) or z (2) at the center." },
	{ L"build", { L"start", L"length", L"", L"" }, { 0.0f, 24.0f, 0.0f, 0.0f }, false, L"Draws the lines on over time, in drawing order, from the start frame over length frames." },
	{ L"shadow", { L"x", L"y", L"z", L"darkness" }, { 0.6f, -0.6f, -0.6f, 0.8f }, true, L"Adds a darker copy offset behind the lines." },
	{ L"glow", { L"width", L"strength", L"", L"" }, { 3.0f, 2.0f, 0.0f, 0.0f }, true, L"Adds a wide glowing halo of the line's color behind it; it lights renders." },
	{ L"outline", { L"width", L"r", L"g", L"b" }, { 1.8f, 0.05f, 0.05f, 0.06f }, true, L"Adds a wider line of another color behind, as a border." }
};

int32_t assets::pencil_mod_find ( const wchar_t* name ) {

	for ( int32_t k = 0; name && k < pencil_mod_count; k++ )
		if ( base::same_text ( name, pencil_mod_infos [ k ].name ) )
			return k;

	return -1;

}

float assets::pencil_line_length ( const pencil_line& line ) {

	float total = 0.0f;

	for ( int32_t p = 3; p + 2 < line.points.count ( ); p += 3 ) {

		float d [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			d [ k ] = line.points [ static_cast < size_t > ( p + k ) ] - line.points [ static_cast < size_t > ( p - 3 + k ) ];

		total += math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

	}

	return total;

}

float assets::pencil_hash ( int32_t a, int32_t b, int32_t c ) {

	uint32_t h = static_cast < uint32_t > ( a ) * 374761393u + static_cast < uint32_t > ( b ) * 668265263u + static_cast < uint32_t > ( c ) * 2246822519u;

	h = ( h ^ ( h >> 13 ) ) * 1274126177u;
	h ^= h >> 16;

	return static_cast < float > ( h & 0xFFFFFFu ) / static_cast < float > ( 0xFFFFFFu ) * 2.0f - 1.0f;

}

float assets::pencil_wave ( float t, int32_t channel, int32_t seed ) {

	int32_t cell = static_cast < int32_t > ( math::floor ( t ) );
	float f = t - static_cast < float > ( cell );
	float s = f * f * ( 3.0f - 2.0f * f );
	float a = pencil_hash ( cell, channel, seed );
	float b = pencil_hash ( cell + 1, channel, seed );

	return a + ( b - a ) * s;

}

void assets::pencil_simplify ( base::list < float >& points, float tolerance ) {

	int32_t count = points.count ( ) / 3;

	if ( count < 3 )
		return;

	base::list < uint8_t > keep;
	base::list < int32_t > stack;

	keep.fill ( static_cast < size_t > ( count ), 0 );
	keep [ 0 ] = 1;
	keep [ static_cast < size_t > ( count - 1 ) ] = 1;
	stack.push ( 0 );
	stack.push ( count - 1 );

	while ( stack.count ( ) >= 2 ) {

		int32_t last = stack.back ( );

		stack.pop ( );

		int32_t first = stack.back ( );

		stack.pop ( );

		const float* a = points.data ( ) + first * 3;
		const float* b = points.data ( ) + last * 3;
		float ab [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
		float span = ab [ 0 ] * ab [ 0 ] + ab [ 1 ] * ab [ 1 ] + ab [ 2 ] * ab [ 2 ];
		float worst = 0.0f;
		int32_t at = -1;

		for ( int32_t i = first + 1; i < last; i++ ) {

			const float* p = points.data ( ) + i * 3;
			float ap [ 3 ] = { p [ 0 ] - a [ 0 ], p [ 1 ] - a [ 1 ], p [ 2 ] - a [ 2 ] };
			float t = span > 1e-12f ? base::clamp ( ( ap [ 0 ] * ab [ 0 ] + ap [ 1 ] * ab [ 1 ] + ap [ 2 ] * ab [ 2 ] ) / span, 0.0f, 1.0f ) : 0.0f;
			float d [ 3 ] = { ap [ 0 ] - ab [ 0 ] * t, ap [ 1 ] - ab [ 1 ] * t, ap [ 2 ] - ab [ 2 ] * t };
			float off = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

			if ( off > worst ) {

				worst = off;
				at = i;

			}

		}

		if ( at >= 0 && worst > tolerance ) {

			keep [ static_cast < size_t > ( at ) ] = 1;
			stack.push ( first );
			stack.push ( at );
			stack.push ( at );
			stack.push ( last );

		}

	}

	base::list < float > kept;

	for ( int32_t i = 0; i < count; i++ )
		if ( keep [ static_cast < size_t > ( i ) ] )
			for ( int32_t k = 0; k < 3; k++ )
				kept.push ( points [ static_cast < size_t > ( i * 3 + k ) ] );

	points = static_cast < base::list < float >&& > ( kept );

}

void assets::pencil_chaikin ( base::list < float >& points ) {

	int32_t count = points.count ( ) / 3;

	if ( count < 3 || count * 2 > pencil_line_points )
		return;

	base::list < float > made;

	for ( int32_t k = 0; k < 3; k++ )
		made.push ( points [ static_cast < size_t > ( k ) ] );

	for ( int32_t i = 0; i + 1 < count; i++ ) {

		const float* a = points.data ( ) + i * 3;
		const float* b = points.data ( ) + ( i + 1 ) * 3;

		for ( int32_t k = 0; k < 3; k++ )
			made.push ( a [ k ] * 0.75f + b [ k ] * 0.25f );

		for ( int32_t k = 0; k < 3; k++ )
			made.push ( a [ k ] * 0.25f + b [ k ] * 0.75f );

	}

	for ( int32_t k = 0; k < 3; k++ )
		made.push ( points [ static_cast < size_t > ( ( count - 1 ) * 3 + k ) ] );

	points = static_cast < base::list < float >&& > ( made );

}

bool assets::apply_pencil_mod ( const pencil_mod& mod, float frame, base::list < pencil_line >& lines ) {

	if ( !mod.enabled )
		return true;

	const float* v = mod.values;
	int32_t original = lines.count ( );

	auto wanted = [ & ] ( const pencil_line& line ) {

		return mod.layer.empty ( ) || base::same_text ( mod.layer.get ( ), line.layer.get ( ) );

	};

	if ( mod.kind == pencil_mod_kind::BUILD ) {

		float total = 0.0f;

		for ( const pencil_line& line : lines )
			total += wanted ( line ) ? pencil_line_length ( line ) : 0.0f;

		float shown = total * base::clamp ( v [ 1 ] > 0.0f ? ( frame - v [ 0 ] ) / v [ 1 ] : 1.0f, 0.0f, 1.0f );

		for ( int32_t l = 0; l < lines.count ( ); l++ ) {

			pencil_line& line = lines [ static_cast < size_t > ( l ) ];

			if ( !wanted ( line ) )
				continue;

			float length = pencil_line_length ( line );

			if ( shown >= length ) {

				shown -= length;

				continue;

			}

			base::list < float > cut;
			float walked = 0.0f;

			for ( int32_t k = 0; k < 3 && line.points.count ( ) >= 3; k++ )
				cut.push ( line.points [ static_cast < size_t > ( k ) ] );

			for ( int32_t p = 3; p + 2 < line.points.count ( ) && shown > 0.0f; p += 3 ) {

				const float* a = line.points.data ( ) + p - 3;
				const float* b = line.points.data ( ) + p;
				float d [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
				float step = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );
				float t = step > 1e-9f ? base::min ( ( shown - walked ) / step, 1.0f ) : 1.0f;

				if ( t <= 0.0f )
					break;

				for ( int32_t k = 0; k < 3; k++ )
					cut.push ( a [ k ] + d [ k ] * t );

				walked += step;

				if ( t < 1.0f )
					break;

			}

			line.points = cut.count ( ) >= 6 ? static_cast < base::list < float >&& > ( cut ) : base::list < float > ( );
			shown = 0.0f;

		}

		for ( int32_t l = lines.count ( ) - 1; l >= 0; l-- )
			if ( lines [ static_cast < size_t > ( l ) ].points.count ( ) < 6 )
				lines.remove_at ( static_cast < size_t > ( l ) );

		return true;

	}

	for ( int32_t l = 0; l < original; l++ ) {

		if ( !wanted ( lines [ static_cast < size_t > ( l ) ] ) )
			continue;

		pencil_line& line = lines [ static_cast < size_t > ( l ) ];
		int32_t count = line.points.count ( ) / 3;

		switch ( mod.kind ) {

			case pencil_mod_kind::SMOOTH: {

				float strength = base::clamp ( v [ 0 ], 0.0f, 1.0f );
				int32_t passes = base::clamp ( static_cast < int32_t > ( v [ 1 ] ), 1, 50 );

				for ( int32_t pass = 0; pass < passes; pass++ ) {

					base::list < float > before = line.points;

					for ( int32_t i = 1; i + 1 < count; i++ )
						for ( int32_t k = 0; k < 3; k++ ) {

							float middle = ( before [ static_cast < size_t > ( ( i - 1 ) * 3 + k ) ] + before [ static_cast < size_t > ( ( i + 1 ) * 3 + k ) ] ) * 0.5f;
							float& value = line.points [ static_cast < size_t > ( i * 3 + k ) ];

							value += ( middle - value ) * strength;

						}

				}

				break;

			}

			case pencil_mod_kind::SUBDIVIDE:

				for ( int32_t level = 0; level < base::clamp ( static_cast < int32_t > ( v [ 0 ] ), 1, 5 ); level++ )
					pencil_chaikin ( line.points );

				break;

			case pencil_mod_kind::SIMPLIFY:

				pencil_simplify ( line.points, base::max ( v [ 0 ], 0.0f ) );

				break;

			case pencil_mod_kind::NOISE: {

				float scale = base::max ( v [ 1 ], 0.5f );
				int32_t seed = static_cast < int32_t > ( v [ 2 ] ) * 7919 + l * 104729;
				float shift = v [ 3 ] > 0.0f ? math::floor ( frame * v [ 3 ] ) * 3.17f : 0.0f;

				for ( int32_t i = 0; i < count; i++ )
					for ( int32_t k = 0; k < 3; k++ )
						line.points [ static_cast < size_t > ( i * 3 + k ) ] += pencil_wave ( static_cast < float > ( i ) / scale + shift, k, seed ) * v [ 0 ];

				break;

			}

			case pencil_mod_kind::THICKNESS:

				line.thickness = base::clamp ( line.thickness * v [ 0 ], 0.005f, 100.0f );

				break;

			case pencil_mod_kind::TINT:

				for ( int32_t k = 0; k < 3; k++ )
					line.color [ k ] += ( v [ k ] - line.color [ k ] ) * base::clamp ( v [ 3 ], 0.0f, 1.0f );

				break;

			case pencil_mod_kind::OFFSET:

				for ( int32_t i = 0; i < count; i++ )
					for ( int32_t k = 0; k < 3; k++ )
						line.points [ static_cast < size_t > ( i * 3 + k ) ] += v [ k ];

				break;

			case pencil_mod_kind::ARRAY: {

				int32_t copies = base::clamp ( static_cast < int32_t > ( v [ 0 ] ), 1, 64 );

				for ( int32_t c = 1; c < copies && lines.count ( ) < pencil_line_limit; c++ ) {

					pencil_line made = lines [ static_cast < size_t > ( l ) ];

					for ( int32_t i = 0; i < count; i++ )
						for ( int32_t k = 0; k < 3; k++ )
							made.points [ static_cast < size_t > ( i * 3 + k ) ] += v [ 1 + k ] * static_cast < float > ( c );

					lines.push ( static_cast < pencil_line&& > ( made ) );

				}

				break;

			}

			case pencil_mod_kind::MIRROR: {

				if ( lines.count ( ) >= pencil_line_limit )
					break;

				int32_t axis = base::clamp ( static_cast < int32_t > ( v [ 0 ] ), 0, 2 );
				pencil_line made = lines [ static_cast < size_t > ( l ) ];

				for ( int32_t i = 0; i < count; i++ ) {

					float& value = made.points [ static_cast < size_t > ( i * 3 + axis ) ];

					value = v [ 1 ] * 2.0f - value;

				}

				lines.push ( static_cast < pencil_line&& > ( made ) );

				break;

			}

			case pencil_mod_kind::SHADOW:
			case pencil_mod_kind::GLOW:
			case pencil_mod_kind::OUTLINE: {

				if ( lines.count ( ) >= pencil_line_limit )
					break;

				pencil_line made = lines [ static_cast < size_t > ( l ) ];

				if ( mod.kind == pencil_mod_kind::SHADOW ) {

					for ( int32_t i = 0; i < count; i++ )
						for ( int32_t k = 0; k < 3; k++ )
							made.points [ static_cast < size_t > ( i * 3 + k ) ] += v [ k ];

					for ( float& value : made.color )
						value *= 1.0f - base::clamp ( v [ 3 ], 0.0f, 1.0f );

					made.push = made.thickness;

				} else if ( mod.kind == pencil_mod_kind::GLOW ) {

					made.thickness *= base::max ( v [ 0 ], 1.0f );
					made.glow = base::max ( v [ 1 ], 0.0f );
					made.push = made.thickness;

					for ( float& value : made.color )
						value = value * 0.6f + 0.4f;

				} else {

					made.thickness *= base::max ( v [ 0 ], 1.0f );
					made.push = made.thickness;

					for ( int32_t k = 0; k < 3; k++ )
						made.color [ k ] = v [ 1 + k ];

				}

				lines.insert ( static_cast < size_t > ( l ), static_cast < pencil_line&& > ( made ) );
				l++;
				original++;

				break;

			}

			default:

				return false;

		}

	}

	return true;

}

bool assets::pencil_fill ( const base::list < float >& points, base::list < uint32_t >& triangles ) {

	int32_t count = points.count ( ) / 3;

	triangles.clear ( );

	if ( count < 3 )
		return false;

	float normal [ 3 ] = { };

	for ( int32_t i = 0; i < count; i++ ) {

		const float* a = points.data ( ) + i * 3;
		const float* b = points.data ( ) + ( ( i + 1 ) % count ) * 3;

		normal [ 0 ] += ( a [ 1 ] - b [ 1 ] ) * ( a [ 2 ] + b [ 2 ] );
		normal [ 1 ] += ( a [ 2 ] - b [ 2 ] ) * ( a [ 0 ] + b [ 0 ] );
		normal [ 2 ] += ( a [ 0 ] - b [ 0 ] ) * ( a [ 1 ] + b [ 1 ] );

	}

	int32_t drop = math::abs ( normal [ 0 ] ) > math::abs ( normal [ 1 ] ) ? ( math::abs ( normal [ 0 ] ) > math::abs ( normal [ 2 ] ) ? 0 : 2 ) : ( math::abs ( normal [ 1 ] ) > math::abs ( normal [ 2 ] ) ? 1 : 2 );
	int32_t u = ( drop + 1 ) % 3;
	int32_t v = ( drop + 2 ) % 3;
	float turn = normal [ drop ] >= 0.0f ? 1.0f : -1.0f;
	base::list < int32_t > left;

	if ( math::abs ( normal [ drop ] ) < 1e-12f )
		return false;

	for ( int32_t i = 0; i < count; i++ )
		left.push ( i );

	auto cross = [ & ] ( int32_t a, int32_t b, int32_t c ) {

		const float* p = points.data ( ) + a * 3;
		const float* q = points.data ( ) + b * 3;
		const float* r = points.data ( ) + c * 3;

		return ( ( q [ u ] - p [ u ] ) * ( r [ v ] - p [ v ] ) - ( q [ v ] - p [ v ] ) * ( r [ u ] - p [ u ] ) ) * turn;

	};

	int32_t guard = count * count + 8;

	while ( left.count ( ) > 3 && guard-- > 0 ) {

		bool clipped = false;

		for ( int32_t i = 0; i < left.count ( ) && !clipped; i++ ) {

			int32_t a = left [ static_cast < size_t > ( ( i + left.count ( ) - 1 ) % left.count ( ) ) ];
			int32_t b = left [ static_cast < size_t > ( i ) ];
			int32_t c = left [ static_cast < size_t > ( ( i + 1 ) % left.count ( ) ) ];

			if ( cross ( a, b, c ) <= 0.0f )
				continue;

			bool empty = true;

			for ( int32_t k = 0; k < left.count ( ) && empty; k++ ) {

				int32_t p = left [ static_cast < size_t > ( k ) ];

				if ( p == a || p == b || p == c )
					continue;

				empty = !( cross ( a, b, p ) >= 0.0f && cross ( b, c, p ) >= 0.0f && cross ( c, a, p ) >= 0.0f );

			}

			if ( !empty )
				continue;

			triangles.push ( static_cast < uint32_t > ( a ) );
			triangles.push ( static_cast < uint32_t > ( b ) );
			triangles.push ( static_cast < uint32_t > ( c ) );
			left.remove_at ( static_cast < size_t > ( i ) );
			clipped = true;

		}

		if ( !clipped )
			left.remove_at ( 0 );

	}

	if ( left.count ( ) == 3 )
		for ( int32_t k = 0; k < 3; k++ )
			triangles.push ( static_cast < uint32_t > ( left [ static_cast < size_t > ( k ) ] ) );

	return triangles.count ( ) >= 3;

}

int32_t assets::pencil_rub ( const base::list < float >& points, const float* center, float radius, base::list < base::list < float > >& pieces ) {

	int32_t count = points.count ( ) / 3;
	int32_t removed = 0;
	base::list < float > run;

	pieces.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		const float* p = points.data ( ) + i * 3;
		float d [ 3 ] = { p [ 0 ] - center [ 0 ], p [ 1 ] - center [ 1 ], p [ 2 ] - center [ 2 ] };
		bool gone = d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] < radius * radius;

		if ( !gone ) {

			for ( int32_t k = 0; k < 3; k++ )
				run.push ( p [ k ] );

			continue;

		}

		removed++;

		if ( run.count ( ) >= 6 )
			pieces.push ( run );

		run.clear ( );

	}

	if ( run.count ( ) >= 6 )
		pieces.push ( run );

	return removed;

}