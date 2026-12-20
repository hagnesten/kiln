#include "assets/simulate/deform/deform.h"
#include "assets/simulate/forces/forces.h"
#include "assets/simulate/emit/emit.h"
#include "base/math/math.h"
#include "base/sort/sort.h"

void assets::deform_prepare ( const sim_settings& settings, const mod_mesh& mesh, deform_state& state ) {

	int32_t count = mesh.positions.count ( ) / 3;
	base::list < int32_t > order;
	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

	state = deform_state ( );

	for ( int32_t v = 0; v < count; v++ ) {

		order.push ( v );

		for ( int32_t k = 0; k < 3; k++ ) {

			low [ k ] = base::min ( low [ k ], mesh.positions [ static_cast < size_t > ( v * 3 + k ) ] );
			high [ k ] = base::max ( high [ k ], mesh.positions [ static_cast < size_t > ( v * 3 + k ) ] );

		}

	}

	float span = base::max ( high [ 0 ] - low [ 0 ], base::max ( high [ 1 ] - low [ 1 ], high [ 2 ] - low [ 2 ] ) );
	float tolerance = base::max ( span * 1e-5f, 1e-6f );
	const float* p = mesh.positions.data ( );

	base::sort ( order.data ( ), order.count ( ), [ & ] ( int32_t a, int32_t b ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			float x = p [ a * 3 + k ];
			float y = p [ b * 3 + k ];

			if ( x < y - tolerance )
				return true;

			if ( x > y + tolerance )
				return false;

		}

		return false;

	} );

	state.map.fill ( static_cast < size_t > ( count ), -1 );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t v = order [ static_cast < size_t > ( i ) ];
		int32_t found = -1;

		for ( int32_t j = i - 1; j >= 0 && found < 0; j-- ) {

			int32_t w = order [ static_cast < size_t > ( j ) ];

			if ( p [ v * 3 ] - p [ w * 3 ] > tolerance )
				break;

			if ( math::abs ( p [ v * 3 + 1 ] - p [ w * 3 + 1 ] ) <= tolerance && math::abs ( p [ v * 3 + 2 ] - p [ w * 3 + 2 ] ) <= tolerance )
				found = state.map [ static_cast < size_t > ( w ) ];

		}

		if ( found < 0 ) {

			found = state.positions.count ( ) / 3;

			for ( int32_t k = 0; k < 3; k++ )
				state.positions.push ( p [ v * 3 + k ] );

		}

		state.map [ static_cast < size_t > ( v ) ] = found;

	}

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

		int32_t corner [ 3 ];
		bool valid = true;

		for ( int32_t c = 0; c < 3; c++ ) {

			int32_t index = static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t + c ) ] );

			valid = valid && index >= 0 && index < count;
			corner [ c ] = valid ? state.map [ static_cast < size_t > ( index ) ] : -1;

		}

		if ( valid && corner [ 0 ] != corner [ 1 ] && corner [ 1 ] != corner [ 2 ] && corner [ 0 ] != corner [ 2 ] )
			for ( int32_t c = 0; c < 3; c++ )
				state.faces.push ( corner [ c ] );

	}

	int32_t welded = state.positions.count ( ) / 3;
	base::list < uint64_t > keys;
	base::list < int32_t > opposite;
	base::list < int32_t > slots;

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 )
		for ( int32_t e = 0; e < 3; e++ ) {

			uint32_t a = static_cast < uint32_t > ( state.map [ mesh.triangles [ static_cast < size_t > ( t + e ) ] ] );
			uint32_t b = static_cast < uint32_t > ( state.map [ mesh.triangles [ static_cast < size_t > ( t + ( e + 1 ) % 3 ) ] ] );

			if ( a == b )
				continue;

			keys.push ( static_cast < uint64_t > ( base::min ( a, b ) ) << 32 | base::max ( a, b ) );
			opposite.push ( state.map [ mesh.triangles [ static_cast < size_t > ( t + ( e + 2 ) % 3 ) ] ] );
			slots.push ( slots.count ( ) );

		}

	base::sort ( slots.data ( ), slots.count ( ), [ & ] ( int32_t a, int32_t b ) { return keys [ static_cast < size_t > ( a ) ] < keys [ static_cast < size_t > ( b ) ]; } );

	base::list < int32_t > border;

	auto distance = [ & ] ( int32_t a, int32_t b ) {

		float d [ 3 ] = { state.positions [ static_cast < size_t > ( a * 3 ) ] - state.positions [ static_cast < size_t > ( b * 3 ) ], state.positions [ static_cast < size_t > ( a * 3 + 1 ) ] - state.positions [ static_cast < size_t > ( b * 3 + 1 ) ], state.positions [ static_cast < size_t > ( a * 3 + 2 ) ] - state.positions [ static_cast < size_t > ( b * 3 + 2 ) ] };

		return math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

	};

	for ( int32_t i = 0; i < slots.count ( ); ) {

		uint64_t key = keys [ static_cast < size_t > ( slots [ static_cast < size_t > ( i ) ] ) ];
		int32_t a = static_cast < int32_t > ( key >> 32 );
		int32_t b = static_cast < int32_t > ( key & 0xFFFFFFFFu );
		int32_t j = i;

		state.edges.push ( a );
		state.edges.push ( b );
		state.lengths.push ( distance ( a, b ) );

		while ( j < slots.count ( ) && keys [ static_cast < size_t > ( slots [ static_cast < size_t > ( j ) ] ) ] == key )
			j++;

		if ( j - i == 1 ) {

			border.push ( a );
			border.push ( b );

		}

		if ( j - i == 2 ) {

			int32_t c = opposite [ static_cast < size_t > ( slots [ static_cast < size_t > ( i ) ] ) ];
			int32_t d = opposite [ static_cast < size_t > ( slots [ static_cast < size_t > ( i + 1 ) ] ) ];

			if ( c != d ) {

				state.bends.push ( c );
				state.bends.push ( d );
				state.bend_lengths.push ( distance ( c, d ) );

			}

		}

		i = j;

	}

	state.previous = state.positions;
	state.rest = state.positions;
	state.inverse_mass.fill ( static_cast < size_t > ( welded ), 1.0f );

	float top = -1e30f;
	float bottom = 1e30f;

	for ( int32_t v = 0; v < welded; v++ ) {

		top = base::max ( top, state.positions [ static_cast < size_t > ( v * 3 + 2 ) ] );
		bottom = base::min ( bottom, state.positions [ static_cast < size_t > ( v * 3 + 2 ) ] );

		for ( int32_t k = 0; k < 3; k++ )
			state.rest_center [ k ] += state.positions [ static_cast < size_t > ( v * 3 + k ) ] / static_cast < float > ( base::max ( welded, 1 ) );

	}

	float pin = settings.values [ 2 ];

	if ( pin > 0.0f )
		for ( int32_t v = 0; v < welded; v++ )
			if ( state.positions [ static_cast < size_t > ( v * 3 + 2 ) ] >= top - ( top - bottom ) * pin - 1e-4f )
				state.inverse_mass [ static_cast < size_t > ( v ) ] = 0.0f;

	for ( int32_t s = 0; s + 3 < settings.pins.count ( ); s += 4 )
		for ( int32_t v = 0; v < welded; v++ ) {

			float d [ 3 ];

			for ( int32_t k = 0; k < 3; k++ )
				d [ k ] = state.positions [ static_cast < size_t > ( v * 3 + k ) ] - settings.pins [ static_cast < size_t > ( s + k ) ];

			if ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] <= settings.pins [ static_cast < size_t > ( s + 3 ) ] * settings.pins [ static_cast < size_t > ( s + 3 ) ] )
				state.inverse_mass [ static_cast < size_t > ( v ) ] = 0.0f;

		}

	if ( settings.kind == sim_kind::CLOTH && settings.values [ 7 ] > 0.0f )
		sew_borders ( state, border, settings.values [ 7 ] );

}

