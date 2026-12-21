#include "assets/kv3_writer/kv3_writer.h"
#include "assets/kv3_numbers/kv3_numbers.h"
#include "assets/writers/writers.h"
#include "base/lz4/lz4.h"
#include "base/strings/strings.h"

uint8_t assets::kv3_pick_type ( const kv3_item& item ) {

	uint8_t was = item.type;

	switch ( item.kind ) {

		case kv3_kind::NONE:
			return kv3_type_null;

		case kv3_kind::BOOLEAN:
			return was == kv3_type_bool ? kv3_type_bool : ( item.integer ? kv3_type_true : kv3_type_false );

		case kv3_kind::INTEGER: {

			int64_t value = item.integer;
			bool zero_one = value == 0 || value == 1;

			if ( ( was == kv3_type_int64_zero || was == kv3_type_int64_one ) && zero_one )
				return value ? kv3_type_int64_one : kv3_type_int64_zero;

			if ( ( was == kv3_type_uint32_zero || was == kv3_type_uint32_one ) && zero_one )
				return value ? kv3_type_uint32_one : kv3_type_uint32_zero;

			if ( was == kv3_type_int8 && value >= -128 && value <= 127 )
				return was;

			if ( was == kv3_type_uint8 && value >= 0 && value <= 255 )
				return was;

			if ( was == kv3_type_int16 && value >= -32768 && value <= 32767 )
				return was;

			if ( was == kv3_type_uint16 && value >= 0 && value <= 65535 )
				return was;

			if ( was == kv3_type_uint32 && value >= 0 && value <= 0xFFFFFFFFll )
				return was;

			if ( was == kv3_type_uint64 || was == kv3_type_int64 )
				return was;

			if ( value >= -2147483648ll && value <= 2147483647ll )
				return kv3_type_int32;

			return kv3_type_int64;

		}

		case kv3_kind::REAL:

			if ( ( was == kv3_type_double_zero || was == kv3_type_double_one ) && ( item.real == 0.0 || item.real == 1.0 ) )
				return item.real == 1.0 ? kv3_type_double_one : kv3_type_double_zero;

			if ( was == kv3_type_float && kv3_float_canonical ( static_cast < double > ( static_cast < float > ( item.real ) ) ) == item.real )
				return kv3_type_float;

			return kv3_type_double;

		case kv3_kind::STRING:
			return kv3_type_string;

		case kv3_kind::BLOB:
			return kv3_type_blob;

		case kv3_kind::OBJECT:
			return kv3_type_object;

		default:
			return kv3_type_array;

	}

}

int32_t assets::kv3_string_index ( kv3_streams& streams, const wchar_t* text ) {

	for ( int32_t i = 0; i < streams.strings.count ( ); i++ )
		if ( base::same_text ( streams.strings [ static_cast < size_t > ( i ) ].get ( ), text ) )
			return i;

	streams.strings.push ( base::text ( text ) );

	return streams.strings.count ( ) - 1;

}

void assets::kv3_put_type ( kv3_streams& streams, uint8_t type, uint8_t flag ) {

	if ( flag ) {

		streams.types.push ( static_cast < uint8_t > ( type | 0x80 ) );
		streams.types.push ( flag );

	} else
		streams.types.push ( type );

}

uint8_t assets::kv3_array_element ( const kv3_tree& tree, const kv3_item& item, uint8_t& flag ) {

	flag = 0;

	uint8_t element = 0;
	bool first = true;

	for ( int32_t child : item.children ) {

		const kv3_item& value = tree.items [ static_cast < size_t > ( child ) ];

		if ( !value.alive )
			continue;

		uint8_t type = kv3_pick_type ( value );

		if ( first ) {

			element = type;
			flag = value.flag;
			first = false;

		} else if ( type != element || value.flag != flag )
			return 0;

	}

	return first ? 0 : element;

}

