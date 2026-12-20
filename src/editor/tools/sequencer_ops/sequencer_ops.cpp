#include "editor/tools/sequencer_ops/sequencer_ops.h"
#include "editor/views/skeleton/skeleton.h"
#include "editor/tools/material_slots/material_slots.h"
#include "editor/shared/disk/disk.h"
#include "assets/video_sound/video_sound.h"
#include "render/video/video.h"
#include "render/png/png.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool models::seq_fetch_image ( void* context, const wchar_t* path, assets::seq_image& out ) {

	editor* owner = static_cast < editor* > ( context );

	if ( !path || !*path )
		return false;

	int32_t mark = -1;

	for ( int32_t i = 0; path [ i ]; i++ )
		if ( path [ i ] == L'?' )
			mark = i;

	if ( mark > 0 ) {

		wchar_t file [ 512 ] = { };
		int32_t wanted = 0;
		seq_video_cached* slot = nullptr;
		const wchar_t* problem = nullptr;

		for ( int32_t i = 0; i < mark && i < 511; i++ )
			file [ i ] = path [ i ];

		for ( const wchar_t* digit = path + mark + 1; *digit >= L'0' && *digit <= L'9'; digit++ )
			wanted = wanted * 10 + ( *digit - L'0' );

		for ( seq_video_cached& held : owner->model_seq_videos )
			if ( !held.path.empty ( ) && base::same_text ( held.path.get ( ), file ) )
				slot = &held;

		if ( !slot ) {

			base::list < uint8_t > bytes;
			base::writer native;

			slot = &owner->model_seq_videos [ owner->model_seq_video_next ];
			owner->model_seq_video_next = ( owner->model_seq_video_next + 1 ) % seq_video_room;
			assets::video_close ( slot->video );
			slot->video = assets::video_file ( );
			slot->path = base::text ( file );
			slot->at = -1;
			disk::native_path ( file, native );
			slot->opened = disk::read_bytes_from_disk ( native.text ( ), bytes );

			for ( int32_t i = 0; slot->opened && i < bytes.count ( ); i++ )
				slot->video.bytes.push ( static_cast < char > ( bytes [ static_cast < size_t > ( i ) ] ) );

			slot->opened = slot->opened && assets::video_open ( slot->video, problem );

		}

		int32_t frames = slot->video.offsets.count ( );

		if ( !slot->opened || frames < 1 )
			return false;

		wanted = base::min ( wanted, frames - 1 );

		if ( slot->at != wanted && !assets::video_frame ( slot->video, wanted, slot->frame, problem ) )
			return false;

		slot->at = wanted;
		out.width = slot->frame.width;
		out.height = slot->frame.height;
		out.bgra = slot->frame.bgra.data ( );

		return out.width > 0 && out.height > 0;

	}

	seq_cached* found = nullptr;

	for ( seq_cached& cached : owner->model_seq_cache )
		if ( base::same_text ( cached.path.get ( ), path ) )
			found = &cached;

	if ( !found ) {

		if ( owner->model_seq_cache.count ( ) >= seq_cache_limit )
			owner->model_seq_cache.remove_at ( 0 );

		seq_cached& made = owner->model_seq_cache.emplace ( );
		base::list < uint8_t > bytes;
		base::writer native;

		made.path = base::text ( path );
		disk::native_path ( path, native );
		made.loaded = disk::read_bytes_from_disk ( native.text ( ), bytes ) && loader::decode_png ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), made.picture );
		found = &made;

	}

	if ( !found->loaded )
		return false;

	out.width = found->picture.width;
	out.height = found->picture.height;
	out.bgra = found->picture.bgra.data ( );

	return true;

}

