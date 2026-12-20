#include "editor/tools/pose_thumbs/pose_thumbs.h"
#include "editor/views/pose_panel/pose_panel.h"
#include "editor/tools/modifiers/modifiers.h"
#include "assets/anim/anim.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void models::pose_world_list ( const assets::model_mesh& mesh, const pose_entry& pose, base::list < float >& out ) {

	out.clear ( );

	for ( const assets::model_bone& bone : mesh.bones )
		for ( int32_t k = 0; k < 16; k++ )
			out.push ( bone.world [ k ] );

	for ( int32_t i = 0; i < pose.bones.count ( ); i++ ) {

		if ( static_cast < size_t > ( i + 1 ) * 16 > static_cast < size_t > ( pose.worlds.count ( ) ) )
			break;

		for ( int32_t b = 0; b < mesh.bones.count ( ); b++ ) {

			if ( !base::same_text ( mesh.bones [ static_cast < size_t > ( b ) ].name.get ( ), pose.bones [ static_cast < size_t > ( i ) ].get ( ) ) )
				continue;

			for ( int32_t k = 0; k < 16; k++ )
				out [ static_cast < size_t > ( b ) * 16 + static_cast < size_t > ( k ) ] = pose.worlds [ static_cast < size_t > ( i ) * 16 + static_cast < size_t > ( k ) ];

			break;

		}

	}

}

int32_t models::render_pose_thumb ( const assets::model_mesh& mesh, const base::list < float >& world, uint8_t* atlas, int32_t stride, int32_t left, int32_t top, int32_t size ) {

	base::list < float > packed;
	base::list < float > depth;
	int32_t floats = stage::mesh_vertex_floats;
	int32_t count = mesh.vertices.count ( );

	for ( int32_t y = 0; y < size; y++ )
		for ( int32_t x = 0; x < size; x++ )
			for ( int32_t k = 0; k < 4; k++ )
				atlas [ ( static_cast < size_t > ( top + y ) * static_cast < size_t > ( stride ) + static_cast < size_t > ( left + x ) ) * 4 + static_cast < size_t > ( k ) ] = 0;

	if ( !count || world.count ( ) != mesh.bones.count ( ) * 16 )
		return 0;

	assets::skin_vertices ( mesh, world, packed );

	if ( packed.count ( ) < count * floats )
		return 0;

	float low [ 2 ] = { 1e30f, 1e30f };
	float high [ 2 ] = { -1e30f, -1e30f };

	for ( const assets::model_part& part : mesh.parts ) {

		if ( !( part.lod_mask & 1u ) )
			continue;

		for ( uint32_t i = part.first_index; i < part.first_index + part.index_count && i < static_cast < uint32_t > ( mesh.indices.count ( ) ); i++ ) {

			uint32_t v = mesh.indices [ i ];

			if ( v >= static_cast < uint32_t > ( count ) )
				continue;

			const float* p = packed.data ( ) + static_cast < size_t > ( v ) * static_cast < size_t > ( floats );

			float flat [ 2 ] = { -p [ 2 ], p [ 1 ] };

			for ( int32_t k = 0; k < 2; k++ ) {

				low [ k ] = base::min ( low [ k ], flat [ k ] );
				high [ k ] = base::max ( high [ k ], flat [ k ] );

			}

		}

	}

	if ( low [ 0 ] > high [ 0 ] )
		return 0;

	float reach = base::max ( high [ 0 ] - low [ 0 ], high [ 1 ] - low [ 1 ] );
	float scale = reach > 1e-6f ? static_cast < float > ( size - 6 ) / reach : 1.0f;
	float middle [ 2 ] = { ( low [ 0 ] + high [ 0 ] ) * 0.5f, ( low [ 1 ] + high [ 1 ] ) * 0.5f };
	float light [ 3 ] = { 0.35f, 0.55f, 0.76f };
	int32_t covered = 0;

	depth.fill ( static_cast < size_t > ( size ) * static_cast < size_t > ( size ), -1e30f );

	for ( const assets::model_part& part : mesh.parts ) {

		if ( !( part.lod_mask & 1u ) )
			continue;

		for ( uint32_t i = part.first_index; i + 2 < part.first_index + part.index_count && i + 2 < static_cast < uint32_t > ( mesh.indices.count ( ) ); i += 3 ) {

			const float* p [ 3 ];
			float sx [ 3 ];
			float sy [ 3 ];
			bool valid = true;

			for ( int32_t k = 0; k < 3; k++ ) {

				uint32_t v = mesh.indices [ i + static_cast < uint32_t > ( k ) ];

				valid = valid && v < static_cast < uint32_t > ( count );
				p [ k ] = valid ? packed.data ( ) + static_cast < size_t > ( v ) * static_cast < size_t > ( floats ) : nullptr;

				if ( valid ) {

					sx [ k ] = static_cast < float > ( size ) * 0.5f + ( -p [ k ] [ 2 ] - middle [ 0 ] ) * scale;
					sy [ k ] = static_cast < float > ( size ) * 0.5f - ( p [ k ] [ 1 ] - middle [ 1 ] ) * scale;

				}

			}

			if ( !valid )
				continue;

			float e1 [ 3 ] = { p [ 1 ] [ 0 ] - p [ 0 ] [ 0 ], p [ 1 ] [ 1 ] - p [ 0 ] [ 1 ], p [ 1 ] [ 2 ] - p [ 0 ] [ 2 ] };
			float e2 [ 3 ] = { p [ 2 ] [ 0 ] - p [ 0 ] [ 0 ], p [ 2 ] [ 1 ] - p [ 0 ] [ 1 ], p [ 2 ] [ 2 ] - p [ 0 ] [ 2 ] };
			float cross [ 3 ] = { e1 [ 1 ] * e2 [ 2 ] - e1 [ 2 ] * e2 [ 1 ], e1 [ 2 ] * e2 [ 0 ] - e1 [ 0 ] * e2 [ 2 ], e1 [ 0 ] * e2 [ 1 ] - e1 [ 1 ] * e2 [ 0 ] };
			float normal [ 3 ] = { -cross [ 2 ], cross [ 1 ], cross [ 0 ] };
			float length = math::sqrt ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] );

			if ( length < 1e-12f )
				continue;

			for ( float& value : normal )
				value /= length * ( normal [ 2 ] < 0.0f ? -1.0f : 1.0f );

			float shade = 0.28f + 0.72f * base::max ( 0.0f, normal [ 0 ] * light [ 0 ] + normal [ 1 ] * light [ 1 ] + normal [ 2 ] * light [ 2 ] );
			uint8_t tone = static_cast < uint8_t > ( base::clamp ( shade * 0.86f, 0.0f, 1.0f ) * 255.0f + 0.5f );
			float area = ( sx [ 1 ] - sx [ 0 ] ) * ( sy [ 2 ] - sy [ 0 ] ) - ( sx [ 2 ] - sx [ 0 ] ) * ( sy [ 1 ] - sy [ 0 ] );

			if ( math::abs ( area ) < 1e-9f )
				continue;

			int32_t x0 = base::max ( 0, static_cast < int32_t > ( math::floor ( base::min ( sx [ 0 ], base::min ( sx [ 1 ], sx [ 2 ] ) ) ) ) );
			int32_t x1 = base::min ( size - 1, static_cast < int32_t > ( math::ceil ( base::max ( sx [ 0 ], base::max ( sx [ 1 ], sx [ 2 ] ) ) ) ) );
			int32_t y0 = base::max ( 0, static_cast < int32_t > ( math::floor ( base::min ( sy [ 0 ], base::min ( sy [ 1 ], sy [ 2 ] ) ) ) ) );
			int32_t y1 = base::min ( size - 1, static_cast < int32_t > ( math::ceil ( base::max ( sy [ 0 ], base::max ( sy [ 1 ], sy [ 2 ] ) ) ) ) );

			for ( int32_t y = y0; y <= y1; y++ )
				for ( int32_t x = x0; x <= x1; x++ ) {

					float px = static_cast < float > ( x ) + 0.5f;
					float py = static_cast < float > ( y ) + 0.5f;
					float w0 = ( ( sx [ 1 ] - px ) * ( sy [ 2 ] - py ) - ( sx [ 2 ] - px ) * ( sy [ 1 ] - py ) ) / area;
					float w1 = ( ( sx [ 2 ] - px ) * ( sy [ 0 ] - py ) - ( sx [ 0 ] - px ) * ( sy [ 2 ] - py ) ) / area;
					float w2 = 1.0f - w0 - w1;

					if ( w0 < 0.0f || w1 < 0.0f || w2 < 0.0f )
						continue;

					float z = w0 * p [ 0 ] [ 0 ] + w1 * p [ 1 ] [ 0 ] + w2 * p [ 2 ] [ 0 ];
					size_t cell = static_cast < size_t > ( y ) * static_cast < size_t > ( size ) + static_cast < size_t > ( x );

					if ( z <= depth [ cell ] )
						continue;

					uint8_t* pixel = atlas + ( static_cast < size_t > ( top + y ) * static_cast < size_t > ( stride ) + static_cast < size_t > ( left + x ) ) * 4;

					covered += depth [ cell ] < -1e29f ? 1 : 0;
					depth [ cell ] = z;
					pixel [ 0 ] = tone;
					pixel [ 1 ] = tone;
					pixel [ 2 ] = tone;
					pixel [ 3 ] = 255;

				}

		}

	}

	return covered;

}

