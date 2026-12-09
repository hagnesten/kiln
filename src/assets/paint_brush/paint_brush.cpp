#include "assets/paint_brush/paint_brush.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/utility/utility.h"

const wchar_t* const assets::brush_mode_names [ brush_mode_count ] = { L"draw", L"erase", L"soften", L"smear", L"clone", L"stencil" };

const wchar_t* const assets::brush_mode_about [ brush_mode_count ] = {
	L"Paints the brush colour",
	L"Brings back the texture underneath",
	L"Blurs colours under the brush together",
	L"Drags colour along the stroke",
	L"Copies colour from elsewhere in the texture, offset by clone x and y texels",
	L"Paints a stencil that protects the texture from the other brushes; the stencil shows pink while painting"
};

int32_t assets::brush_find_mode ( const wchar_t* name ) {

	if ( !name || !*name )
		return -1;

	for ( int32_t m = 0; m < brush_mode_count; m++ )
		if ( base::same_text ( brush_mode_names [ m ], name ) )
			return m;

	return -1;

}

void assets::brush_ready ( paint_canvas& canvas ) {

	size_t texels = static_cast < size_t > ( canvas.size ) * static_cast < size_t > ( canvas.size );

	if ( canvas.color.size ( ) == texels * 3 )
		return;

	if ( canvas.base.size ( ) == texels * 3 )
		canvas.color = canvas.base;
	else
		canvas.color.fill ( texels * 3, 0.8f );

}

float assets::brush_weight ( const paint_brush& brush, float distance ) {

	if ( brush.radius <= 0.0f || distance >= brush.radius )
		return 0.0f;

	float t = distance / brush.radius;
	float hard = base::max ( 0.0f, base::min ( 0.99f, brush.hardness ) );

	return base::max ( 0.0f, base::min ( 1.0f, brush.strength ) ) * ( 1.0f - math::smoothstep ( hard, 1.0f, t ) );

}

