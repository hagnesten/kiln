#include "editor/tools/paint_brush_ops/paint_brush_ops.h"
#include "editor/tools/paint/paint.h"
#include "editor/tools/material_slots/material_slots.h"
#include "editor/views/skeleton/skeleton.h"
#include "render/trace/bvh/bvh.h"
#include "editor/shared/disk/disk.h"
#include "loader/images/images.h"
#include "render/trace/scene/scene.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool models::editor::tex_hit_from_screen ( math::vec2 at, math::rect view, float* source, float* normal ) {

	if ( !model_tex_bound )
		return false;

	float origin [ 3 ];
	float direction [ 3 ];

	if ( !screen_ray ( at, view, origin, direction ) )
		return false;

	render::trace_ray ray;
	render::trace_hit hit;

	ray.origin [ 0 ] = origin [ 0 ];
	ray.origin [ 1 ] = -origin [ 2 ];
	ray.origin [ 2 ] = origin [ 1 ];
	ray.direction [ 0 ] = direction [ 0 ];
	ray.direction [ 1 ] = -direction [ 2 ];
	ray.direction [ 2 ] = direction [ 1 ];
	render::prepare_ray ( ray );

	if ( !render::trace_closest ( model_tex_scene, ray, hit ) )
		return false;

	const float* positions = model_tex_scene.positions.data ( );
	const uint32_t* corner = model_tex_scene.indices.data ( ) + static_cast < size_t > ( hit.triangle ) * 3;
	const float* a = positions + static_cast < size_t > ( corner [ 0 ] ) * 3;
	const float* b = positions + static_cast < size_t > ( corner [ 1 ] ) * 3;
	const float* c = positions + static_cast < size_t > ( corner [ 2 ] ) * 3;
	math::vec3 n = math::normalize ( math::cross ( math::vec3 ( b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] ), math::vec3 ( c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] ) ) );

	if ( n.x * ray.direction [ 0 ] + n.y * ray.direction [ 1 ] + n.z * ray.direction [ 2 ] > 0.0f )
		n = n * -1.0f;

	for ( int32_t k = 0; k < 3; k++ )
		source [ k ] = ray.origin [ k ] + ray.direction [ k ] * hit.distance;

	normal [ 0 ] = n.x;
	normal [ 1 ] = n.y;
	normal [ 2 ] = n.z;

	return true;

}

