#include "assets/usd_crate/usd_crate.h"
#include "assets/unity/unity.h"
#include "base/lz4/lz4.h"

uint64_t assets::crate_get64 ( const uint8_t* at ) {

	uint64_t value = 0;

	for ( int32_t i = 0; i < 8; i++ )
		value |= static_cast < uint64_t > ( at [ i ] ) << ( i * 8 );

	return value;

}

uint32_t assets::crate_get32 ( const uint8_t* at ) {

	return static_cast < uint32_t > ( at [ 0 ] ) | ( static_cast < uint32_t > ( at [ 1 ] ) << 8 ) | ( static_cast < uint32_t > ( at [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( at [ 3 ] ) << 24 );

}

void assets::crate_put64 ( base::list < uint8_t >& out, uint64_t value ) {

	for ( int32_t i = 0; i < 8; i++ )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

}

void assets::crate_put32 ( base::list < uint8_t >& out, uint32_t value ) {

	for ( int32_t i = 0; i < 4; i++ )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

}

bool assets::crate_is ( const uint8_t* data, uint64_t size ) {

	const char* magic = "PXR-USDC";

	if ( !data || size < crate_header_size )
		return false;

	for ( int32_t i = 0; i < 8; i++ )
		if ( data [ i ] != static_cast < uint8_t > ( magic [ i ] ) )
			return false;

	return true;

}

bool assets::crate_same ( const char* left, const char* right ) {

	if ( !left || !right )
		return false;

	int32_t i = 0;

	while ( left [ i ] && left [ i ] == right [ i ] )
		i++;

	return left [ i ] == right [ i ];

}

bool assets::crate_starts ( const char* text, const char* prefix ) {

	if ( !text || !prefix )
		return false;

	int32_t i = 0;

	while ( prefix [ i ] && text [ i ] == prefix [ i ] )
		i++;

	return !prefix [ i ];

}

bool assets::crate_unpack ( const uint8_t* data, uint64_t size, uint8_t* out, uint64_t room, uint64_t& written ) {

	written = 0;

	if ( size < 1 )
		return false;

	uint32_t chunks = data [ 0 ];

	if ( chunks == 0 )
		return lz4_chain ( data + 1, size - 1, out, 0, room, written );

	uint64_t at = 1;

	for ( uint32_t c = 0; c < chunks; c++ ) {

		if ( at + 4 > size )
			return false;

		uint64_t length = crate_get32 ( data + at );

		at += 4;

		if ( length > size - at || !lz4_chain ( data + at, length, out, written, room, written ) )
			return false;

		at += length;

	}

	return true;

}

bool assets::crate_ints ( const uint8_t* data, uint64_t size, uint64_t count, base::list < int32_t >& out ) {

	out.clear ( );

	if ( count == 0 )
		return true;

	if ( count > crate_item_room )
		return false;

	base::list < uint8_t > plain;
	uint64_t room = 4 + ( count * 2 + 7 ) / 8 + count * 4;
	uint64_t written = 0;

	if ( room / 256 > size + 64 )
		return false;

	plain.resize_raw ( static_cast < size_t > ( room ) );

	if ( !crate_unpack ( data, size, plain.data ( ), room, written ) )
		return false;

	uint64_t codes = 4;
	uint64_t values = 4 + ( count * 2 + 7 ) / 8;

	if ( written < values )
		return false;

	int32_t common = static_cast < int32_t > ( crate_get32 ( plain.data ( ) ) );
	int32_t previous = 0;

	out.resize_raw ( static_cast < size_t > ( count ) );

	for ( uint64_t i = 0; i < count; i++ ) {

		uint32_t code = ( plain [ static_cast < size_t > ( codes + i / 4 ) ] >> ( ( i % 4 ) * 2 ) ) & 3u;
		int32_t delta = common;

		if ( code == 1 ) {

			if ( values + 1 > written )
				return false;

			delta = static_cast < int8_t > ( plain [ static_cast < size_t > ( values ) ] );
			values += 1;

		} else if ( code == 2 ) {

			if ( values + 2 > written )
				return false;

			delta = static_cast < int16_t > ( static_cast < uint16_t > ( plain [ static_cast < size_t > ( values ) ] | ( plain [ static_cast < size_t > ( values + 1 ) ] << 8 ) ) );
			values += 2;

		} else if ( code == 3 ) {

			if ( values + 4 > written )
				return false;

			delta = static_cast < int32_t > ( crate_get32 ( plain.data ( ) + values ) );
			values += 4;

		}

		previous = static_cast < int32_t > ( static_cast < uint32_t > ( previous ) + static_cast < uint32_t > ( delta ) );
		out [ static_cast < size_t > ( i ) ] = previous;

	}

	return true;

}

bool assets::crate_read_ints ( const crate_file& file, uint64_t& at, uint64_t end, uint64_t count, base::list < int32_t >& out ) {

	if ( at + 8 > end )
		return false;

	uint64_t packed = crate_get64 ( file.data + at );

	at += 8;

	if ( packed > end - at || !crate_ints ( file.data + at, packed, count, out ) )
		return false;

	at += packed;

	return true;

}

bool assets::crate_open ( const uint8_t* data, uint64_t size, crate_file& out, const wchar_t*& problem ) {

	out = crate_file ( );
	problem = L"not a readable binary USD file";

	if ( !crate_is ( data, size ) )
		return false;

	out.data = data;
	out.size = size;
	out.version = data [ 8 ] * 10000 + data [ 9 ] * 100 + data [ 10 ];

	if ( out.version < 400 ) {

		problem = L"this binary USD file is older than crate version 0.4; save it again with a current USD";

		return false;

	}

	uint64_t toc = crate_get64 ( data + 16 );

	if ( toc < crate_header_size || toc > size - 8 )
		return false;

	uint64_t sections = crate_get64 ( data + toc );

	if ( sections > 64 || toc + 8 + sections * 32 > size )
		return false;

	base::list < crate_section > table;

	for ( uint64_t s = 0; s < sections; s++ ) {

		crate_section made;
		const uint8_t* at = data + toc + 8 + s * 32;

		for ( int32_t i = 0; i < 15; i++ )
			made.name [ i ] = static_cast < char > ( at [ i ] );

		made.start = crate_get64 ( at + 16 );
		made.size = crate_get64 ( at + 24 );

		if ( made.start > size || made.size > size - made.start )
			return false;

		table.push ( made );

	}

	auto find = [ & ] ( const char* name, uint64_t& start, uint64_t& end ) {

		for ( const crate_section& each : table )
			if ( crate_same ( each.name, name ) ) {

				start = each.start;
				end = each.start + each.size;

				return true;

			}

		return false;

	};

	uint64_t at = 0;
	uint64_t end = 0;

	if ( !find ( "TOKENS", at, end ) || at + 24 > end )
		return false;

	uint64_t token_count = crate_get64 ( data + at );
	uint64_t plain_size = crate_get64 ( data + at + 8 );
	uint64_t packed_size = crate_get64 ( data + at + 16 );
	uint64_t written = 0;

	if ( token_count > crate_item_room || plain_size > crate_item_room || packed_size > end - at - 24 || plain_size / 256 > packed_size + 64 )
		return false;

	out.token_text.resize_raw ( static_cast < size_t > ( plain_size + 1 ) );

	if ( !crate_unpack ( data + at + 24, packed_size, reinterpret_cast < uint8_t* > ( out.token_text.data ( ) ), plain_size, written ) || written != plain_size )
		return false;

	out.token_text [ static_cast < size_t > ( plain_size ) ] = 0;

	for ( uint64_t cursor = 0; cursor < plain_size && static_cast < uint64_t > ( out.token_at.count ( ) ) < token_count; ) {

		out.token_at.push ( static_cast < uint32_t > ( cursor ) );

		while ( cursor < plain_size && out.token_text [ static_cast < size_t > ( cursor ) ] )
			cursor++;

		cursor++;

	}

	if ( find ( "STRINGS", at, end ) && at + 8 <= end ) {

		uint64_t count = crate_get64 ( data + at );

		if ( count > ( end - at - 8 ) / 4 )
			return false;

		for ( uint64_t i = 0; i < count; i++ )
			out.strings.push ( crate_get32 ( data + at + 8 + i * 4 ) );

	}

	base::list < int32_t > numbers;

	if ( !find ( "FIELDS", at, end ) || at + 8 > end )
		return false;

	uint64_t field_count = crate_get64 ( data + at );

	at += 8;

	if ( field_count > crate_item_room || !crate_read_ints ( out, at, end, field_count, numbers ) || at + 8 > end )
		return false;

	uint64_t reps_size = crate_get64 ( data + at );
	base::list < uint8_t > reps;

	at += 8;
	if ( reps_size > end - at || field_count * 8 / 256 > reps_size + 64 )
		return false;

	reps.resize_raw ( static_cast < size_t > ( field_count * 8 ) );

	if ( ( field_count && ( !crate_unpack ( data + at, reps_size, reps.data ( ), field_count * 8, written ) || written != field_count * 8 ) ) )
		return false;

	for ( uint64_t i = 0; i < field_count; i++ ) {

		crate_field made;

		made.token = static_cast < uint32_t > ( numbers [ static_cast < size_t > ( i ) ] );
		made.rep = crate_get64 ( reps.data ( ) + i * 8 );
		out.fields.push ( made );

	}

	if ( !find ( "FIELDSETS", at, end ) || at + 8 > end )
		return false;

	uint64_t set_count = crate_get64 ( data + at );

	at += 8;

	if ( set_count > crate_item_room || !crate_read_ints ( out, at, end, set_count, numbers ) )
		return false;

	for ( int32_t each : numbers )
		out.fieldsets.push ( static_cast < uint32_t > ( each ) );

	if ( !find ( "PATHS", at, end ) || at + 16 > end )
		return false;

	uint64_t path_count = crate_get64 ( data + at );
	uint64_t coded = crate_get64 ( data + at + 8 );
	base::list < int32_t > path_indexes;
	base::list < int32_t > element_tokens;
	base::list < int32_t > jumps;

	at += 16;

	if ( path_count > crate_item_room || coded > crate_item_room || !crate_read_ints ( out, at, end, coded, path_indexes ) || !crate_read_ints ( out, at, end, coded, element_tokens ) || !crate_read_ints ( out, at, end, coded, jumps ) )
		return false;

	if ( path_count > coded )
		return false;

	out.paths.resize ( static_cast < size_t > ( path_count ) );

	base::list < int32_t > pending_at;
	base::list < int32_t > pending_parent;
	int64_t steps = 0;

	if ( coded > 0 ) {

		pending_at.push ( 0 );
		pending_parent.push ( -1 );

	}

	while ( !pending_at.empty ( ) ) {

		int32_t cursor = pending_at.back ( );
		int32_t parent = pending_parent.back ( );
		bool first = parent < 0 && cursor == 0;

		pending_at.pop ( );
		pending_parent.pop ( );

		for ( ; ; ) {

			if ( cursor < 0 || static_cast < uint64_t > ( cursor ) >= coded || ++steps > static_cast < int64_t > ( coded ) + 8 )
				break;

			int32_t self = path_indexes [ static_cast < size_t > ( cursor ) ];
			int32_t jump = jumps [ static_cast < size_t > ( cursor ) ];

			if ( self < 0 || static_cast < uint64_t > ( self ) >= path_count )
				return false;

			crate_path& made = out.paths [ static_cast < size_t > ( self ) ];
			int32_t token = element_tokens [ static_cast < size_t > ( cursor ) ];

			made.known = true;
			made.parent = first ? -1 : parent;
			made.property = !first && token < 0;
			made.token = first ? 0 : ( token < 0 ? -token : token );
			first = false;

			bool has_child = jump > 0 || jump == -1;
			bool has_sibling = jump >= 0;

			if ( has_child ) {

				if ( has_sibling ) {

					pending_at.push ( cursor + jump );
					pending_parent.push ( parent < 0 ? -2 : parent );

				}

				parent = self;

			}

			if ( !has_child && !has_sibling )
				break;

			cursor++;

		}

	}

	for ( crate_path& each : out.paths )
		if ( each.parent == -2 )
			each.parent = -1;

	if ( !find ( "SPECS", at, end ) || at + 8 > end )
		return false;

	uint64_t spec_count = crate_get64 ( data + at );
	base::list < int32_t > spec_paths;
	base::list < int32_t > spec_sets;
	base::list < int32_t > spec_types;

	at += 8;

	if ( spec_count > crate_item_room || !crate_read_ints ( out, at, end, spec_count, spec_paths ) || !crate_read_ints ( out, at, end, spec_count, spec_sets ) || !crate_read_ints ( out, at, end, spec_count, spec_types ) )
		return false;

	for ( uint64_t i = 0; i < spec_count; i++ ) {

		crate_spec made;

		made.path = static_cast < uint32_t > ( spec_paths [ static_cast < size_t > ( i ) ] );
		made.fieldset = static_cast < uint32_t > ( spec_sets [ static_cast < size_t > ( i ) ] );
		made.type = static_cast < uint32_t > ( spec_types [ static_cast < size_t > ( i ) ] );

		if ( made.path >= path_count )
			return false;

		out.specs.push ( made );

	}

	problem = nullptr;

	return true;

}

const char* assets::crate_token ( const crate_file& file, uint32_t index ) {

	if ( index >= static_cast < uint32_t > ( file.token_at.count ( ) ) )
		return "";

	return file.token_text.data ( ) + file.token_at [ index ];

}

const assets::crate_field* assets::crate_find ( const crate_file& file, const crate_spec& spec, const char* name ) {

	for ( uint32_t at = spec.fieldset; at < static_cast < uint32_t > ( file.fieldsets.count ( ) ); at++ ) {

		uint32_t index = file.fieldsets [ at ];

		if ( index == crate_set_end || index >= static_cast < uint32_t > ( file.fields.count ( ) ) )
			break;

		if ( crate_same ( crate_token ( file, file.fields [ index ].token ), name ) )
			return &file.fields [ index ];

	}

	return nullptr;

}

assets::crate_type assets::crate_kind ( uint64_t rep ) {

	return static_cast < crate_type > ( ( rep >> 48 ) & 0xFFu );

}

const char* assets::crate_text ( const crate_file& file, uint64_t rep ) {

	crate_type type = crate_kind ( rep );
	uint32_t index = static_cast < uint32_t > ( rep & crate_payload_mask );

	if ( ( rep & crate_array_bit ) || !( rep & crate_inline_bit ) )
		return nullptr;

	if ( type == crate_type::TOKEN )
		return crate_token ( file, index );

	if ( ( type == crate_type::STRING || type == crate_type::ASSET_PATH ) && index < static_cast < uint32_t > ( file.strings.count ( ) ) )
		return crate_token ( file, file.strings [ index ] );

	if ( type == crate_type::ASSET_PATH )
		return crate_token ( file, index );

	return nullptr;

}

float assets::crate_half ( uint16_t bits ) {

	uint32_t sign = ( bits >> 15 ) & 1u;
	uint32_t exponent = ( bits >> 10 ) & 0x1Fu;
	uint32_t mantissa = bits & 0x3FFu;
	uint32_t made = 0;

	if ( exponent == 0 ) {

		if ( mantissa ) {

			int32_t shift = 0;

			while ( !( mantissa & 0x400u ) ) {

				mantissa <<= 1;
				shift++;

			}

			made = ( sign << 31 ) | ( static_cast < uint32_t > ( 113 - shift ) << 23 ) | ( ( mantissa & 0x3FFu ) << 13 );

		} else
			made = sign << 31;

	} else if ( exponent == 31 )
		made = ( sign << 31 ) | 0x7F800000u | ( mantissa << 13 );
	else
		made = ( sign << 31 ) | ( ( exponent + 112 ) << 23 ) | ( mantissa << 13 );

	float value = 0.0f;

	for ( int32_t i = 0; i < 4; i++ )
		reinterpret_cast < uint8_t* > ( &value ) [ i ] = static_cast < uint8_t > ( made >> ( i * 8 ) );

	return value;

}

int32_t assets::crate_width ( crate_type type, int32_t& bytes, bool& real ) {

	real = true;
	bytes = 4;

	switch ( type ) {

		case crate_type::BOOLEAN:
		case crate_type::UCHAR: bytes = 1; real = false; return 1;
		case crate_type::INT:
		case crate_type::UINT: real = false; return 1;
		case crate_type::INT64:
		case crate_type::UINT64: bytes = 8; real = false; return 1;
		case crate_type::HALF: bytes = 2; return 1;
		case crate_type::FLOAT: return 1;
		case crate_type::DOUBLE: bytes = 8; return 1;
		case crate_type::MATRIX2D: bytes = 8; return 4;
		case crate_type::MATRIX3D: bytes = 8; return 9;
		case crate_type::MATRIX4D: bytes = 8; return 16;
		case crate_type::QUATD: bytes = 8; return 4;
		case crate_type::QUATF: return 4;
		case crate_type::QUATH: bytes = 2; return 4;
		case crate_type::VEC2D: bytes = 8; return 2;
		case crate_type::VEC2F: return 2;
		case crate_type::VEC2H: bytes = 2; return 2;
		case crate_type::VEC2I: real = false; return 2;
		case crate_type::VEC3D: bytes = 8; return 3;
		case crate_type::VEC3F: return 3;
		case crate_type::VEC3H: bytes = 2; return 3;
		case crate_type::VEC3I: real = false; return 3;
		case crate_type::VEC4D: bytes = 8; return 4;
		case crate_type::VEC4F: return 4;
		case crate_type::VEC4H: bytes = 2; return 4;
		case crate_type::VEC4I: real = false; return 4;
		default: break;

	}

	return 0;

}

bool assets::crate_number ( const crate_file& file, uint64_t rep, double& out ) {

	base::list < double > values;
	int32_t width = 0;

	if ( ( rep & crate_array_bit ) || !crate_numbers ( file, rep, values, width ) || values.empty ( ) )
		return false;

	out = values [ 0 ];

	return true;

}

bool assets::crate_numbers ( const crate_file& file, uint64_t rep, base::list < double >& out, int32_t& width ) {

	crate_type type = crate_kind ( rep );
	uint64_t payload = rep & crate_payload_mask;
	int32_t bytes = 4;
	bool real = true;

	out.clear ( );
	width = crate_width ( type, bytes, real );

	if ( width == 0 )
		return false;

	auto decode = [ & ] ( const uint8_t* at ) {

		if ( !real ) {

			if ( bytes == 1 )
				return static_cast < double > ( at [ 0 ] );

			if ( bytes == 8 )
				return static_cast < double > ( static_cast < int64_t > ( crate_get64 ( at ) ) );

			return type == crate_type::UINT ? static_cast < double > ( crate_get32 ( at ) ) : static_cast < double > ( static_cast < int32_t > ( crate_get32 ( at ) ) );

		}

		if ( bytes == 2 )
			return static_cast < double > ( crate_half ( static_cast < uint16_t > ( at [ 0 ] | ( at [ 1 ] << 8 ) ) ) );

		if ( bytes == 4 ) {

			float value = 0.0f;

			for ( int32_t i = 0; i < 4; i++ )
				reinterpret_cast < uint8_t* > ( &value ) [ i ] = at [ i ];

			return static_cast < double > ( value );

		}

		double value = 0.0;

		for ( int32_t i = 0; i < 8; i++ )
			reinterpret_cast < uint8_t* > ( &value ) [ i ] = at [ i ];

		return value;

	};

	if ( !( rep & crate_array_bit ) ) {

		if ( rep & crate_inline_bit ) {

			uint8_t raw [ 8 ];

			for ( int32_t i = 0; i < 8; i++ )
				raw [ i ] = static_cast < uint8_t > ( payload >> ( i * 8 ) );

			if ( width == 1 ) {

				if ( type == crate_type::DOUBLE ) {

					float value = 0.0f;

					for ( int32_t i = 0; i < 4; i++ )
						reinterpret_cast < uint8_t* > ( &value ) [ i ] = raw [ i ];

					out.push ( static_cast < double > ( value ) );

				} else if ( type == crate_type::INT64 || type == crate_type::UINT64 )
					out.push ( type == crate_type::INT64 ? static_cast < double > ( static_cast < int32_t > ( crate_get32 ( raw ) ) ) : static_cast < double > ( crate_get32 ( raw ) ) );
				else
					out.push ( decode ( raw ) );

				return true;

			}

			if ( type == crate_type::MATRIX2D || type == crate_type::MATRIX3D || type == crate_type::MATRIX4D ) {

				int32_t side = type == crate_type::MATRIX2D ? 2 : type == crate_type::MATRIX3D ? 3 : 4;

				for ( int32_t r = 0; r < side; r++ )
					for ( int32_t c = 0; c < side; c++ )
						out.push ( r == c ? static_cast < double > ( static_cast < int8_t > ( raw [ r ] ) ) : 0.0 );

				return true;

			}

			for ( int32_t i = 0; i < width; i++ )
				out.push ( static_cast < double > ( static_cast < int8_t > ( raw [ i ] ) ) );

			return true;

		}

		if ( payload > file.size || static_cast < uint64_t > ( width ) * static_cast < uint64_t > ( bytes ) > file.size - payload )
			return false;

		for ( int32_t i = 0; i < width; i++ )
			out.push ( decode ( file.data + payload + static_cast < uint64_t > ( i ) * static_cast < uint64_t > ( bytes ) ) );

		return true;

	}

	if ( ( rep & crate_inline_bit ) || payload == 0 )
		return true;

	uint64_t at = payload;
	uint64_t count = 0;

	if ( file.version < 500 )
		at += 4;

	if ( file.version < 700 ) {

		if ( at + 4 > file.size )
			return false;

		count = crate_get32 ( file.data + at );
		at += 4;

	} else {

		if ( at + 8 > file.size )
			return false;

		count = crate_get64 ( file.data + at );
		at += 8;

	}

	uint64_t items = count * static_cast < uint64_t > ( width );

	if ( count > crate_item_room || items > crate_item_room )
		return false;

	if ( ( rep & crate_packed_bit ) && count >= crate_small_array ) {

		if ( !real && bytes == 4 && width == 1 ) {

			base::list < int32_t > whole;

			if ( !crate_read_ints ( file, at, file.size, count, whole ) )
				return false;

			for ( int32_t each : whole )
				out.push ( type == crate_type::UINT ? static_cast < double > ( static_cast < uint32_t > ( each ) ) : static_cast < double > ( each ) );

			return true;

		}

		if ( real && width == 1 && ( bytes == 4 || bytes == 8 || bytes == 2 ) ) {

			if ( at + 1 > file.size )
				return false;

			char code = static_cast < char > ( file.data [ at++ ] );

			if ( code == 'i' ) {

				base::list < int32_t > whole;

				if ( !crate_read_ints ( file, at, file.size, count, whole ) )
					return false;

				for ( int32_t each : whole )
					out.push ( static_cast < double > ( each ) );

				return true;

			}

			if ( code == 't' ) {

				if ( at + 4 > file.size )
					return false;

				uint64_t table = crate_get32 ( file.data + at );
				base::list < int32_t > slots;

				at += 4;

				if ( table > ( file.size - at ) / static_cast < uint64_t > ( bytes ) )
					return false;

				const uint8_t* entries = file.data + at;

				at += table * static_cast < uint64_t > ( bytes );

				if ( !crate_read_ints ( file, at, file.size, count, slots ) )
					return false;

				for ( int32_t slot : slots ) {

					if ( slot < 0 || static_cast < uint64_t > ( slot ) >= table )
						return false;

					out.push ( decode ( entries + static_cast < uint64_t > ( slot ) * static_cast < uint64_t > ( bytes ) ) );

				}

				return true;

			}

			return false;

		}

		return false;

	}

	if ( items > ( file.size - at ) / static_cast < uint64_t > ( bytes ) )
		return false;

	for ( uint64_t i = 0; i < items; i++ )
		out.push ( decode ( file.data + at + i * static_cast < uint64_t > ( bytes ) ) );

	return true;

}

bool assets::crate_tokens ( const crate_file& file, uint64_t rep, base::list < uint32_t >& out ) {

	crate_type type = crate_kind ( rep );
	uint64_t payload = rep & crate_payload_mask;

	out.clear ( );

	if ( type == crate_type::TOKEN && !( rep & crate_array_bit ) ) {

		out.push ( static_cast < uint32_t > ( payload ) );

		return ( rep & crate_inline_bit ) != 0;

	}

	if ( type != crate_type::TOKEN_VECTOR && type != crate_type::TOKEN )
		return false;

	if ( ( rep & crate_inline_bit ) || payload == 0 )
		return true;

	uint64_t at = payload;
	uint64_t count = 0;

	if ( type == crate_type::TOKEN && file.version < 500 )
		at += 4;

	if ( type == crate_type::TOKEN && file.version < 700 ) {

		if ( at + 4 > file.size )
			return false;

		count = crate_get32 ( file.data + at );
		at += 4;

	} else {

		if ( at + 8 > file.size )
			return false;

		count = crate_get64 ( file.data + at );
		at += 8;

	}

	if ( count > ( file.size - at ) / 4 )
		return false;

	for ( uint64_t i = 0; i < count; i++ )
		out.push ( crate_get32 ( file.data + at + i * 4 ) );

	return true;

}

bool assets::crate_first_sample ( const crate_file& file, uint64_t rep, uint64_t& out ) {

	uint64_t at = rep & crate_payload_mask;

	if ( crate_kind ( rep ) != crate_type::TIME_SAMPLES || ( rep & crate_inline_bit ) || at + 8 > file.size )
		return false;

	uint64_t jump = crate_get64 ( file.data + at );

	if ( jump > file.size || at + jump > file.size - 8 )
		return false;

	at += jump + 8;

	if ( at + 8 > file.size )
		return false;

	jump = crate_get64 ( file.data + at );

	if ( jump > file.size || at + jump > file.size - 16 )
		return false;

	at += jump;

	uint64_t count = crate_get64 ( file.data + at );

	if ( count == 0 )
		return false;

	out = crate_get64 ( file.data + at + 8 );

	return true;

}

void assets::crate_begin ( crate_writer& writer ) {

	const char* magic = "PXR-USDC";

	writer = crate_writer ( );

	for ( int32_t i = 0; i < 8; i++ )
		writer.bytes.push ( static_cast < uint8_t > ( magic [ i ] ) );

	writer.bytes.push ( 0 );
	writer.bytes.push ( 8 );

	while ( static_cast < uint64_t > ( writer.bytes.count ( ) ) < crate_header_size )
		writer.bytes.push ( 0 );

	crate_add_token ( writer, "" );

	crate_node root;

	writer.nodes.push ( root );

}

uint32_t assets::crate_add_token ( crate_writer& writer, const char* text ) {

	for ( int32_t i = 0; i < writer.token_at.count ( ); i++ )
		if ( crate_same ( writer.token_text.data ( ) + writer.token_at [ static_cast < size_t > ( i ) ], text ) )
			return static_cast < uint32_t > ( i );

	writer.token_at.push ( static_cast < uint32_t > ( writer.token_text.count ( ) ) );

	for ( int32_t i = 0; text [ i ]; i++ )
		writer.token_text.push ( text [ i ] );

	writer.token_text.push ( 0 );

	return static_cast < uint32_t > ( writer.token_at.count ( ) - 1 );

}

int32_t assets::crate_add_path ( crate_writer& writer, int32_t parent, const char* name, bool property ) {

	crate_node made;

	made.parent = parent;
	made.token = crate_add_token ( writer, name );
	made.property = property;
	writer.nodes.push ( made );

	return writer.nodes.count ( ) - 1;

}

uint64_t assets::crate_rep_token ( crate_writer& writer, const char* text ) {

	return crate_rep_small ( crate_type::TOKEN, crate_add_token ( writer, text ) );

}

uint64_t assets::crate_rep_small ( crate_type type, uint32_t value ) {

	return static_cast < uint64_t > ( value ) | ( static_cast < uint64_t > ( type ) << 48 ) | crate_inline_bit;

}

uint64_t assets::crate_rep_double ( crate_writer& writer, double value ) {

	uint64_t at = static_cast < uint64_t > ( writer.bytes.count ( ) );

	for ( int32_t i = 0; i < 8; i++ )
		writer.bytes.push ( reinterpret_cast < const uint8_t* > ( &value ) [ i ] );

	return at | ( static_cast < uint64_t > ( crate_type::DOUBLE ) << 48 );

}

uint64_t assets::crate_rep_ints ( crate_writer& writer, const int32_t* values, uint64_t count ) {

	uint64_t at = static_cast < uint64_t > ( writer.bytes.count ( ) );

	crate_put64 ( writer.bytes, count );

	for ( uint64_t i = 0; i < count; i++ )
		crate_put32 ( writer.bytes, static_cast < uint32_t > ( values [ i ] ) );

	return at | ( static_cast < uint64_t > ( crate_type::INT ) << 48 ) | crate_array_bit;

}

uint64_t assets::crate_rep_floats ( crate_writer& writer, crate_type type, const float* values, uint64_t count, int32_t width ) {

	uint64_t at = static_cast < uint64_t > ( writer.bytes.count ( ) );
	uint64_t total = count * static_cast < uint64_t > ( width ) * 4;
	size_t from = 0;

	crate_put64 ( writer.bytes, count );
	from = writer.bytes.size ( );
	writer.bytes.resize_raw ( from + static_cast < size_t > ( total ) );

	for ( uint64_t i = 0; i < total; i++ )
		writer.bytes [ from + static_cast < size_t > ( i ) ] = reinterpret_cast < const uint8_t* > ( values ) [ i ];

	return at | ( static_cast < uint64_t > ( type ) << 48 ) | crate_array_bit;

}

uint64_t assets::crate_rep_tokens ( crate_writer& writer, const uint32_t* tokens, uint64_t count ) {

	uint64_t at = static_cast < uint64_t > ( writer.bytes.count ( ) );

	crate_put64 ( writer.bytes, count );

	for ( uint64_t i = 0; i < count; i++ )
		crate_put32 ( writer.bytes, tokens [ i ] );

	return at | ( static_cast < uint64_t > ( crate_type::TOKEN_VECTOR ) << 48 );

}

void assets::crate_begin_spec ( crate_writer& writer, int32_t path, crate_spec_type type ) {

	crate_spec made;

	made.path = static_cast < uint32_t > ( path );
	made.fieldset = static_cast < uint32_t > ( writer.fieldsets.count ( ) );
	made.type = static_cast < uint32_t > ( type );
	writer.specs.push ( made );

}

void assets::crate_add_field ( crate_writer& writer, const char* name, uint64_t rep ) {

	crate_field made;

	made.token = crate_add_token ( writer, name );
	made.rep = rep;
	writer.fieldsets.push ( static_cast < uint32_t > ( writer.fields.count ( ) ) );
	writer.fields.push ( made );

}

void assets::crate_end_spec ( crate_writer& writer ) {

	writer.fieldsets.push ( crate_set_end );

}

void assets::crate_pack_bytes ( const uint8_t* data, uint64_t size, base::list < uint8_t >& out ) {

	base::list < uint8_t > packed;

	base::lz4_compress ( data, static_cast < uint32_t > ( size ), packed );
	out.clear ( );
	out.push ( 0 );

	for ( uint8_t each : packed )
		out.push ( each );

}

void assets::crate_pack_ints ( const base::list < int32_t >& values, base::list < uint8_t >& out ) {

	base::list < uint8_t > plain;
	base::list < int32_t > deltas;
	uint64_t count = static_cast < uint64_t > ( values.count ( ) );
	int32_t previous = 0;
	int32_t common = 0;
	int32_t best = 0;

	out.clear ( );

	if ( count == 0 )
		return;

	for ( int32_t value : values ) {

		deltas.push ( static_cast < int32_t > ( static_cast < uint32_t > ( value ) - static_cast < uint32_t > ( previous ) ) );
		previous = value;

	}

	for ( uint64_t i = 0; i < count && i < 4096; i++ ) {

		int32_t seen = 0;

		for ( uint64_t k = 0; k < count && k < 4096; k++ )
			seen += deltas [ static_cast < size_t > ( k ) ] == deltas [ static_cast < size_t > ( i ) ] ? 1 : 0;

		if ( seen > best ) {

			best = seen;
			common = deltas [ static_cast < size_t > ( i ) ];

		}

	}

	crate_put32 ( plain, static_cast < uint32_t > ( common ) );

	size_t codes = plain.size ( );

	for ( uint64_t i = 0; i < ( count * 2 + 7 ) / 8; i++ )
		plain.push ( 0 );

	for ( uint64_t i = 0; i < count; i++ ) {

		int32_t delta = deltas [ static_cast < size_t > ( i ) ];
		uint8_t code = 0;

		if ( delta == common )
			code = 0;
		else if ( delta >= -128 && delta <= 127 ) {

			code = 1;
			plain.push ( static_cast < uint8_t > ( delta ) );

		} else if ( delta >= -32768 && delta <= 32767 ) {

			code = 2;
			plain.push ( static_cast < uint8_t > ( delta ) );
			plain.push ( static_cast < uint8_t > ( delta >> 8 ) );

		} else {

			code = 3;
			crate_put32 ( plain, static_cast < uint32_t > ( delta ) );

		}

		plain [ codes + static_cast < size_t > ( i / 4 ) ] |= static_cast < uint8_t > ( code << ( ( i % 4 ) * 2 ) );

	}

	crate_pack_bytes ( plain.data ( ), static_cast < uint64_t > ( plain.count ( ) ), out );

}

void assets::crate_finish ( crate_writer& writer ) {

	base::list < crate_section > table;
	base::list < uint8_t > packed;
	base::list < int32_t > numbers;

	auto open = [ & ] ( const char* name ) {

		crate_section made;

		for ( int32_t i = 0; name [ i ] && i < 15; i++ )
			made.name [ i ] = name [ i ];

		made.start = static_cast < uint64_t > ( writer.bytes.count ( ) );
		table.push ( made );

	};

	auto close = [ & ] ( ) {

		table.back ( ).size = static_cast < uint64_t > ( writer.bytes.count ( ) ) - table.back ( ).start;

	};

	auto put_ints = [ & ] ( ) {

		crate_pack_ints ( numbers, packed );
		crate_put64 ( writer.bytes, static_cast < uint64_t > ( packed.count ( ) ) );

		for ( uint8_t each : packed )
			writer.bytes.push ( each );

	};

	open ( "TOKENS" );
	crate_pack_bytes ( reinterpret_cast < const uint8_t* > ( writer.token_text.data ( ) ), static_cast < uint64_t > ( writer.token_text.count ( ) ), packed );
	crate_put64 ( writer.bytes, static_cast < uint64_t > ( writer.token_at.count ( ) ) );
	crate_put64 ( writer.bytes, static_cast < uint64_t > ( writer.token_text.count ( ) ) );
	crate_put64 ( writer.bytes, static_cast < uint64_t > ( packed.count ( ) ) );

	for ( uint8_t each : packed )
		writer.bytes.push ( each );

	close ( );
	open ( "STRINGS" );
	crate_put64 ( writer.bytes, 0 );
	close ( );
	open ( "FIELDS" );
	crate_put64 ( writer.bytes, static_cast < uint64_t > ( writer.fields.count ( ) ) );
	numbers.clear ( );

	for ( const crate_field& each : writer.fields )
		numbers.push ( static_cast < int32_t > ( each.token ) );

	put_ints ( );

	base::list < uint8_t > reps;

	for ( const crate_field& each : writer.fields )
		crate_put64 ( reps, each.rep );

	crate_pack_bytes ( reps.data ( ), static_cast < uint64_t > ( reps.count ( ) ), packed );
	crate_put64 ( writer.bytes, static_cast < uint64_t > ( packed.count ( ) ) );

	for ( uint8_t each : packed )
		writer.bytes.push ( each );

	close ( );
	open ( "FIELDSETS" );
	crate_put64 ( writer.bytes, static_cast < uint64_t > ( writer.fieldsets.count ( ) ) );
	numbers.clear ( );

	for ( uint32_t each : writer.fieldsets )
		numbers.push ( static_cast < int32_t > ( each ) );

	put_ints ( );
	close ( );

	base::list < int32_t > order;
	base::list < int32_t > jumps;
	base::list < int32_t > stack;
	base::list < int32_t > sizes;
	int32_t nodes = writer.nodes.count ( );

	sizes.fill ( static_cast < size_t > ( nodes ), 1 );

	for ( int32_t n = nodes - 1; n > 0; n-- )
		if ( writer.nodes [ static_cast < size_t > ( n ) ].parent >= 0 )
			sizes [ static_cast < size_t > ( writer.nodes [ static_cast < size_t > ( n ) ].parent ) ] += sizes [ static_cast < size_t > ( n ) ];

	stack.push ( 0 );

	while ( !stack.empty ( ) ) {

		int32_t node = stack.back ( );
		int32_t parent = writer.nodes [ static_cast < size_t > ( node ) ].parent;
		bool has_child = sizes [ static_cast < size_t > ( node ) ] > 1;
		bool has_sibling = false;

		stack.pop ( );

		for ( int32_t n = node + 1; n < nodes && node > 0; n++ )
			if ( writer.nodes [ static_cast < size_t > ( n ) ].parent == parent ) {

				has_sibling = true;

				break;

			}

		order.push ( node );
		jumps.push ( has_child ? ( has_sibling ? sizes [ static_cast < size_t > ( node ) ] : -1 ) : ( has_sibling ? 0 : -2 ) );

		for ( int32_t n = nodes - 1; n > node; n-- )
			if ( writer.nodes [ static_cast < size_t > ( n ) ].parent == node )
				stack.push ( n );

	}

	open ( "PATHS" );
	crate_put64 ( writer.bytes, static_cast < uint64_t > ( nodes ) );
	crate_put64 ( writer.bytes, static_cast < uint64_t > ( order.count ( ) ) );
	numbers = order;
	put_ints ( );
	numbers.clear ( );

	for ( int32_t node : order ) {

		const crate_node& each = writer.nodes [ static_cast < size_t > ( node ) ];

		numbers.push ( each.property ? -static_cast < int32_t > ( each.token ) : static_cast < int32_t > ( each.token ) );

	}

	put_ints ( );
	numbers = jumps;
	put_ints ( );
	close ( );
	open ( "SPECS" );
	crate_put64 ( writer.bytes, static_cast < uint64_t > ( writer.specs.count ( ) ) );

	for ( int32_t pass = 0; pass < 3; pass++ ) {

		numbers.clear ( );

		for ( const crate_spec& each : writer.specs )
			numbers.push ( static_cast < int32_t > ( pass == 0 ? each.path : pass == 1 ? each.fieldset : each.type ) );

		put_ints ( );

	}

	close ( );

	uint64_t toc = static_cast < uint64_t > ( writer.bytes.count ( ) );

	crate_put64 ( writer.bytes, static_cast < uint64_t > ( table.count ( ) ) );

	for ( const crate_section& each : table ) {

		for ( char letter : each.name )
			writer.bytes.push ( static_cast < uint8_t > ( letter ) );

		crate_put64 ( writer.bytes, each.start );
		crate_put64 ( writer.bytes, each.size );

	}

	for ( int32_t i = 0; i < 8; i++ )
		writer.bytes [ static_cast < size_t > ( 16 + i ) ] = static_cast < uint8_t > ( toc >> ( i * 8 ) );

}