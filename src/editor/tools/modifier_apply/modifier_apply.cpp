#include "editor/tools/modifier_apply/modifier_apply.h"
#include "editor/tools/model_modifiers/model_modifiers.h"
#include "editor/tools/importer/importer.h"
#include "editor/tools/skeleton/skeleton.h"
#include "editor/tools/scene/scene.h"
#include "editor/views/skeleton/skeleton.h"
#include "assets/modifiers/stack/stack.h"
#include "assets/modifiers/basic/basic.h"
#include "assets/mesh_topology/mesh_topology.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool models::stacked_part ( const assets::model_mesh& source, int32_t part, const base::list < assets::modifier_spec >& stack, assets::import_mesh& out, base::text& problem ) {

	out = assets::import_mesh ( );

	const assets::model_part& piece = source.parts [ static_cast < size_t > ( part ) ];
	assets::mod_mesh mesh;
	base::list < int32_t > remap;
	base::list < int32_t > sources;
	base::list < assets::modifier_input > inputs;
	assets::model_mesh scratch;

	remap.fill ( static_cast < size_t > ( source.vertices.count ( ) ), -1 );

	for ( uint32_t i = 0; i < piece.index_count && piece.first_index + i < static_cast < uint32_t > ( source.indices.count ( ) ); i++ ) {

		uint32_t corner = source.indices [ static_cast < size_t > ( piece.first_index + i ) ];

		if ( corner >= static_cast < uint32_t > ( source.vertices.count ( ) ) ) {

			problem = base::text ( L"a draw call points past its vertices" );

			return false;

		}

		if ( remap [ corner ] < 0 ) {

			const assets::model_vertex& vertex = source.vertices [ corner ];
			float position [ 3 ];
			float normal [ 3 ];

			assets::view_to_source ( vertex.position, position );
			assets::view_to_source ( vertex.normal, normal );
			remap [ corner ] = sources.count ( );
			sources.push ( static_cast < int32_t > ( corner ) );
			scratch.vertices.push ( vertex );

			for ( int32_t k = 0; k < 3; k++ ) {

				mesh.positions.push ( position [ k ] );
				mesh.normals.push ( normal [ k ] );

			}

			mesh.uvs.push ( vertex.uv [ 0 ] );
			mesh.uvs.push ( vertex.uv [ 1 ] );

		}

		mesh.triangles.push ( static_cast < uint32_t > ( remap [ corner ] ) );

	}

	if ( mesh.triangles.count ( ) < 3 ) {

		problem = base::text ( L"the draw call has no triangles" );

		return false;

	}

	if ( assets::evaluate_stack ( mesh, stack, inputs, problem ) < 0 || mesh.triangles.count ( ) < 3 )
		return false;

	if ( mesh.normals.count ( ) != mesh.positions.count ( ) )
		assets::mesh_normals ( mesh );

	base::list < int32_t > local;
	scene_matrix identity;
	int32_t first = scratch.vertices.count ( );
	int32_t count = mesh.positions.count ( ) / 3;

	for ( int32_t v = 0; v < first; v++ )
		local.push ( v );

	append_scene_object ( scratch, mesh, identity, L"" );
	carry_model_attributes ( scratch, local, first );

	out.positions = mesh.positions;
	out.normals = mesh.normals;
	out.triangles = mesh.triangles;

	if ( mesh.uvs.count ( ) == count * 2 )
		out.uvs = mesh.uvs;

	for ( const assets::model_bone& bone : source.bones )
		out.bone_names.push ( bone.name );

	bool skinned = source.skinned && !source.bones.empty ( ) && scratch.vertices.count ( ) == first + count;

	for ( int32_t v = 0; skinned && v < count; v++ ) {

		const assets::model_vertex& made = scratch.vertices [ static_cast < size_t > ( first + v ) ];

		for ( int32_t k = 0; k < 4; k++ ) {

			bool used = made.weights [ k ] > 0.0f && made.bones [ k ] < source.bones.count ( );

			out.joints.push ( used ? static_cast < int32_t > ( made.bones [ k ] ) : -1 );
			out.weights.push ( used ? made.weights [ k ] : 0.0f );

		}

	}

	return true;

}

