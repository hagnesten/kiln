#ifdef KILN_HARNESS

#include "editor/harness/build_all/build_all.h"
#include "editor/harness/remesh_all/remesh_all.h"
#include "editor/shared/harness/harness.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/mesh_topology/mesh_topology.h"
#include "assets/vmdl/vmdl.h"
#include "assets/mesh_import/mesh_import.h"
#include "assets/normals/normals.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "assets/hull_write/hull_write.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/clock/clock.h"
#include "base/clock/clock.h"

void harness::winding_votes ( const base::list < float >& positions, const base::list < uint32_t >& triangles, const base::list < float >& normals, int64_t& agree, int64_t& disagree ) {

	for ( int32_t t = 0; t + 2 < triangles.count ( ); t += 3 ) {

		const float* a = positions.data ( ) + static_cast < size_t > ( triangles [ static_cast < size_t > ( t ) ] ) * 3;
		const float* b = positions.data ( ) + static_cast < size_t > ( triangles [ static_cast < size_t > ( t + 1 ) ] ) * 3;
		const float* c = positions.data ( ) + static_cast < size_t > ( triangles [ static_cast < size_t > ( t + 2 ) ] ) * 3;
		float e [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
		float f [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
		float n [ 3 ] = { e [ 1 ] * f [ 2 ] - e [ 2 ] * f [ 1 ], e [ 2 ] * f [ 0 ] - e [ 0 ] * f [ 2 ], e [ 0 ] * f [ 1 ] - e [ 1 ] * f [ 0 ] };
		float stored [ 3 ] = { };

		for ( int32_t corner = 0; corner < 3; corner++ )
			for ( int32_t k = 0; k < 3; k++ )
				stored [ k ] += normals [ static_cast < size_t > ( triangles [ static_cast < size_t > ( t + corner ) ] ) * 3 + static_cast < size_t > ( k ) ];

		float dot = n [ 0 ] * stored [ 0 ] + n [ 1 ] * stored [ 1 ] + n [ 2 ] * stored [ 2 ];

		if ( dot > 0.0f )
			agree++;
		else if ( dot < 0.0f )
			disagree++;

	}

}

int32_t harness::hulls_checked = 0;

bool harness::check_built_model ( const assets::build_model& built, int32_t& vertex_moves, float& normal_error, base::text& problem ) {

	assets::editable_doc doc;
	base::list < uint8_t > bytes;

	vertex_moves = 0;
	normal_error = 0.0f;

	if ( !assets::build_model_doc ( built, doc, problem ) )
		return false;

	if ( !assets::save_editable_doc ( doc, bytes ) ) {

		problem = base::text ( L"the document does not save" );

		return false;

	}

	assets::editable_doc reloaded;
	assets::model_mesh mesh;
	base::text load_problem;

	if ( !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), reloaded ) || !assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), mesh, load_problem ) ) {

		problem = base::text ( base::writer ( ).add ( L"the written model does not load: " ).add ( load_problem.get ( ) ? load_problem.get ( ) : L"" ).text ( ) );

		return false;

	}

	base::list < uint8_t > again;

	if ( !assets::save_editable_doc ( reloaded, again ) || again.count ( ) != bytes.count ( ) ) {

		problem = base::text ( L"the written model does not save back identically" );

		return false;

	}

	for ( size_t i = 0; i < bytes.count ( ); i++ )
		if ( again [ i ] != bytes [ i ] ) {

			problem = base::text ( L"the written model does not save back identically" );

			return false;

		}

	int32_t expected_vertices = 0;
	int32_t expected_indices = 0;

	for ( const assets::build_part& part : built.parts ) {

		expected_vertices += part.positions.count ( ) / 3;
		expected_indices += part.triangles.count ( );

	}

	if ( mesh.vertices.count ( ) != expected_vertices || mesh.indices.count ( ) != expected_indices || mesh.parts.count ( ) != built.parts.count ( ) ) {

		problem = base::text ( base::writer ( ).add ( L"counts differ: vertices " ).number ( mesh.vertices.count ( ) ).add ( L"/" ).number ( expected_vertices ).add ( L" indices " ).number ( mesh.indices.count ( ) ).add ( L"/" ).number ( expected_indices ).add ( L" parts " ).number ( mesh.parts.count ( ) ).text ( ) );

		return false;

	}

	int32_t base_vertex = 0;
	int32_t first_index = 0;

	for ( int32_t p = 0; p < built.parts.count ( ); p++ ) {

		const assets::build_part& part = built.parts [ static_cast < size_t > ( p ) ];
		int32_t count = part.positions.count ( ) / 3;

		if ( !base::same_text ( mesh.parts [ static_cast < size_t > ( p ) ].material.get ( ), part.material.get ( ) ) ) {

			problem = base::text ( L"a draw call names the wrong material" );

			return false;

		}

		for ( int32_t v = 0; v < count; v++ ) {

			const assets::model_vertex& made = mesh.vertices [ static_cast < size_t > ( base_vertex + v ) ];
			const float* want = part.positions.data ( ) + static_cast < size_t > ( v ) * 3;
			float source [ 3 ];

			assets::view_to_source ( made.position, source );

			if ( source [ 0 ] != want [ 0 ] || source [ 1 ] != want [ 1 ] || source [ 2 ] != want [ 2 ] )
				vertex_moves++;

		}

		for ( int32_t i = 0; i < part.triangles.count ( ); i++ )
			if ( mesh.indices [ static_cast < size_t > ( first_index + i ) ] != part.triangles [ static_cast < size_t > ( i ) ] + static_cast < uint32_t > ( base_vertex ) && mesh.indices [ static_cast < size_t > ( first_index + i ) ] != part.triangles [ static_cast < size_t > ( i ) ] ) {

				problem = base::text ( L"a triangle reads back with other corners" );

				return false;

			}

		base_vertex += count;
		first_index += part.triangles.count ( );

	}

	base::list < assets::mesh_vertex_data > stored;

	if ( !assets::read_mesh_vertices ( reloaded, 0, stored ) || stored.empty ( ) ) {

		problem = base::text ( L"the written vertex buffer cannot be read" );

		return false;

	}

	int32_t at = 0;

	for ( const assets::build_part& part : built.parts )
		for ( int32_t v = 0; v < part.positions.count ( ) / 3; v++, at++ ) {

			float normal [ 3 ];
			float tangent [ 3 ];
			float sign = 1.0f;

			if ( !assets::decode_vertex_normal ( stored [ 0 ].bytes.data ( ) + static_cast < size_t > ( at ) * stored [ 0 ].stride, stored [ 0 ].normal_offset, stored [ 0 ].normal_format, normal, tangent, sign ) ) {

				problem = base::text ( L"a written normal cannot be decoded" );

				return false;

			}

			for ( int32_t k = 0; k < 3; k++ )
				normal_error = base::max ( normal_error, math::abs ( normal [ k ] - part.normals [ static_cast < size_t > ( v ) * 3 + static_cast < size_t > ( k ) ] ) );

		}

	if ( !built.bones.empty ( ) ) {

		if ( assets::skeleton_bone_count ( reloaded ) != built.bones.count ( ) ) {

			problem = base::text ( L"the skeleton reads back with another bone count" );

			return false;

		}

		float expected [ assets::build_bone_limit ] [ 3 ];

		for ( int32_t b = 0; b < built.bones.count ( ); b++ ) {

			const assets::build_bone& bone = built.bones [ static_cast < size_t > ( b ) ];
			float world [ 12 ];

			for ( int32_t k = 0; k < 3; k++ )
				expected [ b ] [ k ] = bone.position [ k ] + ( bone.parent >= 0 ? expected [ bone.parent ] [ k ] : 0.0f );

			if ( !base::same_text ( assets::skeleton_bone_name ( reloaded, b ), bone.name.get ( ) ) || assets::skeleton_parent ( reloaded, b ) != bone.parent || !assets::bone_world ( reloaded, b, world ) ) {

				problem = base::text ( L"a bone reads back with another name or parent" );

				return false;

			}

			for ( int32_t k = 0; k < 3; k++ )
				if ( math::abs ( world [ k * 4 + 3 ] - expected [ b ] [ k ] ) > 1e-3f ) {

					problem = base::text ( L"a bone's bind position reads back elsewhere" );

					return false;

				}

		}

		assets::skeleton_check skeleton;

		assets::check_skeleton ( reloaded, skeleton );

		at = 0;

		for ( const assets::build_part& part : built.parts )
			for ( int32_t v = 0; v < part.positions.count ( ) / 3; v++, at++ ) {

				int32_t joints [ 4 ];
				float weights [ 4 ];
				uint8_t want [ 4 ];

				assets::quantize_weights ( part.weights.data ( ) + static_cast < size_t > ( v ) * 4, want );

				if ( !assets::read_blend ( stored [ 0 ], at, joints, weights ) ) {

					problem = base::text ( L"a vertex has no blend data" );

					return false;

				}

				for ( int32_t k = 0; k < 4; k++ )
					if ( want [ k ] && ( joints [ k ] != part.joints [ static_cast < size_t > ( v ) * 4 + static_cast < size_t > ( k ) ] || math::abs ( weights [ k ] - static_cast < float > ( want [ k ] ) / 255.0f ) > 1e-4f ) ) {

						problem = base::text ( L"a vertex reads back with other bones or weights" );

						return false;

					}

			}

		base::writer name;

		name.add ( L"kiln_added" );

		assets::bone_transform offset;

		offset.position [ 2 ] = 4.0f;

		if ( !assets::add_bone ( reloaded, name.text ( ), built.bones.back ( ).name.get ( ), offset ) || assets::skeleton_bone_count ( reloaded ) != built.bones.count ( ) + 1 ) {

			problem = base::text ( L"a bone cannot be added to the built skeleton" );

			return false;

		}

	}

	int32_t physics_block = assets::editable_doc_block ( reloaded, "PHYS" );

	if ( physics_block >= 0 ) {

		const assets::kv3_tree& tree = reloaded.blocks [ static_cast < size_t > ( physics_block ) ].tree;
		int32_t parts = assets::tree_child ( tree, tree.root, L"m_parts" );
		int32_t part = parts >= 0 && !tree.items [ static_cast < size_t > ( parts ) ].children.empty ( ) ? tree.items [ static_cast < size_t > ( parts ) ].children [ 0 ] : -1;
		int32_t hulls = assets::tree_child ( tree, assets::tree_child ( tree, part, L"m_rnShape" ), L"m_hulls" );
		int32_t hull = hulls >= 0 && !tree.items [ static_cast < size_t > ( hulls ) ].children.empty ( ) ? assets::tree_child ( tree, tree.items [ static_cast < size_t > ( hulls ) ].children [ 0 ], L"m_Hull" ) : -1;
		assets::hull_mesh solid;

		if ( hull < 0 || !assets::read_hull_mesh ( tree, hull, solid ) || !assets::hull_mesh_valid ( solid ) || !( assets::hull_mesh_volume ( solid ) > 0.0 ) ) {

			problem = base::text ( L"the collision hull is missing or not a closed convex solid" );

			return false;

		}

		for ( const assets::build_part& part_item : built.parts )
			for ( int32_t v = 0; v < part_item.positions.count ( ) / 3; v++ ) {

				const float* p = part_item.positions.data ( ) + static_cast < size_t > ( v ) * 3;

				for ( int32_t f = 0; f + 3 < solid.planes.count ( ); f += 4 ) {

					float distance = solid.planes [ static_cast < size_t > ( f ) ] * p [ 0 ] + solid.planes [ static_cast < size_t > ( f + 1 ) ] * p [ 1 ] + solid.planes [ static_cast < size_t > ( f + 2 ) ] * p [ 2 ] - solid.planes [ static_cast < size_t > ( f + 3 ) ];

					if ( distance > 1e-2f ) {

						problem = base::text ( base::writer ( ).add ( L"a vertex lies outside the collision hull by " ).fixed ( distance, 4 ).text ( ) );

						return false;

					}

				}

			}

		hulls_checked++;

	}

	if ( vertex_moves ) {

		problem = base::text ( base::writer ( ).number ( vertex_moves ).add ( L" vertices read back at other positions" ).text ( ) );

		return false;

	}

	if ( normal_error > build_normal_error ) {

		problem = base::text ( base::writer ( ).add ( L"normals read back off by " ).fixed ( normal_error, 5 ).text ( ) );

		return false;

	}

	return true;

}