const assets::wav_sound* models::seq_fetch_sound_file ( void* context, const wchar_t* path ) {

	editor* owner = static_cast < editor* > ( context );

	if ( !path || !*path )
		return nullptr;

	for ( const seq_sound_cached& cached : owner->model_seq_sounds )
		if ( base::same_text ( cached.path.get ( ), path ) )
			return cached.loaded ? &cached.sound : nullptr;

	if ( owner->model_seq_sounds.count ( ) >= seq_cache_limit )
		owner->model_seq_sounds.remove_at ( 0 );

	seq_sound_cached& made = owner->model_seq_sounds.emplace ( );
	base::list < uint8_t > bytes;
	base::writer native;

	made.path = base::text ( path );
	disk::native_path ( path, native );

	bool video = base::ends_with_folded ( path, L".mp4" ) || base::ends_with_folded ( path, L".mov" ) || base::ends_with_folded ( path, L".m4v" ) || base::ends_with_folded ( path, L".avi" );
	const wchar_t* problem = nullptr;

	made.loaded = disk::read_bytes_from_disk ( native.text ( ), bytes ) && ( video ? assets::video_sound ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), made.sound, problem ) : assets::read_wav ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), made.sound ) );

	return made.loaded ? &made.sound : nullptr;

}

const render::typeface* models::seq_fetch_font_file ( void* context, const wchar_t* path ) {

	editor* owner = static_cast < editor* > ( context );

	if ( !path || !*path )
		return nullptr;

	const render::typeface* face = owner->text_face ( 1, path );

	return face && face != &owner->model_text_face ? face : nullptr;

}