bool models::editor::model_modifiers_apply ( base::writer& note ) {

	if ( !model_open || model.blocks.empty ( ) ) {

		note.add ( L"Open a model first." );

		return false;

	}

	if ( !model_editing_object.empty ( ) ) {

		note.add ( L"Finish editing the mesh of " ).add ( model_editing_object.get ( ) ).add ( L" first." );

		return false;

	}

	base::list < assets::modifier_spec > live;
	base::list < assets::modifier_spec > kept;

	for ( const assets::modifier_spec& spec : model_modifiers ) {

		if ( spec.enabled )
			live.push ( spec );
		else
			kept.push ( spec );

	}

	if ( live.empty ( ) ) {

		note.add ( L"No modifier is on, so there is nothing to apply." );

		return false;

	}

	assets::model_mesh source = model_mesh;
	assets::editable_doc before = model;
	base::list < bool > was;
	int32_t meshes = 0;
	int32_t applied = 0;
	int32_t skipped = 0;
	int32_t triangles_before = 0;
	int32_t triangles_after = 0;
	base::text problem;

	for ( assets::editable_block& block : model.blocks ) {

		was.push ( block.changed );
		block.changed = false;

	}

	for ( const assets::model_part& part : source.parts )
		meshes = base::max ( meshes, part.mesh + 1 );

	for ( int32_t m = 0; m < meshes; m++ ) {

		base::list < int32_t > owned;
		base::list < assets::topology_call > calls;

		for ( int32_t p = 0; p < source.parts.count ( ); p++ )
			if ( source.parts [ static_cast < size_t > ( p ) ].mesh == m )
				owned.push ( p );

		if ( !assets::read_topology_calls ( model, m, calls ) || calls.count ( ) != owned.count ( ) ) {

			skipped += owned.count ( );

			continue;

		}

		for ( int32_t c = 0; c < calls.count ( ); c++ ) {

			const assets::model_part& part = source.parts [ static_cast < size_t > ( owned [ static_cast < size_t > ( c ) ] ) ];
			assets::import_mesh made;
			assets::import_result result;
			int32_t bones_added = 0;

			if ( !part.index_count || calls [ static_cast < size_t > ( c ) ].meshlets || calls [ static_cast < size_t > ( c ) ].morphs || static_cast < int64_t > ( part.index_count ) != calls [ static_cast < size_t > ( c ) ].count ) {

				skipped++;

				continue;

			}

			if ( !stacked_part ( source, owned [ static_cast < size_t > ( c ) ], live, made, problem ) || !import_mesh_doc ( model, m, c, made, false, result, bones_added, problem ) ) {

				skipped++;

				continue;

			}

			triangles_before += static_cast < int32_t > ( part.index_count / 3 );
			triangles_after += made.triangles.count ( ) / 3;
			applied++;

		}

	}

	base::list < bool > touched;

	for ( const assets::editable_block& block : model.blocks )
		touched.push ( block.changed );

	doc_history::doc_step step;

	if ( !applied || !snapshot_step ( before, model, touched, step ) ) {

		model = static_cast < assets::editable_doc&& > ( before );

		for ( int32_t b = 0; b < model.blocks.count ( ) && b < was.count ( ); b++ )
			model.blocks [ static_cast < size_t > ( b ) ].changed = was [ static_cast < size_t > ( b ) ];

		note.add ( L"The modifiers could not be applied: " ).add ( problem.empty ( ) ? L"no draw call could take the new mesh" : problem.get ( ) );

		return false;

	}

	for ( int32_t b = 0; b < model.blocks.count ( ); b++ )
		model.blocks [ static_cast < size_t > ( b ) ].changed = was [ static_cast < size_t > ( b ) ] || touched [ static_cast < size_t > ( b ) ];

	note.add ( L"Applied " ).number ( live.count ( ) ).add ( live.count ( ) == 1 ? L" modifier: " : L" modifiers: " ).number ( triangles_before ).add ( L" to " ).number ( triangles_after ).add ( L" triangles" );

	if ( applied > 1 )
		note.add ( L" in " ).number ( applied ).add ( L" draw calls" );

	if ( skipped )
		note.add ( L"; " ).number ( skipped ).add ( L" draw calls kept as they were (meshlets, morphs or unreadable)" );

	step.label = base::text ( base::writer ( ).add ( L"Apply " ).number ( live.count ( ) ).add ( live.count ( ) == 1 ? L" modifier" : L" modifiers" ).text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_modifiers = kept;
	model_modifiers_revision++;
	model_selection.clear ( );
	model_rebuild ( );
	redraw ( 2 );

	return true;

}