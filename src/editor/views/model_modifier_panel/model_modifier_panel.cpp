#include "editor/views/model_modifier_panel/model_modifier_panel.h"
#include "assets/modifiers/stack/stack.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

float models::editor::draw_model_modifier_panel ( float y, float left, float right ) {

	plugin::painter& c = paint ( );
	base::writer note;

	y = section ( left, right, y, L"MODIFIERS", base::writer ( ).number ( model_modifiers.count ( ) ).add ( L" live" ).text ( ) );

	if ( model_modifiers.empty ( ) )
		y += c.paragraph ( L"Modifiers change how the model looks without changing the mesh you edit: they run live on every level of detail, in the viewport and in renders, and follow the skeleton when posed. Add one:", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 6.0f;

	int32_t remove_at = -1;

	for ( int32_t m = 0; m < model_modifiers.count ( ); m++ ) {

		assets::modifier_spec& spec = model_modifiers [ static_cast < size_t > ( m ) ];
		const assets::modifier_info& info = assets::modifier_infos [ static_cast < int32_t > ( spec.kind ) ];
		base::writer summary;

		for ( int32_t f = 0; f < assets::modifier_value_count && info.fields [ f ]; f++ )
			summary.add ( f ? L", " : L"" ).add ( info.fields [ f ] ).add ( L" " ).fixed ( spec.values [ f ], 2 );

		c.text ( info.name, render::font::SMALL, math::vec2 ( left, y + model_modifier_row * 0.5f ), spec.enabled ? ink ( tone::INK ) : ink ( tone::INK_FAINT ), render::align::LEFT, right - left - 56.0f );

		if ( icon_button ( make_id ( "model_mod_toggle", m ), math::vec2 ( right - 34.0f, y + model_modifier_row * 0.5f ), 20.0f, spec.enabled ? icons::PAUSE : icons::PLAY, 10.0f, spec.enabled ? L"Turn this modifier off" : L"Turn this modifier on" ) )
			model_mesh_modifiers ( spec.enabled ? L"disable" : L"enable", nullptr, m, nullptr, note );

		if ( icon_button ( make_id ( "model_mod_remove", m ), math::vec2 ( right - 10.0f, y + model_modifier_row * 0.5f ), 20.0f, icons::REMOVE, 10.0f, L"Remove this modifier" ) )
			remove_at = m;

		y += model_modifier_row;

		if ( summary.size ( ) )
			y += c.paragraph ( summary.text ( ), render::font::SMALL, math::vec2 ( left + 10.0f, y - 4.0f ), right - left - 10.0f, ink ( tone::INK_SOFT ) ) + 2.0f;

	}

	if ( remove_at >= 0 )
		model_mesh_modifiers ( L"remove", nullptr, remove_at, nullptr, note );

	if ( !model_modifiers.empty ( ) ) {

		if ( text_field ( make_id ( "model_mod_values" ), model_modifier_field, math::rect ( left, y + 2.0f, right - left, 24.0f ), L"New values for the last modifier, like 2", icons::PENCIL, render::font::SMALL ) && model_modifier_field.length ) {

			model_mesh_modifiers ( L"set", nullptr, model_modifiers.count ( ) - 1, model_modifier_field.text, note );
			set_field_text ( model_modifier_field, L"" );

		}

		y += 32.0f;

		uint64_t apply_id = make_id ( "model_mod_apply" );
		math::rect apply_box ( left, y, right - left, 28.0f );

		if ( button ( apply_id, apply_box, L"Apply into the model", icons::CHECK, false ) )
			model_mesh_modifiers ( L"apply", nullptr, -1, nullptr, note );

		tip ( apply_id, L"Write what the modifiers that are on make into the model's own mesh, as one undo step, and take them off the stack", apply_box );
		y += 38.0f;

	}

	float x = left;

	for ( int32_t k = 0; k < assets::modifier_kind_count; k++ ) {

		if ( assets::modifier_needs_target ( static_cast < assets::modifier_kind > ( k ) ) || k == static_cast < int32_t > ( assets::modifier_kind::ARMATURE ) )
			continue;

		const wchar_t* name = assets::modifier_infos [ k ].name;
		float chip_w = math::ceil ( chip_width ( name ) );

		if ( x + chip_w > right ) {

			x = left;
			y += 26.0f;

		}

		uint64_t id = make_id ( "model_mod_add", k );
		math::rect box ( x, y, chip_w, 22.0f );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, name, false, true ) )
			model_mesh_modifiers ( L"add", name, -1, nullptr, note );

		tip ( id, assets::modifier_infos [ k ].about, box );
		x += chip_w + 4.0f;

	}

	y += 34.0f;

	if ( !model_modifier_problem.empty ( ) )
		y += c.paragraph ( model_modifier_problem.get ( ), render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 6.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}