uint8_t assets::kv3_value_type ( const kv3_tree& tree, const kv3_item& item ) {

	uint8_t type = kv3_pick_type ( item );
	uint8_t flag = 0;

	if ( type != kv3_type_array )
		return type;

	uint8_t element = kv3_array_element ( tree, item, flag );

	if ( !element || item.type == kv3_type_array )
		return kv3_type_array;

	uint32_t count = 0;

	for ( int32_t child : item.children )
		count += tree.items [ static_cast < size_t > ( child ) ].alive ? 1u : 0u;

	bool scalar = element != kv3_type_object && element != kv3_type_array && element != kv3_type_typed_array && element != kv3_type_byte_array && element != kv3_type_side_array && element != kv3_type_blob;

	if ( item.type == kv3_type_side_array && scalar && count <= 255 )
		return kv3_type_side_array;

	if ( item.type == kv3_type_typed_array || count > 255 )
		return kv3_type_typed_array;

	return kv3_type_byte_array;

}

void assets::kv3_put_value ( kv3_streams& streams, const kv3_tree& tree, int32_t item, uint8_t type, kv3_lane& lane ) {

	const kv3_item& node = tree.items [ static_cast < size_t > ( item ) ];
	uint64_t bits = 0;

	switch ( type ) {

		case kv3_type_bool:
		case kv3_type_int8:
		case kv3_type_uint8:
			lane.bytes.push ( static_cast < uint8_t > ( node.integer ) );
			return;

		case kv3_type_int16:
		case kv3_type_uint16:
			lane.shorts.push ( static_cast < uint16_t > ( node.integer ) );
			return;

		case kv3_type_int32:
		case kv3_type_uint32:
			lane.ints.push ( static_cast < uint32_t > ( node.integer ) );
			return;

		case kv3_type_float: {

			float value = static_cast < float > ( node.real );
			uint32_t word = 0;

			for ( int32_t i = 0; i < 4; i++ )
				word |= static_cast < uint32_t > ( reinterpret_cast < const uint8_t* > ( &value ) [ i ] ) << ( i * 8 );

			lane.ints.push ( word );
			return;

		}

		case kv3_type_int64:
		case kv3_type_uint64:
			lane.doubles.push ( static_cast < uint64_t > ( node.integer ) );
			return;

		case kv3_type_double:

			for ( int32_t i = 0; i < 8; i++ )
				bits |= static_cast < uint64_t > ( reinterpret_cast < const uint8_t* > ( &node.real ) [ i ] ) << ( i * 8 );

			lane.doubles.push ( bits );
			return;

		case kv3_type_string:
			streams.main.ints.push ( static_cast < uint32_t > ( kv3_string_index ( streams, node.text.get ( ) ) ) );
			return;

		case kv3_type_blob:
			streams.blobs.push ( node.blob );
			return;

		case kv3_type_object: {

			uint32_t count = 0;

			for ( int32_t child : node.children )
				count += tree.items [ static_cast < size_t > ( child ) ].alive ? 1u : 0u;

			streams.objects++;
			streams.members += count;
			streams.counts.push ( count );

			for ( int32_t child : node.children ) {

				const kv3_item& member = tree.items [ static_cast < size_t > ( child ) ];

				if ( !member.alive )
					continue;

				uint8_t member_type = kv3_value_type ( tree, member );

				streams.main.ints.push ( static_cast < uint32_t > ( kv3_string_index ( streams, member.key.get ( ) ) ) );
				kv3_put_type ( streams, member_type, member.flag );
				kv3_put_value ( streams, tree, child, member_type, streams.main );

			}

			return;

		}

		case kv3_type_array:
		case kv3_type_typed_array:
		case kv3_type_byte_array:
		case kv3_type_side_array: {

			uint32_t count = 0;
			uint8_t element_flag = 0;
			uint8_t element = type == kv3_type_array ? 0 : kv3_array_element ( tree, node, element_flag );

			for ( int32_t child : node.children )
				count += tree.items [ static_cast < size_t > ( child ) ].alive ? 1u : 0u;

			streams.arrays++;

			if ( type != kv3_type_side_array ) {

				streams.main_arrays++;
				streams.main_elements += count ? count : 1u;

			}

			if ( type == kv3_type_array || type == kv3_type_typed_array )
				streams.main.ints.push ( count );

			if ( type != kv3_type_array )
				kv3_put_type ( streams, element, element_flag );

			if ( type == kv3_type_byte_array || type == kv3_type_side_array )
				streams.main.bytes.push ( static_cast < uint8_t > ( count ) );

			kv3_lane& values = type == kv3_type_side_array ? streams.side : streams.main;

			for ( int32_t child : node.children ) {

				const kv3_item& value = tree.items [ static_cast < size_t > ( child ) ];

				if ( !value.alive )
					continue;

				uint8_t value_type = type == kv3_type_array ? kv3_value_type ( tree, value ) : element;

				if ( type == kv3_type_array )
					kv3_put_type ( streams, value_type, value.flag );

				kv3_put_value ( streams, tree, child, value_type, values );

			}

			return;

		}

		default:
			return;

	}

}