int32_t assets::sew_borders ( deform_state& state, const base::list < int32_t >& border, float reach ) {

	int32_t welded = state.positions.count ( ) / 3;
	base::list < int32_t > loop;
	base::list < uint8_t > on_border;

	state.seams.clear ( );
	loop.fill ( static_cast < size_t > ( welded ), -1 );
	on_border.fill ( static_cast < size_t > ( welded ), 0 );

	for ( int32_t v = 0; v < welded; v++ )
		loop [ static_cast < size_t > ( v ) ] = v;

	auto root = [ & ] ( int32_t v ) {

		while ( loop [ static_cast < size_t > ( v ) ] != v ) {

			loop [ static_cast < size_t > ( v ) ] = loop [ static_cast < size_t > ( loop [ static_cast < size_t > ( v ) ] ) ];
			v = loop [ static_cast < size_t > ( v ) ];

		}

		return v;

	};

	for ( int32_t e = 0; e + 1 < border.count ( ); e += 2 ) {

		int32_t a = border [ static_cast < size_t > ( e ) ];
		int32_t b = border [ static_cast < size_t > ( e + 1 ) ];

		on_border [ static_cast < size_t > ( a ) ] = 1;
		on_border [ static_cast < size_t > ( b ) ] = 1;
		loop [ static_cast < size_t > ( root ( a ) ) ] = root ( b );

	}

	for ( int32_t a = 0; a < welded; a++ ) {

		if ( !on_border [ static_cast < size_t > ( a ) ] )
			continue;

		int32_t best = -1;
		float best_distance = reach * reach;

		for ( int32_t b = 0; b < welded; b++ ) {

			if ( b == a || !on_border [ static_cast < size_t > ( b ) ] || root ( a ) == root ( b ) )
				continue;

			float d [ 3 ];

			for ( int32_t k = 0; k < 3; k++ )
				d [ k ] = state.positions [ static_cast < size_t > ( a * 3 + k ) ] - state.positions [ static_cast < size_t > ( b * 3 + k ) ];

			float distance = d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ];

			if ( distance <= best_distance ) {

				best_distance = distance;
				best = b;

			}

		}

		if ( best < 0 )
			continue;

		bool known = false;

		for ( int32_t s = 0; s + 1 < state.seams.count ( ) && !known; s += 2 )
			known = ( state.seams [ static_cast < size_t > ( s ) ] == best && state.seams [ static_cast < size_t > ( s + 1 ) ] == a ) || ( state.seams [ static_cast < size_t > ( s ) ] == a && state.seams [ static_cast < size_t > ( s + 1 ) ] == best );

		if ( !known ) {

			state.seams.push ( a );
			state.seams.push ( best );

		}

	}

	return state.seams.count ( ) / 2;

}

