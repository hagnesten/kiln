#include "editor/tools/scene_sound/scene_sound.h"
#include "editor/shared/disk/disk.h"
#include "assets/wav/wav.h"
#include "assets/audio/mp3/mp3.h"
#include "assets/audio/vsnd/vsnd.h"
#include "platform/audio/audio.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void models::sound_to_stereo ( assets::sound_pcm& sound ) {

	if ( sound.channels == 2 || sound.channels < 1 )
		return;

	int32_t source = sound.channels;
	int64_t frames = static_cast < int64_t > ( sound.samples.count ( ) ) / source;
	base::list < int16_t > stereo;

	stereo.resize ( static_cast < size_t > ( frames * 2 ) );

	for ( int64_t f = 0; f < frames; f++ ) {

		int16_t left = sound.samples [ static_cast < size_t > ( f * source ) ];
		int16_t right = source > 1 ? sound.samples [ static_cast < size_t > ( f * source + 1 ) ] : left;

		stereo [ static_cast < size_t > ( f * 2 ) ] = left;
		stereo [ static_cast < size_t > ( f * 2 + 1 ) ] = right;

	}

	sound.samples = static_cast < base::list < int16_t >&& > ( stereo );
	sound.channels = 2;

}

bool models::load_scene_sound ( const wchar_t* path, assets::sound_pcm& out, base::text& problem ) {

	base::list < uint8_t > bytes;
	base::writer native;

	out = assets::sound_pcm ( );

	if ( !path || !*path ) {

		problem = base::text ( L"give the path of a .wav, .mp3 or .vsnd_c file" );

		return false;

	}

	disk::native_path ( path, native );

	if ( !disk::read_bytes_from_disk ( native.text ( ), bytes ) || bytes.count ( ) < 12 ) {

		problem = base::text ( L"the sound file could not be read" );

		return false;

	}

	const uint8_t* data = bytes.data ( );
	uint64_t size = static_cast < uint64_t > ( bytes.count ( ) );
	bool decoded = false;

	if ( data [ 0 ] == 'R' && data [ 1 ] == 'I' && data [ 2 ] == 'F' && data [ 3 ] == 'F' ) {

		assets::wav_sound wav;

		if ( assets::read_wav ( data, size, wav ) && wav.channels > 0 && wav.rate > 0 ) {

			out.rate = wav.rate;
			out.channels = wav.channels;
			out.samples.resize ( wav.samples.size ( ) );

			for ( size_t i = 0; i < wav.samples.size ( ); i++ )
				out.samples [ i ] = static_cast < int16_t > ( base::clamp ( wav.samples [ i ], -1.0f, 1.0f ) * 32767.0f );

			decoded = true;

		}

	} else if ( base::ends_with_folded ( path, L".vsnd_c" ) ) {

		assets::vsnd_info info;

		decoded = assets::read_vsnd ( data, size, info ) && assets::decode_vsnd ( data, size, info, out );

	} else
		decoded = assets::decode_mp3 ( data, size, out );

	if ( !decoded || out.rate <= 0 || out.channels <= 0 || out.samples.empty ( ) ) {

		problem = base::text ( L"not a sound Kiln can decode; use PCM or ADPCM .wav, .mp3 or a game .vsnd_c" );
		out = assets::sound_pcm ( );

		return false;

	}

	sound_to_stereo ( out );

	return true;

}

void models::sound_peaks ( const assets::sound_pcm& sound, base::list < float >& out ) {

	out.clear ( );

	if ( sound.rate <= 0 || sound.channels <= 0 )
		return;

	int64_t frames = static_cast < int64_t > ( sound.samples.count ( ) ) / sound.channels;
	int64_t bucket = base::max ( static_cast < int64_t > ( sound.rate / sound_peaks_per_second ), static_cast < int64_t > ( 1 ) );

	for ( int64_t first = 0; first < frames; first += bucket ) {

		float low = 0.0f;
		float high = 0.0f;

		for ( int64_t f = first; f < first + bucket && f < frames; f++ )
			for ( int32_t c = 0; c < sound.channels; c++ ) {

				float value = static_cast < float > ( sound.samples [ static_cast < size_t > ( f * sound.channels + c ) ] ) / 32768.0f;

				low = base::min ( low, value );
				high = base::max ( high, value );

			}

		out.push ( low );
		out.push ( high );

	}

}

