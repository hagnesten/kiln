#include "editor/tools/alembic_ops/alembic_ops.h"
#include "editor/tools/scene_nodes/scene_nodes.h"
#include "editor/tools/scene/scene.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void models::alembic_to_file ( const float* source, float* out ) {

	float made [ 3 ] = { source [ 0 ], source [ 2 ], -source [ 1 ] };

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = made [ k ];

}

void models::alembic_to_source ( const float* file, float* out ) {

	float made [ 3 ] = { file [ 0 ], -file [ 2 ], file [ 1 ] };

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = made [ k ];

}

bool models::editor::alembic_gather ( int32_t frames, assets::abc_scene& scene, base::writer& note ) {

	base::list < int32_t > owners;
	base::list < bool > steady;
	int32_t model_meshes = 0;
	float keep_time = model_scene_time;
	int32_t keep_frame = model_sim_frame;

	scene = assets::abc_scene ( );

	if ( model_open && !model_mesh.vertices.empty ( ) ) {

		assets::abc_from_model ( model_mesh, "model", scene );
		model_meshes = scene.meshes.count ( );

	}

	int32_t count = frames > 0 ? frames : ( !model_channels.empty ( ) ? model_scene_end - model_scene_start + 1 : model_sim_frames );

	count = base::clamp ( count, 1, alembic_frame_limit );

	for ( int32_t f = 0; f < count; f++ ) {

		if ( count > 1 ) {

			scene_evaluate ( static_cast < float > ( model_scene_start + f ) );
			model_sim_frame = f;

		}

		int32_t slot = 0;

		for ( int32_t o = 0; o < model_objects.count ( ); o++ ) {

			const scene_object& item = model_objects [ static_cast < size_t > ( o ) ];

			if ( !scene_shown ( item.links ) )
				continue;

			const assets::mod_mesh& mesh = scene_mesh ( o );
			scene_matrix world;
			scene_ref ref;

			ref.kind = scene_kind::OBJECT;
			ref.index = o;
			scene_world ( ref, world );

			if ( f == 0 ) {

				assets::abc_mesh made;
				int32_t points = mesh.positions.count ( ) / 3;
				bool has_normals = mesh.normals.count ( ) == points * 3;
				bool has_uvs = mesh.uvs.count ( ) == points * 2;

				made.name = item.name;

				for ( int32_t v = 0; v < points; v++ ) {

					float placed [ 3 ];

					matrix_point ( world, mesh.positions.data ( ) + v * 3, placed );
					alembic_to_file ( placed, placed );

					for ( float each : placed )
						made.positions.push ( each );

				}

				for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

					const int32_t order [ 3 ] = { 0, 2, 1 };

					made.face_counts.push ( 3 );

					for ( int32_t k : order ) {

						uint32_t index = mesh.triangles [ static_cast < size_t > ( t + k ) ];

						made.face_indices.push ( static_cast < int32_t > ( index ) );

						if ( has_uvs ) {

							made.uvs.push ( mesh.uvs [ static_cast < size_t > ( index ) * 2 ] );
							made.uvs.push ( 1.0f - mesh.uvs [ static_cast < size_t > ( index ) * 2 + 1 ] );

						}

						if ( has_normals ) {

							float turned [ 3 ];

							matrix_vector ( world, mesh.normals.data ( ) + index * 3, turned );
							alembic_to_file ( turned, turned );

							float length = math::sqrt ( turned [ 0 ] * turned [ 0 ] + turned [ 1 ] * turned [ 1 ] + turned [ 2 ] * turned [ 2 ] );

							for ( float each : turned )
								made.normals.push ( length > 1e-9f ? each / length : 0.0f );

						}

					}

				}

				made.matrices.resize ( 16 );
				assets::abc_identity ( made.matrices.data ( ) );
				scene.meshes.push ( static_cast < assets::abc_mesh&& > ( made ) );
				owners.push ( o );
				steady.push ( true );

			}

			if ( count > 1 && slot < owners.count ( ) && owners [ static_cast < size_t > ( slot ) ] == o ) {

				assets::abc_mesh& into = scene.meshes [ static_cast < size_t > ( model_meshes + slot ) ];

				if ( mesh.positions.count ( ) != into.positions.count ( ) )
					steady [ static_cast < size_t > ( slot ) ] = false;
				else if ( steady [ static_cast < size_t > ( slot ) ] )
					for ( int32_t v = 0; v + 2 < mesh.positions.count ( ); v += 3 ) {

						float placed [ 3 ];

						matrix_point ( world, mesh.positions.data ( ) + v, placed );
						alembic_to_file ( placed, placed );

						for ( float each : placed )
							into.frames.push ( each );

					}

			}

			slot++;

		}

		for ( int32_t c = 0; c < model_cameras.count ( ); c++ ) {

			const scene_camera& item = model_cameras [ static_cast < size_t > ( c ) ];
			float eye [ 3 ];
			float target [ 3 ];
			double matrix [ 16 ];

			if ( f == 0 ) {

				assets::abc_camera made;
				float half = base::clamp ( item.field, 1.0f, 170.0f ) * 0.5f * 0.01745329252f;

				made.name = item.name;
				made.aperture_tall = alembic_film_tall;
				made.aperture_wide = alembic_film_tall * 16.0 / 9.0;
				made.focal = alembic_film_tall * 10.0 * 0.5 * static_cast < double > ( math::cos ( half ) / base::max ( math::sin ( half ), 0.0001f ) );
				scene.cameras.push ( static_cast < assets::abc_camera&& > ( made ) );

			}

			if ( c >= scene.cameras.count ( ) )
				continue;

			alembic_to_file ( item.eye, eye );
			alembic_to_file ( item.target, target );
			assets::abc_look_at ( eye, target, matrix );

			for ( double each : matrix )
				scene.cameras [ static_cast < size_t > ( c ) ].matrices.push ( each );

			scene.cameras [ static_cast < size_t > ( c ) ].matrix_samples = f + 1;

		}

	}

	if ( count > 1 ) {

		model_sim_frame = keep_frame;
		scene_evaluate ( keep_time );

	}

	int32_t moving = 0;

	for ( int32_t k = 0; k < owners.count ( ); k++ ) {

		assets::abc_mesh& mesh = scene.meshes [ static_cast < size_t > ( model_meshes + k ) ];
		bool changes = false;
		int32_t stride = mesh.positions.count ( );

		if ( count > 1 && steady [ static_cast < size_t > ( k ) ] && mesh.frames.count ( ) == stride * count )
			for ( int32_t i = stride; i < mesh.frames.count ( ) && !changes; i++ )
				changes = mesh.frames [ static_cast < size_t > ( i ) ] != mesh.frames [ static_cast < size_t > ( i % stride ) ];

		if ( changes ) {

			mesh.samples = count;
			moving++;

		} else
			mesh.frames.clear ( );

	}

	for ( assets::abc_camera& camera : scene.cameras ) {

		bool changes = false;

		for ( int32_t i = 16; i < camera.matrices.count ( ) && !changes; i++ )
			changes = camera.matrices [ static_cast < size_t > ( i ) ] != camera.matrices [ static_cast < size_t > ( i % 16 ) ];

		if ( !changes ) {

			camera.matrices.resize ( 16 );
			camera.matrix_samples = 1;

		}

	}

	scene.step = 1.0 / static_cast < double > ( base::max ( model_scene_fps, 1.0f ) );
	scene.start = static_cast < double > ( model_scene_start ) * scene.step;
	note.number ( scene.meshes.count ( ) ).add ( scene.meshes.count ( ) == 1 ? L" mesh" : L" meshes" ).add ( model_meshes ? L" (the model and " : L" (" ).number ( owners.count ( ) ).add ( owners.count ( ) == 1 ? L" scene object), " : L" scene objects), " ).number ( scene.cameras.count ( ) ).add ( scene.cameras.count ( ) == 1 ? L" camera, " : L" cameras, " ).number ( count ).add ( count == 1 ? L" frame" : L" frames" );

	if ( count > 1 )
		note.add ( L" with " ).number ( moving ).add ( moving == 1 ? L" moving mesh" : L" moving meshes" );

	return !scene.meshes.empty ( ) || !scene.cameras.empty ( );

}

