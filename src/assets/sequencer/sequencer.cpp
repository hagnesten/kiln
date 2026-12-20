#include "assets/sequencer/sequencer.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"
#include "base/math/math.h"

const wchar_t* const assets::strip_kind_names [ strip_kind_count ] = { L"image", L"sequence", L"color", L"sound", L"text", L"video" };

const wchar_t* const assets::seq_glyph_letters = L" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,:!?-+'/()%&";

const uint8_t assets::seq_glyphs [ seq_glyph_count ] [ 7 ] = {
	{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }, { 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 }, { 0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E }, { 0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E }, { 0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E },
	{ 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F }, { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 }, { 0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F }, { 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 }, { 0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E },
	{ 0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C }, { 0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11 }, { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F }, { 0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11 }, { 0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11 },
	{ 0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E }, { 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10 }, { 0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D }, { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 }, { 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E },
	{ 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 }, { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E }, { 0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04 }, { 0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A }, { 0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11 },
	{ 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04 }, { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F }, { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E }, { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E }, { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F },
	{ 0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E }, { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 }, { 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E }, { 0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E }, { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 },
	{ 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E }, { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C }, { 0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C }, { 0x00, 0x00, 0x00, 0x00, 0x0C, 0x04, 0x08 }, { 0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00 },
	{ 0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04 }, { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04 }, { 0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00 }, { 0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00 }, { 0x04, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00 },
	{ 0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10 }, { 0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02 }, { 0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08 }, { 0x18, 0x19, 0x02, 0x04, 0x08, 0x13, 0x03 }, { 0x0C, 0x12, 0x14, 0x08, 0x15, 0x12, 0x0D }
};

int32_t assets::seq_text_width ( const wchar_t* text ) {

	int32_t letters = base::text_length ( text ? text : L"" );

	return letters > 0 ? letters * 6 - 1 : 0;

}

