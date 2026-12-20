#include "editor/views/sequencer_view/sequencer_view.h"
#include "editor/tools/sequencer_ops/sequencer_ops.h"
#include "editor/views/skeleton/skeleton.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void models::editor::draw_sequencer_view ( math::rect area ) {

	plugin::painter& c = paint ( );
	assets::seq_project& project = model_seq;
	base::writer note;
	float left = area.x + 10.0f;
	int32_t total = base::max ( assets::seq_length ( project ), project.fps * 4 );

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.push_clip ( area );
	c.text ( L"SEQUENCER", render::font::TINY, math::vec2 ( left, area.y + sequencer_header * 0.5f ), ink ( tone::INK_FAINT ) );

	const wchar_t* adds [ 6 ] = { L"Add color", L"Image", L"Sequence", L"Sound", L"Text", L"Video" };
	const wchar_t* add_kinds [ 6 ] = { L"color", L"image", L"sequence", L"sound", L"text", L"video" };
	const wchar_t* add_tips [ 6 ] = { L"Add a plain color strip at the playhead, on the lowest free channel", L"Add the picture at the path in the field as a strip", L"Add numbered pictures as a strip; # in the path marks the frame digits, like shot_####.png", L"Add the .wav at the path in the field as sound; it plays in rendered .mp4 files", L"Add a title: the words typed in the field, centered over the picture; pick a TrueType font for it in the side column", L"Add the frames of the .avi or .mp4 at the path in the field as a strip" };
	float x = left + 86.0f;

	for ( int32_t a = 0; a < 6; a++ ) {

		float chip_w = math::ceil ( chip_width ( adds [ a ] ) );
		uint64_t id = make_id ( "seq_add", a );
		math::rect box ( x, area.y + 6.0f, chip_w, sequencer_header - 12.0f );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, adds [ a ], false, true ) ) {

			int32_t free_channel = 0;

			for ( const assets::seq_strip& strip : project.strips )
				if ( model_seq_frame >= strip.start && model_seq_frame < strip.start + strip.length )
					free_channel = base::max ( free_channel, strip.channel + 1 );

			model_sequencer ( L"add", add_kinds [ a ], model_seq_fields [ 5 ].length ? model_seq_fields [ 5 ].text : nullptr, -1, free_channel, model_seq_frame, project.fps * 2, a == 0 ? L"334466" : nullptr, note );

		}

		tip ( id, add_tips [ a ], box );
		x += chip_w + 4.0f;

	}

	bool wrapped = area.right ( ) - x - 150.0f < 160.0f;
	float row_y = wrapped ? area.y + sequencer_header - 4.0f : area.y + 6.0f;

	if ( wrapped )
		x = left + 86.0f;

	float path_w = base::min ( 320.0f, area.right ( ) - x - 140.0f );

	model_seq_fields [ 5 ].browse = plugin::browse_save;
	model_seq_fields [ 5 ].browse_types = L"*.png;*.wav;*.avi;*.mp4";
	text_field ( make_id ( "seq_path" ), model_seq_fields [ 5 ], math::rect ( x + 4.0f, row_y, path_w, sequencer_header - 12.0f ), L"File, title words, or render path", icons::FOLDER, render::font::SMALL );
	x += path_w + 10.0f;

	math::rect render_box ( x, row_y, 90.0f, sequencer_header - 12.0f );

	if ( button ( make_id ( "seq_render" ), render_box, L"Render", icons::PLAY, false ) )
		model_sequencer ( L"render", nullptr, model_seq_fields [ 5 ].length ? model_seq_fields [ 5 ].text : nullptr, -1, 0, 0, 0, nullptr, note );

	tip ( make_id ( "seq_render" ), L"Write the whole sequence to the path in the field: an .mp4 video, or numbered .png pictures", render_box );
	if ( icon_button ( make_id ( "seq_close" ), math::vec2 ( area.right ( ) - 18.0f, area.y + sequencer_header * 0.5f ), 22.0f, icons::CLOSE, 10.0f, L"Close the sequencer" ) )
		model_seq_open = false;

	float body_y = area.y + sequencer_header + ( wrapped ? sequencer_header - 10.0f : 0.0f );
	float body_h = area.bottom ( ) - body_y;
	float side_w = base::min ( sequencer_side, base::max ( area.w * 0.3f, base::min ( sequencer_side_least, area.w * 0.45f ) ) );
	float preview_h = base::min ( body_h - 34.0f, ( area.w - side_w ) * 0.25f * 9.0f / 16.0f );
	float preview_w = math::floor ( preview_h * 16.0f / 9.0f );
	math::rect preview ( area.x + 10.0f, body_y + 6.0f, preview_w, preview_h );
	math::rect lanes ( preview.right ( ) + 10.0f, body_y, area.w - side_w - preview_w - 20.0f, body_h );
	math::rect side ( area.right ( ) - side_w, body_y, side_w, body_h );

	int32_t key = model_seq_revision * 100000 + model_seq_frame;

	if ( key != model_seq_preview_key ) {

		assets::seq_project small = project;

		small.width = seq_preview_width;
		small.height = seq_preview_height;
		assets::seq_frame ( small, model_seq_frame, seq_fetch_image, this, model_seq_preview, seq_fetch_font_file );
		model_seq_preview_key = key;

	}

	c.fill ( preview, 0.0f, render::color ( 0.0f, 0.0f, 0.0f, 1.0f ) );

	float cell_w = preview.w / static_cast < float > ( seq_preview_width );
	float cell_h = preview.h / static_cast < float > ( seq_preview_height );

	for ( int32_t py = 0; py < seq_preview_height && model_seq_preview.count ( ) == seq_preview_width * seq_preview_height * 3; py++ )
		for ( int32_t px = 0; px < seq_preview_width; px++ ) {

			const float* rgb = model_seq_preview.data ( ) + ( static_cast < size_t > ( py ) * seq_preview_width + static_cast < size_t > ( px ) ) * 3;

			if ( rgb [ 0 ] + rgb [ 1 ] + rgb [ 2 ] <= 0.0f )
				continue;

			c.fill ( math::rect ( math::floor ( preview.x + px * cell_w ), math::floor ( preview.y + py * cell_h ), math::ceil ( cell_w ) + 0.5f, math::ceil ( cell_h ) + 0.5f ), 0.0f, render::color ( rgb [ 0 ], rgb [ 1 ], rgb [ 2 ], 1.0f ) );

		}

	c.outline ( preview, 0.0f, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );
	c.text ( base::writer ( ).add ( L"Frame " ).number ( model_seq_frame ).add ( L" of " ).number ( assets::seq_length ( project ) ).text ( ), render::font::TINY, math::vec2 ( preview.x, preview.bottom ( ) + 10.0f ), ink ( tone::INK_SOFT ), render::align::LEFT, preview.w );
	c.text ( base::writer ( ).number ( project.width ).add ( L"\x00D7" ).number ( project.height ).add ( L", " ).number ( project.fps ).add ( L" fps" ).text ( ), render::font::TINY, math::vec2 ( preview.x, preview.bottom ( ) + 24.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, preview.w );

	float row_h = math::floor ( ( lanes.h - sequencer_ruler - 6.0f ) / static_cast < float > ( assets::seq_channel_count ) );
	float frame_w = lanes.w / static_cast < float > ( total );
	math::rect ruler ( lanes.x, lanes.y, lanes.w, sequencer_ruler );
	int32_t step = base::max ( 1, static_cast < int32_t > ( math::ceil ( 50.0f / base::max ( frame_w, 0.01f ) / static_cast < float > ( project.fps ) ) ) ) * project.fps;

	c.fill ( ruler, 0.0f, ink ( tone::RAISED ) );

	for ( int32_t f = 0; f <= total; f += step ) {

		float fx = math::floor ( lanes.x + static_cast < float > ( f ) * frame_w );

		c.fill ( math::rect ( fx, ruler.y, 1.0f, ruler.h ), 0.0f, ink ( tone::LINE ) );
		c.text ( base::writer ( ).number ( f / project.fps ).add ( L"s" ).text ( ), render::font::TINY, math::vec2 ( fx + 3.0f, ruler.center ( ).y ), ink ( tone::INK_FAINT ) );

	}

	for ( int32_t ch = 0; ch < assets::seq_channel_count; ch++ ) {

		math::rect row ( lanes.x, lanes.y + sequencer_ruler + static_cast < float > ( assets::seq_channel_count - 1 - ch ) * row_h, lanes.w, row_h - 1.0f );

		c.fill ( row, 0.0f, ch % 2 ? ink ( tone::SUNKEN ) : ink ( tone::BASE ) );

	}

	int32_t hit = -1;

	for ( int32_t s = 0; s < project.strips.count ( ); s++ ) {

		const assets::seq_strip& strip = project.strips [ static_cast < size_t > ( s ) ];
		math::rect box ( math::floor ( lanes.x + static_cast < float > ( strip.start ) * frame_w ), lanes.y + sequencer_ruler + static_cast < float > ( assets::seq_channel_count - 1 - strip.channel ) * row_h + 2.0f, math::floor ( base::max ( static_cast < float > ( strip.length ) * frame_w, 6.0f ) ), row_h - 5.0f );
		render::color fill = strip.kind == assets::strip_kind::COLOR ? render::color ( strip.color [ 0 ], strip.color [ 1 ], strip.color [ 2 ], 1.0f ) : strip.kind == assets::strip_kind::IMAGE ? ink ( tone::ACCENT_SOFT ) : strip.kind == assets::strip_kind::SOUND ? render::color ( 0.22f, 0.45f, 0.36f, 1.0f ) : ink ( tone::SELECT );

		c.outline ( box, metric::radius, strip.muted ? fill.fade ( 0.35f ) : fill, model_seq_pick == s ? 2.0f : 1.0f, model_seq_pick == s ? ink ( tone::ACCENT ) : ink ( tone::LINE_STRONG ) );

		if ( strip.fade_in > 0 )
			c.line ( math::vec2 ( box.x, box.bottom ( ) ), math::vec2 ( box.x + static_cast < float > ( strip.fade_in ) * frame_w, box.y ), 1.0f, ink ( tone::INK_SOFT ) );

		if ( strip.fade_out > 0 )
			c.line ( math::vec2 ( box.right ( ) - static_cast < float > ( strip.fade_out ) * frame_w, box.y ), math::vec2 ( box.right ( ), box.bottom ( ) ), 1.0f, ink ( tone::INK_SOFT ) );

		const wchar_t* label = strip.path.empty ( ) ? assets::strip_kind_names [ static_cast < int32_t > ( strip.kind ) ] : strip.path.get ( );

		for ( const wchar_t* at = label; *at; at++ )
			if ( *at == L'/' || *at == L'\\' )
				label = at + 1;

		c.name_text ( label, render::font::TINY, math::vec2 ( box.x + 6.0f, box.center ( ).y ), strip.kind == assets::strip_kind::COLOR ? render::color ( 1.0f, 1.0f, 1.0f, 0.9f ) : ink ( tone::INK ), box.w - 10.0f );

		if ( box.contains ( mouse ) )
			hit = s;

	}

	float head_x = math::floor ( lanes.x + static_cast < float > ( model_seq_frame ) * frame_w );

	c.fill ( math::rect ( head_x, lanes.y, 1.0f, lanes.h ), 0.0f, ink ( tone::ACCENT ) );

	if ( press_event && ruler.contains ( mouse ) ) {

		model_seq_frame = base::max ( 0, static_cast < int32_t > ( ( mouse.x - lanes.x ) / frame_w ) );
		model_seq_drag = -2;

	} else if ( press_event && hit >= 0 ) {

		const assets::seq_strip& strip = project.strips [ static_cast < size_t > ( hit ) ];

		model_seq_pick = hit;
		model_seq_drag = hit;
		model_seq_grab [ 0 ] = mouse.x - ( lanes.x + static_cast < float > ( strip.start ) * frame_w );
		model_seq_grab [ 1 ] = 0.0f;
		model_seq_fields_for = -2;

	} else if ( mouse_down && model_seq_drag == -2 ) {

		model_seq_frame = base::max ( 0, static_cast < int32_t > ( ( mouse.x - lanes.x ) / frame_w ) );
		redraw ( 2 );

	} else if ( mouse_down && model_seq_drag >= 0 && model_seq_drag < project.strips.count ( ) ) {

		assets::seq_strip& strip = project.strips [ static_cast < size_t > ( model_seq_drag ) ];
		int32_t start = base::max ( 0, static_cast < int32_t > ( math::round ( ( mouse.x - model_seq_grab [ 0 ] - lanes.x ) / frame_w ) ) );
		int32_t channel = base::max ( 0, base::min ( assets::seq_channel_count - 1, assets::seq_channel_count - 1 - static_cast < int32_t > ( ( mouse.y - lanes.y - sequencer_ruler ) / row_h ) ) );

		if ( start != strip.start || channel != strip.channel ) {

			strip.start = start;
			strip.channel = channel;
			model_seq_revision++;

		}

		redraw ( 2 );

	} else if ( !mouse_down )
		model_seq_drag = -1;

	c.fill ( side, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( side.x, side.y, 1.0f, side.h ), 0.0f, ink ( tone::LINE ) );

	uint64_t side_id = make_id ( "seq_side_scroll" );

	scroll_region ( side_id, side );
	seq_side_scroll.target = base::max ( seq_side_scroll.target - take_wheel ( side_id ) * 40.0f, 0.0f );
	seq_side_scroll.offset += ( seq_side_scroll.target - seq_side_scroll.offset ) * 0.35f;
	c.push_clip ( side );

	float sx = side.x + 12.0f;
	float sy = side.y + 10.0f - seq_side_scroll.offset;
	float sw = side.w - 24.0f;

	if ( model_seq_pick < 0 || model_seq_pick >= project.strips.count ( ) ) {

		sy += c.paragraph ( L"Add strips with the buttons above: colors, single pictures or numbered picture sequences such as rendered frames. Drag a strip to move it in time or to another channel; higher channels cover lower ones. Click the ruler to scrub. Render writes an .mp4 or numbered .png frames.", render::font::SMALL, math::vec2 ( sx, sy ), sw, ink ( tone::INK_SOFT ) );

	} else {

		assets::seq_strip& strip = project.strips [ static_cast < size_t > ( model_seq_pick ) ];
		const wchar_t* captions [ 5 ] = { L"opacity", L"fade in", L"fade out", L"length", L"offset" };

		if ( model_seq_fields_for != model_seq_pick ) {

			set_field_text ( model_seq_fields [ 0 ], base::writer ( ).fixed ( strip.opacity, 2 ).text ( ) );
			set_field_text ( model_seq_fields [ 1 ], base::writer ( ).number ( strip.fade_in ).text ( ) );
			set_field_text ( model_seq_fields [ 2 ], base::writer ( ).number ( strip.fade_out ).text ( ) );
			set_field_text ( model_seq_fields [ 3 ], base::writer ( ).number ( strip.length ).text ( ) );
			set_field_text ( model_seq_fields [ 4 ], base::writer ( ).number ( strip.offset ).text ( ) );
			set_field_text ( model_seq_place, base::writer ( ).fixed ( strip.place [ 0 ], 2 ).add ( L" " ).fixed ( strip.place [ 1 ], 2 ).add ( L" " ).fixed ( strip.scale, 2 ).text ( ) );
			set_field_text ( model_seq_turn, base::writer ( ).fixed ( strip.turn, 1 ).text ( ) );
			set_field_text ( model_seq_crop, base::writer ( ).fixed ( strip.crop [ 0 ], 2 ).add ( L" " ).fixed ( strip.crop [ 1 ], 2 ).add ( L" " ).fixed ( strip.crop [ 2 ], 2 ).add ( L" " ).fixed ( strip.crop [ 3 ], 2 ).text ( ) );
			set_field_text ( model_seq_font, strip.font.get ( ) ? strip.font.get ( ) : L"" );
			set_field_text ( model_seq_size, base::writer ( ).fixed ( strip.text_size > 0.0f ? strip.text_size : assets::seq_text_size_default, 1 ).text ( ) );
			set_field_text ( model_seq_volume, base::writer ( ).fixed ( strip.volume, 2 ).text ( ) );
			model_seq_fields_for = model_seq_pick;

		}

		c.text ( base::writer ( ).add ( L"Strip " ).number ( model_seq_pick ).add ( L", " ).add ( assets::strip_kind_names [ static_cast < int32_t > ( strip.kind ) ] ).add ( L", channel " ).number ( strip.channel + 1 ).text ( ), render::font::UI_STRONG, math::vec2 ( sx, sy + 8.0f ), ink ( tone::INK ), render::align::LEFT, sw );
		sy += 22.0f;

		bool entered = false;

		for ( int32_t f = 0; f < 5; f++ ) {

			float fx = sx + static_cast < float > ( f % 2 ) * ( sw * 0.5f + 3.0f );
			float fy = sy + static_cast < float > ( f / 2 ) * 40.0f;

			c.text ( captions [ f ], render::font::TINY, math::vec2 ( fx, fy + 6.0f ), ink ( tone::INK_SOFT ) );
			entered = text_field ( make_id ( "seq_field", f ), model_seq_fields [ f ], math::rect ( fx, fy + 12.0f, sw * 0.5f - 3.0f, 24.0f ), L"0", 0, render::font::SMALL ) || entered;

		}

		c.text ( L"place x y, scale", render::font::TINY, math::vec2 ( sx + sw * 0.5f + 3.0f, sy + 86.0f ), ink ( tone::INK_SOFT ) );

		if ( text_field ( make_id ( "seq_place" ), model_seq_place, math::rect ( sx + sw * 0.5f + 3.0f, sy + 92.0f, sw * 0.5f - 3.0f, 24.0f ), L"0 0 1", 0, render::font::SMALL ) && model_seq_place.length ) {

			float read [ 3 ] = { strip.place [ 0 ], strip.place [ 1 ], strip.scale };

			parse_floats ( model_seq_place.text, read, 3 );
			model_sequencer ( L"place", nullptr, nullptr, model_seq_pick, 0, 0, 0, base::writer ( ).fixed ( read [ 0 ], 3 ).add ( L" " ).fixed ( read [ 1 ], 3 ).add ( L" " ).fixed ( read [ 2 ], 3 ).add ( L" " ).number ( strip.wipe ).text ( ), note );
			model_seq_fields_for = -2;

		}

		if ( entered ) {

			base::writer values;
			double length = 0.0;

			values.add ( model_seq_fields [ 0 ].text ).add ( L" " ).add ( model_seq_fields [ 1 ].text ).add ( L" " ).add ( model_seq_fields [ 2 ].text ).add ( L" " ).number ( strip.blend ).add ( L" " ).add ( model_seq_fields [ 4 ].text );
			base::parse_real ( model_seq_fields [ 3 ].text, length );
			model_sequencer ( L"set", nullptr, nullptr, model_seq_pick, 0, 0, static_cast < int32_t > ( length ), values.text ( ), note );
			model_seq_fields_for = -2;

		}

		sy += 120.0f;

		float half_w = sw * 0.5f - 3.0f;
		float right_x = sx + sw * 0.5f + 3.0f;

		c.text ( L"turn", render::font::TINY, math::vec2 ( sx, sy + 6.0f ), ink ( tone::INK_SOFT ) );
		c.text ( L"crop l t r b", render::font::TINY, math::vec2 ( right_x, sy + 6.0f ), ink ( tone::INK_SOFT ), render::align::LEFT, half_w );

		if ( text_field ( make_id ( "seq_turn" ), model_seq_turn, math::rect ( sx, sy + 12.0f, half_w, 24.0f ), L"0", 0, render::font::SMALL ) && model_seq_turn.length ) {

			double turn = 0.0;

			base::parse_real ( model_seq_turn.text, turn );
			model_sequencer ( L"place", nullptr, nullptr, model_seq_pick, 0, 0, 0, base::writer ( ).fixed ( strip.place [ 0 ], 3 ).add ( L" " ).fixed ( strip.place [ 1 ], 3 ).add ( L" " ).fixed ( strip.scale, 3 ).add ( L" " ).number ( strip.wipe ).add ( L" " ).fixed ( turn, 2 ).text ( ), note );
			model_seq_fields_for = -2;

		}

		if ( text_field ( make_id ( "seq_crop" ), model_seq_crop, math::rect ( right_x, sy + 12.0f, half_w, 24.0f ), L"0 0 0 0", 0, render::font::SMALL ) && model_seq_crop.length ) {

			model_sequencer ( L"crop", nullptr, nullptr, model_seq_pick, 0, 0, 0, model_seq_crop.text, note );
			model_seq_fields_for = -2;

		}

		sy += 44.0f;

		if ( strip.kind == assets::strip_kind::TEXT ) {

			float font_w = math::floor ( sw * 0.68f );

			model_seq_font.browse = plugin::browse_file;
			model_seq_font.browse_types = L"*.ttf";
			c.text ( L"font", render::font::TINY, math::vec2 ( sx, sy + 6.0f ), ink ( tone::INK_SOFT ) );
			c.text ( L"size %", render::font::TINY, math::vec2 ( sx + font_w + 6.0f, sy + 6.0f ), ink ( tone::INK_SOFT ) );

			bool font_entered = text_field ( make_id ( "seq_font" ), model_seq_font, math::rect ( sx, sy + 12.0f, font_w, 24.0f ), L"Built-in capitals", icons::FOLDER, render::font::SMALL );
			bool size_entered = text_field ( make_id ( "seq_size" ), model_seq_size, math::rect ( sx + font_w + 6.0f, sy + 12.0f, sw - font_w - 6.0f, 24.0f ), L"8", 0, render::font::SMALL );

			if ( font_entered || size_entered ) {

				model_sequencer ( L"font", nullptr, model_seq_font.text, model_seq_pick, 0, 0, 0, model_seq_size.length ? model_seq_size.text : nullptr, note );
				model_seq_fields_for = -2;

			}

			sy += 44.0f;

		} else if ( strip.kind == assets::strip_kind::VIDEO ) {

			c.text ( L"sound volume, 0 for off", render::font::TINY, math::vec2 ( sx, sy + 6.0f ), ink ( tone::INK_SOFT ), render::align::LEFT, sw );

			if ( text_field ( make_id ( "seq_volume" ), model_seq_volume, math::rect ( sx, sy + 12.0f, half_w, 24.0f ), L"1", 0, render::font::SMALL ) && model_seq_volume.length ) {

				model_sequencer ( L"volume", nullptr, nullptr, model_seq_pick, 0, 0, 0, model_seq_volume.text, note );
				model_seq_fields_for = -2;

			}

			sy += 44.0f;

		}

		float bx = sx;

		for ( int32_t b = 0; b < 3; b++ ) {

			float chip_w = math::ceil ( chip_width ( assets::strip_blend_names [ b ] ) );
			uint64_t id = make_id ( "seq_blend", b );
			math::rect box ( bx, sy, chip_w, 22.0f );

			c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

			if ( gauge_chip ( id, box, assets::strip_blend_names [ b ], strip.blend == b, true ) ) {

				strip.blend = b;
				model_seq_revision++;

			}

			tip ( id, b == 0 ? L"Cover the channels below" : b == 1 ? L"Add light to the channels below" : L"Darken the channels below by this strip", box );
			bx += chip_w + 4.0f;

		}

		sy += 26.0f;
		bx = sx;

		for ( int32_t b = 0; b < 3; b++ ) {

			float chip_w = math::ceil ( chip_width ( assets::strip_wipe_names [ b ] ) );
			uint64_t id = make_id ( "seq_wipe", b );
			math::rect box ( bx, sy, chip_w, 22.0f );

			c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

			if ( gauge_chip ( id, box, assets::strip_wipe_names [ b ], strip.wipe == b, true ) ) {

				strip.wipe = b;
				model_seq_revision++;

			}

			tip ( id, b == 0 ? L"Fade in and fade out change how solid the strip is" : b == 1 ? L"Fade in and fade out sweep the strip in and out from the left" : L"Fade in and fade out sweep the strip in and out from the top", box );
			bx += chip_w + 4.0f;

		}

		sy += 30.0f;

		float half = math::floor ( ( sw - 6.0f ) * 0.5f );

		if ( button ( make_id ( "seq_mute" ), math::rect ( sx, sy, half, 26.0f ), strip.muted ? L"Unmute" : L"Mute", icons::PAUSE, false ) )
			model_sequencer ( strip.muted ? L"unmute" : L"mute", nullptr, nullptr, model_seq_pick, 0, 0, 0, nullptr, note );

		if ( button ( make_id ( "seq_remove" ), math::rect ( sx + half + 6.0f, sy, half, 26.0f ), L"Remove", icons::REMOVE, false ) )
			model_sequencer ( L"remove", nullptr, nullptr, model_seq_pick, 0, 0, 0, nullptr, note );

		sy += 26.0f;

	}

	seq_side_scroll.target = base::min ( seq_side_scroll.target, base::max ( sy + seq_side_scroll.offset - side.bottom ( ) + 12.0f, 0.0f ) );
	c.pop_clip ( );
	c.pop_clip ( );

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

}