void assets::shape_rotation ( deform_state& state, const float* center ) {

	int32_t count = state.positions.count ( ) / 3;
	float a [ 9 ] = { };

	for ( int32_t v = 0; v < count; v++ ) {

		float p [ 3 ];
		float q [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			p [ k ] = state.positions [ static_cast < size_t > ( v * 3 + k ) ] - center [ k ];
			q [ k ] = state.rest [ static_cast < size_t > ( v * 3 + k ) ] - state.rest_center [ k ];

		}

		for ( int32_t r = 0; r < 3; r++ )
			for ( int32_t c = 0; c < 3; c++ )
				a [ r * 3 + c ] += p [ r ] * q [ c ];

	}

	for ( int32_t pass = 0; pass < 12; pass++ ) {

		float m [ 9 ];
		float omega [ 3 ] = { };
		float dots = 0.0f;

		quat_matrix ( state.turn, m );

		for ( int32_t c = 0; c < 3; c++ ) {

			float rc [ 3 ] = { m [ c ], m [ 3 + c ], m [ 6 + c ] };
			float ac [ 3 ] = { a [ c ], a [ 3 + c ], a [ 6 + c ] };

			omega [ 0 ] += rc [ 1 ] * ac [ 2 ] - rc [ 2 ] * ac [ 1 ];
			omega [ 1 ] += rc [ 2 ] * ac [ 0 ] - rc [ 0 ] * ac [ 2 ];
			omega [ 2 ] += rc [ 0 ] * ac [ 1 ] - rc [ 1 ] * ac [ 0 ];
			dots += rc [ 0 ] * ac [ 0 ] + rc [ 1 ] * ac [ 1 ] + rc [ 2 ] * ac [ 2 ];

		}

		float scale = 1.0f / ( math::abs ( dots ) + 1e-9f );

		for ( int32_t k = 0; k < 3; k++ )
			omega [ k ] *= scale;

		float angle = math::sqrt ( omega [ 0 ] * omega [ 0 ] + omega [ 1 ] * omega [ 1 ] + omega [ 2 ] * omega [ 2 ] );

		if ( angle < 1e-9f )
			break;

		float half = math::sin ( angle * 0.5f ) / angle;
		float step [ 4 ] = { omega [ 0 ] * half, omega [ 1 ] * half, omega [ 2 ] * half, math::cos ( angle * 0.5f ) };

		quat_multiply ( step, state.turn, state.turn );
		quat_normalize ( state.turn );

	}

}

