#include "editor/tools/pencil/pencil.h"
#include "editor/tools/material_slots/material_slots.h"
#include "editor/views/skeleton/skeleton.h"
#include "assets/generators/curve_mesh/curve_mesh.h"
#include "render/camera/camera.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool models::parse_pencil_points ( const wchar_t* text, base::list < float >& out ) {

	out.clear ( );

	for ( const wchar_t* at = text ? text : L""; *at; ) {

		wchar_t piece [ 48 ] = { };
		int32_t n = 0;
		double parsed = 0.0;

		while ( *at == L' ' || *at == L',' || *at == L';' )
			at++;

		while ( *at && *at != L' ' && *at != L',' && *at != L';' && n < 47 )
			piece [ n++ ] = *at++;

		if ( !n )
			break;

		if ( !base::parse_real ( piece, parsed ) )
			return false;

		out.push ( static_cast < float > ( parsed ) );

	}

	return out.count ( ) >= 6 && out.count ( ) % 3 == 0;

}

bool models::editor::screen_ray ( math::vec2 at, math::rect view, float* origin, float* direction ) {

	if ( view.w < 1.0f || view.h < 1.0f )
		return false;

	float matrix [ 16 ];
	float eye [ 3 ];

	render::orbit_matrix ( model_camera, view.w / view.h, 1.0f, 100000.0f, matrix, eye );

	float forward [ 3 ] = { model_camera.center [ 0 ] - eye [ 0 ], model_camera.center [ 1 ] - eye [ 1 ], model_camera.center [ 2 ] - eye [ 2 ] };
	float length = math::sqrt ( forward [ 0 ] * forward [ 0 ] + forward [ 1 ] * forward [ 1 ] + forward [ 2 ] * forward [ 2 ] );

	if ( length < 1e-9f )
		return false;

	for ( float& value : forward )
		value /= length;

	float right [ 3 ] = { forward [ 2 ], 0.0f, -forward [ 0 ] };
	float right_length = math::sqrt ( right [ 0 ] * right [ 0 ] + right [ 2 ] * right [ 2 ] );

	if ( right_length < 1e-9f )
		return false;

	right [ 0 ] /= right_length;
	right [ 2 ] /= right_length;

	float up [ 3 ] = { forward [ 1 ] * right [ 2 ] - forward [ 2 ] * right [ 1 ], forward [ 2 ] * right [ 0 ] - forward [ 0 ] * right [ 2 ], forward [ 0 ] * right [ 1 ] - forward [ 1 ] * right [ 0 ] };
	float half_sine = 0.0f;
	float half_cosine = 1.0f;

	math::sin_cos ( model_camera.field * 0.5f, half_sine, half_cosine );

	float tangent = half_cosine > 0.0f ? half_sine / half_cosine : 1.0f;
	float across = ( ( at.x - view.x ) / view.w * 2.0f - 1.0f ) * tangent * view.w / view.h;
	float rise = ( 1.0f - ( at.y - view.y ) / view.h * 2.0f ) * tangent;
	float best_error = 1e30f;

	for ( int32_t option = 0; option < 4; option++ ) {

		float side = option & 1 ? -1.0f : 1.0f;
		float lift = option & 2 ? -1.0f : 1.0f;
		float ray [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			ray [ k ] = forward [ k ] + right [ k ] * across * side + up [ k ] * rise * lift;

		float probe [ 3 ] = { eye [ 0 ] + ray [ 0 ] * length, eye [ 1 ] + ray [ 1 ] * length, eye [ 2 ] + ray [ 2 ] * length };
		math::vec2 back;

		if ( !stage::project_point ( model_frame, view, probe, back ) )
			continue;

		float error = math::abs ( back.x - at.x ) + math::abs ( back.y - at.y );

		if ( error < best_error ) {

			best_error = error;

			for ( int32_t k = 0; k < 3; k++ ) {

				origin [ k ] = eye [ k ];
				direction [ k ] = ray [ k ];

			}

		}

	}

	return best_error < 4.0f;

}

bool models::editor::pencil_surface_point ( const float* origin, const float* direction, float lift, float* source ) {

	float hit [ 3 ];
	float length = math::sqrt ( direction [ 0 ] * direction [ 0 ] + direction [ 1 ] * direction [ 1 ] + direction [ 2 ] * direction [ 2 ] );

	if ( length < 1e-9f )
		return false;

	bool on_model = vertex_paint_hit ( origin, direction, hit );
	float model_t = 1e30f;
	int32_t object = -1;
	float object_t = scene_objects_ray ( origin, direction, object );

	if ( on_model )
		model_t = ( ( hit [ 0 ] - origin [ 0 ] ) * direction [ 0 ] + ( hit [ 1 ] - origin [ 1 ] ) * direction [ 1 ] + ( hit [ 2 ] - origin [ 2 ] ) * direction [ 2 ] ) / ( length * length );

	if ( object >= 0 && object_t < model_t ) {

		for ( int32_t k = 0; k < 3; k++ )
			hit [ k ] = origin [ k ] + direction [ k ] * object_t;

		on_model = true;

	}

	if ( !on_model )
		return false;

	for ( int32_t k = 0; k < 3; k++ )
		hit [ k ] -= direction [ k ] / length * lift;

	source [ 0 ] = hit [ 0 ];
	source [ 1 ] = -hit [ 2 ];
	source [ 2 ] = hit [ 1 ];

	return true;

}

bool models::editor::pencil_point_from_screen ( math::vec2 at, math::rect view, float* source ) {

	float origin [ 3 ];
	float direction [ 3 ];

	if ( !screen_ray ( at, view, origin, direction ) )
		return false;

	if ( model_pencil_surface && pencil_surface_point ( origin, direction, model_pencil_thickness * 0.5f, source ) )
		return true;

	float eye [ 3 ];
	float matrix [ 16 ];

	render::orbit_matrix ( model_camera, view.w / base::max ( view.h, 1.0f ), 1.0f, 100000.0f, matrix, eye );

	float normal [ 3 ] = { model_camera.center [ 0 ] - eye [ 0 ], model_camera.center [ 1 ] - eye [ 1 ], model_camera.center [ 2 ] - eye [ 2 ] };
	float anchor [ 3 ] = { model_cursor_point [ 0 ], model_cursor_point [ 2 ], -model_cursor_point [ 1 ] };
	float facing = normal [ 0 ] * direction [ 0 ] + normal [ 1 ] * direction [ 1 ] + normal [ 2 ] * direction [ 2 ];

	if ( math::abs ( facing ) < 1e-9f )
		return false;

	float t = ( normal [ 0 ] * ( anchor [ 0 ] - origin [ 0 ] ) + normal [ 1 ] * ( anchor [ 1 ] - origin [ 1 ] ) + normal [ 2 ] * ( anchor [ 2 ] - origin [ 2 ] ) ) / facing;

	if ( t <= 0.0f )
		return false;

	float hit [ 3 ] = { origin [ 0 ] + direction [ 0 ] * t, origin [ 1 ] + direction [ 1 ] * t, origin [ 2 ] + direction [ 2 ] * t };

	source [ 0 ] = hit [ 0 ];
	source [ 1 ] = -hit [ 2 ];
	source [ 2 ] = hit [ 1 ];

	return true;

}

bool models::editor::pencil_shown ( int32_t stroke ) const {

	return pencil_shown_at ( stroke, model_scene_time );

}

bool models::editor::pencil_shown_at ( int32_t stroke, float frame ) const {

	const pencil_stroke& item = model_strokes [ static_cast < size_t > ( stroke ) ];

	if ( item.frame < 0 )
		return true;

	int32_t now = static_cast < int32_t > ( math::floor ( frame + 0.5f ) );
	int32_t key = -1;

	for ( const pencil_stroke& other : model_strokes )
		if ( other.frame >= 0 && other.frame <= now && other.frame > key && base::same_text ( other.layer.get ( ), item.layer.get ( ) ) )
			key = other.frame;

	return item.frame == key;

}

int32_t models::editor::pencil_erase_at ( const float* center, float radius ) {

	int32_t removed = 0;

	for ( int32_t s = model_strokes.count ( ) - 1; s >= 0; s-- ) {

		if ( !pencil_shown ( s ) )
			continue;

		base::list < base::list < float > > pieces;
		pencil_stroke whole = model_strokes [ static_cast < size_t > ( s ) ];
		int32_t gone = assets::pencil_rub ( whole.points, center, radius, pieces );

		if ( !gone )
			continue;

		removed += gone;
		model_strokes.remove_at ( static_cast < size_t > ( s ) );

		for ( int32_t p = 0; p < pieces.count ( ) && model_strokes.count ( ) < pencil_stroke_limit; p++ ) {

			pencil_stroke part = whole;

			part.points = pieces [ static_cast < size_t > ( p ) ];
			part.filled = false;
			model_strokes.insert ( static_cast < size_t > ( s + p ), part );

		}

	}

	if ( removed ) {

		model_scene_revision++;
		redraw ( 2 );

	}

	return removed;

}

void models::editor::pencil_fill_mesh ( const assets::pencil_line& stroke, base::list < float >& positions, base::list < float >& normals, base::list < uint32_t >& triangles, base::list < float >* uvs ) {

	base::list < uint32_t > faces;
	assets::pencil_fill_frame frame;

	assets::make_pencil_fill_frame ( stroke.points, frame );

	if ( !stroke.filled || !assets::pencil_fill ( stroke.points, faces ) )
		return;

	const float* a = stroke.points.data ( ) + faces [ 0 ] * 3;
	const float* b = stroke.points.data ( ) + faces [ 1 ] * 3;
	const float* d = stroke.points.data ( ) + faces [ 2 ] * 3;
	float ab [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
	float ad [ 3 ] = { d [ 0 ] - a [ 0 ], d [ 1 ] - a [ 1 ], d [ 2 ] - a [ 2 ] };
	float facing [ 3 ] = { ab [ 1 ] * ad [ 2 ] - ab [ 2 ] * ad [ 1 ], ab [ 2 ] * ad [ 0 ] - ab [ 0 ] * ad [ 2 ], ab [ 0 ] * ad [ 1 ] - ab [ 1 ] * ad [ 0 ] };
	float length = math::sqrt ( facing [ 0 ] * facing [ 0 ] + facing [ 1 ] * facing [ 1 ] + facing [ 2 ] * facing [ 2 ] );

	if ( length < 1e-12f )
		return;

	for ( int32_t side = 0; side < 2; side++ ) {

		uint32_t first = static_cast < uint32_t > ( positions.count ( ) / 3 );

		for ( int32_t p = 0; p < stroke.points.count ( ); p++ ) {

			positions.push ( stroke.points [ static_cast < size_t > ( p ) ] );
			normals.push ( facing [ p % 3 ] / length * ( side ? -1.0f : 1.0f ) );

		}

		for ( int32_t p = 0; uvs && p + 2 < stroke.points.count ( ); p += 3 ) {

			float uv [ 2 ];

			assets::pencil_fill_uv ( frame, stroke.points.data ( ) + p, uv );
			uvs->push ( uv [ 0 ] );
			uvs->push ( uv [ 1 ] );

		}

		for ( int32_t t = 0; t + 2 < faces.count ( ); t += 3 ) {

			triangles.push ( first + faces [ static_cast < size_t > ( t ) ] );
			triangles.push ( first + faces [ static_cast < size_t > ( t + ( side ? 2 : 1 ) ) ] );
			triangles.push ( first + faces [ static_cast < size_t > ( t + ( side ? 1 : 2 ) ) ] );

		}

	}

}

void models::editor::model_trace_strokes ( render::trace_scene& scene ) {

	base::list < assets::pencil_line > lines;

	pencil_lines ( model_scene_time, lines );

	for ( const assets::pencil_line& stroke : lines ) {

		if ( stroke.points.count ( ) < 6 )
			continue;

		assets::mod_mesh tube;

		if ( !assets::curve_tube ( stroke.points, stroke.thickness * 0.5f, 6, 1, false, false, 1.0f, tube ) )
			continue;

		if ( stroke.filled && stroke.fill_style > 0 ) {

			base::list < float > flat;
			base::list < float > flat_normals;
			base::list < float > flat_uvs;
			base::list < uint32_t > faces;
			base::list < uint8_t > rgba;

			pencil_fill_mesh ( stroke, flat, flat_normals, faces, &flat_uvs );

			if ( !faces.empty ( ) ) {

				const float edge = 0.5f / static_cast < float > ( assets::pencil_fill_texture );
				render::trace_material& fill = scene.materials.emplace ( );
				int32_t fill_slot = scene.materials.count ( ) - 1;
				uint32_t fill_first = static_cast < uint32_t > ( scene.positions.count ( ) / 3 );

				assets::pencil_fill_rgba ( stroke, pencil_fill_picture ( stroke.fill_picture.get ( ) ), assets::pencil_fill_texture, rgba );
				fill.roughness = 0.9f;
				fill.color [ 0 ] = fill.color [ 1 ] = fill.color [ 2 ] = 1.0f;
				fill.texture = render::add_trace_texture ( scene, rgba.data ( ), assets::pencil_fill_texture, assets::pencil_fill_texture );

				for ( float value : flat )
					scene.positions.push ( value );

				for ( float value : flat_normals )
					scene.normals.push ( value );

				for ( int32_t u = 0; u < flat_uvs.count ( ); u++ )
					scene.uvs.push ( edge + base::clamp ( flat_uvs [ static_cast < size_t > ( u ) ], 0.0f, 1.0f ) * ( 1.0f - 2.0f * edge ) );

				for ( int32_t t = 0; t + 2 < faces.count ( ); t += 3 ) {

					for ( int32_t k = 0; k < 3; k++ )
						scene.indices.push ( fill_first + faces [ static_cast < size_t > ( t + k ) ] );

					scene.triangle_materials.push ( fill_slot );

				}

			}

		} else if ( stroke.filled ) {

			base::list < float > flat;
			base::list < float > flat_normals;
			base::list < uint32_t > faces;
			uint32_t base_at = static_cast < uint32_t > ( tube.positions.count ( ) / 3 );
			bool shaded = tube.normals.count ( ) == tube.positions.count ( );

			pencil_fill_mesh ( stroke, flat, flat_normals, faces );

			for ( float value : flat )
				tube.positions.push ( value );

			for ( int32_t v = 0; shaded && v < flat_normals.count ( ); v++ )
				tube.normals.push ( flat_normals [ static_cast < size_t > ( v ) ] );

			for ( uint32_t value : faces )
				tube.triangles.push ( base_at + value );

		}

		render::trace_material& material = scene.materials.emplace ( );
		int32_t slot = scene.materials.count ( ) - 1;
		uint32_t first = static_cast < uint32_t > ( scene.positions.count ( ) / 3 );

		material.roughness = 0.9f;

		for ( int32_t k = 0; k < 3; k++ ) {

			material.color [ k ] = stroke.color [ k ];
			material.emission [ k ] = stroke.color [ k ] * stroke.glow;

		}

		for ( int32_t v = 0; v < tube.positions.count ( ) / 3; v++ ) {

			for ( int32_t k = 0; k < 3; k++ ) {

				scene.positions.push ( tube.positions [ static_cast < size_t > ( v * 3 + k ) ] );
				scene.normals.push ( tube.normals.count ( ) == tube.positions.count ( ) ? tube.normals [ static_cast < size_t > ( v * 3 + k ) ] : 0.0f );

			}

			scene.uvs.push ( 0.0f );
			scene.uvs.push ( 0.0f );

		}

		for ( int32_t t = 0; t + 2 < tube.triangles.count ( ); t += 3 ) {

			for ( int32_t k = 0; k < 3; k++ )
				scene.indices.push ( first + tube.triangles [ static_cast < size_t > ( t + k ) ] );

			scene.triangle_materials.push ( slot );

		}

	}

}

bool models::editor::model_pencil ( const wchar_t* op, const wchar_t* points, const wchar_t* layer, const wchar_t* color, double thickness, int32_t index, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";

	if ( base::same_text ( verb, L"on" ) || base::same_text ( verb, L"off" ) || base::same_text ( verb, L"toggle" ) ) {

		model_pencil_on = base::same_text ( verb, L"toggle" ) ? !model_pencil_on : base::same_text ( verb, L"on" );
		model_pencil_drawing = false;
		model_pencil_erasing = false;
		redraw ( 2 );
		note.add ( model_pencil_on ? L"Drawing: drag in the viewport to draw on a sheet through the 3D cursor, facing you" : L"Stopped drawing" );

		return true;

	}

	if ( base::same_text ( verb, L"keyed" ) || base::same_text ( verb, L"unkeyed" ) ) {

		model_pencil_keyed = base::same_text ( verb, L"keyed" );
		note.add ( model_pencil_keyed ? L"New strokes belong to the current frame and show until the layer's next key" : L"New strokes show on every frame" );

		return true;

	}

	if ( base::same_text ( verb, L"set" ) ) {

		if ( layer && *layer )
			model_pencil_layer = base::text ( layer );

		if ( color && *color && !parse_slot_color ( color, model_pencil_color ) ) {

			note.add ( L"Colors are r g b from 0 to 1, or hex like 1a1a1e." );

			return false;

		}

		if ( thickness > 0.0 )
			model_pencil_thickness = static_cast < float > ( base::clamp ( thickness, 0.01, 50.0 ) );

		note.add ( L"Pencil: layer " ).add ( model_pencil_layer.get ( ) ).add ( L", thickness " ).fixed ( model_pencil_thickness, 2 );

		return true;

	}

	if ( base::same_text ( verb, L"list" ) ) {

		note.add ( L"Strokes: " ).number ( model_strokes.count ( ) );

		for ( int32_t s = 0; s < model_strokes.count ( ) && s < 64; s++ ) {

			const pencil_stroke& stroke = model_strokes [ static_cast < size_t > ( s ) ];

			note.add ( L"\n" ).number ( s ).add ( L" " ).add ( stroke.layer.get ( ) ).add ( L", " ).number ( stroke.points.count ( ) / 3 ).add ( L" points" );

			if ( stroke.frame >= 0 )
				note.add ( L", frame " ).number ( stroke.frame );

			note.add ( pencil_shown ( s ) ? L", shown" : L", hidden now" );

		}

		return true;

	}

	if ( base::same_text ( verb, L"draw" ) ) {

		pencil_stroke made;

		if ( !parse_pencil_points ( points, made.points ) ) {

			note.add ( L"Give at least two points: x y z; x y z, in the scene's units." );

			return false;

		}

		if ( model_strokes.count ( ) >= pencil_stroke_limit || made.points.count ( ) / 3 > pencil_point_limit ) {

			note.add ( L"Too many strokes or points." );

			return false;

		}

		made.layer = base::text ( layer && *layer ? layer : model_pencil_layer.get ( ) );
		made.thickness = thickness > 0.0 ? static_cast < float > ( base::clamp ( thickness, 0.01, 50.0 ) ) : model_pencil_thickness;
		made.frame = model_pencil_keyed ? static_cast < int32_t > ( math::floor ( model_scene_time + 0.5f ) ) : -1;
		made.filled = model_pencil_fill;
		made.fill_style = model_pencil_fill_style;
		made.fill_angle = model_pencil_fill_angle;
		made.fill_picture = model_pencil_fill_picture;

		for ( int32_t k = 0; k < 3; k++ ) {

			made.color [ k ] = model_pencil_color [ k ];
			made.fill_second [ k ] = model_pencil_fill_second [ k ];

		}

		if ( color && *color && !parse_slot_color ( color, made.color ) ) {

			note.add ( L"Colors are r g b from 0 to 1, or hex like 1a1a1e." );

			return false;

		}

		model_strokes.push ( made );
		model_scene_revision++;
		redraw ( 2 );
		note.add ( L"Drew a stroke of " ).number ( made.points.count ( ) / 3 ).add ( L" points on " ).add ( made.layer.get ( ) );

		return true;

	}

	if ( base::same_text ( verb, L"fill" ) ) {

		if ( index >= 0 && index < model_strokes.count ( ) ) {

			pencil_stroke& stroke = model_strokes [ static_cast < size_t > ( index ) ];

			stroke.filled = !stroke.filled;
			model_scene_revision++;
			redraw ( 2 );
			note.add ( L"Stroke " ).number ( index ).add ( stroke.filled ? L" is filled with its color" : L" is a line again" );

			return true;

		}

		model_pencil_fill = !model_pencil_fill;
		note.add ( model_pencil_fill ? L"New strokes close into shapes filled with their color" : L"New strokes are lines" );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"fill_style" ) )
		return pencil_fill_op ( layer, color, points, index, note );

	if ( base::same_text ( verb, L"surface" ) ) {

		model_pencil_surface = !model_pencil_surface;
		note.add ( model_pencil_surface ? L"Strokes drawn in the viewport land on the surface of the model or a scene object where the pointer is over one, and on the sheet through the 3D cursor elsewhere" : L"Strokes are drawn on the sheet through the 3D cursor" );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"eraser" ) ) {

		model_pencil_erasing = !model_pencil_erasing;
		model_pencil_on = model_pencil_erasing || model_pencil_on;
		model_pencil_drawing = false;
		note.add ( model_pencil_erasing ? L"Eraser: drag over strokes in the viewport to rub parts of them out" : L"Back to drawing" );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"rub" ) ) {

		base::list < float > at;
		wchar_t twice [ 256 ] = { };

		base::copy_text ( base::writer ( ).add ( points ? points : L"" ).add ( L"; " ).add ( points ? points : L"" ).text ( ), twice, 256 );

		if ( !parse_pencil_points ( twice, at ) ) {

			note.add ( L"Give the point to rub at as x y z, and the radius as thickness." );

			return false;

		}

		float radius = thickness > 0.0 ? static_cast < float > ( thickness ) : model_pencil_thickness * 4.0f;
		int32_t removed = pencil_erase_at ( at.data ( ), radius );

		note.add ( L"Rubbed out " ).number ( removed ).add ( removed == 1 ? L" point; " : L" points; " ).number ( model_strokes.count ( ) ).add ( L" strokes are left" );

		return true;

	}

	if ( base::same_text ( verb, L"erase" ) ) {

		if ( index < 0 || index >= model_strokes.count ( ) ) {

			note.add ( L"Give the stroke's number from list." );

			return false;

		}

		model_strokes.remove_at ( static_cast < size_t > ( index ) );
		model_scene_revision++;
		note.add ( L"Erased stroke " ).number ( index );

		return true;

	}

	if ( base::same_text ( verb, L"clear" ) ) {

		int32_t removed = 0;

		for ( int32_t s = model_strokes.count ( ) - 1; s >= 0; s-- )
			if ( !layer || !*layer || base::same_text ( model_strokes [ static_cast < size_t > ( s ) ].layer.get ( ), layer ) ) {

				model_strokes.remove_at ( static_cast < size_t > ( s ) );
				removed++;

			}

		model_scene_revision++;
		note.add ( L"Cleared " ).number ( removed ).add ( removed == 1 ? L" stroke" : L" strokes" );

		return true;

	}

	if ( !base::same_text ( verb, L"convert" ) ) {

		note.add ( L"Pencil ops: on, off, toggle, set, keyed, unkeyed, draw, fill, fill_style, surface, eraser, rub, list, erase, clear, convert." );

		return false;

	}

	scene_object made;
	base::writer fresh;
	int32_t used = 0;
	base::list < assets::pencil_line > lines;

	pencil_lines ( model_scene_time, lines );

	for ( const assets::pencil_line& stroke : lines ) {

		assets::mod_mesh tube;

		if ( ( layer && *layer && !base::same_text ( stroke.layer.get ( ), layer ) ) || !assets::curve_tube ( stroke.points, stroke.thickness * 0.5f, 6, 1, false, false, 1.0f, tube ) )
			continue;

		uint32_t first = static_cast < uint32_t > ( made.positions.count ( ) / 3 );

		for ( float value : tube.positions )
			made.positions.push ( value );

		for ( float value : tube.normals )
			made.normals.push ( value );

		for ( uint32_t value : tube.triangles )
			made.triangles.push ( first + value );

		if ( stroke.filled ) {

			pencil_fill_mesh ( stroke, made.positions, made.normals, made.triangles );

		}

		if ( !used )
			for ( int32_t k = 0; k < 3; k++ )
				made.color [ k ] = stroke.color [ k ];

		used++;

	}

	if ( !used ) {

		note.add ( L"No strokes to convert." );

		return false;

	}

	for ( int32_t n = 1; n < 1000; n++ ) {

		fresh.clear ( );
		fresh.add ( L"pencil_" ).number ( n );

		if ( scene_find ( fresh.text ( ) ).kind == scene_kind::NONE )
			break;

	}

	if ( made.normals.count ( ) != made.positions.count ( ) )
		made.normals.clear ( );

	made.name = base::text ( fresh.text ( ) );
	made.path = base::text ( L"generated" );
	model_objects.push ( made );
	model_scene_revision++;
	note.add ( L"Made " ).add ( fresh.text ( ) ).add ( L" from " ).number ( used ).add ( used == 1 ? L" stroke" : L" strokes" );

	return true;

}