#include "editor/tools/hair_groom/hair_groom.h"
#include "editor/tools/scene_nodes/scene_nodes.h"
#include "editor/tools/scene_anim_ops/scene_anim_ops.h"
#include "editor/tools/hitbox/hitbox.h"
#include "assets/simulate/sim_table/sim_table.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void models::vector_view_to_source ( const float* view, float* out ) {

	out [ 0 ] = view [ 0 ];
	out [ 1 ] = -view [ 2 ];
	out [ 2 ] = view [ 1 ];

}

bool models::editor::model_hair_rebake ( int32_t object, int32_t frames ) {

	scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	assets::mod_mesh mesh;
	scene_matrix start;
	assets::sim_world world;
	assets::sim_cache cache;

	scene_sim_world ( world );
	sim_world_mesh ( object, mesh, start );

	if ( !assets::hair_bake ( item.sim, mesh, world, base::max ( frames, 1 ), cache ) )
		return false;

	for ( int32_t k = 0; k < 12; k++ )
		cache.start [ k ] = start.m [ k ];

	cache.serial = ++model_sim_serial;
	item.baked = static_cast < assets::sim_cache&& > ( cache );
	model_object_caches.clear ( );
	model_scene_revision++;
	redraw ( 2 );

	return true;

}

int32_t models::editor::hair_object ( const wchar_t* name ) {

	scene_ref ref = name && *name ? scene_find ( name ) : model_scene_pick;

	if ( ref.kind != scene_kind::OBJECT )
		return -1;

	return model_objects [ static_cast < size_t > ( ref.index ) ].sim.kind == assets::sim_kind::HAIR ? ref.index : -1;

}

bool models::editor::model_hair ( const wchar_t* op, const wchar_t* name, const wchar_t* at, const wchar_t* direction, double radius, double strength, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";
	int32_t object = hair_object ( name );

	if ( base::same_text ( verb, L"brush" ) || base::same_text ( verb, L"comb_brush" ) || base::same_text ( verb, L"cut_brush" ) || base::same_text ( verb, L"off" ) ) {

		if ( base::same_text ( verb, L"off" ) ) {

			model_groom_on = false;
			note.add ( L"Hair brushing off." );
			redraw ( 2 );

			return true;

		}

		if ( object < 0 ) {

			note.add ( L"Pick an object with hair (Simulate > Hair) to groom it." );

			return false;

		}

		model_groom_on = true;
		model_groom_object = object;
		model_groom_cut = base::same_text ( verb, L"cut_brush" );

		if ( radius > 0.0 )
			model_groom_radius = static_cast < float > ( radius );

		if ( strength > 0.0 )
			model_groom_strength = static_cast < float > ( base::min ( strength, 1.0 ) );

		if ( model_objects [ static_cast < size_t > ( object ) ].baked.frames <= 0 )
			model_hair_rebake ( object, 1 );

		note.add ( model_groom_cut ? L"Cut brush on: drag across the hair to shorten the strands it touches." : L"Comb brush on: drag across the hair to comb it the way you drag; Alt still orbits." ).add ( L" Radius " ).fixed ( model_groom_radius, 2 ).add ( L"." );
		redraw ( 2 );

		return true;

	}

	if ( object < 0 ) {

		note.add ( L"Pick an object with hair, or name one." );

		return false;

	}

	scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	assets::mod_mesh mesh;
	scene_matrix start;
	float reach = static_cast < float > ( radius > 0.0 ? radius : model_groom_radius );

	sim_world_mesh ( object, mesh, start );

	if ( base::same_text ( verb, L"comb" ) || base::same_text ( verb, L"cut" ) ) {

		float center [ 3 ] = { model_cursor_point [ 0 ], model_cursor_point [ 1 ], model_cursor_point [ 2 ] };

		if ( at && *at && scene_read_numbers ( at, center, 3 ) < 3 ) {

			note.add ( L"Give at as x y z in scene units, or leave it out to use the 3D cursor." );

			return false;

		}

		int32_t changed = 0;

		if ( base::same_text ( verb, L"comb" ) ) {

			float delta [ 3 ] = { };

			if ( !direction || scene_read_numbers ( direction, delta, 3 ) < 3 ) {

				note.add ( L"Give direction as x y z, how far and which way to comb." );

				return false;

			}

			changed = assets::hair_comb ( item.sim, mesh, center, reach, delta, static_cast < float > ( strength > 0.0 ? base::min ( strength, 1.0 ) : model_groom_strength ) );

		} else
			changed = assets::hair_cut ( item.sim, mesh, center, reach );

		model_hair_rebake ( object, 1 );
		note.add ( base::same_text ( verb, L"comb" ) ? L"Combed " : L"Cut " ).number ( changed ).add ( changed == 1 ? L" strand" : L" strands" ).add ( L" within " ).fixed ( reach, 2 ).add ( L" units." );

		return true;

	}

	if ( base::same_text ( verb, L"reset" ) ) {

		item.sim.groom.clear ( );
		item.sim.trim.clear ( );
		model_hair_rebake ( object, 1 );
		note.add ( L"The hair of " ).add ( item.name.get ( ) ).add ( L" is back to its grown shape and length." );

		return true;

	}

	if ( !base::same_text ( verb, L"state" ) ) {

		note.add ( L"Unknown op " ).add ( verb ).add ( L"; use state, comb, cut, reset, comb_brush, cut_brush or off." );

		return false;

	}

	int32_t strands = assets::hair_strand_count ( item.sim );
	int32_t shortened = 0;

	for ( float keep : item.sim.trim )
		shortened += keep < 0.999f ? 1 : 0;

	note.add ( L"Hair on " ).add ( item.name.get ( ) ).add ( L": " ).number ( strands ).add ( L" strands, " ).add ( item.sim.groom.empty ( ) ? L"not combed" : L"combed" ).add ( L", " ).number ( shortened ).add ( L" cut shorter" ).add ( model_groom_on && model_groom_object == object ? ( model_groom_cut ? L"; cut brush on" : L"; comb brush on" ) : L"" );

	return true;

}