bool models::editor::model_sequencer ( const wchar_t* op, const wchar_t* kind, const wchar_t* path, int32_t index, int32_t channel, int32_t start, int32_t length, const wchar_t* values, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";
	assets::seq_project& project = model_seq;

	auto changed = [ & ] ( ) {

		model_seq_revision++;
		redraw ( 2 );

		return true;

	};

	auto picked = [ & ] ( ) -> assets::seq_strip* {

		int32_t at = index >= 0 ? index : model_seq_pick;

		return at >= 0 && at < project.strips.count ( ) ? &project.strips [ static_cast < size_t > ( at ) ] : nullptr;

	};

	if ( base::same_text ( verb, L"show" ) || base::same_text ( verb, L"hide" ) || base::same_text ( verb, L"toggle" ) ) {

		model_seq_open = base::same_text ( verb, L"toggle" ) ? !model_seq_open : base::same_text ( verb, L"show" );
		note.add ( model_seq_open ? L"The video sequencer shows under the viewport" : L"Closed the video sequencer" );

		return changed ( );

	}

	if ( base::same_text ( verb, L"kinds" ) ) {

		note.add ( L"Strip kinds: image (one picture held for its length), sequence (numbered pictures, # marks the digits, like shot_####.png), color (a plain color, good for fades and titles' backgrounds), sound (a .wav file, mixed into the .mp4's sound track with its opacity as volume and its fades), text (a title, the words given as path, in the strip's color, centered, in built-in capitals or a TrueType font set with font; set's fifth value is its height on the picture in percent from the top), video (the frames of an .avi or baseline .mp4 file, one per sequence frame, and its PCM sound track at the strip's volume; set's fifth value skips frames at the start). place turns any strip by its fifth value in degrees, crop cuts its edges. Blends: over, add, multiply." );

		return true;

	}

	if ( base::same_text ( verb, L"list" ) ) {

		note.add ( L"Sequence " ).number ( project.width ).add ( L"\x00D7" ).number ( project.height ).add ( L" at " ).number ( project.fps ).add ( L" fps, " ).number ( assets::seq_length ( project ) ).add ( L" frames, " ).number ( project.strips.count ( ) ).add ( L" strips" );

		for ( int32_t s = 0; s < project.strips.count ( ); s++ ) {

			const assets::seq_strip& strip = project.strips [ static_cast < size_t > ( s ) ];

			note.add ( L"\n" ).number ( s ).add ( L" " ).add ( assets::strip_kind_names [ static_cast < int32_t > ( strip.kind ) ] ).add ( L" on channel " ).number ( strip.channel + 1 ).add ( L", frames " ).number ( strip.start ).add ( L" to " ).number ( strip.start + strip.length - 1 ).add ( strip.path.empty ( ) ? L"" : L", " ).add ( strip.path.get ( ) ? strip.path.get ( ) : L"" ).add ( strip.muted ? L", muted" : L"" );

		}

		return true;

	}

	if ( base::same_text ( verb, L"size" ) ) {

		float read [ 3 ] = { static_cast < float > ( project.width ), static_cast < float > ( project.height ), static_cast < float > ( project.fps ) };

		parse_floats ( values, read, 3 );
		project.width = base::max ( 16, base::min ( static_cast < int32_t > ( read [ 0 ] ), 3840 ) ) & ~1;
		project.height = base::max ( 16, base::min ( static_cast < int32_t > ( read [ 1 ] ), 2160 ) ) & ~1;
		project.fps = base::max ( 1, base::min ( static_cast < int32_t > ( read [ 2 ] ), 120 ) );
		note.add ( L"The sequence is " ).number ( project.width ).add ( L"\x00D7" ).number ( project.height ).add ( L" at " ).number ( project.fps ).add ( L" fps" );

		return changed ( );

	}

	if ( base::same_text ( verb, L"add" ) ) {

		int32_t found = assets::seq_find_kind ( kind && *kind ? kind : L"color" );

		if ( found < 0 || project.strips.count ( ) >= assets::strip_limit || ( found != static_cast < int32_t > ( assets::strip_kind::COLOR ) && ( !path || !*path ) ) ) {

			note.add ( L"Give a kind (image, sequence, color, sound, text or video) and, for everything but color, a path: a .png, a .wav, an .avi or .mp4, or the words of a text strip (sequence paths mark the digits with #)." );

			return false;

		}

		assets::seq_strip& strip = project.strips.emplace ( );

		strip.kind = static_cast < assets::strip_kind > ( found );
		strip.path = base::text ( path ? path : L"" );
		strip.channel = base::max ( 0, base::min ( channel, assets::seq_channel_count - 1 ) );
		strip.start = base::max ( 0, start );
		strip.length = length > 0 ? length : 30;

		if ( strip.kind == assets::strip_kind::TEXT )
			strip.color [ 0 ] = strip.color [ 1 ] = strip.color [ 2 ] = 1.0f;

		if ( values && *values )
			parse_slot_color ( values, strip.color );

		model_seq_pick = project.strips.count ( ) - 1;
		model_seq_cache.clear ( );
		model_seq_sounds.clear ( );
		note.add ( L"Strip " ).number ( model_seq_pick ).add ( L": " ).add ( assets::strip_kind_names [ found ] ).add ( L" on channel " ).number ( strip.channel + 1 ).add ( L" from frame " ).number ( strip.start ).add ( L" for " ).number ( strip.length );

		return changed ( );

	}

	if ( base::same_text ( verb, L"clear" ) ) {

		project.strips.clear ( );
		model_seq_pick = -1;
		model_seq_cache.clear ( );
		note.add ( L"The sequence is empty" );

		return changed ( );

	}

	if ( base::same_text ( verb, L"frame" ) ) {

		model_seq_frame = base::max ( 0, start );
		note.add ( L"Sequencer at frame " ).number ( model_seq_frame );

		return changed ( );

	}

	if ( base::same_text ( verb, L"render" ) ) {

		int32_t total = assets::seq_length ( project );

		if ( !path || !*path || total <= 0 ) {

			note.add ( L"Give a path ending in .mp4, or a .png path with # for the frame digits, and add strips first." );

			return false;

		}

		bool video = base::ends_with_folded ( path, L".mp4" );
		render::video_writer writer;
		base::list < float > rgb;
		base::list < uint8_t > bgra;
		int32_t written = 0;

		if ( video && !render::video_begin ( writer, project.width, project.height, project.fps ) ) {

			note.add ( L"The video could not start at that size." );

			return false;

		}

		for ( int32_t f = 0; f < total; f++ ) {

			assets::seq_frame ( project, f, seq_fetch_image, this, rgb, seq_fetch_font_file );
			assets::seq_to_bgra ( rgb, bgra );

			if ( video )
				render::video_frame ( writer, bgra.data ( ) );
			else {

				base::text frame_path;
				base::writer native;

				assets::seq_frame_path ( path, f, frame_path );
				disk::native_path ( frame_path.get ( ), native );
				disk::make_folders ( native.text ( ) );

				if ( !render::write_png ( native.text ( ), bgra.data ( ), project.width, project.height ) ) {

					note.add ( L"Could not write " ).add ( native.text ( ) );

					return false;

				}

			}

			written++;

		}

		int32_t heard = 0;

		if ( video && assets::seq_has_sound ( project ) ) {

			base::list < int16_t > samples;

			if ( assets::seq_mix_audio ( project, seq_fetch_sound_file, this, samples ) ) {

				render::video_audio ( writer, samples, assets::seq_audio_rate, 2 );
				heard = samples.count ( ) / 2;

			}

		}

		if ( video ) {

			base::list < uint8_t > file;
			base::writer native;

			render::video_finish ( writer, file );
			disk::native_path ( path, native );
			disk::make_folders ( native.text ( ) );

			if ( !disk::write_bytes ( native.text ( ), file ) ) {

				note.add ( L"Could not write " ).add ( native.text ( ) );

				return false;

			}

		}

		note.add ( L"Rendered " ).number ( written ).add ( L" frames of the sequence to " ).add ( path );

		if ( heard )
			note.add ( L" with " ).fixed ( static_cast < double > ( heard ) / assets::seq_audio_rate, 1 ).add ( L" seconds of sound" );

		return true;

	}

	assets::seq_strip* strip = picked ( );

	if ( !strip ) {

		note.add ( L"Give a strip number from list, or pick one." );

		return false;

	}

	if ( base::same_text ( verb, L"set" ) ) {

		float read [ 5 ] = { strip->opacity, static_cast < float > ( strip->fade_in ), static_cast < float > ( strip->fade_out ), static_cast < float > ( strip->blend ), static_cast < float > ( strip->offset ) };

		parse_floats ( values, read, 5 );
		strip->opacity = base::max ( 0.0f, base::min ( read [ 0 ], 1.0f ) );
		strip->fade_in = base::max ( 0, static_cast < int32_t > ( read [ 1 ] ) );
		strip->fade_out = base::max ( 0, static_cast < int32_t > ( read [ 2 ] ) );
		strip->blend = base::max ( 0, base::min ( static_cast < int32_t > ( read [ 3 ] ), 2 ) );
		strip->offset = base::max ( 0, static_cast < int32_t > ( read [ 4 ] ) );

		if ( length > 0 )
			strip->length = length;

		note.add ( L"Strip set: opacity " ).fixed ( strip->opacity, 2 ).add ( L", fade in " ).number ( strip->fade_in ).add ( L", fade out " ).number ( strip->fade_out ).add ( L", " ).add ( assets::strip_blend_names [ strip->blend ] );

		return changed ( );

	}

	if ( base::same_text ( verb, L"place" ) ) {

		float read [ 5 ] = { strip->place [ 0 ], strip->place [ 1 ], strip->scale, static_cast < float > ( strip->wipe ), strip->turn };

		parse_floats ( values, read, 5 );
		strip->place [ 0 ] = base::max ( -4.0f, base::min ( read [ 0 ], 4.0f ) );
		strip->place [ 1 ] = base::max ( -4.0f, base::min ( read [ 1 ], 4.0f ) );
		strip->scale = base::max ( 0.01f, base::min ( read [ 2 ], 16.0f ) );
		strip->wipe = base::max ( 0, base::min ( static_cast < int32_t > ( read [ 3 ] ), 2 ) );
		strip->turn = base::max ( -3600.0f, base::min ( read [ 4 ], 3600.0f ) );
		note.add ( L"Strip placed " ).fixed ( strip->place [ 0 ], 2 ).add ( L" across and " ).fixed ( strip->place [ 1 ], 2 ).add ( L" down from the center at " ).fixed ( strip->scale, 2 ).add ( L" times its size, turned " ).fixed ( strip->turn, 1 ).add ( L" degrees; its fades " ).add ( strip->wipe ? L"are a " : L"are a plain " ).add ( assets::strip_wipe_names [ strip->wipe ] );

		return changed ( );

	}

	if ( base::same_text ( verb, L"crop" ) ) {

		float read [ 4 ] = { strip->crop [ 0 ], strip->crop [ 1 ], strip->crop [ 2 ], strip->crop [ 3 ] };

		parse_floats ( values, read, 4 );

		for ( int32_t k = 0; k < 4; k++ )
			strip->crop [ k ] = base::max ( 0.0f, base::min ( read [ k ], assets::seq_crop_most ) );

		note.add ( L"Strip cropped " ).fixed ( strip->crop [ 0 ] * 100.0f, 0 ).add ( L"% left, " ).fixed ( strip->crop [ 1 ] * 100.0f, 0 ).add ( L"% top, " ).fixed ( strip->crop [ 2 ] * 100.0f, 0 ).add ( L"% right, " ).fixed ( strip->crop [ 3 ] * 100.0f, 0 ).add ( L"% bottom" );

		return changed ( );

	}

	if ( base::same_text ( verb, L"font" ) ) {

		if ( strip->kind != assets::strip_kind::TEXT ) {

			note.add ( L"Fonts are for text strips." );

			return false;

		}

		float read [ 1 ] = { strip->text_size };

		parse_floats ( values, read, 1 );

		if ( path && *path && !seq_fetch_font_file ( this, path ) ) {

			note.add ( L"Could not read " ).add ( path ).add ( L" as a TrueType font." );

			return false;

		}

		if ( path )
			strip->font = base::text ( path );

		strip->text_size = base::max ( 0.0f, base::min ( read [ 0 ], 100.0f ) );
		note.add ( L"Text in " ).add ( strip->font.empty ( ) ? L"the built-in capitals" : strip->font.get ( ) ).add ( L" at " ).fixed ( strip->text_size > 0.0f ? strip->text_size : assets::seq_text_size_default, 1 ).add ( L"% of the picture's height" );

		return changed ( );

	}

	if ( base::same_text ( verb, L"volume" ) ) {

		float read [ 1 ] = { strip->volume };

		parse_floats ( values, read, 1 );
		strip->volume = base::max ( 0.0f, base::min ( read [ 0 ], 4.0f ) );
		model_seq_sounds.clear ( );
		note.add ( strip->kind == assets::strip_kind::VIDEO ? ( strip->volume > 0.0f ? L"The video's own sound plays at " : L"The video's own sound is off" ) : L"Volume is for video strips; sound strips use their opacity. Set to " );

		if ( strip->volume > 0.0f || strip->kind != assets::strip_kind::VIDEO )
			note.fixed ( strip->volume, 2 );

		return changed ( );

	}

	if ( base::same_text ( verb, L"move" ) ) {

		strip->channel = base::max ( 0, base::min ( channel, assets::seq_channel_count - 1 ) );
		strip->start = base::max ( 0, start );

		if ( length > 0 )
			strip->length = length;

		note.add ( L"Strip moved to channel " ).number ( strip->channel + 1 ).add ( L" at frame " ).number ( strip->start );

		return changed ( );

	}

	if ( base::same_text ( verb, L"mute" ) || base::same_text ( verb, L"unmute" ) ) {

		strip->muted = base::same_text ( verb, L"mute" );
		note.add ( strip->muted ? L"Strip muted" : L"Strip plays" );

		return changed ( );

	}

	if ( base::same_text ( verb, L"remove" ) ) {

		project.strips.remove_at ( static_cast < size_t > ( index >= 0 ? index : model_seq_pick ) );
		model_seq_pick = -1;
		note.add ( L"Strip removed" );

		return changed ( );

	}

	note.add ( L"Sequencer ops: show, hide, toggle, kinds, list, size, add, set, place, crop, font, volume, move, mute, unmute, remove, clear, frame, render." );

	return false;

}