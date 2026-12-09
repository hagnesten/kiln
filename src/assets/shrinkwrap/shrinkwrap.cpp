#include "assets/shrinkwrap/shrinkwrap.h"
#include "render/trace/nearest/nearest.h"
#include "platform/parallel/parallel.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

bool assets::shrinkwrap_points ( float* positions, int32_t count, const uint8_t* chosen, const render::trace_scene& target, float offset, int32_t threads, shrinkwrap_report& report ) {

	report = shrinkwrap_report ( );

	if ( !positions || count <= 0 || target.nodes.empty ( ) )
		return false;

	base::list < float > moves;
	base::list < uint8_t > done;

	moves.fill ( static_cast < size_t > ( count ), 0.0f );
	done.fill ( static_cast < size_t > ( count ), 0 );

	bool smooth = target.normals.count ( ) == target.positions.count ( );

	auto wrap = [ & ] ( int32_t begin, int32_t end ) {

		for ( int32_t v = begin; v < end; v++ ) {

			if ( chosen && !chosen [ v ] )
				continue;

			float* p = positions + static_cast < size_t > ( v ) * 3;
			render::trace_closest_point hit;

			if ( !render::trace_nearest ( target, p, 0.0f, hit ) )
				continue;

			float placed [ 3 ] = { hit.point [ 0 ], hit.point [ 1 ], hit.point [ 2 ] };

			if ( offset != 0.0f && smooth ) {

				uint32_t c [ 3 ] = { target.indices [ static_cast < size_t > ( hit.triangle * 3 ) ], target.indices [ static_cast < size_t > ( hit.triangle * 3 + 1 ) ], target.indices [ static_cast < size_t > ( hit.triangle * 3 + 2 ) ] };
				float w [ 3 ] = { 1.0f - hit.u - hit.v, hit.u, hit.v };
				float n [ 3 ];

				for ( int32_t k = 0; k < 3; k++ )
					n [ k ] = target.normals [ c [ 0 ] * 3 + static_cast < uint32_t > ( k ) ] * w [ 0 ] + target.normals [ c [ 1 ] * 3 + static_cast < uint32_t > ( k ) ] * w [ 1 ] + target.normals [ c [ 2 ] * 3 + static_cast < uint32_t > ( k ) ] * w [ 2 ];

				float length = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );

				for ( int32_t k = 0; length > 0.0f && k < 3; k++ )
					placed [ k ] += n [ k ] / length * offset;

			}

			float move = math::sqrt ( ( placed [ 0 ] - p [ 0 ] ) * ( placed [ 0 ] - p [ 0 ] ) + ( placed [ 1 ] - p [ 1 ] ) * ( placed [ 1 ] - p [ 1 ] ) + ( placed [ 2 ] - p [ 2 ] ) * ( placed [ 2 ] - p [ 2 ] ) );

			for ( int32_t k = 0; k < 3; k++ )
				p [ k ] = placed [ k ];

			moves [ static_cast < size_t > ( v ) ] = move;
			done [ static_cast < size_t > ( v ) ] = 1;

		}

	};

	platform::parallel_for ( count, 256, wrap, threads );

	for ( int32_t v = 0; v < count; v++ ) {

		report.moved += done [ static_cast < size_t > ( v ) ];
		report.largest_move = base::max ( report.largest_move, moves [ static_cast < size_t > ( v ) ] );

	}

	return report.moved > 0;

}