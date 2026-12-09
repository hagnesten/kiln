#include "assets/sequencer/sequencer.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"
#include "base/math/math.h"

const wchar_t* const assets::strip_kind_names [ strip_kind_count ] = { L"image", L"sequence", L"color", L"sound" };

const wchar_t* const assets::strip_blend_names [ 3 ] = { L"over", L"add", L"multiply" };

int32_t assets::seq_find_kind ( const wchar_t* name ) {

	for ( int32_t k = 0; name && k < strip_kind_count; k++ )
		if ( base::same_text ( strip_kind_names [ k ], name ) )
			return k;

	return -1;

}

int32_t assets::seq_length ( const seq_project& project ) {

	int32_t end = 0;

	for ( const seq_strip& strip : project.strips )
		end = base::max ( end, strip.start + strip.length );

	return end;

}

float assets::seq_strip_weight ( const seq_strip& strip, int32_t frame ) {

	if ( strip.muted || frame < strip.start || frame >= strip.start + strip.length )
		return 0.0f;

	float weight = base::max ( 0.0f, base::min ( 1.0f, strip.opacity ) );
	int32_t into = frame - strip.start;
	int32_t left = strip.start + strip.length - 1 - frame;

	if ( strip.fade_in > 0 && into < strip.fade_in )
		weight *= static_cast < float > ( into + 1 ) / static_cast < float > ( strip.fade_in + 1 );

	if ( strip.fade_out > 0 && left < strip.fade_out )
		weight *= static_cast < float > ( left + 1 ) / static_cast < float > ( strip.fade_out + 1 );

	return weight;

}

void assets::seq_frame_path ( const wchar_t* pattern, int32_t number, base::text& out ) {

	base::writer made;
	const wchar_t* at = pattern ? pattern : L"";

	while ( *at ) {

		if ( *at != L'#' ) {

			made.add ( *at++ );

			continue;

		}

		int32_t digits = 0;

		while ( at [ digits ] == L'#' )
			digits++;

		base::writer number_text;

		number_text.number ( number );

		for ( int32_t pad = base::text_length ( number_text.text ( ) ); pad < digits; pad++ )
			made.add ( L'0' );

		made.add ( number_text.text ( ) );
		at += digits;

	}

	out = base::text ( made.text ( ) );

}

void assets::seq_frame ( const seq_project& project, int32_t frame, seq_fetch fetch, void* context, base::list < float >& rgb ) {

	size_t pixels = static_cast < size_t > ( project.width ) * static_cast < size_t > ( project.height );

	rgb.fill ( pixels * 3, 0.0f );

	for ( int32_t channel = 0; channel < seq_channel_count; channel++ ) {

		for ( const seq_strip& strip : project.strips ) {

			if ( strip.channel != channel || strip.kind == strip_kind::SOUND )
				continue;

			float weight = seq_strip_weight ( strip, frame );

			if ( weight <= 0.0f )
				continue;

			seq_image image;
			bool sampled = false;

			if ( strip.kind != strip_kind::COLOR && fetch ) {

				base::text path;

				if ( strip.kind == strip_kind::SEQUENCE )
					seq_frame_path ( strip.path.get ( ), strip.offset + frame - strip.start, path );
				else
					path = strip.path;

				sampled = fetch ( context, path.get ( ), image ) && image.width > 0 && image.height > 0 && image.bgra;

				if ( !sampled )
					continue;

			}

			float fit = sampled ? base::min ( static_cast < float > ( project.width ) / static_cast < float > ( image.width ), static_cast < float > ( project.height ) / static_cast < float > ( image.height ) ) : 1.0f;
			float shown_w = sampled ? static_cast < float > ( image.width ) * fit : static_cast < float > ( project.width );
			float shown_h = sampled ? static_cast < float > ( image.height ) * fit : static_cast < float > ( project.height );
			float left = ( static_cast < float > ( project.width ) - shown_w ) * 0.5f;
			float top = ( static_cast < float > ( project.height ) - shown_h ) * 0.5f;

			for ( int32_t y = 0; y < project.height; y++ ) {

				float sy = ( static_cast < float > ( y ) + 0.5f - top ) / ( sampled ? fit : 1.0f );

				if ( sampled && ( sy < 0.0f || sy >= static_cast < float > ( image.height ) ) )
					continue;

				for ( int32_t x = 0; x < project.width; x++ ) {

					float source [ 3 ] = { strip.color [ 0 ], strip.color [ 1 ], strip.color [ 2 ] };
					float alpha = weight;

					if ( sampled ) {

						float sx = ( static_cast < float > ( x ) + 0.5f - left ) / fit;

						if ( sx < 0.0f || sx >= static_cast < float > ( image.width ) )
							continue;

						const uint8_t* texel = image.bgra + ( static_cast < size_t > ( static_cast < int32_t > ( sy ) ) * static_cast < size_t > ( image.width ) + static_cast < size_t > ( static_cast < int32_t > ( sx ) ) ) * 4;

						source [ 0 ] = static_cast < float > ( texel [ 2 ] ) / 255.0f;
						source [ 1 ] = static_cast < float > ( texel [ 1 ] ) / 255.0f;
						source [ 2 ] = static_cast < float > ( texel [ 0 ] ) / 255.0f;
						alpha *= static_cast < float > ( texel [ 3 ] ) / 255.0f;

					}

					float* target = rgb.data ( ) + ( static_cast < size_t > ( y ) * static_cast < size_t > ( project.width ) + static_cast < size_t > ( x ) ) * 3;

					for ( int32_t k = 0; k < 3; k++ ) {

						float mixed = strip.blend == 1 ? target [ k ] + source [ k ] : strip.blend == 2 ? target [ k ] * source [ k ] : source [ k ];

						target [ k ] = target [ k ] + ( mixed - target [ k ] ) * alpha;

					}

				}

			}

		}

	}

}

