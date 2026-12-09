#include "editor/views/sim_panel/sim_panel.h"
#include "editor/views/scene_inspector/scene_inspector.h"
#include "assets/simulate/sim_table/sim_table.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void models::editor::sim_fields_fill ( scene_ref ref ) {

	for ( int32_t k = 0; k < assets::sim_value_count; k++ ) {

		base::writer text;

		if ( ref.kind == scene_kind::OBJECT )
			vector_text ( &model_objects [ static_cast < size_t > ( ref.index ) ].sim.values [ k ], 1, text );
		else if ( ref.kind == scene_kind::EMPTY && k < 2 ) {

			const assets::sim_field& field = model_empties [ static_cast < size_t > ( ref.index ) ].field;

			vector_text ( k == 0 ? &field.strength : &field.falloff, 1, text );

		}

		set_field_text ( model_sim_fields [ k ], text.text ( ) );

	}

	model_sim_fields_for = ref;
	model_sim_fields_revision = model_scene_revision;

}

float models::editor::draw_sim_panel ( math::rect area, float y, scene_ref ref ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	bool object = ref.kind == scene_kind::OBJECT;
	const wchar_t* name = scene_name_of ( ref );
	bool editing_field = false;
	base::writer note;

	for ( const plugin::field& value : model_sim_fields )
		editing_field = editing_field || focused ( value );

	if ( model_sim_fields_for.kind != ref.kind || model_sim_fields_for.index != ref.index || ( model_sim_fields_revision != model_scene_revision && !editing_field ) )
		sim_fields_fill ( ref );

	c.fill ( math::rect ( left, y, right - left, 1.0f ), 0.0f, ink ( tone::LINE ) );
	y += 8.0f;
	c.text ( object ? L"SIMULATION" : L"FORCE FIELD", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );

	base::writer status;

	if ( model_sim_frames > 0 )
		status.add ( L"Frame " ).number ( model_sim_frame ).add ( L" of " ).number ( model_sim_frames );
	else
		status.add ( L"Not baked" );

	c.text ( status.text ( ), render::font::SMALL, math::vec2 ( right, y + 6.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT );
	y += 16.0f;

	int32_t current = object ? static_cast < int32_t > ( model_objects [ static_cast < size_t > ( ref.index ) ].sim.kind ) : static_cast < int32_t > ( model_empties [ static_cast < size_t > ( ref.index ) ].field.kind );
	int32_t kinds = object ? assets::sim_kind_count : 5;
	float x = left;

	for ( int32_t k = 0; k < kinds; k++ ) {

		const wchar_t* label = object ? assets::sim_infos [ k ].name : assets::field_names [ k ];
		float chip_w = math::ceil ( chip_width ( label ) );
		uint64_t id = make_id ( object ? "model_sim_kind" : "model_field_kind", k );

		if ( x + chip_w > right && x > left ) {

			x = left;
			y += sim_chip + 4.0f;

		}

		c.outline ( math::rect ( x, y, chip_w, sim_chip ), metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, math::rect ( x, y, chip_w, sim_chip ), label, k == current, true ) && k != current )
			model_simulate ( object ? L"set" : L"field", name, label, nullptr, -1, note );

		tip ( id, object ? assets::sim_infos [ k ].about : L"Force fields push every simulation; the empty's z axis sets the direction.", math::rect ( x, y, chip_w, sim_chip ) );
		x += chip_w + 4.0f;

	}

	y += sim_chip + 8.0f;

	if ( current == 0 ) {

		y += c.paragraph ( object ? L"Pick a kind above to simulate this object, then Bake. Rigid bodies fall and bounce, passive objects get in the way, cloth drapes, particles and hair grow from the surface, fluid pours and smoke rises." : L"Pick a kind above to turn this empty into a force that pushes particles, cloth, hair, fluid, smoke and rigid bodies.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_FAINT ) ) + 8.0f;

	} else {

		const wchar_t* field_labels [ 2 ] = { L"strength", L"falloff" };
		const wchar_t* const* labels = object ? assets::sim_infos [ current ].fields : field_labels;
		int32_t count = object ? assets::sim_value_count : 2;
		float column = math::floor ( ( right - left - 8.0f ) * 0.5f );
		int32_t shown = 0;

		if ( object )
			y += c.paragraph ( assets::sim_infos [ current ].about, render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_FAINT ) ) + 6.0f;

		for ( int32_t k = 0; k < count; k++ ) {

			if ( !labels [ k ] )
				continue;

			float fx = left + ( shown % 2 ) * ( column + 8.0f );

			c.text ( labels [ k ], render::font::TINY, math::vec2 ( fx, y + 6.0f ), ink ( tone::INK_SOFT ) );

			if ( text_field ( make_id ( "model_sim_value", k ), model_sim_fields [ k ], math::rect ( fx, y + 12.0f, column, scene_field_height ), L"a number", 0, render::font::SMALL ) ) {

				base::writer values;

				for ( int32_t j = 0; j < count; j++ )
					values.add ( j ? L" " : L"" ).add ( model_sim_fields [ j ].length ? model_sim_fields [ j ].text : L"0" );

				model_simulate ( object ? L"set" : L"field", name, nullptr, values.text ( ), -1, note );

			}

			shown++;

			if ( shown % 2 == 0 )
				y += scene_field_height + 16.0f;

		}

		if ( shown % 2 )
			y += scene_field_height + 16.0f;

	}

	float bw = math::floor ( ( right - left - 8.0f ) / 3.0f );

	if ( button ( make_id ( "model_sim_bake" ), math::rect ( left, y, bw, sim_button ), L"Bake", icons::REFRESH, model_sim_frames == 0 && current != 0 ) )
		model_simulate ( L"bake", nullptr, nullptr, nullptr, -1, note );

	if ( button ( make_id ( "model_sim_play" ), math::rect ( left + bw + 4.0f, y, bw, sim_button ), model_sim_playing ? L"Stop" : L"Play", model_sim_playing ? icons::PAUSE : icons::PLAY, false ) )
		model_simulate ( model_sim_playing ? L"stop" : L"play", nullptr, nullptr, nullptr, -1, note );

	if ( button ( make_id ( "model_sim_clear" ), math::rect ( left + ( bw + 4.0f ) * 2.0f, y, right - left - ( bw + 4.0f ) * 2.0f, sim_button ), L"Clear", icons::CLOSE, false ) )
		model_simulate ( L"clear", nullptr, nullptr, nullptr, -1, note );

	y += sim_button + 10.0f;

	if ( note.size ( ) ) {

		model_save_note = base::text ( note.text ( ) );
		sim_fields_fill ( ref );

	}

	return y;

}