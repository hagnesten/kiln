#include "editor/views/curve_handles/curve_handles.h"
#include "editor/tools/scene_nodes/scene_nodes.h"
#include "editor/tools/generators/generators.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

int32_t models::generator_stride ( const scene_generator& generator, int32_t count ) {

	if ( generator.kind == generator_kind::METABALL )
		return 4;

	if ( generator.kind == generator_kind::NURBS ) {

		int32_t columns = base::max ( static_cast < int32_t > ( generator.values [ 0 ] ), 2 );
		int32_t rows = base::max ( static_cast < int32_t > ( generator.values [ 1 ] ), 2 );

		return count == columns * rows * 4 ? 4 : 3;

	}

	return 3;

}

bool models::curve_is_bezier ( const scene_object& item ) {

	return item.generator.kind == generator_kind::CURVE && item.generator.values [ 4 ] > 1.5f && item.generator.points.count ( ) % 9 == 0 && item.generator.points.count ( ) >= 18;

}

int32_t models::editor::curve_handle_object ( ) {

	if ( model_scene_pick.kind != scene_kind::OBJECT || model_scene_pick.index < 0 || model_scene_pick.index >= model_objects.count ( ) || model_tex_on || model_pencil_on )
		return -1;

	const scene_object& item = model_objects [ static_cast < size_t > ( model_scene_pick.index ) ];
	generator_kind kind = item.generator.kind;

	if ( ( kind != generator_kind::CURVE && kind != generator_kind::NURBS && kind != generator_kind::METABALL ) || !item.generator.source.empty ( ) || item.links.locked || !item.library.empty ( ) )
		return -1;

	return model_scene_pick.index;

}

bool models::editor::curve_handle_screen ( int32_t object, int32_t handle, math::rect view, float* world, math::vec2& out ) {

	const scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	base::list < float > defaults;

	if ( item.generator.points.empty ( ) )
		generator_defaults ( item.generator.kind, defaults );

	const base::list < float >& points = item.generator.points.empty ( ) ? defaults : item.generator.points;
	int32_t stride = generator_stride ( item.generator, points.count ( ) );

	if ( ( handle + 1 ) * stride > points.count ( ) )
		return false;

	scene_matrix matrix;
	float local [ 3 ] = { points [ static_cast < size_t > ( handle * stride ) ], points [ static_cast < size_t > ( handle * stride + 1 ) ], points [ static_cast < size_t > ( handle * stride + 2 ) ] };

	scene_world ( scene_ref { scene_kind::OBJECT, object }, matrix );
	matrix_point ( matrix, local, world );

	float viewed [ 3 ] = { world [ 0 ], world [ 2 ], -world [ 1 ] };

	return stage::project_point ( model_frame, view, viewed, out );

}

void models::editor::draw_curve_handles ( math::rect view ) {

	int32_t object = curve_handle_object ( );

	if ( object < 0 )
		return;

	plugin::painter& c = paint ( );
	const scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	int32_t stride = generator_stride ( item.generator, item.generator.points.count ( ) );
	int32_t count = item.generator.points.empty ( ) ? 0 : item.generator.points.count ( ) / stride;
	math::vec2 previous;
	bool had = false;

	c.push_clip ( view );

	if ( !count ) {

		base::list < float > defaults;

		generator_defaults ( item.generator.kind, defaults );
		count = defaults.count ( ) / generator_stride ( item.generator, defaults.count ( ) );

	}

	for ( int32_t h = 0; h < count; h++ ) {

		float world [ 3 ];
		math::vec2 at;

		if ( !curve_handle_screen ( object, h, view, world, at ) ) {

			had = false;

			continue;

		}

		bool bezier = curve_is_bezier ( item );
		bool anchor = !bezier || h % 3 == 1;

		if ( had && item.generator.kind != generator_kind::METABALL && ( !bezier || h % 3 != 0 ) )
			c.line ( previous, at, 1.0f, bezier ? ink ( tone::INK_SOFT ) : ink ( tone::ACCENT ).fade ( 0.6f ) );

		bool hot = model_handle_drag == h || ( model_handle_drag < 0 && math::abs ( mouse.x - at.x ) < curve_handle_grab && math::abs ( mouse.y - at.y ) < curve_handle_grab );
		float size = ( hot ? curve_handle_size + 2.0f : curve_handle_size ) * ( anchor ? 1.0f : 0.7f );

		c.fill ( math::rect ( at.x - size, at.y - size, size * 2.0f, size * 2.0f ), anchor ? 2.0f : size, hot ? ink ( tone::ACCENT ) : anchor ? ink ( tone::INK ) : ink ( tone::INK_SOFT ) );
		c.outline ( math::rect ( at.x - size, at.y - size, size * 2.0f, size * 2.0f ), 2.0f, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::BASE ) );
		previous = at;
		had = true;

	}

	c.pop_clip ( );

}

