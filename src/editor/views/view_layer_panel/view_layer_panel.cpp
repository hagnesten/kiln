#include "editor/views/view_layer_panel/view_layer_panel.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

float models::editor::draw_view_layer_panel ( math::rect area, float y, int32_t object ) {

	const scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	float half = math::floor ( ( right - left - 6.0f ) * 0.5f );
	base::writer note;

	c.text ( L"VIEW LAYERS", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	y += 16.0f;
	y += c.paragraph ( L"A view layer hides chosen collections. Switch layers to see parts of the scene on their own, and render every layer to its own file.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 6.0f;

	float x = left;

	for ( int32_t k = -1; k < model_view_layers.count ( ); k++ ) {

		const wchar_t* label = k < 0 ? L"all" : model_view_layers [ static_cast < size_t > ( k ) ].name.get ( );
		float chip_w = math::ceil ( chip_width ( label ) );
		uint64_t id = make_id ( "model_view_layer_chip", k + 1 );

		if ( x + chip_w > right && x > left ) {

			x = left;
			y += view_layer_chip + 4.0f;

		}

		math::rect box ( x, y, chip_w, view_layer_chip );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, label, model_view_layer_on == k, true ) )
			model_view_layer ( L"use", k < 0 ? L"all" : label, nullptr, note );

		x += chip_w + 4.0f;

	}

	y += view_layer_chip + 8.0f;

	uint64_t add_id = make_id ( "model_view_layer_add" );
	uint64_t render_id = make_id ( "model_view_layer_render" );
	math::rect add_box ( left, y, half, view_layer_button_height );
	math::rect render_box ( left + half + 6.0f, y, right - left - half - 6.0f, view_layer_button_height );

	if ( button ( add_id, add_box, L"New layer", icons::ADD, false ) )
		model_view_layer ( L"add", nullptr, nullptr, note );

	if ( button ( render_id, render_box, L"Render layers", icons::PICTURE, false ) )
		model_render_layers ( nullptr, nullptr, note );

	tip ( add_id, L"Add a view layer that starts with every collection showing", add_box );
	tip ( render_id, L"Render each view layer to the render panel's output file with the layer's name added", render_box );
	y += view_layer_button_height + 8.0f;

	if ( model_view_layer_on >= 0 && model_view_layer_on < model_view_layers.count ( ) && !item.links.collection.empty ( ) ) {

		const scene_view_layer& layer = model_view_layers [ static_cast < size_t > ( model_view_layer_on ) ];
		bool hidden = view_layer_excludes ( layer, item.links.collection.get ( ) );
		base::writer label;
		uint64_t id = make_id ( "model_view_layer_toggle" );
		math::rect box ( left, y, right - left, view_layer_button_height );

		label.add ( hidden ? L"Show " : L"Hide " ).add ( item.links.collection.get ( ) ).add ( L" in " ).add ( layer.name.get ( ) );

		if ( button ( id, box, label.text ( ), hidden ? icons::VIEW : icons::CANCEL, false ) )
			model_view_layer ( hidden ? L"include" : L"exclude", layer.name.get ( ), item.links.collection.get ( ), note );

		tip ( id, L"Hide or show this object's whole collection in the current view layer", box );
		y += view_layer_button_height + 8.0f;

	} else if ( item.links.collection.empty ( ) ) {

		y += c.paragraph ( L"Put this object in a collection to hide it with a view layer.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_FAINT ) ) + 8.0f;

	}

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}