bool models::editor::groom_hit ( const float* origin, const float* direction, float* center_view, float& depth ) {

	if ( model_groom_object < 0 || model_groom_object >= model_objects.count ( ) )
		return false;

	scene_object& item = model_objects [ static_cast < size_t > ( model_groom_object ) ];
	assets::mod_mesh mesh;
	scene_matrix start;
	base::list < float > rest;
	base::list < float > pieces;

	sim_world_mesh ( model_groom_object, mesh, start );

	if ( !assets::hair_rest ( item.sim, mesh, rest, pieces ) )
		return false;

	float best = model_groom_radius * model_groom_radius * 4.0f;
	bool found = false;

	for ( int32_t i = 0; i + 2 < rest.count ( ); i += 3 ) {

		float view [ 3 ];

		source_to_view ( rest.data ( ) + i, view );

		float d [ 3 ] = { view [ 0 ] - origin [ 0 ], view [ 1 ] - origin [ 1 ], view [ 2 ] - origin [ 2 ] };
		float along = d [ 0 ] * direction [ 0 ] + d [ 1 ] * direction [ 1 ] + d [ 2 ] * direction [ 2 ];

		if ( along <= 0.0f )
			continue;

		float off [ 3 ] = { d [ 0 ] - direction [ 0 ] * along, d [ 1 ] - direction [ 1 ] * along, d [ 2 ] - direction [ 2 ] * along };
		float squared = off [ 0 ] * off [ 0 ] + off [ 1 ] * off [ 1 ] + off [ 2 ] * off [ 2 ];

		if ( squared < best || ( found && squared <= best + 1e-6f && along < depth ) ) {

			best = squared;
			depth = along;
			found = true;

			for ( int32_t k = 0; k < 3; k++ )
				center_view [ k ] = origin [ k ] + direction [ k ] * along;

		}

	}

	return found;

}

