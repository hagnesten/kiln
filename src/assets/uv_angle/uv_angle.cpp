#include "assets/uv_angle/uv_angle.h"
#include "base/sparse/sparse.h"
#include "base/math/math.h"
#include "base/sort/sort.h"
#include "base/utility/utility.h"

double assets::uv_angle_error ( const float* positions, const float* uvs, const base::list < uint32_t >& triangles ) {

	double total = 0.0;
	int64_t count = 0;

	for ( int32_t t = 0; t + 2 < triangles.count ( ); t += 3 ) {

		uint32_t c [ 3 ] = { triangles [ static_cast < size_t > ( t ) ], triangles [ static_cast < size_t > ( t + 1 ) ], triangles [ static_cast < size_t > ( t + 2 ) ] };

		for ( int32_t k = 0; k < 3; k++ ) {

			const float* p = positions + static_cast < size_t > ( c [ k ] ) * 3;
			const float* q = positions + static_cast < size_t > ( c [ ( k + 1 ) % 3 ] ) * 3;
			const float* r = positions + static_cast < size_t > ( c [ ( k + 2 ) % 3 ] ) * 3;
			const float* a = uvs + static_cast < size_t > ( c [ k ] ) * 2;
			const float* b = uvs + static_cast < size_t > ( c [ ( k + 1 ) % 3 ] ) * 2;
			const float* d = uvs + static_cast < size_t > ( c [ ( k + 2 ) % 3 ] ) * 2;
			double e1 [ 3 ] = { q [ 0 ] - p [ 0 ], q [ 1 ] - p [ 1 ], q [ 2 ] - p [ 2 ] };
			double e2 [ 3 ] = { r [ 0 ] - p [ 0 ], r [ 1 ] - p [ 1 ], r [ 2 ] - p [ 2 ] };
			double f1 [ 2 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ] };
			double f2 [ 2 ] = { d [ 0 ] - a [ 0 ], d [ 1 ] - a [ 1 ] };
			double l1 = math::sqrt ( static_cast < float > ( e1 [ 0 ] * e1 [ 0 ] + e1 [ 1 ] * e1 [ 1 ] + e1 [ 2 ] * e1 [ 2 ] ) );
			double l2 = math::sqrt ( static_cast < float > ( e2 [ 0 ] * e2 [ 0 ] + e2 [ 1 ] * e2 [ 1 ] + e2 [ 2 ] * e2 [ 2 ] ) );
			double m1 = math::sqrt ( static_cast < float > ( f1 [ 0 ] * f1 [ 0 ] + f1 [ 1 ] * f1 [ 1 ] ) );
			double m2 = math::sqrt ( static_cast < float > ( f2 [ 0 ] * f2 [ 0 ] + f2 [ 1 ] * f2 [ 1 ] ) );

			if ( l1 <= 0.0 || l2 <= 0.0 || m1 <= 0.0 || m2 <= 0.0 )
				continue;

			double c3 = base::clamp ( ( e1 [ 0 ] * e2 [ 0 ] + e1 [ 1 ] * e2 [ 1 ] + e1 [ 2 ] * e2 [ 2 ] ) / ( l1 * l2 ), -1.0, 1.0 );
			double c2 = base::clamp ( ( f1 [ 0 ] * f2 [ 0 ] + f1 [ 1 ] * f2 [ 1 ] ) / ( m1 * m2 ), -1.0, 1.0 );

			total += math::abs ( math::acos ( static_cast < float > ( c3 ) ) - math::acos ( static_cast < float > ( c2 ) ) );
			count++;

		}

	}

	return count ? total / static_cast < double > ( count ) : 0.0;

}

