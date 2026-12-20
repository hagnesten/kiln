#include "editor/tools/object_edit/object_edit.h"
#include "editor/tools/new_model/new_model.h"
#include "editor/tools/scene_nodes/scene_nodes.h"
#include "editor/tools/scene/scene.h"
#include "editor/tools/companions/companions.h"
#include "assets/model_build/model_build.h"
#include "assets/face_slots/face_slots.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool models::editor::model_edit_object ( const wchar_t* op, const wchar_t* name, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"begin";
	bool editing = !model_editing_object.empty ( );

	if ( base::same_text ( verb, L"state" ) ) {

		if ( editing )
			note.add ( L"Editing the mesh of " ).add ( model_editing_object.get ( ) ).add ( L"; done keeps the edits, cancel drops them" );
		else
			note.add ( L"Not editing a scene object." );

		return true;

	}

	if ( base::same_text ( verb, L"begin" ) ) {

		if ( editing ) {

			note.add ( L"Already editing " ).add ( model_editing_object.get ( ) ).add ( L"; finish it with done or cancel first." );

			return false;

		}

		scene_ref ref = scene_find ( name );

		if ( ref.kind != scene_kind::OBJECT || !model_open ) {

			note.add ( L"Give a scene object name, with a model open." );

			return false;

		}

		scene_object& item = model_objects [ static_cast < size_t > ( ref.index ) ];

		if ( !item.library.empty ( ) ) {

			note.add ( item.name.get ( ) ).add ( L" is linked; make it local before editing its mesh." );

			return false;

		}

		if ( &item != scene_geometry ( item ) ) {

			note.add ( item.name.get ( ) ).add ( L" is an instance; edit the object it shares its mesh with." );

			return false;

		}

		bool converted = false;

		if ( item.generator.kind != generator_kind::NONE ) {

			base::writer quiet;

			if ( !model_generate ( L"convert", item.name.get ( ), nullptr, nullptr, nullptr, nullptr, quiet ) ) {

				note.add ( L"The generated mesh could not be built." );

				return false;

			}

			converted = true;

		}

		scene_object& object = model_objects [ static_cast < size_t > ( ref.index ) ];

		if ( object.triangles.count ( ) < 3 ) {

			note.add ( object.name.get ( ) ).add ( L" has no faces to edit." );

			return false;

		}

		base::list < uint8_t > saved;

		if ( !assets::save_editable_doc ( model, saved ) ) {

			note.add ( L"The open model could not be kept aside." );

			return false;

		}

		scene_matrix world;
		assets::model_mesh backdrop;

		model_refresh_display ( );
		keep_backdrop ( model_display, scene_part_prefix, backdrop );
		scene_world ( ref, world );

		assets::build_model built;
		assets::build_part& part = built.parts.emplace ( );
		base::writer path;
		int32_t count = object.positions.count ( ) / 3;
		base::text problem;

		path.add ( object_edit_prefix ).add ( object.name.get ( ) ).add ( L".vmdl" );
		built.path = base::text ( path.text ( ) );
		part.material = base::text ( assets::build_default_material );

		for ( int32_t v = 0; v < count; v++ ) {

			float placed [ 3 ];

			matrix_point ( world, object.positions.data ( ) + static_cast < size_t > ( v ) * 3, placed );

			for ( float value : placed )
				part.positions.push ( value );

		}

		part.triangles = object.triangles;

		if ( object.uvs.count ( ) == count * 2 )
			part.uvs = object.uvs;
		else
			part.uvs.fill ( static_cast < size_t > ( count ) * 2, 0.0f );

		assets::build_normals ( part );
		assets::bind_to_root ( built );

		base::text before_path ( model.path.get ( ) ? model.path.get ( ) : L"" );

		if ( !open_built_model ( *this, built, problem ) ) {

			note.add ( L"The object's mesh could not be opened for editing: " ).add ( problem.get ( ) ? problem.get ( ) : L"" );

			return false;

		}

		model_editing_object = object.name;
		model_editing_saved = static_cast < base::list < uint8_t >&& > ( saved );
		model_editing_path = before_path;
		model_editing_world = world;
		model_editing_backdrop = static_cast < assets::model_mesh&& > ( backdrop );
		model_editing_hidden = object.links.hidden;
		object.links.hidden = true;
		model_scene_revision++;
		note.add ( L"Editing the mesh of " ).add ( object.name.get ( ) ).add ( L": every model edit tool works on it now. Done puts it back into the scene, Cancel drops the edits" );

		if ( converted )
			note.add ( L". It was generated, so it is a plain mesh from now on" );

		return true;

	}

	if ( !base::same_text ( verb, L"done" ) && !base::same_text ( verb, L"cancel" ) ) {

		note.add ( L"Object edit ops: begin, done, cancel, state." );

		return false;

	}

	if ( !editing ) {

		note.add ( L"Not editing a scene object." );

		return false;

	}

	scene_ref ref = scene_find ( model_editing_object.get ( ) );
	bool keep = base::same_text ( verb, L"done" );
	int32_t triangles = 0;

	if ( keep && ref.kind == scene_kind::OBJECT ) {

		scene_object& object = model_objects [ static_cast < size_t > ( ref.index ) ];
		scene_matrix inverse;
		assets::mod_mesh previous;
		base::list < int32_t > remap;
		base::list < float > positions;
		base::list < float > normals;
		base::list < float > uvs;
		base::list < uint32_t > faces;

		previous.positions = object.positions;
		previous.triangles = object.triangles;
		matrix_invert ( model_editing_world, inverse );
		remap.fill ( static_cast < size_t > ( model_mesh.vertices.count ( ) ), -1 );

		for ( const assets::model_part& part : model_mesh.parts ) {

			if ( !( part.lod_mask & 1u ) )
				continue;

			for ( uint32_t i = 0; i + 2 < part.index_count; i += 3 ) {

				uint32_t corner [ 3 ];
				bool valid = true;

				for ( int32_t k = 0; k < 3; k++ ) {

					corner [ k ] = model_mesh.indices [ static_cast < size_t > ( part.first_index + i + static_cast < uint32_t > ( k ) ) ];
					valid = valid && corner [ k ] < static_cast < uint32_t > ( model_mesh.vertices.count ( ) );

				}

				if ( !valid )
					continue;

				for ( uint32_t v : corner ) {

					if ( remap [ v ] < 0 ) {

						const assets::model_vertex& vertex = model_mesh.vertices [ v ];
						float world_point [ 3 ] = { vertex.position [ 0 ], -vertex.position [ 2 ], vertex.position [ 1 ] };
						float world_normal [ 3 ] = { vertex.normal [ 0 ], -vertex.normal [ 2 ], vertex.normal [ 1 ] };
						float local [ 3 ];
						float turned [ 3 ];

						matrix_point ( inverse, world_point, local );
						matrix_vector ( inverse, world_normal, turned );

						float length = math::sqrt ( turned [ 0 ] * turned [ 0 ] + turned [ 1 ] * turned [ 1 ] + turned [ 2 ] * turned [ 2 ] );

						remap [ v ] = positions.count ( ) / 3;

						for ( int32_t k = 0; k < 3; k++ ) {

							positions.push ( local [ k ] );
							normals.push ( length > 1e-12f ? turned [ k ] / length : ( k == 2 ? 1.0f : 0.0f ) );

						}

						uvs.push ( vertex.uv [ 0 ] );
						uvs.push ( vertex.uv [ 1 ] );

					}

					faces.push ( static_cast < uint32_t > ( remap [ v ] ) );

				}

			}

		}

		if ( faces.count ( ) >= 3 ) {

			object.positions = static_cast < base::list < float >&& > ( positions );
			object.normals = static_cast < base::list < float >&& > ( normals );
			object.uvs = static_cast < base::list < float >&& > ( uvs );
			object.triangles = static_cast < base::list < uint32_t >&& > ( faces );
			triangles = object.triangles.count ( ) / 3;

			if ( !object.face_slots.empty ( ) ) {

				base::list < float > centers;
				assets::mod_mesh fresh;

				assets::face_centers ( previous, centers );
				fresh.positions = object.positions;
				fresh.triangles = object.triangles;

				if ( object.face_slots.count ( ) == previous.triangles.count ( ) / 3 )
					assets::transfer_face_slots ( centers, object.face_slots, fresh );
				else
					fresh.face_slots.fill ( static_cast < size_t > ( triangles ), 0 );

				object.face_slots = fresh.face_slots;

			}

		}

	}

	if ( ref.kind == scene_kind::OBJECT )
		model_objects [ static_cast < size_t > ( ref.index ) ].links.hidden = model_editing_hidden;

	bool restored = open_model_bytes ( model_editing_saved.data ( ), static_cast < uint64_t > ( model_editing_saved.count ( ) ), model_editing_path.get ( ) );
	base::text edited ( model_editing_object.get ( ) );

	model_editing_object = base::text ( );
	model_editing_saved.clear ( );
	model_editing_backdrop = assets::model_mesh ( );
	model_editing_path = base::text ( );
	model_scene_revision++;

	if ( keep )
		note.add ( L"Put the edited mesh back into " ).add ( edited.get ( ) ).add ( L": " ).number ( triangles ).add ( L" triangles" );
	else
		note.add ( L"Dropped the edits to " ).add ( edited.get ( ) );

	if ( !restored )
		note.add ( L". The model that was open could not be reopened" );

	return restored;

}