bool harness::model_build_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-build-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	int32_t shapes = 0;
	int32_t shapes_passed = 0;
	int64_t shape_agree = 0;
	int64_t shape_disagree = 0;
	float worst_normal = 0.0f;

	for ( int32_t s = 0; s < assets::build_shape_count * 2 + 1; s++ ) {

		assets::build_model built;
		int32_t moves = 0;
		float normal = 0.0f;
		base::text problem;
		int32_t shape = s % assets::build_shape_count;
		bool chain = s == assets::build_shape_count * 2;

		built.path = base::text ( L"models/kiln/test_shape.vmdl" );
		assets::build_shape ( chain ? L"cylinder" : assets::build_shape_names [ shape ], 48.0f, nullptr, built.parts.emplace ( ) );

		if ( s == 0 || s == assets::build_shape_count ) {

			assets::build_part& extra = built.parts.emplace ( );

			assets::build_shape ( L"sphere", 20.0f, L"materials/dev/pbr_reflectivity_50b.vmat", extra );

		}

		if ( s >= assets::build_shape_count && !chain )
			assets::bind_to_root ( built );

		if ( chain ) {

			const wchar_t* names [ 3 ] = { L"base", L"middle", L"tip" };

			for ( int32_t b = 0; b < 3; b++ ) {

				assets::build_bone& bone = built.bones.emplace ( );

				bone.name = base::text ( names [ b ] );
				bone.parent = b - 1;
				bone.position [ 2 ] = b == 0 ? -24.0f : 24.0f;

			}

			assets::build_part& part = built.parts [ 0 ];
			int32_t count = part.positions.count ( ) / 3;

			part.joints.fill ( static_cast < size_t > ( count ) * 4, 0 );
			part.weights.fill ( static_cast < size_t > ( count ) * 4, 0.0f );

			for ( int32_t v = 0; v < count; v++ ) {

				float t = base::clamp ( ( part.positions [ static_cast < size_t > ( v ) * 3 + 2 ] + 24.0f ) / 48.0f, 0.0f, 1.0f );

				part.joints [ static_cast < size_t > ( v ) * 4 ] = 0;
				part.joints [ static_cast < size_t > ( v ) * 4 + 1 ] = 1;
				part.joints [ static_cast < size_t > ( v ) * 4 + 2 ] = 2;
				part.weights [ static_cast < size_t > ( v ) * 4 ] = base::max ( 1.0f - t * 2.0f, 0.0f );
				part.weights [ static_cast < size_t > ( v ) * 4 + 1 ] = 1.0f - math::abs ( t * 2.0f - 1.0f );
				part.weights [ static_cast < size_t > ( v ) * 4 + 2 ] = base::max ( t * 2.0f - 1.0f, 0.0f );

			}

		}

		shapes++;

		for ( const assets::build_part& part : built.parts )
			winding_votes ( part.positions, part.triangles, part.normals, shape_agree, shape_disagree );

		if ( !check_built_model ( built, moves, normal, problem ) ) {

			append ( report, base::writer ( ).add ( L"FAIL shape " ).add ( chain ? L"bone chain" : assets::build_shape_names [ shape ] ).add ( s >= assets::build_shape_count && !chain ? L" rigged" : L"" ).add ( L": " ).add ( problem.get ( ) ) );

			continue;

		}

		shapes_passed++;
		worst_normal = base::max ( worst_normal, normal );

	}

	int32_t stride = build_model_stride;

	int64_t stride_value = 0;

	if ( argument ( L"--model-stride" ) && base::parse_integer ( argument ( L"--model-stride" ), stride_value ) )
		stride = base::max ( static_cast < int32_t > ( stride_value ), 1 );

	int64_t game_agree = 0;
	int64_t game_disagree = 0;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t tested = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	int64_t vertices = 0;

	if ( !base::same_text ( archive_path, L"none" ) && platform::map_file ( archive_path, false, map ) && assets::open_archive_view ( map.data, map.size, L"build", archive ) ) {

		map_archive_parts ( archive_path, archive );

		for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

			const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

			if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) )
				continue;

			if ( models++ % stride )
				continue;

			base::list < uint8_t > bytes;
			assets::editable_doc doc;

			if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
				continue;

			assets::topology_mesh source;
			bool found = false;
			int32_t found_mesh = -1;
			int32_t found_buffer = -1;

			for ( int32_t m = 0; m < assets::embedded_mesh_count ( doc ) && !found; m++ ) {

				base::list < assets::topology_call > calls;

				if ( !assets::read_topology_calls ( doc, m, calls ) )
					continue;

				for ( int32_t c = 0; c < calls.count ( ) && !found; c++ ) {

					found = !calls [ static_cast < size_t > ( c ) ].meshlets && calls [ static_cast < size_t > ( c ) ].count >= 3 && assets::read_topology_mesh ( doc, calls [ static_cast < size_t > ( c ) ], source );
					found_mesh = m;
					found_buffer = calls [ static_cast < size_t > ( c ) ].vertex_buffer;

				}

			}

			if ( !found )
				continue;

			base::list < float > game_normals;
			base::list < assets::mesh_vertex_data > buffers;

			if ( assets::read_mesh_vertices ( doc, found_mesh, buffers ) )
				for ( const assets::mesh_vertex_data& data : buffers ) {

					if ( data.buffer != found_buffer || data.count != source.vertex_count || data.normal_offset < 0 )
						continue;

					for ( int32_t v = 0; v < data.count; v++ ) {

						float normal [ 3 ] = { 0.0f, 0.0f, 1.0f };
						float tangent [ 3 ];
						float sign = 1.0f;

						assets::decode_vertex_normal ( data.bytes.data ( ) + static_cast < size_t > ( v ) * data.stride, data.normal_offset, data.normal_format, normal, tangent, sign );

						for ( int32_t k = 0; k < 3; k++ )
							game_normals.push ( normal [ k ] );

					}

				}

			if ( game_normals.count ( ) == source.vertex_count * 3 )
				winding_votes ( source.positions, source.triangles, game_normals, game_agree, game_disagree );

			tested++;

			assets::build_model built;
			assets::build_part& part = built.parts.emplace ( );

			built.path = base::text ( L"models/kiln/rebuilt.vmdl" );
			part.material = base::text ( assets::build_default_material );
			part.positions = source.positions;
			part.triangles = source.triangles;
			part.uvs.fill ( static_cast < size_t > ( source.vertex_count ) * 2, 0.5f );

			if ( game_normals.count ( ) == source.vertex_count * 3 )
				part.normals = game_normals;
			else
				assets::build_normals ( part );

			int32_t moves = 0;
			float normal = 0.0f;
			base::text problem;
			double started = base::seconds ( );
			base::writer current_path;
			base::list < char > current;

			current_path.add ( out_path ).add ( L".current" );
			append ( current, base::writer ( ).add ( entry.path.get ( ) ).add ( L" vertices " ).number ( source.vertex_count ) );
			write_text ( current_path.text ( ), current );

			bool good = check_built_model ( built, moves, normal, problem );
			double spent = base::seconds ( ) - started;

			if ( spent > 1.0 )
				append ( report, base::writer ( ).add ( L"SLOW " ).fixed ( spent, 1 ).add ( L" s " ).add ( entry.path.get ( ) ).add ( L" vertices " ).number ( source.vertex_count ) );

			if ( !good ) {

				if ( listed++ < 30 )
					append ( report, base::writer ( ).add ( L"FAIL " ).add ( entry.path.get ( ) ).add ( L": " ).add ( problem.get ( ) ) );

				continue;

			}

			passed++;
			vertices += source.vertex_count;
			worst_normal = base::max ( worst_normal, normal );

		}

	}

	bool game_majority = game_agree >= game_disagree;
	bool shape_majority = shape_agree >= shape_disagree;

	if ( ( game_agree || game_disagree ) && game_majority != shape_majority )
		append ( report, base::writer ( ).add ( L"FAIL primitive winding is the opposite of the game's: primitives agree " ).number ( shape_agree ).add ( L" disagree " ).number ( shape_disagree ) );

	append ( report, base::writer ( ).add ( L"game triangles whose winding agrees with their stored normals " ).number ( game_agree ).add ( L" disagree " ).number ( game_disagree ).add ( L"; primitive triangles agree " ).number ( shape_agree ).add ( L" disagree " ).number ( shape_disagree ) );
	append ( report, base::writer ( ).add ( L"primitives " ).number ( shapes ).add ( L" built from nothing, loaded with every vertex, index, part and material exact and saved back byte for byte " ).number ( shapes_passed ).add ( L" game draw calls (every " ).number ( build_model_stride ).add ( L"th of " ).number ( models ).add ( L" models) rebuilt into new .vmdl_c files " ).number ( tested ).add ( L" exact " ).number ( passed ).add ( L" vertices " ).number ( vertices ).add ( L" worst normal error " ).fixed ( worst_normal, 5 ).add ( L" collision hulls written and checked " ).number ( hulls_checked ) );
	write_text ( out_path, report );

	return true;

}

#endif