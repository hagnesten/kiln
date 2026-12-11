#include "editor/views/paint_layer_panel/paint_layer_panel.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

float models::editor::draw_paint_layer_panel ( float y, float left, float right ) {

	plugin::painter& c = paint ( );
	base::writer note;

	layers_follow ( );

	int32_t count = model_layer_canvas == model_tex_canvas ? model_layers.count ( ) : 0;
	int32_t elsewhere = 0;

	for ( const assets::paint_stack& parked : model_layer_parked )
		elsewhere += parked.layers.empty ( ) ? 0 : 1;

	c.fill ( math::rect ( left, y, right - left, 1.0f ), 0.0f, ink ( tone::LINE ) );
	y += 8.0f;
	c.text ( L"LAYERS", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	c.text ( base::writer ( ).number ( count ).add ( count == 1 ? L" layer" : L" layers" ).text ( ), render::font::TINY, math::vec2 ( right, y + 6.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT );
	y += 16.0f;

	if ( !count )
		y += c.paragraph ( L"Layers keep strokes apart: each one has its own paint and opacity, and the stack blends into the texture. Add one to paint on it without touching what is below. Every texture keeps its own stack.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 6.0f;

	if ( elsewhere > 0 )
		y += c.paragraph ( base::writer ( ).number ( elsewhere ).add ( elsewhere == 1 ? L" other texture has" : L" other textures have" ).add ( L" layers too; paint on them to see their stack here." ).text ( ), render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_FAINT ) ) + 6.0f;

	int32_t pick = -2;
	int32_t flip = -1;
	int32_t drop = -1;

	for ( int32_t l = count - 1; l >= -1; l-- ) {

		bool bottom = l < 0;
		const wchar_t* name = bottom ? L"Bottom texture" : model_layers [ static_cast < size_t > ( l ) ].name.get ( );
		bool shown = bottom || model_layers [ static_cast < size_t > ( l ) ].visible;
		uint64_t id = make_id ( "model_layer_row", l + 1 );
		math::rect box ( left, y, right - left - ( bottom ? 0.0f : 52.0f ), paint_layer_row - 4.0f );

		if ( !count && bottom )
			break;

		if ( gauge_chip ( id, box, shown ? name : base::writer ( ).add ( name ).add ( L" (hidden)" ).text ( ), model_layer_active == l, true ) )
			pick = l;

		tip ( id, bottom ? L"Paint straight onto the texture under every layer" : L"Paint on this layer", box );

		if ( !bottom ) {

			const assets::paint_layer& layer = model_layers [ static_cast < size_t > ( l ) ];

			c.text ( base::writer ( ).number ( math::round_int ( layer.opacity * 100.0f ) ).add ( L"%" ).text ( ), render::font::TINY, math::vec2 ( box.right ( ) - 6.0f, y + paint_layer_row * 0.5f - 2.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT );

			if ( icon_button ( make_id ( "model_layer_view", l ), math::vec2 ( right - 34.0f, y + paint_layer_row * 0.5f - 2.0f ), 20.0f, icons::VIEW, 10.0f, layer.visible ? L"Hide this layer" : L"Show this layer" ) )
				flip = l;

			if ( icon_button ( make_id ( "model_layer_remove", l ), math::vec2 ( right - 10.0f, y + paint_layer_row * 0.5f - 2.0f ), 20.0f, icons::REMOVE, 10.0f, L"Remove this layer and its paint" ) )
				drop = l;

		}

		y += paint_layer_row;

	}

	if ( pick > -2 )
		model_paint_layers ( L"pick", nullptr, pick, 0.0, note );

	if ( flip >= 0 )
		model_paint_layers ( model_layers [ static_cast < size_t > ( flip ) ].visible ? L"hide" : L"show", nullptr, flip, 0.0, note );

	if ( drop >= 0 )
		model_paint_layers ( L"remove", nullptr, drop, 0.0, note );

	float half = math::floor ( ( right - left - 6.0f ) / 2.0f );
	uint64_t add_id = make_id ( "model_layer_add" );
	uint64_t merge_id = make_id ( "model_layer_merge" );

	if ( button ( add_id, math::rect ( left, y, half, 26.0f ), L"Add layer", icons::ADD, false ) )
		model_paint_layers ( L"add", nullptr, -1, 0.0, note );

	tip ( add_id, L"Stack a new empty layer on top and paint on it", math::rect ( left, y, half, 26.0f ) );

	if ( button ( merge_id, math::rect ( left + half + 6.0f, y, half, 26.0f ), L"Merge all", icons::LAYERS, false ) && count )
		model_paint_layers ( L"merge", nullptr, -1, 0.0, note );

	tip ( merge_id, L"Flatten every layer into the texture", math::rect ( left + half + 6.0f, y, half, 26.0f ) );
	y += 34.0f;

	if ( count && model_layer_active >= 0 && model_layer_active < count ) {

		c.text ( L"opacity of the picked layer, 0 to 1", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_SOFT ) );

		if ( text_field ( make_id ( "model_layer_opacity" ), model_layer_opacity_field, math::rect ( left, y + 12.0f, right - left, 24.0f ), L"0.5", icons::PENCIL, render::font::SMALL ) && model_layer_opacity_field.length ) {

			double value = 1.0;

			if ( base::parse_real ( model_layer_opacity_field.text, value ) )
				model_paint_layers ( L"opacity", nullptr, model_layer_active, value, note );

			set_field_text ( model_layer_opacity_field, L"" );

		}

		y += 44.0f;

	}

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}