void assets::deform_step ( const sim_settings& settings, deform_state& state, const sim_world& world, float dt, float time ) {

	bool soft = settings.kind == sim_kind::SOFT;
	int32_t count = state.positions.count ( ) / 3;
	float stiffness = base::clamp ( settings.values [ 0 ], 0.0f, 1.0f );
	float second = base::clamp ( settings.values [ 1 ], 0.0f, 1.0f );
	float damping = base::clamp ( settings.values [ 3 ], 0.0f, 1.0f );
	int32_t iterations = base::clamp ( static_cast < int32_t > ( settings.values [ 4 ] ), 1, 50 );
	float thickness = base::max ( settings.values [ 5 ], 0.0f );
	float friction = base::clamp ( settings.values [ 6 ], 0.0f, 1.0f );
	base::list < float > velocity;
	float* p = state.positions.data ( );
	float* previous = state.previous.data ( );

	velocity.resize ( state.positions.size ( ) );

	for ( int32_t v = 0; v < count; v++ ) {

		float* at = p + v * 3;
		float* was = previous + v * 3;
		float force [ 3 ];

		if ( state.inverse_mass [ static_cast < size_t > ( v ) ] == 0.0f ) {

			for ( int32_t k = 0; k < 3; k++ )
				was [ k ] = at [ k ];

			continue;

		}

		field_force ( world, at, time, force );

		for ( int32_t k = 0; k < 3; k++ ) {

			float speed = ( at [ k ] - was [ k ] ) / dt * ( 1.0f - damping );

			speed += force [ k ] * dt;
			was [ k ] = at [ k ];
			at [ k ] += speed * dt;

		}

	}

	auto solve = [ & ] ( const base::list < int32_t >& pairs, const base::list < float >& lengths, float k ) {

		for ( int32_t e = 0; e < lengths.count ( ); e++ ) {

			int32_t a = pairs [ static_cast < size_t > ( e * 2 ) ];
			int32_t b = pairs [ static_cast < size_t > ( e * 2 + 1 ) ];
			float wa = state.inverse_mass [ static_cast < size_t > ( a ) ];
			float wb = state.inverse_mass [ static_cast < size_t > ( b ) ];

			if ( wa + wb <= 0.0f )
				continue;

			float d [ 3 ] = { p [ b * 3 ] - p [ a * 3 ], p [ b * 3 + 1 ] - p [ a * 3 + 1 ], p [ b * 3 + 2 ] - p [ a * 3 + 2 ] };
			float length = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

			if ( length < 1e-9f )
				continue;

			float push = ( length - lengths [ static_cast < size_t > ( e ) ] ) / length * k / ( wa + wb );

			for ( int32_t c = 0; c < 3; c++ ) {

				p [ a * 3 + c ] += d [ c ] * push * wa;
				p [ b * 3 + c ] -= d [ c ] * push * wb;

			}

		}

	};

	float per_pass = 1.0f / static_cast < float > ( iterations );
	float edge_k = stiffness >= 1.0f ? 1.0f : 1.0f - math::pow ( 1.0f - stiffness, per_pass );
	float bend_k = second >= 1.0f ? 1.0f : 1.0f - math::pow ( 1.0f - second, per_pass );

	base::list < float > seam_lengths;

	seam_lengths.fill ( static_cast < size_t > ( state.seams.count ( ) / 2 ), 0.0f );

	for ( int32_t pass = 0; pass < iterations; pass++ ) {

		solve ( state.edges, state.lengths, edge_k );

		if ( !state.seams.empty ( ) )
			solve ( state.seams, seam_lengths, sew_pull );

		if ( !soft )
			solve ( state.bends, state.bend_lengths, bend_k * 0.25f );

		if ( soft && second > 0.0f && count > 0 ) {

			float center [ 3 ] = { };

			for ( int32_t v = 0; v < count; v++ )
				for ( int32_t k = 0; k < 3; k++ )
					center [ k ] += p [ v * 3 + k ] / static_cast < float > ( count );

			shape_rotation ( state, center );

			float m [ 9 ];

			quat_matrix ( state.turn, m );

			for ( int32_t v = 0; v < count; v++ ) {

				if ( state.inverse_mass [ static_cast < size_t > ( v ) ] == 0.0f )
					continue;

				float q [ 3 ] = { state.rest [ static_cast < size_t > ( v * 3 ) ] - state.rest_center [ 0 ], state.rest [ static_cast < size_t > ( v * 3 + 1 ) ] - state.rest_center [ 1 ], state.rest [ static_cast < size_t > ( v * 3 + 2 ) ] - state.rest_center [ 2 ] };

				for ( int32_t k = 0; k < 3; k++ ) {

					float goal = center [ k ] + m [ k * 3 ] * q [ 0 ] + m [ k * 3 + 1 ] * q [ 1 ] + m [ k * 3 + 2 ] * q [ 2 ];

					p [ v * 3 + k ] += ( goal - p [ v * 3 + k ] ) * second;

				}

			}

		}

		for ( int32_t v = 0; v < count; v++ )
			if ( state.inverse_mass [ static_cast < size_t > ( v ) ] > 0.0f )
				sim_collide ( world, p + v * 3, previous + v * 3, thickness, friction );

		if ( !soft && pass == iterations - 1 )
			deform_self_collide ( state, thickness );

	}

}

