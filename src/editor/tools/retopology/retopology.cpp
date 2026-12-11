#include "editor/tools/retopology/retopology.h"
#include "editor/tools/hair_groom/hair_groom.h"
#include "editor/tools/hitbox/hitbox.h"
#include "editor/tools/scene_anim_ops/scene_anim_ops.h"
#include "assets/modifiers/basic/basic.h"
#include "render/trace/bvh/bvh.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool models::editor::retopo_objects ( int32_t& target, int32_t& object, bool create, base::writer& note ) {

	target = -1;
	object = -1;

	scene_ref found = model_retopo_target.size ( ) ? scene_find ( model_retopo_target.get ( ) ) : scene_ref { };

	if ( found.kind != scene_kind::OBJECT ) {

		note.add ( L"Name a reference object to draw on, or pick one and choose Object > Draw retopology." );

		return false;

	}

	target = found.index;
	found = model_retopo_object.size ( ) ? scene_find ( model_retopo_object.get ( ) ) : scene_ref { };

	if ( found.kind == scene_kind::OBJECT && found.index != target ) {

		object = found.index;

		return true;

	}

	if ( !create ) {

		note.add ( L"There is no retopology mesh yet; draw a face first." );

		return false;

	}

	scene_object made;
	const scene_object& reference = model_objects [ static_cast < size_t > ( target ) ];

	made.name = model_retopo_object;
	made.path = base::text ( L"retopology" );
	made.links.collection = reference.links.collection;
	made.color [ 0 ] = 0.93f;
	made.color [ 1 ] = 0.56f;
	made.color [ 2 ] = 0.22f;
	made.roughness = 0.5f;
	model_objects.push ( static_cast < scene_object&& > ( made ) );
	model_object_caches.clear ( );
	object = model_objects.count ( ) - 1;

	return true;

}

bool models::editor::retopo_prepare ( int32_t target ) {

	assets::mod_mesh mesh;
	scene_matrix world;

	sim_world_mesh ( target, mesh, world );

	if ( mesh.triangles.count ( ) < 3 )
		return false;

	bool same = model_retopo_surface_for == target && model_retopo_surface_size == mesh.positions.count ( ) && !model_retopo_surface.nodes.empty ( );

	for ( int32_t k = 0; k < 12 && same; k++ )
		same = model_retopo_surface_matrix [ k ] == world.m [ k ];

	if ( same )
		return true;

	float low [ 3 ];
	float high [ 3 ];

	assets::mesh_bounds ( mesh, low, high );
	model_retopo_size = math::sqrt ( ( high [ 0 ] - low [ 0 ] ) * ( high [ 0 ] - low [ 0 ] ) + ( high [ 1 ] - low [ 1 ] ) * ( high [ 1 ] - low [ 1 ] ) + ( high [ 2 ] - low [ 2 ] ) * ( high [ 2 ] - low [ 2 ] ) );
	assets::retopo_surface ( mesh, model_retopo_surface );
	model_retopo_surface_for = target;
	model_retopo_surface_size = mesh.positions.count ( );

	for ( int32_t k = 0; k < 12; k++ )
		model_retopo_surface_matrix [ k ] = world.m [ k ];

	return true;

}

float models::editor::retopo_merge ( ) {

	return model_retopo_merge > 0.0f ? model_retopo_merge : model_retopo_size * retopo_merge_share;

}

float models::editor::retopo_offset ( ) {

	return model_retopo_offset >= 0.0f ? model_retopo_offset : model_retopo_size * retopo_offset_share;

}

void models::editor::retopo_refresh ( int32_t object ) {

	scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	assets::mod_mesh mesh;

	mesh.positions = item.positions;
	mesh.triangles = item.triangles;
	assets::mesh_normals ( mesh );
	item.normals = static_cast < base::list < float >&& > ( mesh.normals );
	item.uvs.clear ( );
	item.uvs.fill ( static_cast < size_t > ( item.positions.count ( ) / 3 ) * 2, 0.0f );
	model_object_caches.clear ( );
	model_scene_revision++;
	model_overlay_pick = -2;
	redraw ( 2 );

}

