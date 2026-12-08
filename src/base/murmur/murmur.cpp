#include "base/murmur/murmur.h"

uint32_t base::murmur2 ( const uint8_t* data, int32_t length, uint32_t seed ) {

	const uint32_t m = 0x5BD1E995u;
	uint32_t h = seed ^ static_cast < uint32_t > ( length );
	int32_t i = 0;

	for ( ; length - i >= 4; i += 4 ) {

		uint32_t k = static_cast < uint32_t > ( data [ i ] ) | static_cast < uint32_t > ( data [ i + 1 ] ) << 8 | static_cast < uint32_t > ( data [ i + 2 ] ) << 16 | static_cast < uint32_t > ( data [ i + 3 ] ) << 24;

		k *= m;
		k ^= k >> 24;
		k *= m;
		h *= m;
		h ^= k;

	}

	int32_t rest = length - i;

	if ( rest >= 3 )
		h ^= static_cast < uint32_t > ( data [ i + 2 ] ) << 16;

	if ( rest >= 2 )
		h ^= static_cast < uint32_t > ( data [ i + 1 ] ) << 8;

	if ( rest >= 1 ) {

		h ^= data [ i ];
		h *= m;

	}

	h ^= h >> 13;
	h *= m;
	h ^= h >> 15;

	return h;

}

uint32_t base::murmur2_lower ( const wchar_t* text, uint32_t seed ) {

	uint8_t bytes [ 512 ];
	int32_t length = 0;

	for ( ; text && text [ length ] && length < 512; length++ ) {

		wchar_t c = text [ length ];

		bytes [ length ] = static_cast < uint8_t > ( c >= L'A' && c <= L'Z' ? c - L'A' + L'a' : c );

	}

	return murmur2 ( bytes, length, seed );

}

uint64_t base::murmur64b ( const uint8_t* data, int32_t length, uint64_t seed ) {

	const uint32_t m = 0x5BD1E995u;
	uint32_t h1 = static_cast < uint32_t > ( seed ) ^ static_cast < uint32_t > ( length );
	uint32_t h2 = static_cast < uint32_t > ( seed >> 32 );
	int32_t i = 0;

	auto word = [ & ] ( int32_t at ) {

		return static_cast < uint32_t > ( data [ at ] ) | static_cast < uint32_t > ( data [ at + 1 ] ) << 8 | static_cast < uint32_t > ( data [ at + 2 ] ) << 16 | static_cast < uint32_t > ( data [ at + 3 ] ) << 24;

	};

	auto mix = [ & ] ( uint32_t& h, uint32_t k ) {

		k *= m;
		k ^= k >> 24;
		k *= m;
		h *= m;
		h ^= k;

	};

	for ( ; length - i >= 8; i += 8 ) {

		mix ( h1, word ( i ) );
		mix ( h2, word ( i + 4 ) );

	}

	if ( length - i >= 4 ) {

		mix ( h1, word ( i ) );
		i += 4;

	}

	int32_t rest = length - i;

	if ( rest >= 3 )
		h2 ^= static_cast < uint32_t > ( data [ i + 2 ] ) << 16;

	if ( rest >= 2 )
		h2 ^= static_cast < uint32_t > ( data [ i + 1 ] ) << 8;

	if ( rest >= 1 ) {

		h2 ^= data [ i ];
		h2 *= m;

	}

	h1 ^= h2 >> 18;
	h1 *= m;
	h2 ^= h1 >> 22;
	h2 *= m;
	h1 ^= h2 >> 17;
	h1 *= m;
	h2 ^= h1 >> 19;
	h2 *= m;

	return static_cast < uint64_t > ( h1 ) << 32 | h2;

}

uint64_t base::resource_id ( const wchar_t* path ) {

	uint8_t bytes [ 1024 ];
	int32_t length = 0;

	for ( ; path && path [ length ] && length < 1024; length++ ) {

		wchar_t c = path [ length ];

		bytes [ length ] = static_cast < uint8_t > ( c >= L'A' && c <= L'Z' ? c - L'A' + L'a' : c );

	}

	return murmur64b ( bytes, length, resource_id_seed );

}