void assets::seq_text_picture ( const seq_project& project, const seq_strip& strip, const render::typeface* face, seq_picture& out ) {

	const wchar_t* text = strip.path.get ( ) ? strip.path.get ( ) : L"";
	uint8_t tint [ 3 ];

	out = seq_picture ( );

	for ( int32_t k = 0; k < 3; k++ )
		tint [ k ] = static_cast < uint8_t > ( base::clamp ( math::round_int ( strip.color [ k ] * 255.0f ), 0, 255 ) );

	auto paint = [ & ] ( int32_t x, int32_t y, float cover ) {

		if ( x < 0 || y < 0 || x >= out.width || y >= out.height || cover <= 0.0f )
			return;

		uint8_t* p = out.bgra.data ( ) + ( static_cast < size_t > ( y ) * static_cast < size_t > ( out.width ) + static_cast < size_t > ( x ) ) * 4;
		uint8_t alpha = static_cast < uint8_t > ( base::clamp ( math::round_int ( cover * 255.0f ), 0, 255 ) );

		p [ 0 ] = tint [ 2 ];
		p [ 1 ] = tint [ 1 ];
		p [ 2 ] = tint [ 0 ];
		p [ 3 ] = base::max ( p [ 3 ], alpha );

	};

	if ( face && face->loaded ( ) && *text ) {

		float size = ( strip.text_size > 0.0f ? strip.text_size : seq_text_size_default ) * 0.01f * static_cast < float > ( project.height );
		float tall = base::max ( face->ascent - face->descent, 1.0f );
		float scale = size / tall;
		float pen = 0.0f;
		uint16_t previous = 0;
		int32_t letters = base::text_length ( text );

		for ( int32_t i = 0; i < letters; i++ ) {

			uint16_t glyph = face->glyph_index ( static_cast < uint32_t > ( text [ i ] ) );

			if ( previous )
				pen += face->kerning ( previous, glyph ) * scale;

			pen += face->advance ( glyph ) * scale;
			previous = glyph;

		}

		int32_t pad = 2;
		int32_t baseline = pad + static_cast < int32_t > ( math::ceil ( face->ascent * scale ) );

		out.width = base::min ( static_cast < int32_t > ( math::ceil ( pen ) ) + pad * 2, seq_text_side_limit );
		out.height = base::min ( baseline + static_cast < int32_t > ( math::ceil ( -face->descent * scale ) ) + pad, seq_text_side_limit );
		out.bgra.fill ( static_cast < size_t > ( out.width ) * static_cast < size_t > ( out.height ) * 4, 0 );
		pen = static_cast < float > ( pad );
		previous = 0;

		for ( int32_t i = 0; i < letters; i++ ) {

			uint16_t glyph = face->glyph_index ( static_cast < uint32_t > ( text [ i ] ) );
			render::outline shape;
			render::glyph_bitmap bitmap;

			if ( previous )
				pen += face->kerning ( previous, glyph ) * scale;

			float whole = math::floor ( pen );

			if ( face->glyph_outline ( glyph, shape ) ) {

				render::rasterize ( shape, scale, pen - whole, bitmap );

				for ( int32_t y = 0; y < bitmap.height; y++ )
					for ( int32_t x = 0; x < bitmap.width; x++ )
						paint ( static_cast < int32_t > ( whole ) + bitmap.left + x, baseline + bitmap.top + y, static_cast < float > ( bitmap.alpha [ static_cast < size_t > ( y * bitmap.width + x ) ] ) / 255.0f );

			}

			pen += face->advance ( glyph ) * scale;
			previous = glyph;

		}

		return;

	}

	int32_t cells = seq_text_width ( text );

	if ( cells <= 0 || project.width < 8 || project.height < 8 )
		return;

	int32_t scale = strip.text_size > 0.0f ? base::max ( 1, math::round_int ( strip.text_size * 0.01f * static_cast < float > ( project.height ) / 7.0f ) ) : base::max ( 1, base::min ( project.height / 90, ( project.width - project.width / 10 ) / cells ) );

	out.width = base::min ( cells * scale, seq_text_side_limit );
	out.height = base::min ( 7 * scale, seq_text_side_limit );
	out.bgra.fill ( static_cast < size_t > ( out.width ) * static_cast < size_t > ( out.height ) * 4, 0 );

	for ( int32_t i = 0; text [ i ]; i++ ) {

		wchar_t letter = text [ i ] >= L'a' && text [ i ] <= L'z' ? static_cast < wchar_t > ( text [ i ] - L'a' + L'A' ) : text [ i ];
		int32_t glyph = 41;

		for ( int32_t g = 0; g < seq_glyph_count; g++ )
			if ( seq_glyph_letters [ g ] == letter )
				glyph = g;

		for ( int32_t row = 0; row < 7; row++ )
			for ( int32_t column = 0; column < 5; column++ ) {

				if ( !( seq_glyphs [ glyph ] [ row ] & ( 0x10 >> column ) ) )
					continue;

				for ( int32_t y = row * scale; y < ( row + 1 ) * scale; y++ )
					for ( int32_t x = ( i * 6 + column ) * scale; x < ( i * 6 + column + 1 ) * scale; x++ )
						paint ( x, y, 1.0f );

			}

	}

}

const wchar_t* const assets::strip_blend_names [ 3 ] = { L"over", L"add", L"multiply" };

const wchar_t* const assets::strip_wipe_names [ 3 ] = { L"fade", L"wipe across", L"wipe down" };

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

	return strip.wipe ? weight : weight * seq_strip_reveal ( strip, frame );

}

