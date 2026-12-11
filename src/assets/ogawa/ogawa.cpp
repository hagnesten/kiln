#include "assets/ogawa/ogawa.h"

void assets::ogawa_put64 ( base::list < uint8_t >& out, uint64_t value ) {

	for ( int32_t i = 0; i < 8; i++ )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

}

uint64_t assets::ogawa_get64 ( const uint8_t* at ) {

	uint64_t value = 0;

	for ( int32_t i = 0; i < 8; i++ )
		value |= static_cast < uint64_t > ( at [ i ] ) << ( i * 8 );

	return value;

}

bool assets::ogawa_open ( const uint8_t* data, uint64_t size, ogawa_view& out ) {

	if ( !data || size < ogawa_header_size )
		return false;

	if ( data [ 0 ] != 'O' || data [ 1 ] != 'g' || data [ 2 ] != 'a' || data [ 3 ] != 'w' || data [ 4 ] != 'a' || data [ 5 ] != 0xFF )
		return false;

	out.data = data;
	out.size = size;
	out.root = ogawa_get64 ( data + 8 );

	return out.root >= ogawa_header_size && out.root <= size - 8;

}

bool assets::ogawa_is_data ( uint64_t child ) {

	return ( child & ogawa_data_bit ) != 0;

}

bool assets::ogawa_children ( const ogawa_view& file, uint64_t group, base::list < uint64_t >& out ) {

	out.clear ( );

	if ( ogawa_is_data ( group ) )
		return false;

	if ( group == 0 )
		return true;

	if ( group < ogawa_header_size || group > file.size - 8 )
		return false;

	uint64_t count = ogawa_get64 ( file.data + group );

	if ( count > ( file.size - group - 8 ) / 8 )
		return false;

	for ( uint64_t i = 0; i < count; i++ )
		out.push ( ogawa_get64 ( file.data + group + 8 + i * 8 ) );

	return true;

}

bool assets::ogawa_data ( const ogawa_view& file, uint64_t child, const uint8_t*& bytes, uint64_t& size ) {

	bytes = nullptr;
	size = 0;

	if ( !ogawa_is_data ( child ) )
		return false;

	uint64_t at = child & ~ogawa_data_bit;

	if ( at == 0 )
		return true;

	if ( at < ogawa_header_size || at > file.size - 8 )
		return false;

	uint64_t length = ogawa_get64 ( file.data + at );

	if ( length > file.size - at - 8 )
		return false;

	bytes = file.data + at + 8;
	size = length;

	return true;

}

void assets::ogawa_begin ( ogawa_writer& writer ) {

	const uint8_t head [ 8 ] = { 'O', 'g', 'a', 'w', 'a', 0xFF, 0x00, 0x01 };

	writer.bytes.clear ( );

	for ( uint8_t each : head )
		writer.bytes.push ( each );

	ogawa_put64 ( writer.bytes, 0 );

}

uint64_t assets::ogawa_add_data ( ogawa_writer& writer, const uint8_t* bytes, uint64_t size ) {

	if ( size == 0 )
		return ogawa_data_bit;

	uint64_t at = static_cast < uint64_t > ( writer.bytes.count ( ) );

	ogawa_put64 ( writer.bytes, size );

	for ( uint64_t i = 0; i < size; i++ )
		writer.bytes.push ( bytes [ i ] );

	return at | ogawa_data_bit;

}

uint64_t assets::ogawa_add_group ( ogawa_writer& writer, const base::list < uint64_t >& children ) {

	if ( children.empty ( ) )
		return 0;

	uint64_t at = static_cast < uint64_t > ( writer.bytes.count ( ) );

	ogawa_put64 ( writer.bytes, static_cast < uint64_t > ( children.count ( ) ) );

	for ( uint64_t child : children )
		ogawa_put64 ( writer.bytes, child );

	return at;

}

void assets::ogawa_finish ( ogawa_writer& writer, uint64_t root ) {

	for ( int32_t i = 0; i < 8; i++ )
		writer.bytes [ static_cast < size_t > ( 8 + i ) ] = static_cast < uint8_t > ( root >> ( i * 8 ) );

}