bool models::editor::retopo_commit ( const float* points, int32_t count, base::writer& note ) {

	int32_t target = -1;
	int32_t object = -1;

	if ( !retopo_objects ( target, object, true, note ) || !retopo_prepare ( target ) ) {

		if ( target >= 0 )
			note.add ( L"The reference object has no surface to draw on." );

		return false;

	}

	scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	assets::retopo_face_report report;

	if ( !assets::retopo_add_face ( item.positions, item.triangles, model_retopo_surface, points, count, retopo_merge ( ), retopo_offset ( ), report ) ) {

		note.add ( L"Those points collapse onto fewer than three corners, so no face was made." );

		return false;

	}

	retopo_refresh ( object );
	note.add ( count == 4 ? L"Added a quad to " : L"Added a triangle to " ).add ( item.name.get ( ) ).add ( L" on the surface of " ).add ( model_objects [ static_cast < size_t > ( target ) ].name.get ( ) ).add ( L": " ).number ( report.added ).add ( L" new corners, " ).number ( report.reused ).add ( L" shared with faces already there" ).add ( report.flipped ? L", turned to face outward." : L"." );

	return true;

}

bool models::editor::retopo_place ( const float* point, bool close, base::writer& note ) {

	int32_t target = -1;
	int32_t object = -1;
	base::writer quiet;
	float landed [ 3 ] = { point [ 0 ], point [ 1 ], point [ 2 ] };

	retopo_objects ( target, object, false, quiet );

	if ( target >= 0 && retopo_prepare ( target ) )
		assets::retopo_snap ( model_retopo_surface, point, landed, nullptr, retopo_offset ( ) );

	for ( int32_t k = 0; k < 3; k++ )
		model_retopo_points.push ( landed [ k ] );

	int32_t count = model_retopo_points.count ( ) / 3;

	if ( count < 4 && !( close && count == 3 ) ) {

		note.add ( L"Point " ).number ( count ).add ( count < 3 ? L" of 4; keep clicking on the surface." : L" of 4; click once more for a quad or Shift+click for a triangle." );

		return true;

	}

	base::list < float > corners = model_retopo_points;
	bool made = retopo_commit ( corners.data ( ), count, note );

	model_retopo_points.clear ( );

	if ( made && count == 4 ) {

		for ( int32_t k = 0; k < 3; k++ )
			model_retopo_points.push ( corners [ static_cast < size_t > ( 9 + k ) ] );

		for ( int32_t k = 0; k < 3; k++ )
			model_retopo_points.push ( corners [ static_cast < size_t > ( 6 + k ) ] );

		note.add ( L" The last edge carries on, so two more clicks make the next quad." );

	}

	return made;

}