int32_t assets::paint_dab ( paint_canvas& canvas, const paint_brush& brush, const brush_stamp& stamp, base::list < float >* layer_rgb, base::list < float >* layer_alpha ) {

	int32_t size = canvas.size;
	size_t texels = static_cast < size_t > ( size ) * static_cast < size_t > ( size );

	if ( size < 1 || brush.radius <= 0.0f )
		return 0;

	brush_ready ( canvas );

	base::list < float >& color = layer_rgb && layer_rgb->size ( ) == texels * 3 ? *layer_rgb : canvas.color;
	bool layered = &color != &canvas.color && layer_alpha && layer_alpha->size ( ) == texels;

	bool placed = canvas.position.size ( ) == texels * 3;
	bool covered = canvas.covered.size ( ) == texels;
	bool facing = canvas.normal.size ( ) == texels * 3 && stamp.normal [ 0 ] * stamp.normal [ 0 ] + stamp.normal [ 1 ] * stamp.normal [ 1 ] + stamp.normal [ 2 ] * stamp.normal [ 2 ] > 0.5f;
	bool has_base = canvas.base.size ( ) == texels * 3;

	if ( !stamp.uv && !placed )
		return 0;

	auto distance_of = [ & ] ( size_t at, const float* center ) {

		if ( stamp.uv ) {

			float u = ( static_cast < float > ( at % static_cast < size_t > ( size ) ) + 0.5f ) / static_cast < float > ( size ) - center [ 0 ];
			float v = ( static_cast < float > ( at / static_cast < size_t > ( size ) ) + 0.5f ) / static_cast < float > ( size ) - center [ 1 ];

			return math::sqrt ( u * u + v * v ) * 64.0f;

		}

		const float* p = canvas.position.data ( ) + at * 3;
		float dx = p [ 0 ] - center [ 0 ];
		float dy = p [ 1 ] - center [ 1 ];
		float dz = p [ 2 ] - center [ 2 ];

		return math::sqrt ( dx * dx + dy * dy + dz * dz );

	};

	auto usable = [ & ] ( size_t at ) {

		if ( !stamp.uv && covered && !canvas.covered [ at ] )
			return false;

		if ( !stamp.uv && facing ) {

			const float* n = canvas.normal.data ( ) + at * 3;

			if ( n [ 0 ] * stamp.normal [ 0 ] + n [ 1 ] * stamp.normal [ 1 ] + n [ 2 ] * stamp.normal [ 2 ] < 0.1f )
				return false;

		}

		return true;

	};

	float smear [ 3 ] = { };
	bool smearing = false;

	if ( brush.mode == brush_mode::SMEAR ) {

		if ( !stamp.has_previous )
			return 0;

		float total = 0.0f;
		float reach = brush.radius * 0.5f;

		for ( size_t at = 0; at < texels; at++ ) {

			if ( !usable ( at ) || distance_of ( at, stamp.previous ) >= reach )
				continue;

			for ( int32_t k = 0; k < 3; k++ )
				smear [ k ] += color [ at * 3 + static_cast < size_t > ( k ) ];

			total += 1.0f;

		}

		if ( total <= 0.0f )
			return 0;

		for ( float& value : smear )
			value /= total;

		smearing = true;

	}

	base::list < int32_t > touched;
	base::list < float > made;
	base::list < float > weights;

	for ( size_t at = 0; at < texels; at++ ) {

		if ( !usable ( at ) )
			continue;

		float w = brush_weight ( brush, distance_of ( at, stamp.center ) );

		if ( w <= 0.0f )
			continue;

		if ( brush.mode == brush_mode::STENCIL ) {

			if ( canvas.mask.size ( ) != texels )
				canvas.mask.fill ( texels, 1.0f );

			canvas.mask [ at ] *= 1.0f - w;
			touched.push ( -1 );

			continue;

		}

		if ( canvas.mask.size ( ) == texels )
			w *= canvas.mask [ at ];

		if ( w <= 0.0f )
			continue;

		const float* now = color.data ( ) + at * 3;
		float want [ 3 ] = { now [ 0 ], now [ 1 ], now [ 2 ] };
		int32_t x = static_cast < int32_t > ( at % static_cast < size_t > ( size ) );
		int32_t y = static_cast < int32_t > ( at / static_cast < size_t > ( size ) );

		switch ( brush.mode ) {

			case brush_mode::DRAW:
				for ( int32_t k = 0; k < 3; k++ )
					want [ k ] = brush.color [ k ];
				break;

			case brush_mode::ERASE:
				for ( int32_t k = 0; k < 3; k++ )
					want [ k ] = has_base ? canvas.base [ at * 3 + static_cast < size_t > ( k ) ] : 0.8f;
				break;

			case brush_mode::SOFTEN: {

				float sum [ 3 ] = { };
				float count = 0.0f;

				for ( int32_t oy = -1; oy <= 1; oy++ )
					for ( int32_t ox = -1; ox <= 1; ox++ ) {

						int32_t nx = x + ox;
						int32_t ny = y + oy;

						if ( nx < 0 || ny < 0 || nx >= size || ny >= size )
							continue;

						size_t near_at = static_cast < size_t > ( ny ) * static_cast < size_t > ( size ) + static_cast < size_t > ( nx );

						if ( covered && !canvas.covered [ near_at ] )
							continue;

						for ( int32_t k = 0; k < 3; k++ )
							sum [ k ] += color [ near_at * 3 + static_cast < size_t > ( k ) ];

						count += 1.0f;

					}

				for ( int32_t k = 0; k < 3; k++ )
					want [ k ] = count > 0.0f ? sum [ k ] / count : now [ k ];

				break;

			}

			case brush_mode::SMEAR:
				for ( int32_t k = 0; k < 3; k++ )
					want [ k ] = smearing ? smear [ k ] : now [ k ];
				break;

			case brush_mode::STENCIL:
				break;

			case brush_mode::CLONE: {

				int32_t sx = ( ( x + brush.clone [ 0 ] ) % size + size ) % size;
				int32_t sy = ( ( y + brush.clone [ 1 ] ) % size + size ) % size;
				size_t from = static_cast < size_t > ( sy ) * static_cast < size_t > ( size ) + static_cast < size_t > ( sx );

				for ( int32_t k = 0; k < 3; k++ )
					want [ k ] = color [ from * 3 + static_cast < size_t > ( k ) ];

				break;

			}

		}

		touched.push ( static_cast < int32_t > ( at ) );

		for ( int32_t k = 0; k < 3; k++ )
			made.push ( layered ? want [ k ] : now [ k ] + ( want [ k ] - now [ k ] ) * w );

		weights.push ( w );

	}

	for ( int32_t i = 0; i < touched.count ( ) && brush.mode != brush_mode::STENCIL; i++ ) {

		size_t at = static_cast < size_t > ( touched [ static_cast < size_t > ( i ) ] );

		if ( !layered ) {

			for ( int32_t k = 0; k < 3; k++ )
				color [ at * 3 + static_cast < size_t > ( k ) ] = made [ static_cast < size_t > ( i * 3 + k ) ];

			continue;

		}

		float w = weights [ static_cast < size_t > ( i ) ];
		float& a = ( *layer_alpha ) [ at ];

		if ( brush.mode == brush_mode::ERASE ) {

			a *= 1.0f - w;

			continue;

		}

		float covered_now = a + ( 1.0f - a ) * w;

		for ( int32_t k = 0; k < 3; k++ ) {

			float& c = color [ at * 3 + static_cast < size_t > ( k ) ];

			c = covered_now > 1e-6f ? ( c * a * ( 1.0f - w ) + made [ static_cast < size_t > ( i * 3 + k ) ] * w ) / covered_now : made [ static_cast < size_t > ( i * 3 + k ) ];

		}

		a = covered_now;

	}

	return touched.count ( );

}