void models::editor::pose_thumbs_ready ( ) {

	uint64_t key = 0xCBF29CE484222325ull;
	int32_t numbers [ 3 ] = { model_poses.count ( ), model_mesh_revision, model_mesh.vertices.count ( ) };

	hash_bytes ( key, numbers, sizeof ( numbers ) );

	for ( const pose_entry& pose : model_poses ) {

		hash_bytes ( key, pose.name.get ( ), static_cast < size_t > ( pose.name.size ( ) ) * sizeof ( wchar_t ) );
		hash_bytes ( key, pose.worlds.data ( ), static_cast < size_t > ( pose.worlds.count ( ) ) * sizeof ( float ) );

	}

	if ( key == model_pose_atlas_key && model_pose_atlas.count ( ) == pose_thumb_atlas * pose_thumb_atlas * 4 )
		return;

	model_pose_atlas.fill ( static_cast < size_t > ( pose_thumb_atlas ) * static_cast < size_t > ( pose_thumb_atlas ) * 4, 0 );
	model_pose_atlas_key = key;

	base::list < float > world;

	for ( int32_t p = 0; p < model_poses.count ( ) && p < pose_thumb_columns * pose_thumb_columns; p++ ) {

		pose_world_list ( model_mesh, model_poses [ static_cast < size_t > ( p ) ], world );
		render_pose_thumb ( model_mesh, world, model_pose_atlas.data ( ), pose_thumb_atlas, ( p % pose_thumb_columns ) * pose_thumb_size, ( p / pose_thumb_columns ) * pose_thumb_size, pose_thumb_size );

	}

	if ( model_picture_owner == pose_thumb_owner )
		model_picture_owner = -1;

}