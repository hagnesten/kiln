#include "editor/views/scene_timeline/scene_timeline.h"
#include "editor/tools/scene_sound/scene_sound.h"
#include "base/writer/writer.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

float models::editor::draw_scene_timeline ( math::rect area ) {

	plugin::painter& c = paint ( );
	base::writer note;
	float left = area.x + 10.0f;
	float right = area.right ( ) - 10.0f;
	float y = area.y;

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.push_clip ( area );

	uint64_t play_id = make_id ( "scene_timeline_play" );

	if ( icon_button ( play_id, math::vec2 ( left + 12.0f, y + scene_timeline_header * 0.5f ), 22.0f, model_scene_playing ? icons::PAUSE : icons::PLAY, 10.0f, model_scene_playing ? L"Stop the scene animation" : L"Play the scene animation" ) )
		model_scene_animate ( model_scene_playing ? L"stop" : L"play", nullptr, nullptr, nullptr, -1.0, note );

	base::writer frame_text;

	frame_text.add ( L"Frame " ).fixed ( model_scene_time, 0 ).add ( L"  of " ).number ( model_scene_start ).add ( L"-" ).number ( model_scene_end );
	c.text ( frame_text.text ( ), render::font::SMALL_STRONG, math::vec2 ( left + 30.0f, y + scene_timeline_header * 0.5f ), ink ( tone::INK ) );

	const wchar_t* modes [ 2 ] = { L"Dope sheet", L"Graph" };
	const wchar_t* mode_tips [ 2 ] = { L"Every channel as a row of keys; drag a key sideways to retime it", L"The picked channel as a curve; drag keys up, down and sideways, and drag a smooth key's square handles to shape the curve (Shift moves one side only); Ctrl+drag a box to pick several keys and drag one to move them all; X removes the picked keys" };
	float x = left + 170.0f;

	for ( int32_t k = 0; k < 2; k++ ) {

		float chip_w = math::ceil ( chip_width ( modes [ k ] ) );
		uint64_t id = make_id ( "scene_timeline_mode", k );
		math::rect box ( x, y + 4.0f, chip_w, scene_timeline_header - 8.0f );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, modes [ k ], model_timeline_mode == k, true ) )
			model_timeline_mode = k;

		tip ( id, mode_tips [ k ], box );
		x += chip_w + 4.0f;

	}

	const wchar_t* hint = model_timeline_mode == 1 ? L"Drag keys or handles, Shift breaks handles, Ctrl+drag a box picks keys" : L"Click the ruler to scrub, drag keys to move them, X removes the picked key";

	if ( c.measure ( hint, render::font::SMALL ) <= right - x - 10.0f )
		c.text ( hint, render::font::SMALL, math::vec2 ( x + 10.0f, y + scene_timeline_header * 0.5f ), ink ( tone::INK_FAINT ) );
	y += scene_timeline_header;

	math::rect names ( area.x, y, scene_timeline_names, area.bottom ( ) - y );
	math::rect track ( area.x + scene_timeline_names, y, area.w - scene_timeline_names - 10.0f, area.bottom ( ) - y - 4.0f );
	float span = static_cast < float > ( base::max ( model_scene_end - model_scene_start, 1 ) );

	auto frame_x = [ & ] ( float frame ) { return track.x + ( frame - static_cast < float > ( model_scene_start ) ) / span * track.w; };
	auto x_frame = [ & ] ( float px ) { return static_cast < float > ( model_scene_start ) + ( px - track.x ) / track.w * span; };

	c.fill ( math::rect ( track.x, track.y, track.w, scene_timeline_ruler ), 0.0f, ink ( tone::SUNKEN ) );

	int32_t step = span > 400.0f ? 50 : span > 150.0f ? 20 : span > 60.0f ? 10 : 5;

	for ( int32_t f = model_scene_start - model_scene_start % step; f <= model_scene_end; f += step ) {

		float px = frame_x ( static_cast < float > ( f ) );

		if ( px < track.x )
			continue;

		base::writer ruler_label;

		ruler_label.number ( f );
		c.fill ( math::rect ( px, track.y + scene_timeline_ruler - 6.0f, 1.0f, 6.0f ), 0.0f, ink ( tone::LINE_STRONG ) );

		if ( px + 2.0f + c.measure ( ruler_label.text ( ), render::font::TINY ) <= track.right ( ) )
			c.text ( ruler_label.text ( ), render::font::TINY, math::vec2 ( px + 2.0f, track.y + 7.0f ), ink ( tone::INK_FAINT ) );

	}

	for ( const scene_marker& marker : model_markers ) {

		float px = frame_x ( marker.frame );

		c.fill ( math::rect ( px - 3.0f, track.y + scene_timeline_ruler - 8.0f, 6.0f, 6.0f ), 1.0f, ink ( tone::ACCENT ) );
		c.text ( marker.name.get ( ), render::font::TINY, math::vec2 ( px + 5.0f, track.y + scene_timeline_ruler - 4.0f ), ink ( tone::ACCENT ) );

	}

	float rows_top = track.y + scene_timeline_ruler + 4.0f;
	int32_t row = 0;
	bool pressing_track = press_event && over ( track ) && !model_timeline_dragging;

	if ( model_sound.loaded ) {

		float row_y = rows_top;
		float seconds = static_cast < float > ( assets::sound_frames ( model_sound.pcm ) ) / static_cast < float > ( model_sound.pcm.rate );
		float begin = frame_x ( model_sound.start );
		float finish = frame_x ( model_sound.start + seconds * model_scene_fps );
		math::rect band ( begin, row_y + 2.0f, base::max ( finish - begin, 2.0f ), scene_timeline_row * 2.0f - 4.0f );
		math::rect row_box ( track.x, row_y, track.w, scene_timeline_row * 2.0f );
		const wchar_t* short_name = model_sound.path.get ( );
		base::writer label;

		for ( const wchar_t* at = model_sound.path.get ( ); at && *at; at++ )
			short_name = *at == L'/' || *at == L'\\' ? at + 1 : short_name;

		label.add ( L"Sound " ).add ( short_name ? short_name : L"" ).add ( model_sound.muted ? L" (muted)" : L"" );
		c.text ( label.text ( ), render::font::SMALL, math::vec2 ( names.x + 10.0f, row_y + scene_timeline_row ), model_sound.muted ? ink ( tone::INK_FAINT ) : ink ( tone::INK_SOFT ), render::align::LEFT, names.w - 14.0f );
		c.fill ( band, 3.0f, ink ( tone::SUNKEN ) );

		int32_t buckets = model_sound.peaks.count ( ) / 2;
		float middle = band.center ( ).y;
		float reach = band.h * 0.5f - 2.0f;

		for ( float px = base::max ( band.x, track.x ); px < band.right ( ) && px < track.right ( ); px += 1.0f ) {

			float from = ( px - begin ) / base::max ( finish - begin, 1.0f );
			float to = ( px + 1.0f - begin ) / base::max ( finish - begin, 1.0f );
			int32_t first = base::clamp ( static_cast < int32_t > ( from * static_cast < float > ( buckets ) ), 0, base::max ( buckets - 1, 0 ) );
			int32_t last = base::clamp ( static_cast < int32_t > ( to * static_cast < float > ( buckets ) ), first, base::max ( buckets - 1, 0 ) );
			float low = 0.0f;
			float high = 0.0f;

			for ( int32_t b = first; b <= last && buckets > 0; b++ ) {

				low = base::min ( low, model_sound.peaks [ static_cast < size_t > ( b * 2 ) ] * model_sound.volume );
				high = base::max ( high, model_sound.peaks [ static_cast < size_t > ( b * 2 + 1 ) ] * model_sound.volume );

			}

			c.fill ( math::rect ( px, middle - base::min ( high, 1.0f ) * reach, 1.0f, base::max ( ( base::min ( high, 1.0f ) - base::max ( low, -1.0f ) ) * reach, 1.0f ) ), 0.0f, model_sound.muted ? ink ( tone::INK_FAINT ) : ink ( tone::ACCENT ) );

		}

		uint64_t sound_id = make_id ( "scene_timeline_sound" );

		tip ( sound_id, L"The timeline sound: it plays with the scene and when you scrub; drag it sideways to move where it starts", band );

		if ( pressing_track && over ( row_box ) && mouse.x >= band.x && mouse.x <= band.right ( ) ) {

			model_sound_dragging = true;
			model_sound_drag_from = x_frame ( mouse.x ) - model_sound.start;
			pressing_track = false;

		}

		if ( model_sound_dragging ) {

			if ( mouse_down ) {

				model_sound.start = math::round ( x_frame ( mouse.x ) - model_sound_drag_from );
				redraw ( 2 );

			} else {

				model_sound_dragging = false;
				model_sound_stop ( );
				note.add ( L"The sound starts at frame " ).fixed ( model_sound.start, 0 );

			}

		}

		row += 2;

	}

	for ( int32_t s = 0; s < model_strips.count ( ); s++, row++ ) {

		const scene_strip& strip = model_strips [ static_cast < size_t > ( s ) ];
		float first = 1e30f;
		float last = -1e30f;

		for ( const scene_channel& channel : model_channels )
			if ( base::same_text ( channel.action.get ( ) ? channel.action.get ( ) : L"", strip.action.get ( ) ? strip.action.get ( ) : L"" ) && !channel.curve.keys.empty ( ) ) {

				first = base::min ( first, channel.curve.keys [ 0 ].frame );
				last = base::max ( last, channel.curve.keys.back ( ).frame );

			}

		float length = first <= last ? base::max ( last - first, 1.0f ) * strip.scale * static_cast < float > ( strip.repeat ) : 10.0f;
		float row_y = rows_top + static_cast < float > ( row ) * scene_timeline_row;
		base::writer label;

		label.add ( L"NLA " ).add ( strip.action.get ( ) );
		c.text ( label.text ( ), render::font::SMALL, math::vec2 ( names.x + 10.0f, row_y + scene_timeline_row * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, names.w - 14.0f );
		c.fill ( math::rect ( frame_x ( strip.start ), row_y + 3.0f, base::max ( frame_x ( strip.start + length ) - frame_x ( strip.start ), 4.0f ), scene_timeline_row - 6.0f ), 3.0f, strip.add ? ink ( tone::ACCENT_SOFT ) : ink ( tone::SELECT ) );

	}

	bool pressing = pressing_track && !model_sound_dragging;
	int32_t hit_channel = -1;
	int32_t hit_key = -1;
	int32_t hit_handle = -1;

	if ( model_timeline_mode == 0 ) {

		for ( int32_t ch = 0; ch < model_channels.count ( ); ch++, row++ ) {

			const scene_channel& channel = model_channels [ static_cast < size_t > ( ch ) ];
			float row_y = rows_top + static_cast < float > ( row ) * scene_timeline_row;

			if ( row_y > area.bottom ( ) )
				break;

			uint64_t name_id = make_id ( "scene_timeline_channel", ch );
			math::rect name_box ( names.x + 4.0f, row_y, names.w - 8.0f, scene_timeline_row );
			base::writer label;

			if ( model_timeline_pick == ch )
				c.fill ( math::rect ( area.x, row_y, area.w, scene_timeline_row ), 0.0f, ink ( tone::SELECT ) );

			if ( interact ( name_id, name_box, state ( name_id ) ) ) {

				model_timeline_pick = ch;
				model_timeline_key = -1;
				model_graph_keys.clear ( );

			}

			label.add ( channel.owner.get ( ) ).add ( L"." ).add ( channel.property.get ( ) ).add ( channel.driver.empty ( ) ? L"" : L" (driver)" );
			c.text ( label.text ( ), render::font::SMALL, math::vec2 ( names.x + 10.0f, row_y + scene_timeline_row * 0.5f ), channel.muted ? ink ( tone::INK_FAINT ) : ink ( tone::INK ), render::align::LEFT, names.w - 14.0f );

			for ( int32_t k = 0; k < channel.curve.keys.count ( ); k++ ) {

				math::vec2 at ( frame_x ( channel.curve.keys [ static_cast < size_t > ( k ) ].frame ), row_y + scene_timeline_row * 0.5f );
				bool picked = model_timeline_pick == ch && model_timeline_key == k;

				c.fill ( math::rect ( at.x - 4.0f, at.y - 4.0f, 8.0f, 8.0f ), 2.0f, picked ? ink ( tone::ACCENT ) : ink ( tone::INK_SOFT ) );

				if ( pressing && math::abs ( mouse.x - at.x ) < 6.0f && math::abs ( mouse.y - at.y ) < 7.0f ) {

					hit_channel = ch;
					hit_key = k;

				}

			}

		}

	} else if ( model_timeline_pick >= 0 && model_timeline_pick < model_channels.count ( ) ) {

		const scene_channel& channel = model_channels [ static_cast < size_t > ( model_timeline_pick ) ];
		math::rect plot ( track.x, rows_top + static_cast < float > ( row ) * scene_timeline_row, track.w, track.bottom ( ) - rows_top - static_cast < float > ( row ) * scene_timeline_row );
		float low = 1e30f;
		float high = -1e30f;

		for ( int32_t px = 0; px <= static_cast < int32_t > ( plot.w ); px += 4 ) {

			float v = assets::curve_value ( channel.curve, x_frame ( plot.x + static_cast < float > ( px ) ) );

			low = base::min ( low, v );
			high = base::max ( high, v );

		}

		if ( high - low < 1e-3f ) {

			low -= 1.0f;
			high += 1.0f;

		}

		float pad = ( high - low ) * 0.1f;

		low -= pad;
		high += pad;

		if ( model_timeline_dragging ) {

			low = model_graph_range [ 0 ];
			high = model_graph_range [ 1 ];

		} else {

			model_graph_range [ 0 ] = low;
			model_graph_range [ 1 ] = high;

		}

		auto value_y = [ & ] ( float v ) { return plot.bottom ( ) - ( v - low ) / ( high - low ) * plot.h; };

		base::writer label;

		label.add ( channel.owner.get ( ) ).add ( L"." ).add ( channel.property.get ( ) );
		c.text ( label.text ( ), render::font::SMALL_STRONG, math::vec2 ( names.x + 10.0f, plot.y + 10.0f ), ink ( tone::INK ), render::align::LEFT, names.w - 14.0f );
		c.text ( base::writer ( ).fixed ( high, 2 ).text ( ), render::font::TINY, math::vec2 ( names.x + 10.0f, plot.y + 26.0f ), ink ( tone::INK_FAINT ) );
		c.text ( base::writer ( ).fixed ( low, 2 ).text ( ), render::font::TINY, math::vec2 ( names.x + 10.0f, plot.bottom ( ) - 8.0f ), ink ( tone::INK_FAINT ) );
		c.text ( base::writer ( ).add ( assets::curve_extend_names [ static_cast < int32_t > ( channel.curve.extend ) ] ).add ( channel.curve.noise_amount != 0.0f ? L", noise" : L"" ).text ( ), render::font::TINY, math::vec2 ( names.x + 10.0f, plot.y + 42.0f ), ink ( tone::INK_SOFT ) );

		math::vec2 previous;

		for ( int32_t px = 0; px <= static_cast < int32_t > ( plot.w ); px += 3 ) {

			float fx = plot.x + static_cast < float > ( px );
			math::vec2 point ( fx, value_y ( assets::curve_value ( channel.curve, x_frame ( fx ) ) ) );

			if ( px )
				c.line ( previous, point, 1.5f, ink ( tone::ACCENT ) );

			previous = point;

		}

		for ( int32_t k = 0; k < channel.curve.keys.count ( ); k++ ) {

			const assets::curve_key& key = channel.curve.keys [ static_cast < size_t > ( k ) ];
			math::vec2 at ( frame_x ( key.frame ), value_y ( key.value ) );
			bool picked = model_timeline_key == k || graph_key_picked ( k );

			if ( model_timeline_key == k && model_graph_keys.count ( ) <= 1 && key.shape == assets::curve_shape::smooth ) {

				float frames = graph_handle_reach / track.w * span;
				math::vec2 ends [ 2 ] = { math::vec2 ( at.x - graph_handle_reach, value_y ( key.value - key.in_slope * frames ) ), math::vec2 ( at.x + graph_handle_reach, value_y ( key.value + key.out_slope * frames ) ) };

				c.line ( ends [ 0 ], at, 1.0f, ink ( tone::INK_SOFT ) );
				c.line ( at, ends [ 1 ], 1.0f, ink ( tone::INK_SOFT ) );

				for ( int32_t side = 0; side < 2; side++ ) {

					math::rect grip ( ends [ side ].x - 4.0f, ends [ side ].y - 4.0f, 8.0f, 8.0f );
					bool live = model_timeline_handle == side;

					if ( key.free_handles || live )
						c.fill ( grip, 1.0f, live ? ink ( tone::ACCENT ) : ink ( tone::INK_SOFT ) );
					else
						c.outline ( grip, 1.0f, ink ( tone::PANEL ), 1.5f, ink ( tone::INK_SOFT ) );

					if ( pressing && math::abs ( mouse.x - ends [ side ].x ) < 7.0f && math::abs ( mouse.y - ends [ side ].y ) < 7.0f )
						hit_handle = side;

				}

			}

			c.circle ( at, picked ? 5.0f : 4.0f, picked ? ink ( tone::ACCENT ) : ink ( tone::INK ) );

			if ( pressing && math::abs ( mouse.x - at.x ) < 7.0f && math::abs ( mouse.y - at.y ) < 7.0f ) {

				hit_channel = model_timeline_pick;
				hit_key = k;

			}

		}

		if ( model_timeline_dragging && model_graph_group && mouse_down )
			graph_keys_drag ( x_frame ( mouse.x ) - x_frame ( model_graph_drag_mouse.x ), ( model_graph_drag_mouse.y - mouse.y ) / plot.h * ( high - low ) );
		else if ( model_timeline_dragging && mouse_down && model_timeline_key >= 0 && model_timeline_key < channel.curve.keys.count ( ) ) {

			scene_channel& editable = model_channels [ static_cast < size_t > ( model_timeline_pick ) ];
			assets::curve_key& key = editable.curve.keys [ static_cast < size_t > ( model_timeline_key ) ];
			float value = low + ( plot.bottom ( ) - mouse.y ) / plot.h * ( high - low );

			if ( model_timeline_handle >= 0 ) {

				float along = x_frame ( mouse.x ) - key.frame;
				float frames = graph_handle_reach / track.w * span * 0.25f;

				if ( model_timeline_handle == 0 )
					along = base::min ( along, -frames );
				else
					along = base::max ( along, frames );

				float slope = ( value - key.value ) / along;

				key.free_handles = true;

				if ( model_timeline_handle == 0 || !key_shift )
					key.in_slope = slope;

				if ( model_timeline_handle == 1 || !key_shift )
					key.out_slope = slope;

				assets::curve_slopes ( editable.curve );
				redraw ( 2 );

			} else
				key.value = value;

		}

		if ( model_graph_boxing ) {

			math::rect box ( base::min ( model_graph_box_from.x, mouse.x ), base::min ( model_graph_box_from.y, mouse.y ), math::abs ( mouse.x - model_graph_box_from.x ), math::abs ( mouse.y - model_graph_box_from.y ) );

			c.fill ( box, 0.0f, ink ( tone::SELECT ) );
			c.fill ( math::rect ( box.x, box.y, box.w, 1.0f ), 0.0f, ink ( tone::ACCENT ) );
			c.fill ( math::rect ( box.x, box.bottom ( ) - 1.0f, box.w, 1.0f ), 0.0f, ink ( tone::ACCENT ) );
			c.fill ( math::rect ( box.x, box.y, 1.0f, box.h ), 0.0f, ink ( tone::ACCENT ) );
			c.fill ( math::rect ( box.right ( ) - 1.0f, box.y, 1.0f, box.h ), 0.0f, ink ( tone::ACCENT ) );
			redraw ( 2 );

			if ( !mouse_down ) {

				float top = low + ( plot.bottom ( ) - box.y ) / plot.h * ( high - low );
				float bottom = low + ( plot.bottom ( ) - box.bottom ( ) ) / plot.h * ( high - low );
				int32_t got = graph_box_keys ( model_timeline_pick, x_frame ( box.x ), x_frame ( box.right ( ) ), bottom, top, key_shift );

				model_graph_boxing = false;
				note.add ( L"Picked " ).number ( got ).add ( got == 1 ? L" key" : L" keys" ).add ( got > 1 ? L"; drag one to move them all, X removes them" : L"" );

			}

		}

	} else
		c.text ( L"Pick a channel in the dope sheet to see its curve.", render::font::SMALL, math::vec2 ( track.x + 10.0f, rows_top + 12.0f ), ink ( tone::INK_FAINT ) );

	if ( hit_handle >= 0 ) {

		model_timeline_handle = hit_handle;
		model_timeline_dragging = true;

	} else if ( hit_key >= 0 ) {

		bool grouped = model_timeline_mode == 1 && hit_channel == model_timeline_pick && model_graph_keys.count ( ) > 1 && graph_key_picked ( hit_key );

		if ( !grouped ) {

			model_graph_keys.clear ( );
			model_graph_keys.push ( hit_key );

		}

		model_timeline_pick = hit_channel;
		model_timeline_key = hit_key;
		model_timeline_handle = -1;
		model_timeline_dragging = true;
		model_graph_group = grouped && graph_keys_begin_drag ( );
		model_graph_drag_mouse = mouse;

	} else if ( pressing && model_timeline_mode == 1 && key_control && model_timeline_pick >= 0 && model_timeline_pick < model_channels.count ( ) ) {

		model_graph_boxing = true;
		model_graph_box_from = mouse;

	} else if ( pressing ) {

		model_graph_keys.clear ( );
		model_timeline_key = -1;
		model_timeline_dragging = false;
		scene_evaluate ( math::round ( base::clamp ( x_frame ( mouse.x ), static_cast < float > ( model_scene_start ), static_cast < float > ( model_scene_end ) ) ) );

		if ( !model_scene_playing )
			model_sound_play_from ( model_scene_time, sound_scrub_seconds );

	}

	if ( model_timeline_dragging && model_timeline_pick >= 0 && model_timeline_pick < model_channels.count ( ) ) {

		scene_channel& channel = model_channels [ static_cast < size_t > ( model_timeline_pick ) ];

		if ( !model_graph_group && model_timeline_handle < 0 && model_timeline_key >= 0 && model_timeline_key < channel.curve.keys.count ( ) && mouse_down ) {

			float frame = math::round ( x_frame ( mouse.x ) );
			float before = model_timeline_key > 0 ? channel.curve.keys [ static_cast < size_t > ( model_timeline_key - 1 ) ].frame + 1.0f : -1e30f;
			float after = model_timeline_key + 1 < channel.curve.keys.count ( ) ? channel.curve.keys [ static_cast < size_t > ( model_timeline_key + 1 ) ].frame - 1.0f : 1e30f;

			channel.curve.keys [ static_cast < size_t > ( model_timeline_key ) ].frame = base::clamp ( frame, before, after );
			assets::curve_slopes ( channel.curve );
			redraw ( 2 );

		}

		if ( !mouse_down ) {

			if ( model_graph_group )
				note.add ( L"Moved " ).number ( model_graph_keys.count ( ) ).add ( L" keys together" );

			model_timeline_dragging = false;
			model_graph_group = false;
			model_timeline_handle = -1;
			scene_evaluate ( model_scene_time );

		}

	}

	float head = frame_x ( model_scene_time );

	c.fill ( math::rect ( head, track.y, 1.5f, track.h ), 0.0f, ink ( tone::ACCENT ) );
	c.pop_clip ( );

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return area.bottom ( );

}