bool assets::flatten_chart ( const float* positions, const base::list < int32_t >& vertices, const base::list < uint32_t >& triangles, base::list < float >& uvs ) {

	int32_t n = vertices.count ( );
	int32_t t_count = triangles.count ( ) / 3;

	if ( n < 3 || t_count < 1 )
		return false;

	int32_t highest = 0;

	for ( int32_t v : vertices )
		highest = base::max ( highest, v );

	base::list < int32_t > local;

	local.fill ( static_cast < size_t > ( highest ) + 1, -1 );

	for ( int32_t i = 0; i < n; i++ )
		local [ static_cast < size_t > ( vertices [ static_cast < size_t > ( i ) ] ) ] = i;

	base::list < int32_t > corner_vertex;
	base::list < double > beta;

	corner_vertex.resize ( static_cast < size_t > ( t_count ) * 3 );
	beta.resize ( static_cast < size_t > ( t_count ) * 3 );

	for ( int32_t t = 0; t < t_count; t++ )
		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t a = static_cast < int32_t > ( triangles [ static_cast < size_t > ( t * 3 + k ) ] );
			int32_t b = static_cast < int32_t > ( triangles [ static_cast < size_t > ( t * 3 + ( k + 1 ) % 3 ) ] );
			int32_t c = static_cast < int32_t > ( triangles [ static_cast < size_t > ( t * 3 + ( k + 2 ) % 3 ) ] );
			const float* p = positions + static_cast < size_t > ( a ) * 3;
			const float* q = positions + static_cast < size_t > ( b ) * 3;
			const float* r = positions + static_cast < size_t > ( c ) * 3;
			double e1 [ 3 ] = { q [ 0 ] - p [ 0 ], q [ 1 ] - p [ 1 ], q [ 2 ] - p [ 2 ] };
			double e2 [ 3 ] = { r [ 0 ] - p [ 0 ], r [ 1 ] - p [ 1 ], r [ 2 ] - p [ 2 ] };
			double l1 = e1 [ 0 ] * e1 [ 0 ] + e1 [ 1 ] * e1 [ 1 ] + e1 [ 2 ] * e1 [ 2 ];
			double l2 = e2 [ 0 ] * e2 [ 0 ] + e2 [ 1 ] * e2 [ 1 ] + e2 [ 2 ] * e2 [ 2 ];
			double cosine = l1 > 0.0 && l2 > 0.0 ? ( e1 [ 0 ] * e2 [ 0 ] + e1 [ 1 ] * e2 [ 1 ] + e1 [ 2 ] * e2 [ 2 ] ) / math::sqrt ( static_cast < float > ( l1 * l2 ) ) : 0.5;

			corner_vertex [ static_cast < size_t > ( t * 3 + k ) ] = local [ static_cast < size_t > ( a ) ];
			beta [ static_cast < size_t > ( t * 3 + k ) ] = base::clamp ( static_cast < double > ( math::acos ( static_cast < float > ( base::clamp ( cosine, -1.0, 1.0 ) ) ) ), 0.02, 3.12 );

		}

	base::list < uint64_t > edges;

	for ( int32_t t = 0; t < t_count; t++ )
		for ( int32_t k = 0; k < 3; k++ ) {

			uint64_t a = static_cast < uint64_t > ( corner_vertex [ static_cast < size_t > ( t * 3 + k ) ] );
			uint64_t b = static_cast < uint64_t > ( corner_vertex [ static_cast < size_t > ( t * 3 + ( k + 1 ) % 3 ) ] );

			edges.push ( a < b ? ( a << 32 ) | b : ( b << 32 ) | a );

		}

	base::sort ( edges.data ( ), edges.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );

	base::list < uint8_t > boundary;

	boundary.fill ( static_cast < size_t > ( n ), 0 );

	for ( int32_t i = 0; i < edges.count ( ); ) {

		int32_t j = i;

		while ( j < edges.count ( ) && edges [ static_cast < size_t > ( j ) ] == edges [ static_cast < size_t > ( i ) ] )
			j++;

		if ( j - i != 2 ) {

			boundary [ static_cast < size_t > ( edges [ static_cast < size_t > ( i ) ] >> 32 ) ] = 1;
			boundary [ static_cast < size_t > ( edges [ static_cast < size_t > ( i ) ] & 0xFFFFFFFFull ) ] = 1;

		}

		i = j;

	}

	base::list < double > angle_sum;
	base::list < int32_t > interior_index;
	int32_t interior = 0;

	angle_sum.fill ( static_cast < size_t > ( n ), 0.0 );
	interior_index.fill ( static_cast < size_t > ( n ), -1 );

	for ( int32_t c = 0; c < t_count * 3; c++ )
		angle_sum [ static_cast < size_t > ( corner_vertex [ static_cast < size_t > ( c ) ] ) ] += beta [ static_cast < size_t > ( c ) ];

	for ( int32_t v = 0; v < n; v++ )
		if ( !boundary [ static_cast < size_t > ( v ) ] )
			interior_index [ static_cast < size_t > ( v ) ] = interior++;

	for ( int32_t c = 0; c < t_count * 3; c++ ) {

		int32_t v = corner_vertex [ static_cast < size_t > ( c ) ];

		if ( interior_index [ static_cast < size_t > ( v ) ] >= 0 && angle_sum [ static_cast < size_t > ( v ) ] > 0.0 )
			beta [ static_cast < size_t > ( c ) ] *= 6.283185307179586 / angle_sum [ static_cast < size_t > ( v ) ];

	}

	int32_t constraints = t_count + interior;
	base::list < base::sparse_entry > entries;
	base::list < double > right;
	base::list < double > lambda;

	right.fill ( static_cast < size_t > ( constraints ), 0.0 );
	lambda.fill ( static_cast < size_t > ( constraints ), 0.0 );

	auto add = [ & ] ( int32_t row, int32_t column, double value ) {

		base::sparse_entry& entry = entries.emplace ( );

		entry.row = row;
		entry.column = column;
		entry.value = value;

	};

	for ( int32_t t = 0; t < t_count; t++ ) {

		double sum = 0.0;

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t c = t * 3 + k;
			double w = beta [ static_cast < size_t > ( c ) ] * beta [ static_cast < size_t > ( c ) ];
			int32_t vi = interior_index [ static_cast < size_t > ( corner_vertex [ static_cast < size_t > ( c ) ] ) ];

			sum += beta [ static_cast < size_t > ( c ) ];
			add ( t, t, w );

			if ( vi >= 0 ) {

				add ( t, t_count + vi, w );
				add ( t_count + vi, t, w );
				add ( t_count + vi, t_count + vi, w );

			}

		}

		right [ static_cast < size_t > ( t ) ] = 3.141592653589793 - sum;

	}

	base::list < double > vertex_sum;

	vertex_sum.fill ( static_cast < size_t > ( n ), 0.0 );

	for ( int32_t c = 0; c < t_count * 3; c++ )
		vertex_sum [ static_cast < size_t > ( corner_vertex [ static_cast < size_t > ( c ) ] ) ] += beta [ static_cast < size_t > ( c ) ];

	for ( int32_t v = 0; v < n; v++ )
		if ( interior_index [ static_cast < size_t > ( v ) ] >= 0 )
			right [ static_cast < size_t > ( t_count + interior_index [ static_cast < size_t > ( v ) ] ) ] = 6.283185307179586 - vertex_sum [ static_cast < size_t > ( v ) ];

	base::sparse_matrix system;

	base::sparse_build ( constraints, entries, system );
	base::conjugate_gradient ( system, right.data ( ), lambda.data ( ), uv_solver_iterations, 1e-10 );

	base::list < double > alpha;

	alpha.resize ( static_cast < size_t > ( t_count ) * 3 );

	for ( int32_t c = 0; c < t_count * 3; c++ ) {

		int32_t vi = interior_index [ static_cast < size_t > ( corner_vertex [ static_cast < size_t > ( c ) ] ) ];
		double w = beta [ static_cast < size_t > ( c ) ] * beta [ static_cast < size_t > ( c ) ];
		double e = w * ( lambda [ static_cast < size_t > ( c / 3 ) ] + ( vi >= 0 ? lambda [ static_cast < size_t > ( t_count + vi ) ] : 0.0 ) );

		alpha [ static_cast < size_t > ( c ) ] = base::clamp ( beta [ static_cast < size_t > ( c ) ] + e, 0.01, 3.13 );

	}

	int32_t pin_a = 0;
	int32_t pin_b = 0;
	double far = -1.0;

	for ( int32_t round = 0; round < 2; round++ ) {

		int32_t from = round ? pin_b : 0;
		const float* p = positions + static_cast < size_t > ( vertices [ static_cast < size_t > ( from ) ] ) * 3;

		far = -1.0;

		for ( int32_t v = 0; v < n; v++ ) {

			const float* q = positions + static_cast < size_t > ( vertices [ static_cast < size_t > ( v ) ] ) * 3;
			double d = ( q [ 0 ] - p [ 0 ] ) * ( q [ 0 ] - p [ 0 ] ) + ( q [ 1 ] - p [ 1 ] ) * ( q [ 1 ] - p [ 1 ] ) + ( q [ 2 ] - p [ 2 ] ) * ( q [ 2 ] - p [ 2 ] );

			if ( d > far ) {

				far = d;

				if ( round )
					pin_a = v;
				else
					pin_b = v;

			}

		}

	}

	if ( pin_a == pin_b || far <= 0.0 )
		return false;

	double pin_u [ 2 ] = { 0.0, math::sqrt ( static_cast < float > ( far ) ) };
	int32_t pins [ 2 ] = { pin_a, pin_b };
	base::list < int32_t > free_index;
	int32_t unknowns = 0;

	free_index.fill ( static_cast < size_t > ( n ), -1 );

	for ( int32_t v = 0; v < n; v++ )
		if ( v != pin_a && v != pin_b )
			free_index [ static_cast < size_t > ( v ) ] = unknowns++;

	base::list < base::sparse_entry > normal;
	base::list < double > rhs;
	base::list < double > solution;

	rhs.fill ( static_cast < size_t > ( unknowns ) * 2, 0.0 );
	solution.fill ( static_cast < size_t > ( unknowns ) * 2, 0.0 );

	for ( int32_t t = 0; t < t_count; t++ ) {

		double a0 = alpha [ static_cast < size_t > ( t * 3 ) ];
		double a1 = alpha [ static_cast < size_t > ( t * 3 + 1 ) ];
		double a2 = alpha [ static_cast < size_t > ( t * 3 + 2 ) ];
		double x [ 3 ] = { 0.0, math::sin ( static_cast < float > ( a2 ) ), math::sin ( static_cast < float > ( a1 ) ) * math::cos ( static_cast < float > ( a0 ) ) };
		double y [ 3 ] = { 0.0, 0.0, math::sin ( static_cast < float > ( a1 ) ) * math::sin ( static_cast < float > ( a0 ) ) };
		double area2 = ( x [ 1 ] - x [ 0 ] ) * ( y [ 2 ] - y [ 0 ] ) - ( x [ 2 ] - x [ 0 ] ) * ( y [ 1 ] - y [ 0 ] );

		if ( !( area2 > 1e-12 ) )
			continue;

		double scale = 1.0 / math::sqrt ( static_cast < float > ( area2 ) );
		double wr [ 3 ] = { ( x [ 2 ] - x [ 1 ] ) * scale, ( x [ 0 ] - x [ 2 ] ) * scale, ( x [ 1 ] - x [ 0 ] ) * scale };
		double wi [ 3 ] = { ( y [ 2 ] - y [ 1 ] ) * scale, ( y [ 0 ] - y [ 2 ] ) * scale, ( y [ 1 ] - y [ 0 ] ) * scale };

		for ( int32_t part = 0; part < 2; part++ ) {

			int32_t columns [ 6 ];
			double values [ 6 ];
			double constant = 0.0;
			int32_t used = 0;

			for ( int32_t m = 0; m < 3; m++ ) {

				int32_t v = corner_vertex [ static_cast < size_t > ( t * 3 + m ) ];
				double cu = part == 0 ? wr [ m ] : wi [ m ];
				double cv = part == 0 ? -wi [ m ] : wr [ m ];
				int32_t f = free_index [ static_cast < size_t > ( v ) ];

				if ( f >= 0 ) {

					columns [ used ] = f * 2;
					values [ used++ ] = cu;
					columns [ used ] = f * 2 + 1;
					values [ used++ ] = cv;

				} else {

					double pu = v == pins [ 0 ] ? pin_u [ 0 ] : pin_u [ 1 ];

					constant += cu * pu;

				}

			}

			for ( int32_t i = 0; i < used; i++ ) {

				for ( int32_t j = 0; j < used; j++ ) {

					base::sparse_entry& entry = normal.emplace ( );

					entry.row = columns [ i ];
					entry.column = columns [ j ];
					entry.value = values [ i ] * values [ j ];

				}

				rhs [ static_cast < size_t > ( columns [ i ] ) ] -= values [ i ] * constant;

			}

		}

	}

	for ( int32_t i = 0; i < unknowns * 2; i++ ) {

		base::sparse_entry& entry = normal.emplace ( );

		entry.row = i;
		entry.column = i;
		entry.value = 1e-12;

	}

	base::sparse_matrix lscm;

	base::sparse_build ( unknowns * 2, normal, lscm );
	base::conjugate_gradient ( lscm, rhs.data ( ), solution.data ( ), uv_solver_iterations * 4, 1e-9 );

	for ( int32_t v = 0; v < n; v++ ) {

		int32_t global = vertices [ static_cast < size_t > ( v ) ];
		int32_t f = free_index [ static_cast < size_t > ( v ) ];

		uvs [ static_cast < size_t > ( global ) * 2 ] = static_cast < float > ( f >= 0 ? solution [ static_cast < size_t > ( f ) * 2 ] : ( v == pins [ 0 ] ? pin_u [ 0 ] : pin_u [ 1 ] ) );
		uvs [ static_cast < size_t > ( global ) * 2 + 1 ] = static_cast < float > ( f >= 0 ? solution [ static_cast < size_t > ( f ) * 2 + 1 ] : 0.0 );

	}

	return true;

}

