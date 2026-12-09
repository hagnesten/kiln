#include "assets/text_out/text_out.h"

void assets::put_ascii ( base::list < uint8_t >& out, const char* text ) {

	for ( const char* p = text; p && *p; p++ )
		out.push ( static_cast < uint8_t > ( *p ) );

}

void assets::put_whole ( base::list < uint8_t >& out, int64_t value ) {

	char digits [ 24 ] = { };
	int32_t d = 0;
	uint64_t magnitude = value < 0 ? static_cast < uint64_t > ( -( value + 1 ) ) + 1 : static_cast < uint64_t > ( value );

	if ( value < 0 )
		out.push ( '-' );

	do {

		digits [ d++ ] = static_cast < char > ( '0' + magnitude % 10 );
		magnitude /= 10;

	} while ( magnitude && d < 23 );

	while ( d > 0 )
		out.push ( static_cast < uint8_t > ( digits [ --d ] ) );

}

void assets::put_real ( base::list < uint8_t >& out, double value, int32_t decimals ) {

	if ( value != value || value > 1e15 || value < -1e15 ) {

		out.push ( '0' );

		return;

	}

	double factor = 1.0;

	for ( int32_t i = 0; i < decimals; i++ )
		factor *= 10.0;

	bool negative = value < 0.0;
	uint64_t scaled = static_cast < uint64_t > ( ( negative ? -value : value ) * factor + 0.5 );
	uint64_t whole = scaled / static_cast < uint64_t > ( factor );
	uint64_t part = scaled % static_cast < uint64_t > ( factor );

	if ( negative && scaled )
		out.push ( '-' );

	put_whole ( out, static_cast < int64_t > ( whole ) );

	if ( decimals <= 0 || part == 0 )
		return;

	char digits [ 24 ] = { };

	for ( int32_t i = decimals - 1; i >= 0; i-- ) {

		digits [ i ] = static_cast < char > ( '0' + part % 10 );
		part /= 10;

	}

	int32_t used = decimals;

	while ( used > 0 && digits [ used - 1 ] == '0' )
		used--;

	out.push ( '.' );

	for ( int32_t i = 0; i < used; i++ )
		out.push ( static_cast < uint8_t > ( digits [ i ] ) );

}

bool assets::scan_real ( const char*& at, const char* end, double& out ) {

	while ( at < end && !( ( *at >= '0' && *at <= '9' ) || *at == '-' || *at == '+' || *at == '.' ) ) {

		if ( *at == ']' || *at == '<' )
			return false;

		at++;

	}

	if ( at >= end )
		return false;

	bool negative = false;

	if ( *at == '-' || *at == '+' ) {

		negative = *at == '-';
		at++;

	}

	double value = 0.0;
	bool digits = false;

	while ( at < end && *at >= '0' && *at <= '9' ) {

		value = value * 10.0 + ( *at - '0' );
		digits = true;
		at++;

	}

	if ( at < end && *at == '.' ) {

		double scale = 0.1;

		at++;

		while ( at < end && *at >= '0' && *at <= '9' ) {

			value += ( *at - '0' ) * scale;
			scale *= 0.1;
			digits = true;
			at++;

		}

	}

	if ( at < end && ( *at == 'e' || *at == 'E' ) ) {

		at++;

		bool down = false;
		int32_t power = 0;

		if ( at < end && ( *at == '-' || *at == '+' ) ) {

			down = *at == '-';
			at++;

		}

		while ( at < end && *at >= '0' && *at <= '9' ) {

			power = power * 10 + ( *at - '0' );
			at++;

		}

		for ( int32_t i = 0; i < power && i < 400; i++ )
			value = down ? value * 0.1 : value * 10.0;

	}

	out = negative ? -value : value;

	return digits;

}

const char* assets::find_text ( const char* from, const char* end, const char* wanted ) {

	int32_t length = 0;

	while ( wanted [ length ] )
		length++;

	for ( const char* at = from; at && at + length <= end; at++ ) {

		int32_t k = 0;

		while ( k < length && at [ k ] == wanted [ k ] )
			k++;

		if ( k == length )
			return at;

	}

	return nullptr;

}

bool assets::attribute_text ( const char* tag, const char* end, const char* name, char* out, int32_t room ) {

	const char* close = tag;

	while ( close < end && *close != '>' )
		close++;

	int32_t length = 0;

	while ( name [ length ] )
		length++;

	for ( const char* at = tag; at + length + 2 <= close; at++ ) {

		bool match = at == tag || at [ -1 ] == ' ' || at [ -1 ] == '\t' || at [ -1 ] == '\n' || at [ -1 ] == '\r';

		for ( int32_t k = 0; match && k < length; k++ )
			match = at [ k ] == name [ k ];

		if ( !match || at [ length ] != '=' || ( at [ length + 1 ] != '"' && at [ length + 1 ] != '\'' ) )
			continue;

		char quote = at [ length + 1 ];
		const char* value = at + length + 2;
		int32_t n = 0;

		while ( value < close && *value != quote && n < room - 1 )
			out [ n++ ] = *value++;

		out [ n ] = 0;

		return true;

	}

	if ( room > 0 )
		out [ 0 ] = 0;

	return false;

}