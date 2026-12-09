#include "editor/tools/paint_layer_ops/paint_layer_ops.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void models::editor::layers_composite ( ) {

	if ( model_tex_canvas < 0 || model_tex_canvas >= model_canvases.count ( ) )
		return;

	assets::paint_canvas& canvas = model_canvases [ static_cast < size_t > ( model_tex_canvas ) ];

	if ( !model_layers.empty ( ) && model_layer_bottom.size ( ) == canvas.color.size ( ) )
		assets::composite_layers ( model_layer_bottom, model_layers, canvas.color );

	model_show_canvas ( canvas );

}

int32_t models::editor::tex_dab ( const assets::brush_stamp& stamp ) {

	if ( model_tex_canvas < 0 || model_tex_canvas >= model_canvases.count ( ) )
		return 0;

	assets::paint_canvas& canvas = model_canvases [ static_cast < size_t > ( model_tex_canvas ) ];

	if ( model_layer_canvas != model_tex_canvas || model_layers.empty ( ) || model_tex_brush.mode == assets::brush_mode::STENCIL ) {

		int32_t touched = assets::paint_dab ( canvas, model_tex_brush, stamp );

		if ( touched > 0 )
			model_show_canvas ( canvas );

		return touched;

	}

	int32_t touched = 0;

	if ( model_layer_active >= 0 && model_layer_active < model_layers.count ( ) ) {

		assets::paint_layer& layer = model_layers [ static_cast < size_t > ( model_layer_active ) ];

		touched = assets::paint_dab ( canvas, model_tex_brush, stamp, &layer.rgb, &layer.alpha );

	} else
		touched = assets::paint_dab ( canvas, model_tex_brush, stamp, &model_layer_bottom, nullptr );

	if ( touched > 0 )
		layers_composite ( );

	return touched;

}

bool models::editor::model_paint_layers ( const wchar_t* op, const wchar_t* name, int32_t index, double value, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";

	if ( model_tex_canvas < 0 || model_tex_canvas >= model_canvases.count ( ) ) {

		note.add ( L"Turn texture painting on first (UV > Texture paint): layers stack on the texture being painted." );

		return false;

	}

	assets::paint_canvas& canvas = model_canvases [ static_cast < size_t > ( model_tex_canvas ) ];
	size_t texels = static_cast < size_t > ( canvas.size ) * static_cast < size_t > ( canvas.size );

	if ( model_layer_canvas != model_tex_canvas ) {

		model_layers.clear ( );
		model_layer_bottom.clear ( );
		model_layer_active = -1;
		model_layer_canvas = model_tex_canvas;

	}

	auto changed = [ & ] ( ) {

		layers_composite ( );
		model_canvas_ref_revision = -1;
		model_scene_resync ( );
		redraw ( 2 );

		return true;

	};

	if ( base::same_text ( verb, L"list" ) ) {

		note.add ( L"Paint layers on " ).add ( canvas.material.get ( ) ).add ( L": " ).number ( model_layers.count ( ) ).add ( model_layer_active < 0 ? L"; painting the bottom" : L"" );

		for ( int32_t l = model_layers.count ( ) - 1; l >= 0; l-- ) {

			const assets::paint_layer& layer = model_layers [ static_cast < size_t > ( l ) ];

			note.add ( L"\n" ).number ( l ).add ( L" " ).add ( layer.name.get ( ) ).add ( L", opacity " ).fixed ( layer.opacity, 2 ).add ( layer.visible ? L"" : L", hidden" ).add ( l == model_layer_active ? L", painting" : L"" );

		}

		return true;

	}

	if ( base::same_text ( verb, L"add" ) ) {

		if ( model_layers.count ( ) >= assets::paint_layer_limit ) {

			note.add ( L"A texture keeps at most 16 paint layers." );

			return false;

		}

		if ( model_layers.empty ( ) )
			model_layer_bottom = canvas.color;

		assets::paint_layer& layer = model_layers.emplace ( );

		layer.name = base::text ( name && *name ? name : base::writer ( ).add ( L"Layer " ).number ( model_layers.count ( ) ).text ( ) );
		layer.rgb.fill ( texels * 3, 0.0f );
		layer.alpha.fill ( texels, 0.0f );
		model_layer_active = model_layers.count ( ) - 1;
		note.add ( L"Added paint layer " ).add ( layer.name.get ( ) ).add ( L"; the brush paints on it now" );

		return changed ( );

	}

	if ( base::same_text ( verb, L"merge" ) ) {

		if ( model_layers.empty ( ) ) {

			note.add ( L"There are no layers to merge." );

			return false;

		}

		layers_composite ( );
		model_layers.clear ( );
		model_layer_bottom.clear ( );
		model_layer_active = -1;
		note.add ( L"Merged every layer into the texture" );

		return changed ( );

	}

	if ( base::same_text ( verb, L"pick" ) ) {

		if ( index < -1 || index >= model_layers.count ( ) ) {

			note.add ( L"Pick a layer number from list, or -1 for the bottom." );

			return false;

		}

		model_layer_active = index;
		note.add ( index < 0 ? L"The brush paints the bottom" : L"The brush paints layer " ).add ( index < 0 ? L"" : model_layers [ static_cast < size_t > ( index ) ].name.get ( ) );
		redraw ( 2 );

		return true;

	}

	if ( index < 0 )
		index = model_layer_active;

	if ( index < 0 || index >= model_layers.count ( ) ) {

		note.add ( L"Give a layer number from list." );

		return false;

	}

	assets::paint_layer& layer = model_layers [ static_cast < size_t > ( index ) ];

	if ( base::same_text ( verb, L"opacity" ) ) {

		layer.opacity = static_cast < float > ( base::max ( 0.0, base::min ( value, 1.0 ) ) );
		note.add ( L"Layer " ).add ( layer.name.get ( ) ).add ( L" opacity " ).fixed ( layer.opacity, 2 );

		return changed ( );

	}

	if ( base::same_text ( verb, L"show" ) || base::same_text ( verb, L"hide" ) ) {

		layer.visible = base::same_text ( verb, L"show" );
		note.add ( L"Layer " ).add ( layer.name.get ( ) ).add ( layer.visible ? L" shows" : L" is hidden" );

		return changed ( );

	}

	if ( base::same_text ( verb, L"remove" ) ) {

		note.add ( L"Removed layer " ).add ( layer.name.get ( ) );
		model_layers.remove_at ( static_cast < size_t > ( index ) );
		model_layer_active = base::min ( model_layer_active, model_layers.count ( ) - 1 );

		if ( model_layers.empty ( ) ) {

			canvas.color = model_layer_bottom;
			model_layer_bottom.clear ( );
			model_layer_active = -1;

		}

		return changed ( );

	}

	note.add ( L"Paint layer ops: list, add, pick, opacity, show, hide, remove, merge." );

	return false;

}