float assets::seq_strip_reveal ( const seq_strip& strip, int32_t frame ) {

	int32_t into = frame - strip.start;
	int32_t left = strip.start + strip.length - 1 - frame;
	float shown = 1.0f;

	if ( strip.fade_in > 0 && into < strip.fade_in )
		shown *= static_cast < float > ( into + 1 ) / static_cast < float > ( strip.fade_in + 1 );

	if ( strip.fade_out > 0 && left < strip.fade_out )
		shown *= static_cast < float > ( left + 1 ) / static_cast < float > ( strip.fade_out + 1 );

	return shown;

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

void assets::seq_frame ( const seq_project& project, int32_t frame, seq_fetch fetch, void* context, base::list < float >& rgb, seq_fetch_font fonts ) {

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
			seq_picture lettering;
			bool sampled = false;
			bool text = strip.kind == strip_kind::TEXT;

			if ( text ) {

				seq_text_picture ( project, strip, fonts && !strip.font.empty ( ) ? fonts ( context, strip.font.get ( ) ) : nullptr, lettering );

				if ( lettering.width <= 0 || lettering.height <= 0 )
					continue;

				image.width = lettering.width;
				image.height = lettering.height;
				image.bgra = lettering.bgra.data ( );
				sampled = true;

			} else if ( strip.kind != strip_kind::COLOR && fetch ) {

				base::text path;

				if ( strip.kind == strip_kind::SEQUENCE )
					seq_frame_path ( strip.path.get ( ), strip.offset + frame - strip.start, path );
				else if ( strip.kind == strip_kind::VIDEO )
					path = base::text ( base::writer ( ).add ( strip.path.get ( ) ).add ( L"?" ).number ( strip.offset + frame - strip.start ).text ( ) );
				else
					path = strip.path;

				sampled = fetch ( context, path.get ( ), image ) && image.width > 0 && image.height > 0 && image.bgra;

				if ( !sampled )
					continue;

			}

			float size = base::clamp ( strip.scale, 0.01f, 16.0f );
			float fit = ( sampled && !text ? base::min ( static_cast < float > ( project.width ) / static_cast < float > ( image.width ), static_cast < float > ( project.height ) / static_cast < float > ( image.height ) ) : 1.0f ) * size;
			float shown_w = sampled ? static_cast < float > ( image.width ) * fit : static_cast < float > ( project.width ) * size;
			float shown_h = sampled ? static_cast < float > ( image.height ) * fit : static_cast < float > ( project.height ) * size;
			float left = ( static_cast < float > ( project.width ) - shown_w ) * 0.5f + strip.place [ 0 ] * static_cast < float > ( project.width );
			float top = ( static_cast < float > ( project.height ) - shown_h ) * 0.5f + strip.place [ 1 ] * static_cast < float > ( project.height );

			if ( text ) {

				float center = static_cast < float > ( project.height ) * static_cast < float > ( strip.offset > 0 ? base::min ( strip.offset, 100 ) : 50 ) * 0.01f;

				left = math::floor ( ( static_cast < float > ( project.width ) - shown_w ) * 0.5f ) + strip.place [ 0 ] * static_cast < float > ( project.width );
				top = base::clamp ( math::floor ( center - shown_h * 0.5f + 0.5f ), 0.0f, base::max ( static_cast < float > ( project.height ) - shown_h, 0.0f ) ) + strip.place [ 1 ] * static_cast < float > ( project.height );

			}

			float reveal = strip.wipe ? seq_strip_reveal ( strip, frame ) : 1.0f;
			float middle_x = left + shown_w * 0.5f;
			float middle_y = top + shown_h * 0.5f;
			float sine = 0.0f;
			float cosine = 1.0f;
			float crop [ 4 ];

			for ( int32_t k = 0; k < 4; k++ )
				crop [ k ] = base::clamp ( strip.crop [ k ], 0.0f, seq_crop_most );

			math::sin_cos ( math::radians ( strip.turn ), sine, cosine );

			float reach_x = math::abs ( cosine ) * shown_w * 0.5f + math::abs ( sine ) * shown_h * 0.5f;
			float reach_y = math::abs ( sine ) * shown_w * 0.5f + math::abs ( cosine ) * shown_h * 0.5f;
			int32_t first_y = base::max ( 0, static_cast < int32_t > ( math::floor ( middle_y - reach_y ) ) - 1 );
			int32_t last_y = base::min ( project.height, static_cast < int32_t > ( math::ceil ( middle_y + reach_y ) ) + 1 );
			int32_t first_x = base::max ( 0, static_cast < int32_t > ( math::floor ( middle_x - reach_x ) ) - 1 );
			int32_t last_x = base::min ( project.width, static_cast < int32_t > ( math::ceil ( middle_x + reach_x ) ) + 1 );

			for ( int32_t y = first_y; y < last_y; y++ ) {

				if ( strip.wipe == 2 && ( static_cast < float > ( y ) + 0.5f ) / static_cast < float > ( project.height ) > reveal )
					continue;

				for ( int32_t x = first_x; x < last_x; x++ ) {

					float source [ 3 ] = { strip.color [ 0 ], strip.color [ 1 ], strip.color [ 2 ] };
					float alpha = weight;

					if ( strip.wipe == 1 && ( static_cast < float > ( x ) + 0.5f ) / static_cast < float > ( project.width ) > reveal )
						continue;

					float dx = static_cast < float > ( x ) + 0.5f - middle_x;
					float dy = static_cast < float > ( y ) + 0.5f - middle_y;
					float across = ( dx * cosine - dy * sine + shown_w * 0.5f ) / shown_w;
					float down = ( dx * sine + dy * cosine + shown_h * 0.5f ) / shown_h;

					if ( across < crop [ 0 ] || across >= 1.0f - crop [ 2 ] || down < crop [ 1 ] || down >= 1.0f - crop [ 3 ] )
						continue;

					if ( sampled ) {

						int32_t sx = base::min ( static_cast < int32_t > ( across * static_cast < float > ( image.width ) ), image.width - 1 );
						int32_t sy = base::min ( static_cast < int32_t > ( down * static_cast < float > ( image.height ) ), image.height - 1 );
						const uint8_t* texel = image.bgra + ( static_cast < size_t > ( sy ) * static_cast < size_t > ( image.width ) + static_cast < size_t > ( sx ) ) * 4;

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
		if ( ( strip.kind == strip_kind::SOUND || ( strip.kind == strip_kind::VIDEO && strip.volume > 0.0f ) ) && !strip.muted )
			return true;

	return false;

}

bool assets::seq_mix_audio ( const seq_project& project, seq_fetch_sound fetch, void* context, base::list < int16_t >& out ) {

	int32_t frames = seq_length ( project );
	int64_t total = static_cast < int64_t > ( frames ) * seq_audio_rate / base::max ( project.fps, 1 );
	base::list < float > mix;

	bool heard = false;

	mix.fill ( static_cast < size_t > ( total ) * 2, 0.0f );

	for ( const seq_strip& strip : project.strips ) {

		bool from_video = strip.kind == strip_kind::VIDEO && strip.volume > 0.0f;

		if ( ( strip.kind != strip_kind::SOUND && !from_video ) || strip.muted || !fetch )
			continue;

		const wav_sound* sound = fetch ( context, strip.path.get ( ) );

		if ( !sound )
			continue;

		float level = from_video ? base::clamp ( strip.volume, 0.0f, 4.0f ) : 1.0f;

		heard = true;

		int64_t first = static_cast < int64_t > ( strip.start ) * seq_audio_rate / project.fps;
		int64_t last = static_cast < int64_t > ( strip.start + strip.length ) * seq_audio_rate / project.fps;
		double skip = static_cast < double > ( strip.offset ) / static_cast < double > ( project.fps );

		for ( int64_t s = base::max ( first, static_cast < int64_t > ( 0 ) ); s < last && s < total; s++ ) {

			int32_t frame = static_cast < int32_t > ( s * project.fps / seq_audio_rate );
			float gain = seq_strip_weight ( strip, frame );
			double seconds = static_cast < double > ( s - first ) / static_cast < double > ( seq_audio_rate ) + skip;

			for ( int32_t c = 0; c < 2; c++ )
				mix [ static_cast < size_t > ( s * 2 + c ) ] += wav_sample ( *sound, seconds, c ) * gain * level;

		}

	}

	out.resize ( mix.size ( ) );

	for ( size_t i = 0; i < mix.size ( ); i++ )
		out [ i ] = static_cast < int16_t > ( base::clamp ( math::round_int ( mix [ i ] * 32767.0f ), -32768, 32767 ) );

	return heard;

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