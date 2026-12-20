#include "effects/tools/bundled/bundled.h"

#if defined ( _WIN32 )

#include <windows.h>

bool particles::bundled_schema ( const uint8_t*& data, uint64_t& size ) {

	HRSRC found = FindResourceW ( nullptr, MAKEINTRESOURCEW ( bundled_schema_resource ), MAKEINTRESOURCEW ( 10 ) );
	HGLOBAL loaded = found ? LoadResource ( nullptr, found ) : nullptr;
	DWORD length = found ? SizeofResource ( nullptr, found ) : 0;

	data = loaded ? static_cast < const uint8_t* > ( LockResource ( loaded ) ) : nullptr;
	size = data ? length : 0;

	return data && size;

}

bool particles::bundled_help ( const uint8_t*& data, uint64_t& size ) {

	HRSRC found = FindResourceW ( nullptr, MAKEINTRESOURCEW ( bundled_help_resource ), MAKEINTRESOURCEW ( 10 ) );
	HGLOBAL loaded = found ? LoadResource ( nullptr, found ) : nullptr;
	DWORD length = found ? SizeofResource ( nullptr, found ) : 0;

	data = loaded ? static_cast < const uint8_t* > ( LockResource ( loaded ) ) : nullptr;
	size = data ? length : 0;

	return data && size;

}

#else

extern "C" const uint8_t _binary_src_effects_data_schema_txt_start [ ];

extern "C" const uint8_t _binary_src_effects_data_schema_txt_end [ ];

extern "C" const uint8_t _binary_src_effects_data_help_txt_start [ ];

extern "C" const uint8_t _binary_src_effects_data_help_txt_end [ ];

bool particles::bundled_schema ( const uint8_t*& data, uint64_t& size ) {

	data = _binary_src_effects_data_schema_txt_start;
	size = static_cast < uint64_t > ( _binary_src_effects_data_schema_txt_end - _binary_src_effects_data_schema_txt_start );

	return size > 0;

}

bool particles::bundled_help ( const uint8_t*& data, uint64_t& size ) {

	data = _binary_src_effects_data_help_txt_start;
	size = static_cast < uint64_t > ( _binary_src_effects_data_help_txt_end - _binary_src_effects_data_help_txt_start );

	return size > 0;

}

#endif