bool assets::unwrap_angle ( const float* positions, int32_t vertex_count, const base::list < uint32_t >& triangles, float margin, uv_unwrap_result& out, uv_angle_report& report ) {

	report = uv_angle_report ( );

	if ( !unwrap_box ( positions, vertex_count, triangles, margin, out ) )
		return false;

	base::list < float > all_positions;

	for ( int32_t i = 0; i < vertex_count * 3; i++ )
		all_positions.push ( positions [ i ] );

	for ( float value : out.positions )
		all_positions.push ( value );

	report.angle_error_box = uv_angle_error ( all_positions.data ( ), out.uvs.data ( ), out.triangles );

	int32_t count = all_positions.count ( ) / 3;
	base::list < int32_t > parents;

	parents.resize ( static_cast < size_t > ( count ) );

	for ( int32_t v = 0; v < count; v++ )
		parents [ static_cast < size_t > ( v ) ] = v;

	for ( int32_t t = 0; t + 2 < out.triangles.count ( ); t += 3 )
		for ( int32_t k = 1; k < 3; k++ ) {

			int32_t a = find_root ( parents, static_cast < int32_t > ( out.triangles [ static_cast < size_t > ( t ) ] ) );
			int32_t b = find_root ( parents, static_cast < int32_t > ( out.triangles [ static_cast < size_t > ( t + k ) ] ) );

			if ( a != b )
				parents [ static_cast < size_t > ( b ) ] = a;

		}

	base::list < int32_t > chart_of;
	base::list < int32_t > chart_root;

	chart_of.fill ( static_cast < size_t > ( count ), -1 );

	base::list < uint8_t > referenced;

	referenced.fill ( static_cast < size_t > ( count ), 0 );

	for ( uint32_t corner : out.triangles )
		referenced [ corner ] = 1;

	for ( int32_t v = 0; v < count; v++ ) {

		if ( !referenced [ static_cast < size_t > ( v ) ] )
			continue;

		int32_t root = find_root ( parents, v );
		int32_t found = -1;

		if ( chart_of [ static_cast < size_t > ( root ) ] >= 0 )
			found = chart_of [ static_cast < size_t > ( root ) ];
		else {

			found = chart_root.count ( );
			chart_root.push ( root );
			chart_of [ static_cast < size_t > ( root ) ] = found;

		}

		chart_of [ static_cast < size_t > ( v ) ] = found;

	}

	int32_t charts = chart_root.count ( );
	base::list < base::list < int32_t > > chart_vertices;
	base::list < base::list < uint32_t > > chart_triangles;

	chart_vertices.resize ( static_cast < size_t > ( charts ) );
	chart_triangles.resize ( static_cast < size_t > ( charts ) );

	for ( int32_t v = 0; v < count; v++ )
		if ( referenced [ static_cast < size_t > ( v ) ] )
			chart_vertices [ static_cast < size_t > ( chart_of [ static_cast < size_t > ( v ) ] ) ].push ( v );

	for ( int32_t t = 0; t + 2 < out.triangles.count ( ); t += 3 ) {

		int32_t chart = chart_of [ static_cast < size_t > ( out.triangles [ static_cast < size_t > ( t ) ] ) ];

		for ( int32_t k = 0; k < 3; k++ )
			chart_triangles [ static_cast < size_t > ( chart ) ].push ( out.triangles [ static_cast < size_t > ( t + k ) ] );

	}

	base::list < float > flat = out.uvs;
	base::list < float > box_uvs = out.uvs;
	int32_t box_flipped = 0;
	base::list < uv_chart_box > boxes;
	base::list < float > lows;
	double box_world = 0.0;
	double box_flat = 0.0;

	for ( int32_t t = 0; t + 2 < out.triangles.count ( ); t += 3 ) {

		const float* p = all_positions.data ( ) + static_cast < size_t > ( out.triangles [ static_cast < size_t > ( t ) ] ) * 3;
		const float* q = all_positions.data ( ) + static_cast < size_t > ( out.triangles [ static_cast < size_t > ( t + 1 ) ] ) * 3;
		const float* r = all_positions.data ( ) + static_cast < size_t > ( out.triangles [ static_cast < size_t > ( t + 2 ) ] ) * 3;
		const float* a = out.uvs.data ( ) + static_cast < size_t > ( out.triangles [ static_cast < size_t > ( t ) ] ) * 2;
		const float* b = out.uvs.data ( ) + static_cast < size_t > ( out.triangles [ static_cast < size_t > ( t + 1 ) ] ) * 2;
		const float* d = out.uvs.data ( ) + static_cast < size_t > ( out.triangles [ static_cast < size_t > ( t + 2 ) ] ) * 2;
		double e1 [ 3 ] = { q [ 0 ] - p [ 0 ], q [ 1 ] - p [ 1 ], q [ 2 ] - p [ 2 ] };
		double e2 [ 3 ] = { r [ 0 ] - p [ 0 ], r [ 1 ] - p [ 1 ], r [ 2 ] - p [ 2 ] };
		double cross [ 3 ] = { e1 [ 1 ] * e2 [ 2 ] - e1 [ 2 ] * e2 [ 1 ], e1 [ 2 ] * e2 [ 0 ] - e1 [ 0 ] * e2 [ 2 ], e1 [ 0 ] * e2 [ 1 ] - e1 [ 1 ] * e2 [ 0 ] };

		box_world += math::sqrt ( static_cast < float > ( cross [ 0 ] * cross [ 0 ] + cross [ 1 ] * cross [ 1 ] + cross [ 2 ] * cross [ 2 ] ) ) * 0.5;
		box_flat += math::abs ( static_cast < float > ( ( ( b [ 0 ] - a [ 0 ] ) * ( d [ 1 ] - a [ 1 ] ) - ( d [ 0 ] - a [ 0 ] ) * ( b [ 1 ] - a [ 1 ] ) ) * 0.5 ) );

	}

	double box_scale = box_flat > 1e-30 ? math::sqrt ( static_cast < float > ( box_world / box_flat ) ) : 1.0;

	for ( int32_t c = 0; c < charts; c++ ) {

		const base::list < int32_t >& members = chart_vertices [ static_cast < size_t > ( c ) ];
		const base::list < uint32_t >& faces = chart_triangles [ static_cast < size_t > ( c ) ];

		bool flattened = faces.count ( ) >= 3 && flatten_chart ( all_positions.data ( ), members, faces, flat );

		if ( flattened && uv_angle_error ( all_positions.data ( ), out.uvs.data ( ), faces ) <= uv_angle_error ( all_positions.data ( ), flat.data ( ), faces ) )
			flattened = false;

		if ( !flattened )
			for ( int32_t v : members ) {

				flat [ static_cast < size_t > ( v ) * 2 ] = static_cast < float > ( out.uvs [ static_cast < size_t > ( v ) * 2 ] * box_scale );
				flat [ static_cast < size_t > ( v ) * 2 + 1 ] = static_cast < float > ( out.uvs [ static_cast < size_t > ( v ) * 2 + 1 ] * box_scale );

			}

		if ( flattened ) {

			double area3 = 0.0;
			double area2 = 0.0;

			for ( int32_t t = 0; t + 2 < faces.count ( ); t += 3 ) {

				const float* p = all_positions.data ( ) + static_cast < size_t > ( faces [ static_cast < size_t > ( t ) ] ) * 3;
				const float* q = all_positions.data ( ) + static_cast < size_t > ( faces [ static_cast < size_t > ( t + 1 ) ] ) * 3;
				const float* r = all_positions.data ( ) + static_cast < size_t > ( faces [ static_cast < size_t > ( t + 2 ) ] ) * 3;
				const float* a = flat.data ( ) + static_cast < size_t > ( faces [ static_cast < size_t > ( t ) ] ) * 2;
				const float* b = flat.data ( ) + static_cast < size_t > ( faces [ static_cast < size_t > ( t + 1 ) ] ) * 2;
				const float* d = flat.data ( ) + static_cast < size_t > ( faces [ static_cast < size_t > ( t + 2 ) ] ) * 2;
				double e1 [ 3 ] = { q [ 0 ] - p [ 0 ], q [ 1 ] - p [ 1 ], q [ 2 ] - p [ 2 ] };
				double e2 [ 3 ] = { r [ 0 ] - p [ 0 ], r [ 1 ] - p [ 1 ], r [ 2 ] - p [ 2 ] };
				double cross [ 3 ] = { e1 [ 1 ] * e2 [ 2 ] - e1 [ 2 ] * e2 [ 1 ], e1 [ 2 ] * e2 [ 0 ] - e1 [ 0 ] * e2 [ 2 ], e1 [ 0 ] * e2 [ 1 ] - e1 [ 1 ] * e2 [ 0 ] };

				area3 += math::sqrt ( static_cast < float > ( cross [ 0 ] * cross [ 0 ] + cross [ 1 ] * cross [ 1 ] + cross [ 2 ] * cross [ 2 ] ) ) * 0.5;
				area2 += ( ( b [ 0 ] - a [ 0 ] ) * ( d [ 1 ] - a [ 1 ] ) - ( d [ 0 ] - a [ 0 ] ) * ( b [ 1 ] - a [ 1 ] ) ) * 0.5;

			}

			bool mirror = area2 < 0.0;
			double scale = math::abs ( static_cast < float > ( area2 ) ) > area3 * 1e-9 && area3 > 0.0 ? math::sqrt ( static_cast < float > ( area3 / math::abs ( static_cast < float > ( area2 ) ) ) ) : 0.0;

			if ( !( scale > 0.0 ) ) {

				mirror = false;

				for ( int32_t v : members ) {

					flat [ static_cast < size_t > ( v ) * 2 ] = out.uvs [ static_cast < size_t > ( v ) * 2 ];
					flat [ static_cast < size_t > ( v ) * 2 + 1 ] = out.uvs [ static_cast < size_t > ( v ) * 2 + 1 ];

				}

				scale = box_scale;

			}

			for ( int32_t v : members ) {

				flat [ static_cast < size_t > ( v ) * 2 ] = static_cast < float > ( flat [ static_cast < size_t > ( v ) * 2 ] * scale * ( mirror ? -1.0 : 1.0 ) );
				flat [ static_cast < size_t > ( v ) * 2 + 1 ] = static_cast < float > ( flat [ static_cast < size_t > ( v ) * 2 + 1 ] * scale );

			}

			int32_t flipped = 0;

			for ( int32_t t = 0; t + 2 < faces.count ( ); t += 3 ) {

				const float* a = flat.data ( ) + static_cast < size_t > ( faces [ static_cast < size_t > ( t ) ] ) * 2;
				const float* b = flat.data ( ) + static_cast < size_t > ( faces [ static_cast < size_t > ( t + 1 ) ] ) * 2;
				const float* d = flat.data ( ) + static_cast < size_t > ( faces [ static_cast < size_t > ( t + 2 ) ] ) * 2;

				flipped += ( b [ 0 ] - a [ 0 ] ) * ( d [ 1 ] - a [ 1 ] ) - ( d [ 0 ] - a [ 0 ] ) * ( b [ 1 ] - a [ 1 ] ) < 0.0f ? 1 : 0;

			}

			report.flipped += flipped;

		}

		float low [ 2 ] = { 1e30f, 1e30f };
		float high [ 2 ] = { -1e30f, -1e30f };

		for ( int32_t v : members )
			for ( int32_t k = 0; k < 2; k++ ) {

				low [ k ] = base::min ( low [ k ], flat [ static_cast < size_t > ( v ) * 2 + static_cast < size_t > ( k ) ] );
				high [ k ] = base::max ( high [ k ], flat [ static_cast < size_t > ( v ) * 2 + static_cast < size_t > ( k ) ] );

			}

		uv_chart_box& box = boxes.emplace ( );

		box.chart = c;
		box.width = base::max ( high [ 0 ] - low [ 0 ], 1e-6f );
		box.height = base::max ( high [ 1 ] - low [ 1 ], 1e-6f );
		lows.push ( low [ 0 ] );
		lows.push ( low [ 1 ] );

	}

	float extent = 1.0f;
	float total_width = 0.0f;

	for ( const uv_chart_box& box : boxes )
		total_width = base::max ( total_width, box.width );

	shelf_pack ( boxes, margin * total_width, extent );

	for ( const uv_chart_box& box : boxes ) {

		const base::list < int32_t >& members = chart_vertices [ static_cast < size_t > ( box.chart ) ];

		for ( int32_t v : members ) {

			out.uvs [ static_cast < size_t > ( v ) * 2 ] = ( flat [ static_cast < size_t > ( v ) * 2 ] - lows [ static_cast < size_t > ( box.chart ) * 2 ] + box.x ) / extent;
			out.uvs [ static_cast < size_t > ( v ) * 2 + 1 ] = ( flat [ static_cast < size_t > ( v ) * 2 + 1 ] - lows [ static_cast < size_t > ( box.chart ) * 2 + 1 ] + box.y ) / extent;

		}

	}

	report.charts = charts;
	report.angle_error = uv_angle_error ( all_positions.data ( ), out.uvs.data ( ), out.triangles );
	out.charts = charts;

	if ( report.angle_error > report.angle_error_box ) {

		out.uvs = box_uvs;
		report.angle_error = report.angle_error_box;
		report.flipped = box_flipped;
		report.fell_back = true;

	}

	return true;

}