double models::sound_seconds_at ( const scene_sound& sound, float frame, float fps ) {

	return static_cast < double > ( frame - sound.start ) / static_cast < double > ( fps > 0.0f ? fps : 24.0f );

}

void models::scale_sound ( const assets::sound_pcm& sound, float volume, base::list < int16_t >& out ) {

	out.resize ( sound.samples.size ( ) );

	for ( size_t i = 0; i < sound.samples.size ( ); i++ )
		out [ i ] = static_cast < int16_t > ( base::clamp ( static_cast < float > ( sound.samples [ i ] ) * volume, -32768.0f, 32767.0f ) );

}

void models::mix_scene_sound ( const scene_sound& sound, float first_frame, float frames_per_second, float scene_fps, int32_t frames, float video_fps, int32_t rate, base::list < int16_t >& out ) {

	out.clear ( );

	if ( !sound.loaded || sound.muted || frames <= 0 || video_fps <= 0.0f || rate <= 0 )
		return;

	int64_t length = static_cast < int64_t > ( static_cast < double > ( frames ) / video_fps * rate );
	int64_t source_frames = static_cast < int64_t > ( sound.pcm.samples.count ( ) ) / 2;

	out.fill ( static_cast < size_t > ( length * 2 ), 0 );

	for ( int64_t s = 0; s < length; s++ ) {

		double video_seconds = static_cast < double > ( s ) / rate;
		float frame = first_frame + static_cast < float > ( video_seconds * frames_per_second );
		double at = sound_seconds_at ( sound, frame, scene_fps ) * sound.pcm.rate;
		int64_t index = static_cast < int64_t > ( math::floor ( static_cast < float > ( at ) ) );
		float blend = static_cast < float > ( at - static_cast < double > ( index ) );

		if ( index < 0 || index + 1 >= source_frames )
			continue;

		for ( int32_t c = 0; c < 2; c++ ) {

			float a = sound.pcm.samples [ static_cast < size_t > ( index * 2 + c ) ];
			float b = sound.pcm.samples [ static_cast < size_t > ( index * 2 + 2 + c ) ];

			out [ static_cast < size_t > ( s * 2 + c ) ] = static_cast < int16_t > ( base::clamp ( ( a + ( b - a ) * blend ) * sound.volume, -32768.0f, 32767.0f ) );

		}

	}

}

