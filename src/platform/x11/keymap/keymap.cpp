#include "platform/x11/keymap/keymap.h"
#include "platform/keys/keys.h"

const platform::x11_key_pair platform::x11_key_pairs [ x11_key_pair_count ] = {
	{ 0xFF08, keys::BACK }, { 0xFF09, keys::TAB }, { 0xFF0D, keys::RETURN }, { 0xFF8D, keys::RETURN }, { 0xFF1B, keys::ESCAPE }, { 0xFFFF, keys::DELETE_KEY },
	{ 0xFF50, keys::HOME }, { 0xFF51, keys::LEFT }, { 0xFF52, keys::UP }, { 0xFF53, keys::RIGHT }, { 0xFF54, keys::DOWN }, { 0xFF55, keys::PRIOR },
	{ 0xFF56, keys::NEXT }, { 0xFF57, keys::END }, { 0xFF63, keys::INSERT }, { 0xFFE1, keys::SHIFT }, { 0xFFE2, keys::SHIFT }, { 0xFFE3, keys::CONTROL },
	{ 0xFFE4, keys::CONTROL }, { 0xFFE9, keys::MENU }, { 0xFFEA, keys::MENU }, { 0xFFAA, keys::MULTIPLY }, { 0xFFAB, keys::ADD }, { 0xFFAD, keys::SUBTRACT },
	{ 0xFFAE, keys::DECIMAL }, { 0xFFAF, keys::DIVIDE }, { 0x0020, keys::SPACE }, { 0x003B, keys::OEM_1 }, { 0x003D, keys::OEM_PLUS }, { 0x002C, keys::OEM_COMMA },
	{ 0x002D, keys::OEM_MINUS }, { 0x002E, keys::OEM_PERIOD }, { 0x002F, keys::OEM_2 }, { 0x0060, keys::OEM_3 }, { 0x005B, keys::OEM_4 }, { 0x005C, keys::OEM_5 },
	{ 0x005D, keys::OEM_6 }, { 0x0027, keys::OEM_7 }, { 0xFF95, keys::HOME }, { 0xFF96, keys::LEFT }, { 0xFF97, keys::UP }, { 0xFF98, keys::RIGHT },
	{ 0xFF99, keys::DOWN }, { 0xFF9A, keys::PRIOR }, { 0xFF9B, keys::NEXT }, { 0xFF9C, keys::END }, { 0xFF9E, keys::INSERT }, { 0xFF9F, keys::DELETE_KEY }
};

uint32_t platform::x11_virtual_key ( uint32_t keysym ) {

	if ( keysym >= 'a' && keysym <= 'z' )
		return keysym - 32;

	if ( ( keysym >= 'A' && keysym <= 'Z' ) || ( keysym >= '0' && keysym <= '9' ) )
		return keysym;

	if ( keysym >= 0xFFBE && keysym <= 0xFFC9 )
		return keys::F1 + ( keysym - 0xFFBE );

	if ( keysym >= 0xFFB0 && keysym <= 0xFFB9 )
		return keys::NUMPAD0 + ( keysym - 0xFFB0 );

	for ( const x11_key_pair& pair : x11_key_pairs )
		if ( pair.keysym == keysym )
			return pair.code;

	return 0;

}

uint32_t platform::x11_character ( uint32_t keysym ) {

	if ( ( keysym >= 0x20 && keysym <= 0x7E ) || ( keysym >= 0xA0 && keysym <= 0xFF ) )
		return keysym;

	if ( keysym >= 0xFFB0 && keysym <= 0xFFB9 )
		return '0' + ( keysym - 0xFFB0 );

	if ( keysym == 0xFFAA || keysym == 0xFFAB || keysym == 0xFFAD || keysym == 0xFFAE || keysym == 0xFFAF )
		return keysym - 0xFF80;

	if ( ( keysym & 0xFF000000u ) == 0x01000000u )
		return keysym & 0x00FFFFFFu;

	return 0;

}