int32_t assets::deform_self_collide ( deform_state& state, float thickness ) {

	int32_t count = state.positions.count ( ) / 3;
	float* p = state.positions.data ( );
	double span = 0.0;

	if ( count < 4 || state.lengths.empty ( ) || state.rest.count ( ) != state.positions.count ( ) )
		return 0;

	for ( float length : state.lengths )
		span += length;

	float edge = static_cast < float > ( span / static_cast < double > ( state.lengths.count ( ) ) );
	float reach = base::min ( base::max ( thickness * 2.0f, edge * 0.25f ), edge * 0.8f );

	if ( reach < 1e-6f )
		return 0;

	int32_t buckets = 1;

	while ( buckets < count * 2 )
		buckets <<= 1;

	base::list < int32_t > heads;
	base::list < int32_t > nexts;
	base::list < uint8_t > sewn;
	int32_t pushed = 0;

	heads.fill ( static_cast < size_t > ( buckets ), -1 );
	nexts.fill ( static_cast < size_t > ( count ), -1 );
	sewn.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t point : state.seams )
		if ( point >= 0 && point < count )
			sewn [ static_cast < size_t > ( point ) ] = 1;

	auto cell_of = [ & ] ( float value ) {

		return static_cast < int32_t > ( math::floor ( value / reach ) );

	};

	auto bucket_of = [ & ] ( int32_t x, int32_t y, int32_t z ) {

		uint32_t h = static_cast < uint32_t > ( x ) * 73856093u ^ static_cast < uint32_t > ( y ) * 19349663u ^ static_cast < uint32_t > ( z ) * 83492791u;

		return static_cast < int32_t > ( h & static_cast < uint32_t > ( buckets - 1 ) );

	};

	for ( int32_t v = 0; v < count; v++ ) {

		int32_t at = bucket_of ( cell_of ( p [ v * 3 ] ), cell_of ( p [ v * 3 + 1 ] ), cell_of ( p [ v * 3 + 2 ] ) );

		nexts [ static_cast < size_t > ( v ) ] = heads [ static_cast < size_t > ( at ) ];
		heads [ static_cast < size_t > ( at ) ] = v;

	}

	for ( int32_t v = 0; v < count; v++ ) {

		int32_t cell [ 3 ] = { cell_of ( p [ v * 3 ] ), cell_of ( p [ v * 3 + 1 ] ), cell_of ( p [ v * 3 + 2 ] ) };

		for ( int32_t dz = -1; dz <= 1; dz++ )
			for ( int32_t dy = -1; dy <= 1; dy++ )
				for ( int32_t dx = -1; dx <= 1; dx++ )
					for ( int32_t other = heads [ static_cast < size_t > ( bucket_of ( cell [ 0 ] + dx, cell [ 1 ] + dy, cell [ 2 ] + dz ) ) ]; other >= 0; other = nexts [ static_cast < size_t > ( other ) ] ) {

						if ( other <= v || ( sewn [ static_cast < size_t > ( v ) ] && sewn [ static_cast < size_t > ( other ) ] ) )
							continue;

						float wa = state.inverse_mass [ static_cast < size_t > ( v ) ];
						float wb = state.inverse_mass [ static_cast < size_t > ( other ) ];
						float d [ 3 ] = { p [ other * 3 ] - p [ v * 3 ], p [ other * 3 + 1 ] - p [ v * 3 + 1 ], p [ other * 3 + 2 ] - p [ v * 3 + 2 ] };
						float distance = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

						if ( distance >= reach || distance < 1e-9f || wa + wb <= 0.0f )
							continue;

						float r [ 3 ] = { state.rest [ static_cast < size_t > ( other * 3 ) ] - state.rest [ static_cast < size_t > ( v * 3 ) ], state.rest [ static_cast < size_t > ( other * 3 + 1 ) ] - state.rest [ static_cast < size_t > ( v * 3 + 1 ) ], state.rest [ static_cast < size_t > ( other * 3 + 2 ) ] - state.rest [ static_cast < size_t > ( v * 3 + 2 ) ] };

						if ( r [ 0 ] * r [ 0 ] + r [ 1 ] * r [ 1 ] + r [ 2 ] * r [ 2 ] < reach * reach * 2.25f )
							continue;

						float push = ( reach - distance ) / distance / ( wa + wb );

						for ( int32_t k = 0; k < 3; k++ ) {

							p [ v * 3 + k ] -= d [ k ] * push * wa;
							p [ other * 3 + k ] += d [ k ] * push * wb;

						}

						pushed++;

					}

	}

	for ( int32_t f = 0; f + 2 < state.faces.count ( ); f += 3 ) {

		int32_t corner [ 3 ] = { state.faces [ static_cast < size_t > ( f ) ], state.faces [ static_cast < size_t > ( f + 1 ) ], state.faces [ static_cast < size_t > ( f + 2 ) ] };
		int32_t from [ 3 ];
		int32_t to [ 3 ];

		if ( corner [ 0 ] >= count || corner [ 1 ] >= count || corner [ 2 ] >= count )
			continue;

		for ( int32_t k = 0; k < 3; k++ ) {

			float least = base::min ( p [ corner [ 0 ] * 3 + k ], base::min ( p [ corner [ 1 ] * 3 + k ], p [ corner [ 2 ] * 3 + k ] ) ) - reach;
			float most = base::max ( p [ corner [ 0 ] * 3 + k ], base::max ( p [ corner [ 1 ] * 3 + k ], p [ corner [ 2 ] * 3 + k ] ) ) + reach;

			from [ k ] = cell_of ( least );
			to [ k ] = base::min ( cell_of ( most ), from [ k ] + self_face_cells );

		}

		for ( int32_t z = from [ 2 ]; z <= to [ 2 ]; z++ )
			for ( int32_t y = from [ 1 ]; y <= to [ 1 ]; y++ )
				for ( int32_t x = from [ 0 ]; x <= to [ 0 ]; x++ )
					for ( int32_t v = heads [ static_cast < size_t > ( bucket_of ( x, y, z ) ) ]; v >= 0; v = nexts [ static_cast < size_t > ( v ) ] ) {

						if ( v == corner [ 0 ] || v == corner [ 1 ] || v == corner [ 2 ] || cell_of ( p [ v * 3 ] ) != x || cell_of ( p [ v * 3 + 1 ] ) != y || cell_of ( p [ v * 3 + 2 ] ) != z )
							continue;

						if ( sewn [ static_cast < size_t > ( v ) ] && ( sewn [ static_cast < size_t > ( corner [ 0 ] ) ] || sewn [ static_cast < size_t > ( corner [ 1 ] ) ] || sewn [ static_cast < size_t > ( corner [ 2 ] ) ] ) )
							continue;

						if ( math::triangle_distance ( state.rest.data ( ) + v * 3, state.rest.data ( ) + corner [ 0 ] * 3, state.rest.data ( ) + corner [ 1 ] * 3, state.rest.data ( ) + corner [ 2 ] * 3 ) < reach * 1.5f )
							continue;

						const float* a = p + corner [ 0 ] * 3;
						const float* b = p + corner [ 1 ] * 3;
						const float* c = p + corner [ 2 ] * 3;
						float closest [ 3 ];
						float weights [ 3 ];

						math::triangle_closest ( p + v * 3, a, b, c, closest, weights );

						float away [ 3 ] = { p [ v * 3 ] - closest [ 0 ], p [ v * 3 + 1 ] - closest [ 1 ], p [ v * 3 + 2 ] - closest [ 2 ] };
						float distance = math::sqrt ( away [ 0 ] * away [ 0 ] + away [ 1 ] * away [ 1 ] + away [ 2 ] * away [ 2 ] );

						if ( distance >= reach )
							continue;

						float ab [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
						float ac [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
						float n [ 3 ] = { ab [ 1 ] * ac [ 2 ] - ab [ 2 ] * ac [ 1 ], ab [ 2 ] * ac [ 0 ] - ab [ 0 ] * ac [ 2 ], ab [ 0 ] * ac [ 1 ] - ab [ 1 ] * ac [ 0 ] };
						float length = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );

						if ( length < 1e-12f )
							continue;

						float side = away [ 0 ] * n [ 0 ] + away [ 1 ] * n [ 1 ] + away [ 2 ] * n [ 2 ] >= 0.0f ? 1.0f : -1.0f;
						float dir [ 3 ];

						for ( int32_t k = 0; k < 3; k++ )
							dir [ k ] = distance > 1e-6f ? away [ k ] / distance : n [ k ] / length * side;

						float wp = state.inverse_mass [ static_cast < size_t > ( v ) ];
						float total = wp;

						for ( int32_t c3 = 0; c3 < 3; c3++ )
							total += state.inverse_mass [ static_cast < size_t > ( corner [ c3 ] ) ] * weights [ c3 ] * weights [ c3 ];

						if ( total <= 0.0f )
							continue;

						float lambda = ( reach - distance ) / total;

						for ( int32_t k = 0; k < 3; k++ ) {

							p [ v * 3 + k ] += dir [ k ] * wp * lambda;

							for ( int32_t c3 = 0; c3 < 3; c3++ )
								p [ corner [ c3 ] * 3 + k ] -= dir [ k ] * state.inverse_mass [ static_cast < size_t > ( corner [ c3 ] ) ] * weights [ c3 ] * lambda;

						}

						pushed++;

					}

	}

	return pushed;

}

