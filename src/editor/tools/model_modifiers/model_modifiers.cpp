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

		if ( !part.lod_mask || !part.index_count )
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

		base::list < int32_t > sources;

		for ( int32_t v = 0; v < remap.count ( ); v++ )
			if ( remap [ static_cast < size_t > ( v ) ] >= 0 )
				sources.push ( v );

		int32_t first_vertex = display.vertices.count ( );
		int32_t first_part = display.parts.count ( );

		display.parts [ static_cast < size_t > ( p ) ].lod_mask = 0;
		append_scene_object ( display, mesh, identity, part.material.get ( ) );

		for ( int32_t made = first_part; made < display.parts.count ( ); made++ ) {

			display.parts [ static_cast < size_t > ( made ) ].lod_mask = part.lod_mask;
			display.parts [ static_cast < size_t > ( made ) ].group_mask = part.group_mask;

		}

		carry_model_attributes ( display, sources, first_vertex );

	}

}

void models::carry_model_attributes ( assets::model_mesh& display, const base::list < int32_t >& sources, int32_t first_vertex ) {

	if ( sources.empty ( ) || first_vertex >= display.vertices.count ( ) )
		return;

	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

	for ( int32_t s : sources )
		for ( int32_t k = 0; k < 3; k++ ) {

			low [ k ] = base::min ( low [ k ], display.vertices [ static_cast < size_t > ( s ) ].position [ k ] );
			high [ k ] = base::max ( high [ k ], display.vertices [ static_cast < size_t > ( s ) ].position [ k ] );

		}

	float span = base::max ( high [ 0 ] - low [ 0 ], base::max ( high [ 1 ] - low [ 1 ], high [ 2 ] - low [ 2 ] ) );
	float cell = base::max ( span / static_cast < float > ( carry_grid ), 1e-4f );
	int32_t cells = carry_grid + 1;
	base::list < int32_t > heads;
	base::list < int32_t > next;

	heads.fill ( static_cast < size_t > ( cells ) * static_cast < size_t > ( cells ) * static_cast < size_t > ( cells ), -1 );
	next.fill ( sources.size ( ), -1 );

	auto cell_of = [ & ] ( const float* position, int32_t* out ) {

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] = base::max ( 0, base::min ( static_cast < int32_t > ( ( position [ k ] - low [ k ] ) / cell ), cells - 1 ) );

	};

	for ( int32_t i = 0; i < sources.count ( ); i++ ) {

		int32_t at [ 3 ];

		cell_of ( display.vertices [ static_cast < size_t > ( sources [ static_cast < size_t > ( i ) ] ) ].position, at );

		size_t slot = ( static_cast < size_t > ( at [ 2 ] ) * static_cast < size_t > ( cells ) + static_cast < size_t > ( at [ 1 ] ) ) * static_cast < size_t > ( cells ) + static_cast < size_t > ( at [ 0 ] );

		next [ static_cast < size_t > ( i ) ] = heads [ slot ];
		heads [ slot ] = i;

	}

	for ( int32_t v = first_vertex; v < display.vertices.count ( ); v++ ) {

		assets::model_vertex& made = display.vertices [ static_cast < size_t > ( v ) ];
		int32_t at [ 3 ];
		int32_t best = -1;
		float best_distance = 1e30f;

		cell_of ( made.position, at );

		for ( int32_t reach = 0; reach < cells && best < 0; reach++ )
			for ( int32_t z = base::max ( 0, at [ 2 ] - reach ); z <= base::min ( cells - 1, at [ 2 ] + reach ); z++ )
				for ( int32_t y = base::max ( 0, at [ 1 ] - reach ); y <= base::min ( cells - 1, at [ 1 ] + reach ); y++ )
					for ( int32_t x = base::max ( 0, at [ 0 ] - reach ); x <= base::min ( cells - 1, at [ 0 ] + reach ); x++ ) {

						size_t slot = ( static_cast < size_t > ( z ) * static_cast < size_t > ( cells ) + static_cast < size_t > ( y ) ) * static_cast < size_t > ( cells ) + static_cast < size_t > ( x );

						for ( int32_t i = heads [ slot ]; i >= 0; i = next [ static_cast < size_t > ( i ) ] ) {

							const float* p = display.vertices [ static_cast < size_t > ( sources [ static_cast < size_t > ( i ) ] ) ].position;
							float dx = p [ 0 ] - made.position [ 0 ];
							float dy = p [ 1 ] - made.position [ 1 ];
							float dz = p [ 2 ] - made.position [ 2 ];
							float distance = dx * dx + dy * dy + dz * dz;

							if ( distance < best_distance ) {

								best_distance = distance;
								best = sources [ static_cast < size_t > ( i ) ];

							}

						}

					}

		if ( best < 0 )
			continue;

		const assets::model_vertex& from = display.vertices [ static_cast < size_t > ( best ) ];

		for ( int32_t k = 0; k < 4; k++ ) {

			made.bones [ k ] = from.bones [ k ];
			made.weights [ k ] = from.weights [ k ];
			made.color [ k ] = from.color [ k ];

		}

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

		note.add ( L"The model's modifiers: " ).number ( model_modifiers.count ( ) ).add ( model_modifiers.empty ( ) ? L", so it shows as edited" : L", run live on every level of detail in the viewport and in renders" );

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

	if ( base::same_text ( verb, L"apply" ) )
		return model_modifiers_apply ( note );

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

	note.add ( L"Model modifier ops: kinds, list, add, set, enable, disable, remove, apply, clear." );

	return false;

}