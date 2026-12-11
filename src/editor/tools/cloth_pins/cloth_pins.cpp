#include "editor/tools/cloth_pins/cloth_pins.h"
#include "editor/views/viewport/viewport.h"
#include "editor/tools/hitbox/hitbox.h"
#include "assets/simulate/sim_table/sim_table.h"
#include "editor/tools/scene_anim_ops/scene_anim_ops.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool models::editor::model_cloth ( const wchar_t* op, const wchar_t* name, const wchar_t* at, double radius, double sewing, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";
	scene_ref ref = name && *name ? scene_find ( name ) : model_scene_pick;

	if ( ref.kind != scene_kind::OBJECT ) {

		note.add ( L"Pick a cloth object, or name one." );

		return false;

	}

	scene_object& item = model_objects [ static_cast < size_t > ( ref.index ) ];

	if ( item.sim.kind != assets::sim_kind::CLOTH ) {

		if ( base::same_text ( verb, L"state" ) ) {

			note.add ( item.name.get ( ) ).add ( L" is not cloth; Simulate > Cloth makes it cloth." );

			return true;

		}

		item.sim = assets::sim_settings ( );
		item.sim.kind = assets::sim_kind::CLOTH;

		for ( int32_t k = 0; k < assets::sim_value_count; k++ )
			item.sim.values [ k ] = assets::sim_infos [ static_cast < int32_t > ( assets::sim_kind::CLOTH ) ].defaults [ k ];

	}

	if ( base::same_text ( verb, L"pin" ) ) {

		float point [ 3 ] = { model_cursor_point [ 0 ], model_cursor_point [ 1 ], model_cursor_point [ 2 ] };

		if ( at && *at && scene_read_numbers ( at, point, 3 ) < 3 ) {

			note.add ( L"Give at as x y z, or leave it out to pin at the 3D cursor." );

			return false;

		}

		if ( item.sim.pins.count ( ) / 4 >= pin_limit ) {

			note.add ( L"That cloth already has the most pins." );

			return false;

		}

		for ( int32_t k = 0; k < 3; k++ )
			item.sim.pins.push ( point [ k ] );

		item.sim.pins.push ( static_cast < float > ( radius > 0.0 ? radius : pin_default_radius ) );

	} else if ( base::same_text ( verb, L"clear" ) )
		item.sim.pins.clear ( );
	else if ( base::same_text ( verb, L"sew" ) )
		item.sim.values [ 7 ] = static_cast < float > ( base::max ( sewing, 0.0 ) );
	else if ( !base::same_text ( verb, L"state" ) ) {

		note.add ( L"Unknown op " ).add ( verb ).add ( L"; use state, pin, clear or sew." );

		return false;

	}

	model_overlay_pick = -2;
	model_scene_revision++;
	redraw ( 2 );
	note.add ( L"Cloth " ).add ( item.name.get ( ) ).add ( L": " ).number ( item.sim.pins.count ( ) / 4 ).add ( item.sim.pins.count ( ) == 4 ? L" pin sphere" : L" pin spheres" );

	for ( int32_t s = 0; s + 3 < item.sim.pins.count ( ); s += 4 )
		note.add ( s ? L", " : L" (" ).fixed ( item.sim.pins [ static_cast < size_t > ( s ) ], 1 ).add ( L" " ).fixed ( item.sim.pins [ static_cast < size_t > ( s + 1 ) ], 1 ).add ( L" " ).fixed ( item.sim.pins [ static_cast < size_t > ( s + 2 ) ], 1 ).add ( L" r " ).fixed ( item.sim.pins [ static_cast < size_t > ( s + 3 ) ], 1 ).add ( s + 4 >= item.sim.pins.count ( ) ? L")" : L"" );

	if ( item.sim.values [ 7 ] > 0.0f )
		note.add ( L"; sewing borders closer than " ).fixed ( item.sim.values [ 7 ], 2 ).add ( L" units" );
	else
		note.add ( L"; no sewing" );

	note.add ( L". Bake the simulation to see it." );

	return true;

}

void models::editor::build_pin_overlay ( ) {

	render::color accent = ink ( tone::ACCENT );

	for ( const scene_object& item : model_objects ) {

		if ( item.sim.kind != assets::sim_kind::CLOTH || item.links.hidden )
			continue;

		for ( int32_t s = 0; s + 3 < item.sim.pins.count ( ); s += 4 ) {

			const float* center = item.sim.pins.data ( ) + s;
			float radius = center [ 3 ];

			for ( int32_t ring = 0; ring < 3; ring++ )
				for ( int32_t i = 0; i < pin_ring_steps; i++ ) {

					float a0 = 2.0f * math::pi * static_cast < float > ( i ) / static_cast < float > ( pin_ring_steps );
					float a1 = 2.0f * math::pi * static_cast < float > ( i + 1 ) / static_cast < float > ( pin_ring_steps );
					float p0 [ 3 ] = { center [ 0 ], center [ 1 ], center [ 2 ] };
					float p1 [ 3 ] = { center [ 0 ], center [ 1 ], center [ 2 ] };
					int32_t u = ring;
					int32_t v = ( ring + 1 ) % 3;
					float view0 [ 3 ];
					float view1 [ 3 ];

					p0 [ u ] += math::cos ( a0 ) * radius;
					p0 [ v ] += math::sin ( a0 ) * radius;
					p1 [ u ] += math::cos ( a1 ) * radius;
					p1 [ v ] += math::sin ( a1 ) * radius;
					source_to_view ( p0, view0 );
					source_to_view ( p1, view1 );
					push_overlay_line ( model_lines, view0, view1, accent );

				}

		}

	}

}