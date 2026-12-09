#include "editor/tools/model_modifiers/model_modifiers.h"
#include "editor/tools/scene/scene.h"
#include "editor/tools/hitbox/hitbox.h"
#include "editor/views/skeleton/skeleton.h"
#include "assets/modifiers/stack/stack.h"
#include "assets/modifiers/basic/basic.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void models::apply_model_modifiers ( const base::list < assets::modifier_spec >& stack, assets::model_mesh& display, int32_t model_parts, base::text& problem ) {

	base::list < assets::modifier_input > inputs;
	scene_matrix identity;
	int32_t parts = base::min ( model_parts, display.parts.count ( ) );

	for ( int32_t p = 0; p < parts; p++ ) {

		assets::model_part part = display.parts [ static_cast < size_t > ( p ) ];

		if ( !( part.lod_mask & 1u ) || !part.index_count )
			continue;

		assets::mod_mesh mesh;
		base::list < int32_t > remap;

		remap.fill ( display.vertices.count ( ), -1 );

		for ( uint32_t i = 0; i < part.index_count; i++ ) {

			uint32_t source = display.indices [ static_cast < size_t > ( part.first_index + i ) ];

			if ( remap [ source ] < 0 ) {

				const assets::model_vertex& vertex = display.vertices [ source ];
				float position [ 3 ];
				float normal [ 3 ];

				view_to_source ( vertex.position, position );
				view_to_source ( vertex.normal, normal );
				remap [ source ] = mesh.positions.count ( ) / 3;

				for ( int32_t k = 0; k < 3; k++ ) {

					mesh.positions.push ( position [ k ] );
					mesh.normals.push ( normal [ k ] );

				}

				mesh.uvs.push ( vertex.uv [ 0 ] );
				mesh.uvs.push ( vertex.uv [ 1 ] );

			}

			mesh.triangles.push ( static_cast < uint32_t > ( remap [ source ] ) );

		}

		if ( assets::evaluate_stack ( mesh, stack, inputs, problem ) < 0 )
			continue;

		if ( mesh.normals.count ( ) != mesh.positions.count ( ) )
			assets::mesh_normals ( mesh );

		display.parts [ static_cast < size_t > ( p ) ].lod_mask = 0;
		append_scene_object ( display, mesh, identity, part.material.get ( ) );

	}

}

bool models::editor::model_mesh_modifiers ( const wchar_t* op, const wchar_t* kind, int32_t index, const wchar_t* values, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";

	auto changed = [ & ] ( ) {

		model_modifiers_revision++;
		redraw ( 2 );

		return true;

	};

	if ( base::same_text ( verb, L"kinds" ) ) {

		note.add ( L"Modifiers for the model:" );

		for ( int32_t k = 0; k < assets::modifier_kind_count; k++ )
			if ( !assets::modifier_needs_target ( static_cast < assets::modifier_kind > ( k ) ) )
				note.add ( L"\n" ).add ( assets::modifier_infos [ k ].name ).add ( L": " ).add ( assets::modifier_infos [ k ].about );

		return true;

	}

	if ( base::same_text ( verb, L"list" ) ) {

		note.add ( L"The model's modifiers: " ).number ( model_modifiers.count ( ) ).add ( model_modifiers.empty ( ) ? L", so it shows as edited" : L", run live on its first level of detail in the viewport and in renders" );

		for ( int32_t m = 0; m < model_modifiers.count ( ); m++ ) {

			const assets::modifier_spec& spec = model_modifiers [ static_cast < size_t > ( m ) ];
			const assets::modifier_info& info = assets::modifier_infos [ static_cast < int32_t > ( spec.kind ) ];

			note.add ( L"\n" ).number ( m ).add ( L" " ).add ( info.name ).add ( spec.enabled ? L"" : L" (off)" );

			for ( int32_t f = 0; f < assets::modifier_value_count && info.fields [ f ]; f++ )
				note.add ( f ? L", " : L": " ).add ( info.fields [ f ] ).add ( L" " ).fixed ( spec.values [ f ], 2 );

		}

		if ( !model_modifier_problem.empty ( ) )
			note.add ( L"\nLast problem: " ).add ( model_modifier_problem.get ( ) );

		return true;

	}

	if ( base::same_text ( verb, L"clear" ) ) {

		model_modifiers.clear ( );
		note.add ( L"The model has no modifiers now" );

		return changed ( );

	}

	if ( base::same_text ( verb, L"add" ) ) {

		int32_t found = assets::find_modifier_kind ( kind );

		if ( found < 0 || assets::modifier_needs_target ( static_cast < assets::modifier_kind > ( found ) ) || model_modifiers.count ( ) >= assets::modifier_stack_limit ) {

			note.add ( L"Give a modifier kind; op kinds lists the ones the model can use (those that follow another object work on scene objects)." );

			return false;

		}

		assets::modifier_spec& spec = model_modifiers.emplace ( );

		spec.kind = static_cast < assets::modifier_kind > ( found );

		for ( int32_t f = 0; f < assets::modifier_value_count; f++ )
			spec.values [ f ] = assets::modifier_infos [ found ].defaults [ f ];

		if ( values && *values )
			parse_floats ( values, spec.values, assets::modifier_value_count );

		note.add ( L"Added " ).add ( assets::modifier_infos [ found ].name ).add ( L" to the model as modifier " ).number ( model_modifiers.count ( ) - 1 );

		return changed ( );

	}

	if ( index < 0 || index >= model_modifiers.count ( ) ) {

		note.add ( L"Give a modifier number from list." );

		return false;

	}

	assets::modifier_spec& spec = model_modifiers [ static_cast < size_t > ( index ) ];

	if ( base::same_text ( verb, L"set" ) ) {

		parse_floats ( values, spec.values, assets::modifier_value_count );
		note.add ( L"Set modifier " ).number ( index );

		return changed ( );

	}

	if ( base::same_text ( verb, L"enable" ) || base::same_text ( verb, L"disable" ) ) {

		spec.enabled = base::same_text ( verb, L"enable" );
		note.add ( L"Modifier " ).number ( index ).add ( spec.enabled ? L" is on" : L" is off" );

		return changed ( );

	}

	if ( base::same_text ( verb, L"remove" ) ) {

		model_modifiers.remove_at ( static_cast < size_t > ( index ) );
		note.add ( L"Removed modifier " ).number ( index );

		return changed ( );

	}

	note.add ( L"Model modifier ops: kinds, list, add, set, enable, disable, remove, clear." );

	return false;

}