bool models::editor::model_retopo ( const wchar_t* op, const wchar_t* target, const wchar_t* object, const wchar_t* points, double value, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";

	if ( target && *target )
		model_retopo_target = base::text ( target );

	if ( object && *object )
		model_retopo_object = base::text ( object );
	else if ( ( target && *target ) || !model_retopo_object.size ( ) )
		model_retopo_object = base::text ( base::writer ( ).add ( model_retopo_target.get ( ) ? model_retopo_target.get ( ) : L"" ).add ( L"_retopo" ).text ( ) );

	if ( base::same_text ( verb, L"draw" ) ) {

		if ( ( !target || !*target ) && model_scene_pick.kind == scene_kind::OBJECT ) {

			const scene_object& picked = model_objects [ static_cast < size_t > ( model_scene_pick.index ) ];
			bool drawn = picked.path.size ( ) && base::same_text ( picked.path.get ( ), L"retopology" );

			if ( !drawn || !model_retopo_target.size ( ) )
				model_retopo_target = picked.name;

		}

		if ( !model_retopo_target.size ( ) ) {

			note.add ( L"Pick the detailed object to draw new topology on, or give its name." );

			return false;

		}

		int32_t found = scene_find ( model_retopo_target.get ( ) ).kind == scene_kind::OBJECT ? scene_find ( model_retopo_target.get ( ) ).index : -1;

		if ( found < 0 || !retopo_prepare ( found ) ) {

			note.add ( L"There is no object with a surface called " ).add ( model_retopo_target.get ( ) ).add ( L"." );

			return false;

		}

		if ( !object || !*object ) {

			const scene_object* chosen = model_scene_pick.kind == scene_kind::OBJECT ? &model_objects [ static_cast < size_t > ( model_scene_pick.index ) ] : nullptr;
			bool drawn = chosen && chosen->path.size ( ) && base::same_text ( chosen->path.get ( ), L"retopology" ) && ( !target || !*target );

			model_retopo_object = drawn ? chosen->name : base::text ( base::writer ( ).add ( model_objects [ static_cast < size_t > ( found ) ].name.get ( ) ).add ( L"_retopo" ).text ( ) );

		}

		if ( value > 0.0 )
			model_retopo_merge = static_cast < float > ( value );

		model_retopo_on = true;
		model_retopo_points.clear ( );
		note.add ( L"Drawing retopology on " ).add ( model_retopo_target.get ( ) ).add ( L" into " ).add ( model_retopo_object.get ( ) ).add ( L": click four points on the surface for a quad, Shift+click the third for a triangle, Ctrl+click to start a new strip. Clicks near a corner reuse it. Alt still orbits." );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"off" ) ) {

		model_retopo_on = false;
		model_retopo_points.clear ( );
		note.add ( L"Retopology drawing off." );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"clear_points" ) || base::same_text ( verb, L"back" ) ) {

		if ( base::same_text ( verb, L"back" ) && model_retopo_points.count ( ) >= 3 )
			model_retopo_points.resize ( static_cast < size_t > ( model_retopo_points.count ( ) - 3 ) );
		else
			model_retopo_points.clear ( );

		note.number ( model_retopo_points.count ( ) / 3 ).add ( L" points waiting." );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"face" ) || base::same_text ( verb, L"point" ) || base::same_text ( verb, L"triangle" ) ) {

		float read [ 12 ] = { };
		int32_t numbers = points ? scene_read_numbers ( points, read, 12 ) : 0;

		if ( base::same_text ( verb, L"face" ) ) {

			if ( numbers != 9 && numbers != 12 ) {

				note.add ( L"Give points as three or four x y z corners in scene units." );

				return false;

			}

			return retopo_commit ( read, numbers / 3, note );

		}

		if ( numbers < 3 ) {

			note.add ( L"Give points as x y z in scene units." );

			return false;

		}

		return retopo_place ( read, base::same_text ( verb, L"triangle" ), note );

	}

	int32_t target_index = -1;
	int32_t object_index = -1;

	if ( base::same_text ( verb, L"relax" ) || base::same_text ( verb, L"snap" ) ) {

		if ( !retopo_objects ( target_index, object_index, false, note ) || !retopo_prepare ( target_index ) )
			return false;

		scene_object& item = model_objects [ static_cast < size_t > ( object_index ) ];
		int32_t moved = 0;

		if ( base::same_text ( verb, L"relax" ) ) {

			int32_t rounds = value > 0.0 ? static_cast < int32_t > ( value ) : retopo_default_rounds;

			moved = assets::retopo_relax ( item.positions, item.triangles, model_retopo_surface, rounds, retopo_offset ( ) );
			note.add ( L"Relaxed " ).number ( moved ).add ( L" inner corners of " ).add ( item.name.get ( ) ).add ( L" over " ).number ( base::clamp ( rounds, 1, assets::retopo_relax_limit ) ).add ( L" rounds; borders stay put and every corner stays on the surface." );

		} else {

			if ( value > 0.0 )
				model_retopo_offset = static_cast < float > ( value );

			moved = assets::retopo_snap_all ( item.positions, model_retopo_surface, retopo_offset ( ) );
			note.add ( L"Snapped " ).number ( moved ).add ( L" corners of " ).add ( item.name.get ( ) ).add ( L" onto " ).add ( model_objects [ static_cast < size_t > ( target_index ) ].name.get ( ) ).add ( L"." );

		}

		retopo_refresh ( object_index );

		return true;

	}

	if ( !base::same_text ( verb, L"state" ) ) {

		note.add ( L"Unknown op " ).add ( verb ).add ( L"; use state, draw, off, point, triangle, face, back, clear_points, relax or snap." );

		return false;

	}

	if ( !model_retopo_target.size ( ) ) {

		note.add ( L"No retopology yet. Pick a detailed object and use Object > Draw retopology." );

		return true;

	}

	base::writer quiet;

	if ( !retopo_objects ( target_index, object_index, false, quiet ) ) {

		note.add ( L"Retopology on " ).add ( model_retopo_target.get ( ) ).add ( L": no faces yet" ).add ( model_retopo_on ? L"; drawing is on." : L"." );

		return true;

	}

	scene_object& item = model_objects [ static_cast < size_t > ( object_index ) ];
	int32_t triangles = item.triangles.count ( ) / 3;
	int32_t quad_count = 0;

	for ( int32_t t = 0; t + 5 < item.triangles.count ( ); t += 3 )
		if ( item.triangles [ static_cast < size_t > ( t ) ] == item.triangles [ static_cast < size_t > ( t + 3 ) ] && item.triangles [ static_cast < size_t > ( t + 2 ) ] == item.triangles [ static_cast < size_t > ( t + 4 ) ] ) {

			quad_count++;
			t += 3;

		}

	retopo_prepare ( target_index );
	note.add ( item.name.get ( ) ).add ( L" on " ).add ( model_retopo_target.get ( ) ).add ( L": " ).number ( quad_count ).add ( L" quads, " ).number ( triangles - quad_count * 2 ).add ( L" triangles, " ).number ( item.positions.count ( ) / 3 ).add ( L" corners, " ).number ( assets::retopo_border_edges ( item.triangles ) ).add ( L" open border edges, farthest corner " ).fixed ( assets::retopo_worst_gap ( item.positions, model_retopo_surface ), 3 ).add ( L" units off the surface" ).add ( model_retopo_on ? L"; drawing is on." : L"." );

	return true;

}