bool models::editor::model_paint_brush ( const wchar_t* op, const wchar_t* mode, const wchar_t* color, double radius, double strength, double hardness, const wchar_t* clone, const wchar_t* at, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";

	auto describe = [ & ] ( ) {

		note.add ( L"Brush " ).add ( assets::brush_mode_names [ static_cast < int32_t > ( model_tex_brush.mode ) ] ).add ( L", radius " ).fixed ( model_tex_brush.radius, 2 ).add ( L", strength " ).fixed ( model_tex_brush.strength, 2 ).add ( L", hardness " ).fixed ( model_tex_brush.hardness, 2 ).add ( L", color " ).fixed ( model_tex_brush.color [ 0 ], 2 ).add ( L" " ).fixed ( model_tex_brush.color [ 1 ], 2 ).add ( L" " ).fixed ( model_tex_brush.color [ 2 ], 2 ).add ( L", clone offset " ).number ( model_tex_brush.clone [ 0 ] ).add ( L" " ).number ( model_tex_brush.clone [ 1 ] ).add ( model_tex_on ? L"; painting is on" : L"; painting is off" );

	};

	if ( base::same_text ( verb, L"modes" ) ) {

		note.add ( L"Brush modes:" );

		for ( int32_t m = 0; m < assets::brush_mode_count; m++ )
			note.add ( L"\n" ).add ( assets::brush_mode_names [ m ] ).add ( L": " ).add ( assets::brush_mode_about [ m ] );

		return true;

	}

	if ( base::same_text ( verb, L"state" ) ) {

		describe ( );

		return true;

	}

	if ( base::same_text ( verb, L"set" ) ) {

		if ( mode && *mode ) {

			int32_t found = assets::brush_find_mode ( mode );

			if ( found < 0 ) {

				note.add ( L"Modes: draw, erase, soften, smear, clone, stencil." );

				return false;

			}

			model_tex_brush.mode = static_cast < assets::brush_mode > ( found );

		}

		if ( color && *color && !parse_slot_color ( color, model_tex_brush.color ) ) {

			note.add ( L"Give the color as hex like e07b39 or r g b from 0 to 1." );

			return false;

		}

		if ( color && *color )
			for ( float& value : model_tex_brush.color )
				value = render::srgb_to_linear ( value );

		if ( radius > 0.0 )
			model_tex_brush.radius = static_cast < float > ( radius );

		if ( strength >= 0.0 )
			model_tex_brush.strength = static_cast < float > ( base::min ( strength, 1.0 ) );

		if ( hardness >= 0.0 )
			model_tex_brush.hardness = static_cast < float > ( base::min ( hardness, 1.0 ) );

		if ( clone && *clone ) {

			float offset [ 2 ] = { };

			if ( parse_floats ( clone, offset, 2 ) == 2 ) {

				model_tex_brush.clone [ 0 ] = static_cast < int32_t > ( offset [ 0 ] );
				model_tex_brush.clone [ 1 ] = static_cast < int32_t > ( offset [ 1 ] );

			}

		}

		for ( plugin::field& field : model_tex_fields )
			set_field_text ( field, L"" );

		describe ( );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"off" ) || ( base::same_text ( verb, L"toggle" ) && model_tex_on ) ) {

		model_tex_on = false;
		model_tex_painting = false;
		note.add ( L"Texture painting is off; the viewport orbits and picks again" );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"object" ) ) {

		if ( !tex_paint_object ( at, note ) )
			return false;

		model_tex_on = true;
		model_pencil_on = false;
		model_vpaint_on = false;
		model_tex_has_last = false;
		note.add ( L"Texture painting is on: drag on " ).add ( model_tex_object.get ( ) ).add ( L" to paint its own texture" );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"model" ) ) {

		model_tex_object = base::text ( );
		model_tex_bound = false;
		model_tex_canvas = -1;
		verb = L"on";

	}

	if ( base::same_text ( verb, L"on" ) || base::same_text ( verb, L"toggle" ) || base::same_text ( verb, L"dab" ) || base::same_text ( verb, L"lift" ) || base::same_text ( verb, L"stencil_clear" ) || base::same_text ( verb, L"stencil_invert" ) || base::same_text ( verb, L"stencil_image" ) ) {

		if ( model.blocks.empty ( ) || model_mesh.vertices.empty ( ) ) {

			note.add ( L"Open a model first." );

			return false;

		}

		if ( !model_tex_object.empty ( ) && ( model_tex_object_revision != model_scene_revision || model_tex_canvas < 0 || model_tex_canvas >= model_canvases.count ( ) ) ) {

			base::writer quiet;
			base::text target ( model_tex_object.get ( ) );

			if ( !tex_paint_object ( target.get ( ), quiet ) ) {

				model_tex_object = base::text ( );
				model_tex_bound = false;

			}

		}

		if ( model_tex_object.empty ( ) && ( model_tex_canvas < 0 || model_tex_canvas >= model_canvases.count ( ) || !model_tex_bound || model_tex_revision != model_mesh_revision ) ) {

			const assets::model_part* target = nullptr;

			for ( const assets::model_part& part : model_mesh.parts )
				if ( !target && ( part.lod_mask & 1u ) && part.index_count )
					target = &part;

			if ( !target ) {

				note.add ( L"The model has no triangles to paint." );

				return false;

			}

			int32_t existing = -1;

			for ( int32_t c = 0; c < model_canvases.count ( ); c++ )
				if ( !base::compare_folded ( model_canvases [ static_cast < size_t > ( c ) ].material.get ( ), target->material.get ( ) ) )
					existing = c;

			int32_t found = model_ensure_canvas ( *target, existing >= 0 ? model_canvases [ static_cast < size_t > ( existing ) ].size : brush_canvas_size, false, note );

			if ( found < 0 )
				return false;

			assets::brush_ready ( model_canvases [ static_cast < size_t > ( found ) ] );
			model_tex_canvas = found;
			model_trace_bind ( model_mesh, model_tex_scene );
			model_tex_bound = true;
			model_tex_revision = model_mesh_revision;
			model_show_canvas ( model_canvases [ static_cast < size_t > ( found ) ] );

		}

		if ( base::same_text ( verb, L"on" ) || base::same_text ( verb, L"toggle" ) ) {

			model_tex_on = true;
			model_pencil_on = false;
			model_vpaint_on = false;
			note.add ( model_tex_object.empty ( ) ? L"Texture painting is on: drag on the model to paint " : L"Texture painting is on: drag on the object to paint " ).add ( model_canvases [ static_cast < size_t > ( model_tex_canvas ) ].material.get ( ) );
			redraw ( 2 );

			return true;

		}

		if ( base::same_text ( verb, L"stencil_image" ) ) {

			assets::paint_canvas& canvas = model_canvases [ static_cast < size_t > ( model_tex_canvas ) ];
			size_t texels = static_cast < size_t > ( canvas.size ) * static_cast < size_t > ( canvas.size );
			base::list < uint8_t > bytes;
			base::writer native;
			loader::picture picture;

			if ( at && *at )
				disk::native_path ( at, native );

			if ( !at || !*at || !disk::read_bytes_from_disk ( native.text ( ), bytes ) || !loader::decode_png ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), picture ) || picture.width < 1 || picture.height < 1 ) {

				note.add ( L"Give at as the path of a .png: white parts take paint, black parts are protected, grays in between." );

				return false;

			}

			canvas.mask.fill ( texels, 1.0f );

			for ( int32_t y = 0; y < canvas.size; y++ )
				for ( int32_t x = 0; x < canvas.size; x++ ) {

					int32_t px = base::min ( x * picture.width / canvas.size, picture.width - 1 );
					int32_t py = base::min ( y * picture.height / canvas.size, picture.height - 1 );
					const uint8_t* texel = picture.bgra.data ( ) + ( static_cast < size_t > ( py ) * static_cast < size_t > ( picture.width ) + static_cast < size_t > ( px ) ) * 4;

					canvas.mask [ static_cast < size_t > ( y ) * static_cast < size_t > ( canvas.size ) + static_cast < size_t > ( x ) ] = ( texel [ 0 ] * 0.0722f + texel [ 1 ] * 0.7152f + texel [ 2 ] * 0.2126f ) / 255.0f;

				}

			model_show_canvas ( canvas );
			note.add ( L"The stencil comes from " ).add ( at ).add ( L": white takes paint, black is protected" );

			return true;

		}
		if ( base::same_text ( verb, L"stencil_clear" ) || base::same_text ( verb, L"stencil_invert" ) ) {

			assets::paint_canvas& canvas = model_canvases [ static_cast < size_t > ( model_tex_canvas ) ];
			size_t texels = static_cast < size_t > ( canvas.size ) * static_cast < size_t > ( canvas.size );
			bool invert = base::same_text ( verb, L"stencil_invert" );

			if ( canvas.mask.size ( ) != texels )
				canvas.mask.fill ( texels, 1.0f );

			for ( float& value : canvas.mask )
				value = invert ? 1.0f - value : 1.0f;

			model_show_canvas ( canvas );
			note.add ( invert ? L"The stencil is inverted: what was protected takes paint now" : L"The stencil is cleared: every texel takes paint" );

			return true;

		}

		if ( base::same_text ( verb, L"lift" ) ) {

			model_tex_has_last = false;
			note.add ( L"Stroke ended" );

			return true;

		}

		float point [ 3 ] = { };
		int32_t given = at ? parse_floats ( at, point, 3 ) : 0;

		if ( given < 2 ) {

			note.add ( L"Give at as x y z on the model in model units, or u v from 0 to 1 to paint the texture flat." );

			return false;

		}

		assets::brush_stamp stamp;

		stamp.uv = given == 2;

		for ( int32_t k = 0; k < 3; k++ ) {

			stamp.center [ k ] = point [ k ];
			stamp.previous [ k ] = model_tex_last [ k ];

		}

		stamp.has_previous = model_tex_has_last;

		int32_t touched = tex_dab ( stamp );

		for ( int32_t k = 0; k < 3; k++ )
			model_tex_last [ k ] = point [ k ];

		model_tex_has_last = true;
		model_tex_dabs++;
		note.add ( L"Painted " ).number ( touched ).add ( L" texels with " ).add ( assets::brush_mode_names [ static_cast < int32_t > ( model_tex_brush.mode ) ] );

		return true;

	}

	note.add ( L"Paint brush ops: on, off, toggle, object (at the scene object to paint), model, set, dab, lift, stencil_clear, stencil_invert, stencil_image, modes, state." );

	return false;

}