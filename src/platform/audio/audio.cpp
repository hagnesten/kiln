#include "platform/audio/audio.h"
#include "platform/clock/clock.h"
#include "platform/threads/threads.h"
#include "platform/syscalls/syscalls.h"

#if defined ( _WIN32 )

#include <windows.h>
#include <mmsystem.h>

bool platform::audio_play ( audio_out& out, const int16_t* samples, int64_t frames, int32_t channels, int32_t rate, int64_t start ) {

	audio_stop ( out );

	if ( !samples || frames <= 0 || start >= frames || channels < 1 || channels > 2 || rate <= 0 )
		return false;

	static_assert ( sizeof ( WAVEHDR ) <= sizeof ( out.header ), "header room" );

	WAVEFORMATEX format = { };
	HWAVEOUT device = nullptr;

	format.wFormatTag = WAVE_FORMAT_PCM;
	format.nChannels = static_cast < WORD > ( channels );
	format.nSamplesPerSec = static_cast < DWORD > ( rate );
	format.wBitsPerSample = 16;
	format.nBlockAlign = static_cast < WORD > ( channels * 2 );
	format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;

	if ( waveOutOpen ( &device, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL ) != MMSYSERR_NOERROR )
		return false;

	WAVEHDR* header = reinterpret_cast < WAVEHDR* > ( out.header );

	*header = WAVEHDR ( );
	header->lpData = reinterpret_cast < LPSTR > ( const_cast < int16_t* > ( samples + start * channels ) );
	header->dwBufferLength = static_cast < DWORD > ( ( frames - start ) * channels * 2 );

	if ( waveOutPrepareHeader ( device, header, sizeof ( WAVEHDR ) ) != MMSYSERR_NOERROR || waveOutWrite ( device, header, sizeof ( WAVEHDR ) ) != MMSYSERR_NOERROR ) {

		waveOutUnprepareHeader ( device, header, sizeof ( WAVEHDR ) );
		waveOutClose ( device );

		return false;

	}

	out.device = reinterpret_cast < uint64_t > ( device );
	out.queued = true;
	out.start = start;
	out.frames = frames;
	out.rate = rate;

	return true;

}

void platform::audio_stop ( audio_out& out ) {

	if ( !out.device )
		return;

	HWAVEOUT device = reinterpret_cast < HWAVEOUT > ( out.device );
	WAVEHDR* header = reinterpret_cast < WAVEHDR* > ( out.header );

	waveOutReset ( device );

	if ( out.queued )
		waveOutUnprepareHeader ( device, header, sizeof ( WAVEHDR ) );

	waveOutClose ( device );
	out.device = 0;
	out.queued = false;

}

bool platform::audio_playing ( const audio_out& out ) {

	if ( !out.device || !out.queued )
		return false;

	const WAVEHDR* header = reinterpret_cast < const WAVEHDR* > ( out.header );

	return ( header->dwFlags & WHDR_DONE ) == 0;

}

int64_t platform::audio_position ( const audio_out& out ) {

	if ( !out.device )
		return out.start;

	MMTIME time = { };

	time.wType = TIME_SAMPLES;

	if ( waveOutGetPosition ( reinterpret_cast < HWAVEOUT > ( out.device ), &time, sizeof ( time ) ) != MMSYSERR_NOERROR || time.wType != TIME_SAMPLES )
		return out.start;

	int64_t at = out.start + static_cast < int64_t > ( time.u.sample );

	return at < out.frames ? at : out.frames;

}

#elif defined ( __linux__ )

bool platform::alsa_open ( audio_out& out, int32_t channels, int32_t rate ) {

	for ( int32_t card = 0; card < 4; card++ )
		for ( int32_t device = 0; device < 4; device++ ) {

			char path [ 32 ] = "/dev/snd/pcmC0D0p";

			path [ 13 ] = static_cast < char > ( '0' + card );
			path [ 15 ] = static_cast < char > ( '0' + device );

			long handle = kernel::call ( kernel::OPENAT, kernel::HERE, reinterpret_cast < long > ( path ), kernel::READ_WRITE | kernel::CLOSE_ON_EXEC );

			if ( kernel::failed ( handle ) )
				continue;

			alsa_hw_params params;

			alsa_any ( params );
			alsa_mask ( params, 0, 3 );
			alsa_mask ( params, 1, 2 );
			alsa_mask ( params, 2, 0 );
			alsa_interval ( params, 0, 16 );
			alsa_interval ( params, 1, static_cast < uint32_t > ( 16 * channels ) );
			alsa_interval ( params, 2, static_cast < uint32_t > ( channels ) );
			alsa_interval ( params, 3, static_cast < uint32_t > ( rate ) );

			if ( !kernel::failed ( kernel::call ( kernel::IOCTL, handle, static_cast < long > ( alsa_hw_params_call ), reinterpret_cast < long > ( params.raw ) ) ) && !kernel::failed ( kernel::call ( kernel::IOCTL, handle, static_cast < long > ( alsa_prepare_call ), 0 ) ) ) {

				out.handle = handle;

				return true;

			}

			kernel::call ( kernel::CLOSE, handle );

		}

	return false;

}

uint32_t platform::alsa_feed ( void* argument ) {

	audio_out& out = *static_cast < audio_out* > ( argument );
	int64_t cursor = out.start;

	while ( !out.halt && cursor < out.device_frames ) {

		alsa_transfer transfer;
		int64_t left = out.device_frames - cursor;

		transfer.buffer = out.data + cursor * out.channels;
		transfer.frames = static_cast < uint64_t > ( left < alsa_chunk_frames ? left : alsa_chunk_frames );

		long result = kernel::call ( kernel::IOCTL, out.handle, static_cast < long > ( alsa_write_call ), reinterpret_cast < long > ( &transfer ) );

		if ( result == -32 ) {

			kernel::call ( kernel::IOCTL, out.handle, static_cast < long > ( alsa_prepare_call ), 0 );

			continue;

		}

		if ( kernel::failed ( result ) || transfer.result <= 0 )
			break;

		cursor += transfer.result;

	}

	if ( !out.halt )
		kernel::call ( kernel::IOCTL, out.handle, static_cast < long > ( alsa_drain_call ), 0 );

	out.finished = 1;

	return 0;

}

