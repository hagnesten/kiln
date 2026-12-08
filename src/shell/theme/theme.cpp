#include "shell/theme/theme.h"

const uint32_t theme::dark_tones [ tone_count ] = {
	0xFF1C1D20, 0xFF222327, 0xFF2A2C31, 0xFF17181A, 0xFF303237, 0xFF41444A, 0xFFE3E4E6, 0xFFA7AAB0, 0xFF6C7077, 0xFFE07B39, 0x38E07B39, 0xFF1A0F07,
	0x5AE07B39, 0xFFE07B39, 0x10FFFFFF, 0x1CFFFFFF, 0x99000000, 0xFFD9A75E, 0xFF9DC37B, 0xFF6C7077, 0xFF8EA2BE, 0xFFE3E4E6, 0xFFF1F2F3, 0xFFE5574C, 0xFF5DBA72,
	0xFFE7B048, 0xFFC897E8, 0xFF6DB2D1, 0xFFE2C27C
};

const uint32_t theme::light_tones [ tone_count ] = {
	0xFFF2F2F3, 0xFFEAEAEC, 0xFFFFFFFF, 0xFFE3E3E6, 0xFFD6D7DB, 0xFFBEC0C5, 0xFF1C1D20, 0xFF4F525A, 0xFF8A8D94, 0xFFC7612A, 0x30C7612A, 0xFFFFFFFF,
	0x40C7612A, 0xFFC7612A, 0x0F000000, 0x1A000000, 0x40000000, 0xFF9A6A1C, 0xFF3F7F2C, 0xFF8A8D94, 0xFF45618A, 0xFF1C1D20, 0xFF111214, 0xFFC93A30, 0xFF2E8A45,
	0xFFAE7A12, 0xFF8442B8, 0xFF1F78A0, 0xFF8C6A18
};

render::color theme::tone_color ( plugin::tone value, bool light ) {

	int32_t index = static_cast < int32_t > ( value );

	if ( index < 0 || index >= tone_count )
		index = static_cast < int32_t > ( plugin::tone::INK );

	uint32_t packed = light ? light_tones [ index ] : dark_tones [ index ];

	return render::rgb ( packed & 0xFFFFFF, static_cast < float > ( packed >> 24 ) / 255.0f );

}