bool models::editor::alembic_place ( const assets::abc_scene& scene, base::writer& note ) {

	int32_t placed = 0;
	int32_t moving = 0;
	int32_t cameras = 0;
	int32_t skipped = 0;

	auto fresh_name = [ & ] ( const base::text& wanted, const wchar_t* fallback ) {

		const wchar_t* base_name = wanted.get ( ) && *wanted.get ( ) ? wanted.get ( ) : fallback;

		for ( int32_t n = 1; n < 1000; n++ ) {

			base::writer made;

			made.add ( base_name );

			if ( n > 1 )
				made.add ( L"_" ).number ( n );

			if ( scene_find ( made.text ( ) ).kind == scene_kind::NONE )
				return base::text ( made.text ( ) );

		}

		return base::text ( base_name );

	};

	for ( const assets::abc_mesh& mesh : scene.meshes ) {

		if ( model_objects.count ( ) >= scene_item_limit ) {

			skipped++;

			continue;

		}

		assets::abc_built built;
		scene_object made;
		double still [ 16 ];
		int32_t matrix_samples = mesh.matrices.count ( ) >= 16 ? base::max ( base::min ( mesh.matrix_samples, mesh.matrices.count ( ) / 16 ), 1 ) : 1;
		const double* matrices = mesh.matrices.count ( ) >= 16 ? mesh.matrices.data ( ) : still;
		int32_t point_floats = mesh.positions.count ( );
		bool points_move = mesh.samples > 1 && mesh.frames.count ( ) >= mesh.samples * point_floats;
		int32_t frames = base::max ( points_move ? mesh.samples : 1, matrix_samples );

		assets::abc_identity ( still );
		assets::abc_mesh_build ( mesh, built );

		if ( built.triangles.empty ( ) ) {

			skipped++;

			continue;

		}

		int32_t count = built.positions.count ( ) / 3;

		made.name = fresh_name ( mesh.name, L"alembic" );
		made.path = base::text ( L"alembic" );
		made.triangles = built.triangles;
		made.uvs = built.uvs;

		for ( int32_t v = 0; v < count; v++ ) {

			float at [ 3 ];
			float ahead [ 3 ];
			float origin [ 3 ];
			const float zero [ 3 ] = { 0.0f, 0.0f, 0.0f };

			assets::abc_transform ( matrices, built.positions.data ( ) + v * 3, at );
			assets::abc_transform ( matrices, built.normals.data ( ) + v * 3, ahead );
			assets::abc_transform ( matrices, zero, origin );

			float direction [ 3 ] = { ahead [ 0 ] - origin [ 0 ], ahead [ 1 ] - origin [ 1 ], ahead [ 2 ] - origin [ 2 ] };
			float length = math::sqrt ( direction [ 0 ] * direction [ 0 ] + direction [ 1 ] * direction [ 1 ] + direction [ 2 ] * direction [ 2 ] );

			for ( float& each : direction )
				each = length > 1e-9f ? each / length : 0.0f;

			alembic_to_source ( at, at );
			alembic_to_source ( direction, direction );

			for ( int32_t k = 0; k < 3; k++ ) {

				made.positions.push ( at [ k ] );
				made.normals.push ( direction [ k ] );

			}

		}

		if ( frames > 1 && static_cast < int64_t > ( frames ) * count * 3 <= assets::abc_frame_room ) {

			made.baked.frames = frames;
			made.baked.stride = count * 3;
			made.baked.serial = 1;

			for ( int32_t f = 0; f < frames; f++ ) {

				const double* matrix = matrices + static_cast < size_t > ( base::min ( f, matrix_samples - 1 ) ) * 16;
				const float* from = points_move ? mesh.frames.data ( ) + static_cast < size_t > ( base::min ( f, mesh.samples - 1 ) ) * static_cast < size_t > ( point_floats ) : mesh.positions.data ( );

				for ( int32_t v = 0; v < count; v++ ) {

					float at [ 3 ];

					assets::abc_transform ( matrix, from + static_cast < size_t > ( built.points [ static_cast < size_t > ( v ) ] ) * 3, at );
					alembic_to_source ( at, at );

					for ( float each : at )
						made.baked.data.push ( each );

				}

			}

			model_sim_frames = base::max ( model_sim_frames, frames );
			moving++;

		}

		model_objects.push ( static_cast < scene_object&& > ( made ) );
		placed++;

	}

	for ( const assets::abc_camera& camera : scene.cameras ) {

		if ( model_cameras.count ( ) >= scene_item_limit || camera.matrices.count ( ) < 16 ) {

			skipped++;

			continue;

		}

		scene_camera made;
		const double* m = camera.matrices.data ( );
		float eye [ 3 ] = { static_cast < float > ( m [ 12 ] ), static_cast < float > ( m [ 13 ] ), static_cast < float > ( m [ 14 ] ) };
		float target [ 3 ] = { eye [ 0 ] - static_cast < float > ( m [ 8 ] ) * alembic_camera_reach, eye [ 1 ] - static_cast < float > ( m [ 9 ] ) * alembic_camera_reach, eye [ 2 ] - static_cast < float > ( m [ 10 ] ) * alembic_camera_reach };

		made.name = fresh_name ( camera.name, L"alembic_camera" );
		alembic_to_source ( eye, made.eye );
		alembic_to_source ( target, made.target );

		if ( camera.focal > 0.0001 && camera.aperture_tall > 0.0001 )
			made.field = base::clamp ( 2.0f * math::atan ( static_cast < float > ( camera.aperture_tall * 10.0 * 0.5 / camera.focal ) ) * 57.29577951f, 1.0f, 170.0f );

		model_cameras.push ( static_cast < scene_camera&& > ( made ) );
		cameras++;

	}

	model_scene_revision++;
	redraw ( 2 );
	note.number ( placed ).add ( placed == 1 ? L" object" : L" objects" ).add ( L" and " ).number ( cameras ).add ( cameras == 1 ? L" camera" : L" cameras" );

	if ( moving )
		note.add ( L"; " ).number ( moving ).add ( moving == 1 ? L" plays back as a point cache over " : L" play back as point caches over " ).number ( model_sim_frames ).add ( L" frames (Simulate > Play)" );

	if ( skipped )
		note.add ( L"; " ).number ( skipped ).add ( L" skipped (empty, or the scene is full)" );

	return placed > 0 || cameras > 0;

}