bool assets::deform_bake ( const sim_settings& settings, const mod_mesh& mesh, const sim_world& world, int32_t frames, sim_cache& out ) {

	deform_state state;
	int32_t count = mesh.positions.count ( ) / 3;

	out = sim_cache ( );

	if ( count == 0 || frames <= 0 )
		return false;

	frames = base::min ( frames, base::min ( sim_frame_limit, sim_float_limit / ( count * 3 ) ) );

	if ( frames <= 0 )
		return false;

	deform_prepare ( settings, mesh, state );
	out.frames = frames;
	out.stride = count * 3;
	out.data.resize ( static_cast < size_t > ( frames ) * static_cast < size_t > ( out.stride ) );

	float dt = 1.0f / world.fps / static_cast < float > ( sim_substeps );

	for ( int32_t f = 0; f < frames; f++ ) {

		if ( f > 0 )
			for ( int32_t s = 0; s < sim_substeps; s++ )
				deform_step ( settings, state, world, dt, ( static_cast < float > ( f - 1 ) + static_cast < float > ( s ) / static_cast < float > ( sim_substeps ) ) / world.fps );

		float* write = out.data.data ( ) + static_cast < size_t > ( f ) * static_cast < size_t > ( out.stride );

		for ( int32_t v = 0; v < count; v++ ) {

			int32_t w = state.map [ static_cast < size_t > ( v ) ];

			for ( int32_t k = 0; k < 3; k++ )
				write [ v * 3 + k ] = state.positions [ static_cast < size_t > ( w * 3 + k ) ];

		}

	}

	return true;

}