bool assets::seq_has_sound ( const seq_project& project ) {

	for ( const seq_strip& strip : project.strips )
		if ( strip.kind == strip_kind::SOUND && !strip.muted )
			return true;

	return false;

}

void assets::seq_mix_audio ( const seq_project& project, seq_fetch_sound fetch, void* context, base::list < int16_t >& out ) {

	int32_t frames = seq_length ( project );
	int64_t total = static_cast < int64_t > ( frames ) * seq_audio_rate / base::max ( project.fps, 1 );
	base::list < float > mix;

	mix.fill ( static_cast < size_t > ( total ) * 2, 0.0f );

	for ( const seq_strip& strip : project.strips ) {

		if ( strip.kind != strip_kind::SOUND || strip.muted || !fetch )
			continue;

		const wav_sound* sound = fetch ( context, strip.path.get ( ) );

		if ( !sound )
			continue;

		int64_t first = static_cast < int64_t > ( strip.start ) * seq_audio_rate / project.fps;
		int64_t last = static_cast < int64_t > ( strip.start + strip.length ) * seq_audio_rate / project.fps;
		double skip = static_cast < double > ( strip.offset ) / static_cast < double > ( project.fps );

		for ( int64_t s = base::max ( first, static_cast < int64_t > ( 0 ) ); s < last && s < total; s++ ) {

			int32_t frame = static_cast < int32_t > ( s * project.fps / seq_audio_rate );
			float gain = seq_strip_weight ( strip, frame );
			double seconds = static_cast < double > ( s - first ) / static_cast < double > ( seq_audio_rate ) + skip;

			for ( int32_t c = 0; c < 2; c++ )
				mix [ static_cast < size_t > ( s * 2 + c ) ] += wav_sample ( *sound, seconds, c ) * gain;

		}

	}

	out.resize ( mix.size ( ) );

	for ( size_t i = 0; i < mix.size ( ); i++ )
		out [ i ] = static_cast < int16_t > ( base::clamp ( math::round_int ( mix [ i ] * 32767.0f ), -32768, 32767 ) );

}

void assets::seq_to_bgra ( const base::list < float >& rgb, base::list < uint8_t >& bgra ) {

	size_t pixels = rgb.size ( ) / 3;

	bgra.resize ( pixels * 4 );

	for ( size_t i = 0; i < pixels; i++ ) {

		for ( int32_t k = 0; k < 3; k++ )
			bgra [ i * 4 + static_cast < size_t > ( 2 - k ) ] = static_cast < uint8_t > ( base::clamp ( math::round_int ( rgb [ i * 3 + static_cast < size_t > ( k ) ] * 255.0f ), 0, 255 ) );

		bgra [ i * 4 + 3 ] = 255;

	}

}