bool models::editor::curve_handle_input ( math::rect view, uint64_t viewport_id ) {

	int32_t object = curve_handle_object ( );

	if ( object < 0 || key_alt ) {

		model_handle_drag = -1;

		return false;

	}

	scene_object& item = model_objects [ static_cast < size_t > ( object ) ];

	if ( press_event && active_id ( ) == viewport_id && view.contains ( mouse ) ) {

		int32_t stride = generator_stride ( item.generator, item.generator.points.count ( ) );
		int32_t count = item.generator.points.empty ( ) ? 0 : item.generator.points.count ( ) / stride;

		if ( !count ) {

			generator_defaults ( item.generator.kind, item.generator.points );
			count = item.generator.points.count ( ) / generator_stride ( item.generator, item.generator.points.count ( ) );

		}

		for ( int32_t h = 0; h < count && model_handle_drag < 0; h++ ) {

			float world [ 3 ];
			math::vec2 at;

			if ( !curve_handle_screen ( object, h, view, world, at ) || math::abs ( mouse.x - at.x ) >= curve_handle_grab || math::abs ( mouse.y - at.y ) >= curve_handle_grab )
				continue;

			float origin [ 3 ];
			float direction [ 3 ];
			math::vec2 middle ( view.x + view.w * 0.5f, view.y + view.h * 0.5f );

			if ( !screen_ray ( middle, view, origin, direction ) )
				break;

			float facing [ 3 ] = { direction [ 0 ], -direction [ 2 ], direction [ 1 ] };

			model_handle_drag = h;

			for ( int32_t k = 0; k < 3; k++ )
				model_handle_plane [ k ] = facing [ k ];

			model_handle_plane [ 3 ] = facing [ 0 ] * world [ 0 ] + facing [ 1 ] * world [ 1 ] + facing [ 2 ] * world [ 2 ];

		}

		return model_handle_drag >= 0;

	}

	if ( model_handle_drag < 0 )
		return false;

	if ( !mouse_down ) {

		model_save_note = base::text ( base::writer ( ).add ( L"Moved control point " ).number ( model_handle_drag ).add ( L" of " ).add ( item.name.get ( ) ).text ( ) );
		model_handle_drag = -1;
		model_scene_watch ( model_save_note.get ( ) );

		return true;

	}

	float origin [ 3 ];
	float direction [ 3 ];

	if ( !screen_ray ( mouse, view, origin, direction ) )
		return true;

	float o [ 3 ] = { origin [ 0 ], -origin [ 2 ], origin [ 1 ] };
	float d [ 3 ] = { direction [ 0 ], -direction [ 2 ], direction [ 1 ] };
	float facing = model_handle_plane [ 0 ] * d [ 0 ] + model_handle_plane [ 1 ] * d [ 1 ] + model_handle_plane [ 2 ] * d [ 2 ];

	if ( math::abs ( facing ) < 1e-6f )
		return true;

	float t = ( model_handle_plane [ 3 ] - ( model_handle_plane [ 0 ] * o [ 0 ] + model_handle_plane [ 1 ] * o [ 1 ] + model_handle_plane [ 2 ] * o [ 2 ] ) ) / facing;
	float hit [ 3 ] = { o [ 0 ] + d [ 0 ] * t, o [ 1 ] + d [ 1 ] * t, o [ 2 ] + d [ 2 ] * t };
	scene_matrix matrix;
	scene_matrix inverse;
	float local [ 3 ];
	int32_t stride = generator_stride ( item.generator, item.generator.points.count ( ) );

	scene_world ( scene_ref { scene_kind::OBJECT, object }, matrix );

	if ( t <= 0.0f || !matrix_invert ( matrix, inverse ) )
		return true;

	matrix_point ( inverse, hit, local );

	bool carry = curve_is_bezier ( item ) && model_handle_drag % 3 == 1;

	for ( int32_t k = 0; k < 3; k++ ) {

		float shift = local [ k ] - item.generator.points [ static_cast < size_t > ( model_handle_drag * stride + k ) ];

		item.generator.points [ static_cast < size_t > ( model_handle_drag * stride + k ) ] = local [ k ];

		if ( carry ) {

			item.generator.points [ static_cast < size_t > ( ( model_handle_drag - 1 ) * stride + k ) ] += shift;
			item.generator.points [ static_cast < size_t > ( ( model_handle_drag + 1 ) * stride + k ) ] += shift;

		}

	}

	model_object_caches.clear ( );
	model_scene_revision++;
	redraw ( 2 );

	return true;

}