bool models::editor::retopo_pick ( math::vec2 at, math::rect view, float* source ) {

	int32_t target = -1;
	int32_t object = -1;
	base::writer quiet;
	float origin [ 3 ];
	float direction [ 3 ];

	if ( !screen_ray ( at, view, origin, direction ) )
		return false;

	retopo_objects ( target, object, false, quiet );

	if ( object >= 0 ) {

		const scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
		float best = retopo_pick_pixels * retopo_pick_pixels;
		int32_t chosen = -1;

		for ( int32_t v = 0; v * 3 + 2 < item.positions.count ( ); v++ ) {

			float seen [ 3 ];
			math::vec2 spot;

			source_to_view ( item.positions.data ( ) + static_cast < size_t > ( v ) * 3, seen );

			if ( !stage::project_point ( model_frame, view, seen, spot ) )
				continue;

			float squared = ( spot.x - at.x ) * ( spot.x - at.x ) + ( spot.y - at.y ) * ( spot.y - at.y );

			if ( squared < best ) {

				best = squared;
				chosen = v;

			}

		}

		if ( chosen >= 0 ) {

			for ( int32_t k = 0; k < 3; k++ )
				source [ k ] = item.positions [ static_cast < size_t > ( chosen * 3 + k ) ];

			return true;

		}

	}

	if ( target < 0 || !retopo_prepare ( target ) )
		return false;

	render::trace_ray ray;
	render::trace_hit hit;

	view_to_source ( origin, ray.origin );
	vector_view_to_source ( direction, ray.direction );
	render::prepare_ray ( ray );

	if ( !render::trace_closest ( model_retopo_surface, ray, hit ) )
		return false;

	for ( int32_t k = 0; k < 3; k++ )
		source [ k ] = ray.origin [ k ] + ray.direction [ k ] * hit.distance;

	return true;

}

bool models::editor::retopo_input ( math::rect view, uint64_t viewport_id ) {

	if ( !model_retopo_on || key_alt )
		return false;

	if ( press_event && active_id ( ) == viewport_id && view.contains ( mouse ) ) {

		float point [ 3 ];

		if ( !retopo_pick ( mouse, view, point ) )
			return false;

		base::writer note;

		if ( key_control )
			model_retopo_points.clear ( );

		bool made = model_retopo_points.count ( ) / 3 >= 3 || ( key_shift && model_retopo_points.count ( ) / 3 == 2 );

		retopo_place ( point, key_shift, note );

		if ( made )
			model_scene_watch ( L"Drew retopology" );

		model_save_note = base::text ( note.text ( ) );
		model_retopo_held = true;
		redraw ( 2 );

		return true;

	}

	if ( !model_retopo_held )
		return false;

	if ( !mouse_down )
		model_retopo_held = false;

	return true;

}

