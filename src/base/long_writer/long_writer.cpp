#include "base/long_writer/long_writer.h"
#include "base/writer/writer.h"

base::long_writer& base::long_writer::add ( const wchar_t* value ) {

	if ( !chars.empty ( ) )
		chars.pop ( );

	while ( value && *value )
		chars.push ( *value++ );

	chars.push ( 0 );

	return *this;

}

base::long_writer& base::long_writer::add ( const char* value ) {

	if ( !chars.empty ( ) )
		chars.pop ( );

	while ( value && *value )
		chars.push ( static_cast < wchar_t > ( static_cast < uint8_t > ( *value++ ) ) );

	chars.push ( 0 );

	return *this;

}

base::long_writer& base::long_writer::add ( wchar_t value ) {

	wchar_t one [ 2 ] = { value, 0 };

	return add ( one );

}

base::long_writer& base::long_writer::number ( int64_t value ) {

	return add ( writer ( ).number ( value ).text ( ) );

}

base::long_writer& base::long_writer::fixed ( double value, int32_t decimals ) {

	return add ( writer ( ).fixed ( value, decimals ).text ( ) );

}

const wchar_t* base::long_writer::text ( ) const {

	return chars.empty ( ) ? L"" : chars.data ( );

}

int32_t base::long_writer::size ( ) const {

	return chars.empty ( ) ? 0 : chars.count ( ) - 1;

}