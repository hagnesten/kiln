#include "editor/views/sound_panel/sound_panel.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

float models::editor::draw_sound_panel ( math::rect area, float y ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	base::writer note;

	c.fill ( math::rect ( left, y, right - left, 1.0f ), 0.0f, ink ( tone::LINE ) );
	y += 10.0f;
	c.text ( L"TIMELINE SOUND", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	y += 16.0f;

	if ( !model_sound.loaded ) {

		y += c.paragraph ( L"A .wav, .mp3 or game .vsnd_c that plays with the scene animation, scrubs with the ruler and goes into .mp4 renders.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 8.0f;

		float load_w = 72.0f;
		model_sound_fields [ 0 ].browse = plugin::browse_file;
		model_sound_fields [ 0 ].browse_types = L"*.wav";

		bool entered = text_field ( make_id ( "model_sound_path" ), model_sound_fields [ 0 ], math::rect ( left, y, right - left - load_w - 6.0f, sound_field_height ), L"sound file path", icons::VOLUME, render::font::SMALL );
		uint64_t load_id = make_id ( "model_sound_load" );

		if ( ( button ( load_id, math::rect ( right - load_w, y, load_w, sound_field_height ), L"Load", icons::IMPORT, false ) || entered ) && model_sound_fields [ 0 ].length )
			model_timeline_sound ( L"load", model_sound_fields [ 0 ].text, -1e30, 1.0, note );

		tip ( load_id, L"Put the sound on the timeline, starting at the first frame", math::rect ( right - load_w, y, load_w, sound_field_height ) );
		y += sound_field_height + 12.0f;

	} else {

		base::writer info;

		model_timeline_sound ( L"state", nullptr, -1e30, 1.0, info );
		y += c.paragraph ( info.text ( ), render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 8.0f;

		float half = math::floor ( ( right - left - 6.0f ) / 2.0f );
		float shown [ 2 ] = { model_sound.start, model_sound.volume };

		if ( model_sound_synced [ 0 ] != shown [ 0 ] || model_sound_synced [ 1 ] != shown [ 1 ] ) {

			set_field_text ( model_sound_fields [ 1 ], base::writer ( ).fixed ( model_sound.start, 0 ).text ( ) );
			set_field_text ( model_sound_fields [ 2 ], base::writer ( ).fixed ( model_sound.volume, 2 ).text ( ) );
			model_sound_synced [ 0 ] = shown [ 0 ];
			model_sound_synced [ 1 ] = shown [ 1 ];

		}

		c.text ( L"start frame", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_SOFT ) );
		c.text ( L"volume", render::font::TINY, math::vec2 ( left + half + 6.0f, y + 6.0f ), ink ( tone::INK_SOFT ) );

		double value = 0.0;

		if ( text_field ( make_id ( "model_sound_start" ), model_sound_fields [ 1 ], math::rect ( left, y + 12.0f, half, sound_field_height ), L"0", 0, render::font::SMALL ) && base::parse_real ( model_sound_fields [ 1 ].text, value ) )
			model_timeline_sound ( L"start", nullptr, value, 1.0, note );

		if ( text_field ( make_id ( "model_sound_volume" ), model_sound_fields [ 2 ], math::rect ( left + half + 6.0f, y + 12.0f, half, sound_field_height ), L"1", 0, render::font::SMALL ) && base::parse_real ( model_sound_fields [ 2 ].text, value ) )
			model_timeline_sound ( L"volume", nullptr, -1e30, value, note );

		y += 44.0f;

		uint64_t mute_id = make_id ( "model_sound_mute" );
		uint64_t clear_id = make_id ( "model_sound_clear" );

		if ( button ( mute_id, math::rect ( left, y, half, 26.0f ), model_sound.muted ? L"Unmute" : L"Mute", icons::VOLUME, false ) )
			model_timeline_sound ( model_sound.muted ? L"unmute" : L"mute", nullptr, -1e30, 1.0, note );

		tip ( mute_id, L"Silence the sound in playback and renders without removing it", math::rect ( left, y, half, 26.0f ) );

		if ( button ( clear_id, math::rect ( left + half + 6.0f, y, half, 26.0f ), L"Remove", icons::REMOVE, false ) )
			model_timeline_sound ( L"clear", nullptr, -1e30, 1.0, note );

		tip ( clear_id, L"Take the sound off the timeline", math::rect ( left + half + 6.0f, y, half, 26.0f ) );
		y += 36.0f;

	}

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}