bool models::editor::model_timeline_sound ( const wchar_t* op, const wchar_t* path, double start, double volume, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";

	auto describe = [ & ] ( ) {

		if ( !model_sound.loaded ) {

			note.add ( L"No sound on the timeline." );

			return;

		}

		double seconds = static_cast < double > ( assets::sound_frames ( model_sound.pcm ) ) / model_sound.pcm.rate;

		note.add ( L"Sound " ).add ( model_sound.path.get ( ) ).add ( L": " ).fixed ( seconds, 2 ).add ( L" s at " ).number ( model_sound.pcm.rate ).add ( L" Hz from frame " ).fixed ( model_sound.start, 0 ).add ( L" to " ).fixed ( model_sound.start + static_cast < float > ( seconds ) * model_scene_fps, 0 ).add ( L", volume " ).fixed ( model_sound.volume, 2 ).add ( model_sound.muted ? L", muted" : L"" );

	};

	if ( base::same_text ( verb, L"load" ) ) {

		base::text problem;
		assets::sound_pcm loaded;

		if ( !load_scene_sound ( path, loaded, problem ) ) {

			note.add ( L"No sound loaded: " ).add ( problem.get ( ) );

			return false;

		}

		model_sound_stop ( );
		model_sound = scene_sound ( );
		model_sound.path = base::text ( path );
		model_sound.pcm = static_cast < assets::sound_pcm&& > ( loaded );
		model_sound.start = start > -1e29 ? static_cast < float > ( start ) : static_cast < float > ( model_scene_start );
		model_sound.loaded = true;
		sound_peaks ( model_sound.pcm, model_sound.peaks );
		model_sound_revision++;
		describe ( );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"state" ) ) {

		describe ( );

		return true;

	}

	if ( !model_sound.loaded ) {

		note.add ( L"Load a sound first: op load with a .wav, .mp3 or .vsnd_c path." );

		return false;

	}

	if ( base::same_text ( verb, L"start" ) )
		model_sound.start = static_cast < float > ( start > -1e29 ? start : model_scene_time );
	else if ( base::same_text ( verb, L"volume" ) )
		model_sound.volume = static_cast < float > ( base::clamp ( volume, 0.0, 4.0 ) );
	else if ( base::same_text ( verb, L"mute" ) || base::same_text ( verb, L"unmute" ) )
		model_sound.muted = base::same_text ( verb, L"mute" );
	else if ( base::same_text ( verb, L"clear" ) ) {

		model_sound_stop ( );
		model_sound = scene_sound ( );
		model_sound_revision++;
		note.add ( L"Removed the timeline sound." );
		redraw ( 2 );

		return true;

	} else {

		note.add ( L"Unknown op " ).add ( verb ).add ( L"; use state, load, start, volume, mute, unmute or clear." );

		return false;

	}

	model_sound_stop ( );
	model_sound_revision++;
	describe ( );
	redraw ( 2 );

	return true;

}

void models::editor::model_sound_stop ( ) {

	platform::audio_stop ( model_sound_out );
	model_sound_live = false;

}

bool models::editor::model_sound_play_from ( float frame, double seconds_long ) {

	if ( !model_sound.loaded || model_sound.muted || model_sound.pcm.rate <= 0 )
		return false;

	int64_t frames = assets::sound_frames ( model_sound.pcm );
	int64_t at = static_cast < int64_t > ( sound_seconds_at ( model_sound, frame, model_scene_fps ) * model_sound.pcm.rate );

	if ( at < 0 || at >= frames )
		return false;

	if ( model_sound_scaled_revision != model_sound_revision || model_sound_scaled_volume != model_sound.volume ) {

		scale_sound ( model_sound.pcm, model_sound.volume, model_sound_buffer );
		model_sound_scaled_revision = model_sound_revision;
		model_sound_scaled_volume = model_sound.volume;

	}

	int64_t end = seconds_long > 0.0 ? base::min ( frames, at + static_cast < int64_t > ( seconds_long * model_sound.pcm.rate ) ) : frames;

	model_sound_live = platform::audio_play ( model_sound_out, model_sound_buffer.data ( ), end, 2, model_sound.pcm.rate, at );

	return model_sound_live;

}

void models::editor::model_sound_sync ( ) {

	if ( !model_sound.loaded || model_sound.muted || !model_scene_playing )
		return;

	double wanted = sound_seconds_at ( model_sound, model_scene_time, model_scene_fps );
	double length = static_cast < double > ( assets::sound_frames ( model_sound.pcm ) ) / model_sound.pcm.rate;

	if ( wanted < 0.0 || wanted >= length ) {

		if ( model_sound_live )
			model_sound_stop ( );

		return;

	}

	double heard = static_cast < double > ( platform::audio_position ( model_sound_out ) ) / model_sound.pcm.rate;

	if ( !model_sound_live || !platform::audio_playing ( model_sound_out ) || math::abs ( static_cast < float > ( heard - wanted ) ) > sound_drift_seconds )
		model_sound_play_from ( model_scene_time, 0.0 );

}