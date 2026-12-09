#include "assets/quad_remesh/quad_remesh.h"
#include "assets/mesh_ops/mesh_ops.h"
#include "render/trace/bvh/bvh.h"
#include "render/trace/nearest/nearest.h"
#include "platform/parallel/parallel.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

void assets::surface_scene ( const topology_mesh& mesh, render::trace_scene& out ) {

	out = render::trace_scene ( );

	base::list < int32_t > canon;
	base::list < float > sums;

	canonical_vertices ( mesh, canon );
	sums.fill ( static_cast < size_t > ( mesh.vertex_count ) * 3, 0.0f );

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

		const float* a = mesh.positions.data ( ) + static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( t ) ] ) * 3;
		const float* b = mesh.positions.data ( ) + static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( t + 1 ) ] ) * 3;
		const float* c = mesh.positions.data ( ) + static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( t + 2 ) ] ) * 3;
		float e [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
		float f [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
		float n [ 3 ] = { e [ 1 ] * f [ 2 ] - e [ 2 ] * f [ 1 ], e [ 2 ] * f [ 0 ] - e [ 0 ] * f [ 2 ], e [ 0 ] * f [ 1 ] - e [ 1 ] * f [ 0 ] };

		for ( int32_t corner = 0; corner < 3; corner++ ) {

			int32_t v = canon [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( t + corner ) ] ) ];

			for ( int32_t k = 0; k < 3; k++ )
				sums [ static_cast < size_t > ( v ) * 3 + static_cast < size_t > ( k ) ] += n [ k ];

		}

	}

	out.positions = mesh.positions;
	out.normals.resize ( static_cast < size_t > ( mesh.vertex_count ) * 3 );

	for ( int32_t v = 0; v < mesh.vertex_count; v++ ) {

		const float* s = sums.data ( ) + static_cast < size_t > ( canon [ static_cast < size_t > ( v ) ] ) * 3;
		float length = math::sqrt ( s [ 0 ] * s [ 0 ] + s [ 1 ] * s [ 1 ] + s [ 2 ] * s [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			out.normals [ static_cast < size_t > ( v ) * 3 + static_cast < size_t > ( k ) ] = length > 0.0f ? s [ k ] / length : ( k == 2 ? 1.0f : 0.0f );

	}

	out.indices = mesh.triangles;
	out.triangle_materials.fill ( static_cast < size_t > ( mesh.triangles.count ( ) / 3 ), 0 );
	render::build_trace_bvh ( out );

}

bool assets::pair_quads ( const base::list < uint32_t >& triangles, base::list < int32_t >& quads ) {

	quads.clear ( );

	if ( triangles.count ( ) % 6 )
		return false;

	for ( int32_t t = 0; t + 5 < triangles.count ( ); t += 6 ) {

		int32_t a [ 3 ] = { static_cast < int32_t > ( triangles [ static_cast < size_t > ( t ) ] ), static_cast < int32_t > ( triangles [ static_cast < size_t > ( t + 1 ) ] ), static_cast < int32_t > ( triangles [ static_cast < size_t > ( t + 2 ) ] ) };
		int32_t b [ 3 ] = { static_cast < int32_t > ( triangles [ static_cast < size_t > ( t + 3 ) ] ), static_cast < int32_t > ( triangles [ static_cast < size_t > ( t + 4 ) ] ), static_cast < int32_t > ( triangles [ static_cast < size_t > ( t + 5 ) ] ) };
		int32_t lone = -1;
		int32_t extra = -1;

		for ( int32_t i = 0; i < 3; i++ ) {

			bool in_b = a [ i ] == b [ 0 ] || a [ i ] == b [ 1 ] || a [ i ] == b [ 2 ];
			bool in_a = b [ i ] == a [ 0 ] || b [ i ] == a [ 1 ] || b [ i ] == a [ 2 ];

			if ( !in_b )
				lone = i;

			if ( !in_a )
				extra = b [ i ];

		}

		if ( lone < 0 || extra < 0 )
			return false;

		quads.push ( a [ lone ] );
		quads.push ( a [ ( lone + 1 ) % 3 ] );
		quads.push ( extra );
		quads.push ( a [ ( lone + 2 ) % 3 ] );

	}

	return true;

}

float assets::field_alignment ( const float* positions, const base::list < int32_t >& quads, const base::list < float >& field, const base::list < float >& normals ) {

	double total = 0.0;
	int64_t count = 0;

	for ( int32_t q = 0; q + 3 < quads.count ( ); q += 4 )
		for ( int32_t k = 0; k < 4; k++ ) {

			int32_t v = quads [ static_cast < size_t > ( q + k ) ];
			int32_t w = quads [ static_cast < size_t > ( q + ( k + 1 ) % 4 ) ];
			const float* p = positions + static_cast < size_t > ( v ) * 3;
			const float* r = positions + static_cast < size_t > ( w ) * 3;
			const float* n = normals.data ( ) + static_cast < size_t > ( v ) * 3;
			const float* u = field.data ( ) + static_cast < size_t > ( v ) * 3;
			float e [ 3 ] = { r [ 0 ] - p [ 0 ], r [ 1 ] - p [ 1 ], r [ 2 ] - p [ 2 ] };
			float along = e [ 0 ] * n [ 0 ] + e [ 1 ] * n [ 1 ] + e [ 2 ] * n [ 2 ];

			for ( int32_t c = 0; c < 3; c++ )
				e [ c ] -= n [ c ] * along;

			float length = math::sqrt ( e [ 0 ] * e [ 0 ] + e [ 1 ] * e [ 1 ] + e [ 2 ] * e [ 2 ] );

			if ( !( length > 1e-9f ) )
				continue;

			float side [ 3 ] = { n [ 1 ] * u [ 2 ] - n [ 2 ] * u [ 1 ], n [ 2 ] * u [ 0 ] - n [ 0 ] * u [ 2 ], n [ 0 ] * u [ 1 ] - n [ 1 ] * u [ 0 ] };
			float a = math::abs ( e [ 0 ] * u [ 0 ] + e [ 1 ] * u [ 1 ] + e [ 2 ] * u [ 2 ] ) / length;
			float b = math::abs ( e [ 0 ] * side [ 0 ] + e [ 1 ] * side [ 1 ] + e [ 2 ] * side [ 2 ] ) / length;

			total += base::max ( a, b );
			count++;

		}

	return count ? static_cast < float > ( total / static_cast < double > ( count ) ) : 0.0f;

}

bool assets::quad_remesh ( const topology_mesh& mesh, const quad_settings& settings, topology_edit& out, quad_report& report, base::text& problem ) {

	out = topology_edit ( );
	report = quad_report ( );

	remesh_settings voxel;
	topology_edit base_edit;
	remesh_report voxel_report;

	voxel.resolution = settings.resolution;
	voxel.project = true;

	if ( !voxel_remesh ( mesh, voxel, base_edit, voxel_report, problem ) )
		return false;

	int32_t count = base_edit.sources.count ( );
	base::list < uint32_t > local;
	base::list < int32_t > quads;

	for ( uint32_t corner : base_edit.triangles )
		local.push ( corner - static_cast < uint32_t > ( mesh.vertex_count ) );

	if ( !pair_quads ( local, quads ) || quads.empty ( ) ) {

		problem = base::text ( L"the voxel surface did not come out as quads" );

		return false;

	}

	render::trace_scene surface;

	surface_scene ( mesh, surface );

	base::list < float > positions = base_edit.positions;
	base::list < float > normals;
	base::list < float > frames;
	base::list < int32_t > neighbour_start;
	base::list < int32_t > neighbours;

	auto surface_normal = [ & ] ( const float* p, float* n ) {

		render::trace_closest_point hit;

		if ( !render::trace_nearest ( surface, p, 0.0f, hit ) ) {

			n [ 0 ] = 0.0f;
			n [ 1 ] = 0.0f;
			n [ 2 ] = 1.0f;

			return;

		}

		uint32_t c [ 3 ] = { surface.indices [ static_cast < size_t > ( hit.triangle * 3 ) ], surface.indices [ static_cast < size_t > ( hit.triangle * 3 + 1 ) ], surface.indices [ static_cast < size_t > ( hit.triangle * 3 + 2 ) ] };
		float w [ 3 ] = { 1.0f - hit.u - hit.v, hit.u, hit.v };

		for ( int32_t k = 0; k < 3; k++ )
			n [ k ] = surface.normals [ c [ 0 ] * 3 + static_cast < uint32_t > ( k ) ] * w [ 0 ] + surface.normals [ c [ 1 ] * 3 + static_cast < uint32_t > ( k ) ] * w [ 1 ] + surface.normals [ c [ 2 ] * 3 + static_cast < uint32_t > ( k ) ] * w [ 2 ];

		float length = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			n [ k ] = length > 0.0f ? n [ k ] / length : ( k == 2 ? 1.0f : 0.0f );

	};

	normals.resize ( static_cast < size_t > ( count ) * 3 );
	frames.resize ( static_cast < size_t > ( count ) * 6 );

	auto build_normals = [ & ] ( int32_t begin, int32_t end ) {

		for ( int32_t v = begin; v < end; v++ ) {

			float* n = normals.data ( ) + static_cast < size_t > ( v ) * 3;
			float* t1 = frames.data ( ) + static_cast < size_t > ( v ) * 6;
			float* t2 = t1 + 3;

			surface_normal ( positions.data ( ) + static_cast < size_t > ( v ) * 3, n );

			float helper [ 3 ] = { math::abs ( n [ 0 ] ) < 0.9f ? 1.0f : 0.0f, math::abs ( n [ 0 ] ) < 0.9f ? 0.0f : 1.0f, 0.0f };
			float dot = helper [ 0 ] * n [ 0 ] + helper [ 1 ] * n [ 1 ];

			for ( int32_t k = 0; k < 3; k++ )
				t1 [ k ] = helper [ k ] - n [ k ] * dot;

			float length = math::sqrt ( t1 [ 0 ] * t1 [ 0 ] + t1 [ 1 ] * t1 [ 1 ] + t1 [ 2 ] * t1 [ 2 ] );

			for ( int32_t k = 0; k < 3; k++ )
				t1 [ k ] /= length;

			t2 [ 0 ] = n [ 1 ] * t1 [ 2 ] - n [ 2 ] * t1 [ 1 ];
			t2 [ 1 ] = n [ 2 ] * t1 [ 0 ] - n [ 0 ] * t1 [ 2 ];
			t2 [ 2 ] = n [ 0 ] * t1 [ 1 ] - n [ 1 ] * t1 [ 0 ];

		}

	};

	platform::parallel_for ( count, 256, build_normals, settings.threads );

	base::list < int32_t > degree;
	double edge_sum = 0.0;
	int64_t edge_count = 0;

	degree.fill ( static_cast < size_t > ( count ) + 1, 0 );

	for ( int32_t q = 0; q + 3 < quads.count ( ); q += 4 )
		for ( int32_t k = 0; k < 4; k++ )
			degree [ static_cast < size_t > ( quads [ static_cast < size_t > ( q + k ) ] ) ] += 2;

	neighbour_start.fill ( static_cast < size_t > ( count ) + 1, 0 );

	for ( int32_t v = 0; v < count; v++ )
		neighbour_start [ static_cast < size_t > ( v + 1 ) ] = neighbour_start [ static_cast < size_t > ( v ) ] + degree [ static_cast < size_t > ( v ) ];

	base::list < int32_t > fill_at = neighbour_start;

	neighbours.fill ( static_cast < size_t > ( neighbour_start [ static_cast < size_t > ( count ) ] ), -1 );

	for ( int32_t q = 0; q + 3 < quads.count ( ); q += 4 )
		for ( int32_t k = 0; k < 4; k++ ) {

			int32_t v = quads [ static_cast < size_t > ( q + k ) ];
			int32_t next = quads [ static_cast < size_t > ( q + ( k + 1 ) % 4 ) ];
			int32_t previous = quads [ static_cast < size_t > ( q + ( k + 3 ) % 4 ) ];

			neighbours [ static_cast < size_t > ( fill_at [ static_cast < size_t > ( v ) ]++ ) ] = next;
			neighbours [ static_cast < size_t > ( fill_at [ static_cast < size_t > ( v ) ]++ ) ] = previous;

			const float* p = positions.data ( ) + static_cast < size_t > ( v ) * 3;
			const float* r = positions.data ( ) + static_cast < size_t > ( next ) * 3;

			edge_sum += math::sqrt ( ( r [ 0 ] - p [ 0 ] ) * ( r [ 0 ] - p [ 0 ] ) + ( r [ 1 ] - p [ 1 ] ) * ( r [ 1 ] - p [ 1 ] ) + ( r [ 2 ] - p [ 2 ] ) * ( r [ 2 ] - p [ 2 ] ) );
			edge_count++;

		}

	float edge = edge_count ? static_cast < float > ( edge_sum / static_cast < double > ( edge_count ) ) : 1.0f;
	base::list < float > curvature;
	base::list < float > field;

	curvature.fill ( static_cast < size_t > ( count ) * 3, 0.0f );

	auto measure = [ & ] ( int32_t begin, int32_t end ) {

		for ( int32_t v = begin; v < end; v++ ) {

			const float* p = positions.data ( ) + static_cast < size_t > ( v ) * 3;
			const float* n = normals.data ( ) + static_cast < size_t > ( v ) * 3;
			const float* t1 = frames.data ( ) + static_cast < size_t > ( v ) * 6;
			const float* t2 = t1 + 3;
			double xx = 0.0;
			double xy = 0.0;
			double yy = 0.0;

			for ( int32_t i = neighbour_start [ static_cast < size_t > ( v ) ]; i < neighbour_start [ static_cast < size_t > ( v + 1 ) ]; i++ ) {

				int32_t w = neighbours [ static_cast < size_t > ( i ) ];
				const float* r = positions.data ( ) + static_cast < size_t > ( w ) * 3;
				const float* m = normals.data ( ) + static_cast < size_t > ( w ) * 3;
				float e [ 3 ] = { r [ 0 ] - p [ 0 ], r [ 1 ] - p [ 1 ], r [ 2 ] - p [ 2 ] };
				float length = math::sqrt ( e [ 0 ] * e [ 0 ] + e [ 1 ] * e [ 1 ] + e [ 2 ] * e [ 2 ] );

				if ( !( length > 1e-9f ) )
					continue;

				float bend = math::sqrt ( ( m [ 0 ] - n [ 0 ] ) * ( m [ 0 ] - n [ 0 ] ) + ( m [ 1 ] - n [ 1 ] ) * ( m [ 1 ] - n [ 1 ] ) + ( m [ 2 ] - n [ 2 ] ) * ( m [ 2 ] - n [ 2 ] ) ) / length;
				double a = ( e [ 0 ] * t1 [ 0 ] + e [ 1 ] * t1 [ 1 ] + e [ 2 ] * t1 [ 2 ] ) / length;
				double b = ( e [ 0 ] * t2 [ 0 ] + e [ 1 ] * t2 [ 1 ] + e [ 2 ] * t2 [ 2 ] ) / length;

				xx += bend * a * a;
				xy += bend * a * b;
				yy += bend * b * b;

			}

			double angle = 0.5 * math::atan2 ( static_cast < float > ( 2.0 * xy ), static_cast < float > ( xx - yy ) );
			double strength = math::sqrt ( static_cast < float > ( ( xx - yy ) * ( xx - yy ) + 4.0 * xy * xy ) );
			float sine = 0.0f;
			float cosine = 1.0f;

			math::sin_cos ( static_cast < float > ( angle * 4.0 ), sine, cosine );
			curvature [ static_cast < size_t > ( v ) * 3 ] = static_cast < float > ( strength ) * cosine;
			curvature [ static_cast < size_t > ( v ) * 3 + 1 ] = static_cast < float > ( strength ) * sine;
			curvature [ static_cast < size_t > ( v ) * 3 + 2 ] = static_cast < float > ( strength );

		}

	};

	platform::parallel_for ( count, 256, measure, settings.threads );

	double strength_sum = 0.0;

	for ( int32_t v = 0; v < count; v++ )
		strength_sum += curvature [ static_cast < size_t > ( v ) * 3 + 2 ];

	float strength_scale = strength_sum > 0.0 ? static_cast < float > ( static_cast < double > ( count ) / strength_sum ) : 0.0f;
	base::list < float > angle_now;
	base::list < float > angle_next;

	angle_now.fill ( static_cast < size_t > ( count ) * 2, 0.0f );

	for ( int32_t v = 0; v < count; v++ ) {

		float x = curvature [ static_cast < size_t > ( v ) * 3 ];
		float y = curvature [ static_cast < size_t > ( v ) * 3 + 1 ];
		float length = math::sqrt ( x * x + y * y );

		angle_now [ static_cast < size_t > ( v ) * 2 ] = length > 0.0f ? x / length : 1.0f;
		angle_now [ static_cast < size_t > ( v ) * 2 + 1 ] = length > 0.0f ? y / length : 0.0f;

	}

	angle_next = angle_now;

	auto direction_of = [ & ] ( const base::list < float >& state, int32_t v, float* out_direction ) {

		float angle = math::atan2 ( state [ static_cast < size_t > ( v ) * 2 + 1 ], state [ static_cast < size_t > ( v ) * 2 ] ) * 0.25f;
		float sine = 0.0f;
		float cosine = 1.0f;
		const float* t1 = frames.data ( ) + static_cast < size_t > ( v ) * 6;
		const float* t2 = t1 + 3;

		math::sin_cos ( angle, sine, cosine );

		for ( int32_t k = 0; k < 3; k++ )
			out_direction [ k ] = t1 [ k ] * cosine + t2 [ k ] * sine;

	};

	for ( int32_t round = 0; round < quad_field_rounds; round++ ) {

		auto smooth = [ & ] ( int32_t begin, int32_t end ) {

			for ( int32_t v = begin; v < end; v++ ) {

				const float* t1 = frames.data ( ) + static_cast < size_t > ( v ) * 6;
				const float* t2 = t1 + 3;
				float weight = curvature [ static_cast < size_t > ( v ) * 3 + 2 ] * strength_scale * 2.0f;
				float sx = curvature [ static_cast < size_t > ( v ) * 3 + 2 ] > 0.0f ? curvature [ static_cast < size_t > ( v ) * 3 ] / curvature [ static_cast < size_t > ( v ) * 3 + 2 ] * weight : 0.0f;
				float sy = curvature [ static_cast < size_t > ( v ) * 3 + 2 ] > 0.0f ? curvature [ static_cast < size_t > ( v ) * 3 + 1 ] / curvature [ static_cast < size_t > ( v ) * 3 + 2 ] * weight : 0.0f;

				for ( int32_t i = neighbour_start [ static_cast < size_t > ( v ) ]; i < neighbour_start [ static_cast < size_t > ( v + 1 ) ]; i++ ) {

					float d [ 3 ];

					direction_of ( angle_now, neighbours [ static_cast < size_t > ( i ) ], d );

					float angle = math::atan2 ( d [ 0 ] * t2 [ 0 ] + d [ 1 ] * t2 [ 1 ] + d [ 2 ] * t2 [ 2 ], d [ 0 ] * t1 [ 0 ] + d [ 1 ] * t1 [ 1 ] + d [ 2 ] * t1 [ 2 ] );
					float sine = 0.0f;
					float cosine = 1.0f;

					math::sin_cos ( angle * 4.0f, sine, cosine );
					sx += cosine;
					sy += sine;

				}

				float length = math::sqrt ( sx * sx + sy * sy );

				angle_next [ static_cast < size_t > ( v ) * 2 ] = length > 1e-9f ? sx / length : angle_now [ static_cast < size_t > ( v ) * 2 ];
				angle_next [ static_cast < size_t > ( v ) * 2 + 1 ] = length > 1e-9f ? sy / length : angle_now [ static_cast < size_t > ( v ) * 2 + 1 ];

			}

		};

		platform::parallel_for ( count, 256, smooth, settings.threads );
		base::swap ( angle_now, angle_next );

	}

	field.resize ( static_cast < size_t > ( count ) * 3 );

	for ( int32_t v = 0; v < count; v++ )
		direction_of ( angle_now, v, field.data ( ) + static_cast < size_t > ( v ) * 3 );

	auto project_all = [ & ] ( int32_t begin, int32_t end ) {

		for ( int32_t v = begin; v < end; v++ ) {

			render::trace_closest_point hit;
			float* p = positions.data ( ) + static_cast < size_t > ( v ) * 3;

			if ( render::trace_nearest ( surface, p, 0.0f, hit ) )
				for ( int32_t k = 0; k < 3; k++ )
					p [ k ] = hit.point [ k ];

		}

	};

	platform::parallel_for ( count, 256, project_all, settings.threads );
	report.alignment_before = field_alignment ( positions.data ( ), quads, field, normals );

	base::list < float > moved = positions;
	base::list < float > best = positions;
	float best_alignment = report.alignment_before;

	for ( int32_t round = 0; round < settings.relax; round++ ) {

		auto relax = [ & ] ( int32_t begin, int32_t end ) {

			for ( int32_t v = begin; v < end; v++ ) {

				const float* p = positions.data ( ) + static_cast < size_t > ( v ) * 3;
				const float* n = normals.data ( ) + static_cast < size_t > ( v ) * 3;
				const float* u = field.data ( ) + static_cast < size_t > ( v ) * 3;
				float side [ 3 ] = { n [ 1 ] * u [ 2 ] - n [ 2 ] * u [ 1 ], n [ 2 ] * u [ 0 ] - n [ 0 ] * u [ 2 ], n [ 0 ] * u [ 1 ] - n [ 1 ] * u [ 0 ] };
				float target [ 3 ] = { };
				int32_t used = 0;

				for ( int32_t i = neighbour_start [ static_cast < size_t > ( v ) ]; i < neighbour_start [ static_cast < size_t > ( v + 1 ) ]; i++ ) {

					const float* r = positions.data ( ) + static_cast < size_t > ( neighbours [ static_cast < size_t > ( i ) ] ) * 3;
					float e [ 3 ] = { r [ 0 ] - p [ 0 ], r [ 1 ] - p [ 1 ], r [ 2 ] - p [ 2 ] };
					float a = e [ 0 ] * u [ 0 ] + e [ 1 ] * u [ 1 ] + e [ 2 ] * u [ 2 ];
					float b = e [ 0 ] * side [ 0 ] + e [ 1 ] * side [ 1 ] + e [ 2 ] * side [ 2 ];
					const float* axis = math::abs ( a ) >= math::abs ( b ) ? u : side;
					float sign = ( math::abs ( a ) >= math::abs ( b ) ? a : b ) >= 0.0f ? 1.0f : -1.0f;

					for ( int32_t k = 0; k < 3; k++ )
						target [ k ] += r [ k ] - axis [ k ] * sign * edge;

					used++;

				}

				float* q = moved.data ( ) + static_cast < size_t > ( v ) * 3;

				if ( !used ) {

					for ( int32_t k = 0; k < 3; k++ )
						q [ k ] = p [ k ];

					continue;

				}

				float wanted [ 3 ];

				for ( int32_t k = 0; k < 3; k++ )
					wanted [ k ] = p [ k ] + ( target [ k ] / static_cast < float > ( used ) - p [ k ] ) * settings.follow;

				render::trace_closest_point hit;

				if ( render::trace_nearest ( surface, wanted, 0.0f, hit ) )
					for ( int32_t k = 0; k < 3; k++ )
						q [ k ] = hit.point [ k ];
				else
					for ( int32_t k = 0; k < 3; k++ )
						q [ k ] = wanted [ k ];

			}

		};

		platform::parallel_for ( count, 256, relax, settings.threads );
		base::swap ( positions, moved );

		float now = field_alignment ( positions.data ( ), quads, field, normals );

		if ( now > best_alignment ) {

			best_alignment = now;
			best = positions;

		}

	}

	positions = best;
	report.alignment_after = best_alignment;
	report.quads = quads.count ( ) / 4;
	report.vertices = count;
	report.edge = edge;

	base::list < int32_t > owner;
	base::list < float > bary;

	owner.fill ( static_cast < size_t > ( count ), 0 );
	bary.fill ( static_cast < size_t > ( count ) * 2, 0.0f );

	base::list < float > gaps;

	gaps.fill ( static_cast < size_t > ( count ), 0.0f );

	auto locate = [ & ] ( int32_t begin, int32_t end ) {

		for ( int32_t v = begin; v < end; v++ ) {

			render::trace_closest_point hit;

			if ( !render::trace_nearest ( surface, positions.data ( ) + static_cast < size_t > ( v ) * 3, 0.0f, hit ) )
				continue;

			owner [ static_cast < size_t > ( v ) ] = hit.triangle;
			bary [ static_cast < size_t > ( v ) * 2 ] = hit.u;
			bary [ static_cast < size_t > ( v ) * 2 + 1 ] = hit.v;
			gaps [ static_cast < size_t > ( v ) ] = hit.distance;

		}

	};

	platform::parallel_for ( count, 256, locate, settings.threads );

	for ( float gap : gaps )
		report.worst_gap = base::max ( report.worst_gap, gap );

	for ( int32_t v = 0; v < count; v++ ) {

		int32_t t = owner [ static_cast < size_t > ( v ) ];

		out.sources.push ( static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t * 3 ) ] ) );
		out.blend_with.push ( static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t * 3 + 1 ) ] ) );
		out.blend_weight.push ( bary [ static_cast < size_t > ( v ) * 2 ] );
		out.blend_third.push ( static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t * 3 + 2 ) ] ) );
		out.blend_third_weight.push ( bary [ static_cast < size_t > ( v ) * 2 + 1 ] );

		for ( int32_t k = 0; k < 3; k++ )
			out.positions.push ( positions [ static_cast < size_t > ( v ) * 3 + static_cast < size_t > ( k ) ] );

	}

	auto at = [ & ] ( int32_t v ) {

		return positions.data ( ) + static_cast < size_t > ( v ) * 3;

	};

	for ( int32_t q = 0; q + 3 < quads.count ( ); q += 4 ) {

		int32_t c [ 4 ] = { quads [ static_cast < size_t > ( q ) ], quads [ static_cast < size_t > ( q + 1 ) ], quads [ static_cast < size_t > ( q + 2 ) ], quads [ static_cast < size_t > ( q + 3 ) ] };
		auto gap = [ & ] ( int32_t i, int32_t j ) {

			float s = 0.0f;

			for ( int32_t k = 0; k < 3; k++ )
				s += ( at ( i ) [ k ] - at ( j ) [ k ] ) * ( at ( i ) [ k ] - at ( j ) [ k ] );

			return s;

		};

		float d1 [ 3 ];
		float d2 [ 3 ];
		float centre [ 3 ];
		float n [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			d1 [ k ] = at ( c [ 2 ] ) [ k ] - at ( c [ 0 ] ) [ k ];
			d2 [ k ] = at ( c [ 3 ] ) [ k ] - at ( c [ 1 ] ) [ k ];
			centre [ k ] = ( at ( c [ 0 ] ) [ k ] + at ( c [ 1 ] ) [ k ] + at ( c [ 2 ] ) [ k ] + at ( c [ 3 ] ) [ k ] ) * 0.25f;

		}

		float facing [ 3 ] = { d1 [ 1 ] * d2 [ 2 ] - d1 [ 2 ] * d2 [ 1 ], d1 [ 2 ] * d2 [ 0 ] - d1 [ 0 ] * d2 [ 2 ], d1 [ 0 ] * d2 [ 1 ] - d1 [ 1 ] * d2 [ 0 ] };

		surface_normal ( centre, n );
		report.flipped += facing [ 0 ] * n [ 0 ] + facing [ 1 ] * n [ 1 ] + facing [ 2 ] * n [ 2 ] < 0.0f ? 1 : 0;

		const int32_t short_one [ 6 ] = { c [ 0 ], c [ 1 ], c [ 2 ], c [ 0 ], c [ 2 ], c [ 3 ] };
		const int32_t long_one [ 6 ] = { c [ 0 ], c [ 1 ], c [ 3 ], c [ 1 ], c [ 2 ], c [ 3 ] };
		const int32_t* order = gap ( c [ 0 ], c [ 2 ] ) <= gap ( c [ 1 ], c [ 3 ] ) ? short_one : long_one;

		for ( int32_t k = 0; k < 6; k++ )
			out.triangles.push ( static_cast < uint32_t > ( mesh.vertex_count + order [ k ] ) );

	}

	return true;

}