bool models::editor::model_alembic ( const wchar_t* op, const wchar_t* file, int32_t frames, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";
	bool named = file && *file && base::ends_with_folded ( file, L".abc" );

	if ( base::same_text ( verb, L"state" ) ) {

		assets::abc_scene scene;
		base::writer what;

		if ( !alembic_gather ( frames, scene, what ) ) {

			note.add ( L"There is nothing to write to Alembic yet: open a model or add scene objects or cameras." );

			return true;

		}

		note.add ( L"An Alembic export would hold " ).add ( what.text ( ) ).add ( L", y up, in Kiln's units." );

		return true;

	}

	if ( !named ) {

		note.add ( L"Give a path ending in .abc." );

		return false;

	}

	if ( base::same_text ( verb, L"export" ) ) {

		assets::abc_scene scene;
		base::writer what;
		base::list < uint8_t > bytes;

		if ( !alembic_gather ( frames, scene, what ) ) {

			note.add ( L"There is nothing to export: open a model or add scene objects or cameras." );

			return false;

		}

		assets::write_abc ( scene, bytes );

		if ( !files::write ( file, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ) ) {

			note.add ( L"Could not write " ).add ( file ).add ( L". Check that the folder exists." );

			return false;

		}

		note.add ( L"Exported " ).add ( file ).add ( L" as Alembic (Ogawa): " ).add ( what.text ( ) ).add ( L", " ).bytes ( static_cast < uint64_t > ( bytes.count ( ) ) );

		return true;

	}

	if ( base::same_text ( verb, L"import" ) ) {

		base::list < char > bytes;
		assets::abc_scene scene;
		base::text problem;
		base::writer what;

		if ( !files::read ( file, bytes ) ) {

			note.add ( L"Could not read " ).add ( file ).add ( L"." );

			return false;

		}

		if ( !assets::read_abc ( reinterpret_cast < const uint8_t* > ( bytes.data ( ) ), static_cast < uint64_t > ( bytes.count ( ) ), scene, problem ) ) {

			note.add ( L"Could not import " ).add ( file ).add ( L": " ).add ( problem.get ( ) ? problem.get ( ) : L"not a readable Alembic file" );

			return false;

		}

		if ( !alembic_place ( scene, what ) ) {

			note.add ( L"Nothing in " ).add ( file ).add ( L" could be placed: " ).add ( what.text ( ) );

			return false;

		}

		note.add ( L"Imported " ).add ( file ).add ( L" into the scene: " ).add ( what.text ( ) );

		return true;

	}

	note.add ( L"Give the op as state, export or import." );

	return false;

}