void assets::kv3_lane_out ( const base::list < uint8_t >& lead_bytes, const base::list < uint32_t >& lead_ints, const kv3_lane& lane, base::list < uint8_t >& out ) {

	auto pad = [ & ] ( int32_t step ) {

		while ( out.count ( ) % step )
			out.push ( 0 );

	};

	for ( uint8_t value : lead_bytes )
		out.push ( value );

	for ( uint8_t value : lane.bytes )
		out.push ( value );

	if ( !lane.shorts.empty ( ) ) {

		pad ( 2 );

		for ( uint16_t value : lane.shorts )
			put_u16 ( out, value );

	}

	if ( !lead_ints.empty ( ) || !lane.ints.empty ( ) ) {

		pad ( 4 );

		for ( uint32_t value : lead_ints )
			put_u32 ( out, value );

		for ( uint32_t value : lane.ints )
			put_u32 ( out, value );

	}

	if ( !lane.doubles.empty ( ) ) {

		pad ( 8 );

		for ( uint64_t value : lane.doubles )
			put_u64 ( out, value );

	}

}

bool assets::kv3_write_binary ( const kv3_tree& tree, bool compress, base::list < uint8_t >& out ) {

	out.clear ( );

	if ( tree.root < 0 || tree.root >= tree.items.count ( ) )
		return false;

	kv3_streams streams;
	const kv3_item& root = tree.items [ static_cast < size_t > ( tree.root ) ];
	uint8_t root_type = kv3_value_type ( tree, root );

	kv3_put_type ( streams, root_type, root.flag );
	kv3_put_value ( streams, tree, tree.root, root_type, streams.main );

	bool packed = compress || !streams.blobs.empty ( );
	base::list < uint8_t > string_bytes;
	base::list < uint32_t > string_count;
	base::list < uint8_t > none;
	base::list < uint32_t > no_ints;

	for ( const base::text& text : streams.strings ) {

		for ( const wchar_t* at = text.get ( ); *at; at++ )
			string_bytes.push ( static_cast < uint8_t > ( *at > 255 ? '?' : *at ) );

		string_bytes.push ( 0 );

	}

	string_count.push ( static_cast < uint32_t > ( streams.strings.count ( ) ) );

	base::list < uint8_t > first;
	base::list < uint8_t > second;
	base::list < uint8_t > blob_data;
	base::list < uint16_t > chunks;
	uint32_t blob_total = 0;

	kv3_lane_out ( string_bytes, string_count, streams.side, first );

	for ( uint32_t value : streams.counts )
		put_u32 ( second, value );

	kv3_lane_out ( none, no_ints, streams.main, second );

	for ( uint8_t value : streams.types )
		second.push ( value );

	for ( const base::list < uint8_t >& blob : streams.blobs ) {

		put_u32 ( second, static_cast < uint32_t > ( blob.count ( ) ) );
		blob_total += static_cast < uint32_t > ( blob.count ( ) );

		for ( uint32_t start = 0; start < static_cast < uint32_t > ( blob.count ( ) ); start += kv3_write_frame ) {

			uint32_t piece = base::min ( kv3_write_frame, static_cast < uint32_t > ( blob.count ( ) ) - start );
			base::list < uint8_t > squeezed;

			base::lz4_compress ( blob.data ( ) + start, piece, squeezed );

			if ( squeezed.count ( ) > 0xFFFF )
				return false;

			chunks.push ( static_cast < uint16_t > ( squeezed.count ( ) ) );
			put_bytes ( blob_data, squeezed );

		}

	}

	put_u32 ( second, kv3_blob_marker );

	for ( uint16_t value : chunks )
		put_u16 ( second, value );

	base::list < uint8_t > first_packed;
	base::list < uint8_t > second_packed;

	if ( packed ) {

		base::lz4_compress ( first.data ( ), static_cast < uint32_t > ( first.count ( ) ), first_packed );
		base::lz4_compress ( second.data ( ), static_cast < uint32_t > ( second.count ( ) ), second_packed );

	}

	const base::list < uint8_t >& first_out = packed ? first_packed : first;
	const base::list < uint8_t >& second_out = packed ? second_packed : second;

	put_u32 ( out, kv3_write_magic );

	for ( uint8_t value : kv3_format_generic )
		out.push ( value );

	put_u32 ( out, packed ? 1u : 0u );
	put_u16 ( out, 0 );
	put_u16 ( out, packed ? kv3_write_frame : 0u );
	put_u32 ( out, static_cast < uint32_t > ( string_bytes.count ( ) + streams.side.bytes.count ( ) ) );
	put_u32 ( out, static_cast < uint32_t > ( 1 + streams.side.ints.count ( ) ) );
	put_u32 ( out, static_cast < uint32_t > ( streams.side.doubles.count ( ) ) );
	put_u32 ( out, static_cast < uint32_t > ( streams.types.count ( ) ) );
	put_u16 ( out, streams.objects > 0xFFFF ? 0xFFFF : streams.objects );
	put_u16 ( out, streams.arrays > 0xFFFF ? 0xFFFF : streams.arrays );
	put_u32 ( out, static_cast < uint32_t > ( first.count ( ) + second.count ( ) ) );
	put_u32 ( out, static_cast < uint32_t > ( first_out.count ( ) + second_out.count ( ) ) );
	put_u32 ( out, static_cast < uint32_t > ( streams.blobs.count ( ) ) );
	put_u32 ( out, blob_total );
	put_u32 ( out, static_cast < uint32_t > ( streams.side.shorts.count ( ) ) );
	put_u32 ( out, static_cast < uint32_t > ( chunks.count ( ) * 2 ) );
	put_u32 ( out, static_cast < uint32_t > ( first.count ( ) ) );
	put_u32 ( out, static_cast < uint32_t > ( first_out.count ( ) ) );
	put_u32 ( out, static_cast < uint32_t > ( second.count ( ) ) );
	put_u32 ( out, static_cast < uint32_t > ( second_out.count ( ) ) );
	put_u32 ( out, static_cast < uint32_t > ( streams.main.bytes.count ( ) ) );
	put_u32 ( out, static_cast < uint32_t > ( streams.main.shorts.count ( ) ) );
	put_u32 ( out, static_cast < uint32_t > ( streams.main.ints.count ( ) ) );
	put_u32 ( out, static_cast < uint32_t > ( streams.main.doubles.count ( ) ) );
	put_u32 ( out, streams.members + 1 );
	put_u32 ( out, streams.objects );
	put_u32 ( out, streams.main_arrays );
	put_u32 ( out, streams.main_elements );
	put_bytes ( out, first_out );
	put_bytes ( out, second_out );

	if ( packed )
		put_bytes ( out, blob_data );
	else
		for ( const base::list < uint8_t >& blob : streams.blobs )
			put_bytes ( out, blob );

	if ( !streams.blobs.empty ( ) )
		put_u32 ( out, kv3_blob_marker );

	return true;

}