bool models::editor::hair_groom_input ( math::rect view, uint64_t viewport_id ) {

	if ( !model_groom_on || key_alt || model_groom_object < 0 || model_groom_object >= model_objects.count ( ) )
		return false;

	float origin [ 3 ];
	float direction [ 3 ];

	if ( press_event && active_id ( ) == viewport_id && view.contains ( mouse ) ) {

		float center [ 3 ];

		if ( !screen_ray ( mouse, view, origin, direction ) || !groom_hit ( origin, direction, center, model_groom_depth ) )
			return false;

		model_groom_active = true;
		model_groom_strokes = 0;

		for ( int32_t k = 0; k < 3; k++ )
			model_groom_last [ k ] = center [ k ];

		if ( model_groom_cut ) {

			float source [ 3 ];
			assets::mod_mesh mesh;
			scene_matrix start;

			view_to_source ( center, source );
			sim_world_mesh ( model_groom_object, mesh, start );
			model_groom_strokes += assets::hair_cut ( model_objects [ static_cast < size_t > ( model_groom_object ) ].sim, mesh, source, model_groom_radius );
			model_hair_rebake ( model_groom_object, 1 );

		}

		return true;

	}

	if ( !model_groom_active )
		return false;

	if ( mouse_down ) {

		if ( !screen_ray ( mouse, view, origin, direction ) )
			return true;

		float here [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			here [ k ] = origin [ k ] + direction [ k ] * model_groom_depth;

		float moved [ 3 ] = { here [ 0 ] - model_groom_last [ 0 ], here [ 1 ] - model_groom_last [ 1 ], here [ 2 ] - model_groom_last [ 2 ] };

		if ( moved [ 0 ] * moved [ 0 ] + moved [ 1 ] * moved [ 1 ] + moved [ 2 ] * moved [ 2 ] < model_groom_radius * model_groom_radius * 0.01f )
			return true;

		float source [ 3 ];
		float delta [ 3 ];
		assets::mod_mesh mesh;
		scene_matrix start;
		scene_object& item = model_objects [ static_cast < size_t > ( model_groom_object ) ];

		view_to_source ( here, source );
		vector_view_to_source ( moved, delta );
		sim_world_mesh ( model_groom_object, mesh, start );

		if ( model_groom_cut )
			model_groom_strokes += assets::hair_cut ( item.sim, mesh, source, model_groom_radius );
		else {

			float last_source [ 3 ];

			view_to_source ( model_groom_last, last_source );
			model_groom_strokes += assets::hair_comb ( item.sim, mesh, last_source, model_groom_radius, delta, model_groom_strength );

		}

		for ( int32_t k = 0; k < 3; k++ )
			model_groom_last [ k ] = here [ k ];

		model_hair_rebake ( model_groom_object, 1 );

		return true;

	}

	model_groom_active = false;
	model_hair_rebake ( model_groom_object, model_sim_frames > 0 ? model_sim_frames : 1 );
	model_scene_watch ( model_groom_cut ? L"Cut hair" : L"Combed hair" );
	model_save_note = base::text ( base::writer ( ).add ( model_groom_cut ? L"Cut " : L"Combed " ).number ( model_groom_strokes ).add ( L" strand touches" ).text ( ) );

	return true;

}

void models::editor::draw_groom_ring ( math::rect view ) {

	if ( !model_groom_on || !view.contains ( mouse ) )
		return;

	float origin [ 3 ];
	float direction [ 3 ];
	float center [ 3 ];
	float depth = 0.0f;

	if ( !screen_ray ( mouse, view, origin, direction ) )
		return;

	if ( !groom_hit ( origin, direction, center, depth ) ) {

		plugin::painter& c = paint ( );

		c.ring ( mouse, 18.0f, groom_ring_width, 0.0f, 6.2831853f, ink ( tone::INK_FAINT ) );

		return;

	}

	float edge [ 3 ] = { center [ 0 ] + model_groom_radius, center [ 1 ], center [ 2 ] };
	math::vec2 middle;
	math::vec2 rim;

	if ( !stage::project_point ( model_frame, view, center, middle ) || !stage::project_point ( model_frame, view, edge, rim ) )
		return;

	float pixels = base::max ( 3.0f, math::sqrt ( ( rim.x - middle.x ) * ( rim.x - middle.x ) + ( rim.y - middle.y ) * ( rim.y - middle.y ) ) );
	plugin::painter& c = paint ( );

	c.ring ( middle, pixels, groom_ring_width, 0.0f, 6.2831853f, model_groom_cut ? ink ( tone::DANGER ) : ink ( tone::ACCENT ) );

}