bool platform::audio_play ( audio_out& out, const int16_t* samples, int64_t frames, int32_t channels, int32_t rate, int64_t start ) {

	audio_stop ( out );

	if ( !samples || frames <= 0 || start >= frames || channels < 1 || channels > 2 || rate <= 0 )
		return false;

	out.data = samples;
	out.channels = channels;
	out.rate = rate;
	out.frames = frames;
	out.start = start;
	out.device_rate = rate;
	out.device_frames = frames;
	out.converted.clear ( );

	if ( !alsa_open ( out, channels, rate ) ) {

		if ( !alsa_open ( out, channels, alsa_fallback_rate ) )
			return false;

		double ratio = static_cast < double > ( rate ) / alsa_fallback_rate;
		int64_t made = static_cast < int64_t > ( static_cast < double > ( frames ) / ratio );

		out.converted.resize ( static_cast < size_t > ( made * channels ) );

		for ( int64_t f = 0; f < made; f++ ) {

			double at = static_cast < double > ( f ) * ratio;
			int64_t index = static_cast < int64_t > ( at );
			double blend = at - static_cast < double > ( index );
			int64_t next = index + 1 < frames ? index + 1 : index;

			for ( int32_t c = 0; c < channels; c++ ) {

				double a = samples [ index * channels + c ];
				double b = samples [ next * channels + c ];

				out.converted [ static_cast < size_t > ( f * channels + c ) ] = static_cast < int16_t > ( a + ( b - a ) * blend );

			}

		}

		out.data = out.converted.data ( );
		out.device_rate = alsa_fallback_rate;
		out.device_frames = made;
		out.start = static_cast < int64_t > ( static_cast < double > ( start ) / ratio );

	}

	out.halt = 0;
	out.finished = 0;
	out.began = counter ( );
	out.thread = start_thread ( alsa_feed, &out );

	if ( !out.thread ) {

		kernel::call ( kernel::CLOSE, out.handle );
		out.handle = -1;
		out.finished = 1;

		return false;

	}

	out.start = start;
	out.queued = true;

	return true;

}

void platform::audio_stop ( audio_out& out ) {

	if ( out.handle < 0 )
		return;

	out.halt = 1;
	kernel::call ( kernel::IOCTL, out.handle, static_cast < long > ( alsa_drop_call ), 0 );

	if ( out.thread )
		join_threads ( &out.thread, 1 );

	kernel::call ( kernel::CLOSE, out.handle );
	out.thread = nullptr;
	out.handle = -1;
	out.queued = false;
	out.finished = 1;

}

bool platform::audio_playing ( const audio_out& out ) {

	return out.handle >= 0 && !out.finished;

}

int64_t platform::audio_position ( const audio_out& out ) {

	if ( out.handle < 0 || out.rate <= 0 )
		return out.start;

	uint64_t rate = counter_rate ( );
	double seconds = rate ? static_cast < double > ( counter ( ) - out.began ) / static_cast < double > ( rate ) : 0.0;
	int64_t at = out.start + static_cast < int64_t > ( seconds * out.rate );

	return at < out.frames ? at : out.frames;

}

#else

bool platform::audio_play ( audio_out& out, const int16_t* samples, int64_t frames, int32_t channels, int32_t rate, int64_t start ) {

	out.start = start;

	return samples && frames > 0 && channels > 0 && rate > 0 && false;

}

void platform::audio_stop ( audio_out& out ) {

	out.queued = false;

}

bool platform::audio_playing ( const audio_out& out ) {

	return out.queued;

}

int64_t platform::audio_position ( const audio_out& out ) {

	return out.start;

}

#endif

void platform::alsa_any ( alsa_hw_params& params ) {

	for ( uint8_t& byte : params.raw )
		byte = 0;

	for ( int32_t k = 4; k < 4 + 3 * 32; k++ )
		params.raw [ k ] = 0xFF;

	for ( int32_t i = 0; i < 12; i++ ) {

		uint8_t* interval = params.raw + 260 + i * 12;

		interval [ 4 ] = interval [ 5 ] = interval [ 6 ] = interval [ 7 ] = 0xFF;

	}

	params.raw [ 512 ] = params.raw [ 513 ] = params.raw [ 514 ] = params.raw [ 515 ] = 0xFF;

}

void platform::alsa_mask ( alsa_hw_params& params, int32_t index, int32_t bit ) {

	uint8_t* mask = params.raw + 4 + index * 32;

	for ( int32_t k = 0; k < 32; k++ )
		mask [ k ] = 0;

	mask [ bit / 8 ] = static_cast < uint8_t > ( 1u << ( bit % 8 ) );

}

void platform::alsa_interval ( alsa_hw_params& params, int32_t index, uint32_t value ) {

	uint8_t* interval = params.raw + 260 + index * 12;

	for ( int32_t k = 0; k < 4; k++ ) {

		interval [ k ] = static_cast < uint8_t > ( value >> ( k * 8 ) );
		interval [ 4 + k ] = static_cast < uint8_t > ( value >> ( k * 8 ) );

	}

	interval [ 8 ] = 4;
	interval [ 9 ] = interval [ 10 ] = interval [ 11 ] = 0;

}