void models::editor::draw_retopo ( math::rect view ) {

	if ( !model_retopo_on )
		return;

	plugin::painter& c = paint ( );
	int32_t target = -1;
	int32_t object = -1;
	base::writer quiet;
	float eye [ 3 ];
	float ahead [ 3 ];
	float eye_source [ 3 ];
	render::color wire = ink ( tone::ACCENT );

	retopo_objects ( target, object, false, quiet );

	if ( !screen_ray ( math::vec2 ( view.x + view.w * 0.5f, view.y + view.h * 0.5f ), view, eye, ahead ) )
		return;

	view_to_source ( eye, eye_source );

	auto spot_of = [ & ] ( const float* source, math::vec2& out ) {

		float seen [ 3 ];

		source_to_view ( source, seen );

		return stage::project_point ( model_frame, view, seen, out );

	};

	if ( object >= 0 ) {

		const scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
		const base::list < uint32_t >& tri = item.triangles;
		int32_t corners = item.positions.count ( ) / 3;

		for ( int32_t t = 0; t + 2 < tri.count ( ); t += 3 ) {

			const float* p [ 3 ];
			bool valid = true;

			for ( int32_t k = 0; k < 3; k++ ) {

				valid = valid && static_cast < int32_t > ( tri [ static_cast < size_t > ( t + k ) ] ) < corners;
				p [ k ] = valid ? item.positions.data ( ) + static_cast < size_t > ( tri [ static_cast < size_t > ( t + k ) ] ) * 3 : nullptr;

			}

			if ( !valid )
				continue;

			float e [ 3 ] = { p [ 1 ] [ 0 ] - p [ 0 ] [ 0 ], p [ 1 ] [ 1 ] - p [ 0 ] [ 1 ], p [ 1 ] [ 2 ] - p [ 0 ] [ 2 ] };
			float f [ 3 ] = { p [ 2 ] [ 0 ] - p [ 0 ] [ 0 ], p [ 2 ] [ 1 ] - p [ 0 ] [ 1 ], p [ 2 ] [ 2 ] - p [ 0 ] [ 2 ] };
			float n [ 3 ] = { e [ 1 ] * f [ 2 ] - e [ 2 ] * f [ 1 ], e [ 2 ] * f [ 0 ] - e [ 0 ] * f [ 2 ], e [ 0 ] * f [ 1 ] - e [ 1 ] * f [ 0 ] };
			float look [ 3 ] = { p [ 0 ] [ 0 ] - eye_source [ 0 ], p [ 0 ] [ 1 ] - eye_source [ 1 ], p [ 0 ] [ 2 ] - eye_source [ 2 ] };

			if ( n [ 0 ] * look [ 0 ] + n [ 1 ] * look [ 1 ] + n [ 2 ] * look [ 2 ] > 0.0f )
				continue;

			bool quad_first = t + 5 < tri.count ( ) && tri [ static_cast < size_t > ( t ) ] == tri [ static_cast < size_t > ( t + 3 ) ] && tri [ static_cast < size_t > ( t + 2 ) ] == tri [ static_cast < size_t > ( t + 4 ) ];
			bool quad_second = t >= 3 && tri [ static_cast < size_t > ( t ) ] == tri [ static_cast < size_t > ( t - 3 ) ] && tri [ static_cast < size_t > ( t + 1 ) ] == tri [ static_cast < size_t > ( t - 1 ) ];

			for ( int32_t k = 0; k < 3; k++ ) {

				if ( ( quad_first && k == 2 ) || ( quad_second && k == 0 ) )
					continue;

				math::vec2 a;
				math::vec2 b;

				if ( spot_of ( p [ k ], a ) && spot_of ( p [ ( k + 1 ) % 3 ], b ) )
					c.line ( a, b, 1.5f, wire );

			}

			for ( int32_t k = 0; k < 3; k++ ) {

				math::vec2 a;

				if ( spot_of ( p [ k ], a ) )
					c.circle ( a, 2.5f, wire );

			}

		}

	}

	int32_t waiting = model_retopo_points.count ( ) / 3;
	math::vec2 last;
	bool has_last = false;

	for ( int32_t i = 0; i < waiting; i++ ) {

		math::vec2 a;

		if ( !spot_of ( model_retopo_points.data ( ) + i * 3, a ) )
			continue;

		if ( has_last )
			c.line ( last, a, 1.5f, ink ( tone::INK ) );

		c.circle ( a, 4.0f, ink ( tone::INK ) );
		last = a;
		has_last = true;

	}

	float hover [ 3 ];

	if ( view.contains ( mouse ) && retopo_pick ( mouse, view, hover ) ) {

		math::vec2 a;

		if ( spot_of ( hover, a ) ) {

			if ( has_last )
				c.line ( last, a, 1.0f, ink ( tone::INK_FAINT ) );

			c.ring ( a, 6.0f, 1.5f, 0.0f, 6.2831853f, ink ( tone::INK ) );

		}

	}

}