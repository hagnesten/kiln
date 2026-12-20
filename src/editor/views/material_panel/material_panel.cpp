#include "editor/views/material_panel/material_panel.h"
#include "editor/views/skeleton/skeleton.h"
#include "editor/tools/modifiers/modifiers.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const models::material_field_info models::material_field_infos [ material_field_count ] = {
	{ L"color r g b", L"The surface color, three numbers from 0 to 1. It multiplies the material's own texture", 3 },
	{ L"emission r g b", L"Light the surface gives off by itself; above 1 it lights the scene in renders", 3 },
	{ L"roughness", L"0 is a mirror-sharp highlight, 1 is fully matte", 1 },
	{ L"metallic", L"0 for plastic, wood, skin and stone; 1 for bare metal, which tints its reflections", 1 },
	{ L"sheen", L"A soft glow at grazing angles, for cloth and velvet", 1 },
	{ L"anisotropy", L"Stretches highlights along the surface, like brushed metal or hair; 0 is round", 1 },
	{ L"transmission", L"How much light passes through: 1 is clear glass, 0 is solid", 1 },
	{ L"index of refraction", L"How strongly glass bends light: 1.0 air, 1.33 water, 1.45 glass, 2.4 diamond", 1 },
	{ L"clearcoat", L"A thin glossy layer on top, like car paint or varnish", 1 },
	{ L"clearcoat roughness", L"How blurred the clearcoat's highlight is", 1 },
	{ L"subsurface", L"How much light goes under the surface before it comes back, for skin, wax and marble", 1 },
	{ L"subsurface radius", L"How far light travels inside, in scene units. Above 0 renders walk light through the object so thin parts glow; 0 keeps the quick surface-only look", 1 },
	{ L"subsurface r g b", L"The color light takes under the surface", 3 },
	{ L"volume r g b", L"The color light picks up each time it scatters in the medium inside", 3 },
	{ L"volume density", L"A medium inside the object such as milk, juice or smoke, used with transmission 1; 0 for none", 1 },
	{ L"subsurface spread r g b", L"How far each color travels under the surface as a share of the radius; skin is about 1 0.5 0.25, red reaching deepest", 3 },
	{ L"nesting priority", L"For glass and liquids that overlap or touch, like water in a glass: the higher number fills the shared space and light bends by the ratio of the two indices", 1 }
};

float* models::material_field_value ( pbr_material& material, int32_t field ) {

	float* places [ material_field_count ] = { material.color, material.emission, &material.roughness, &material.metallic, &material.sheen, &material.anisotropy, &material.transmission, &material.ior, &material.clearcoat, &material.clearcoat_roughness, &material.subsurface, &material.subsurface_radius, material.subsurface_color, material.volume_color, &material.volume_density, material.subsurface_scale, &material.priority };

	return field >= 0 && field < material_field_count ? places [ field ] : nullptr;

}

float models::editor::draw_material_panel ( float y, float left, float right, const wchar_t* name ) {

	plugin::painter& c = paint ( );
	wchar_t stem [ 128 ] = { };
	const wchar_t* start = name;
	int32_t n = 0;

	for ( const wchar_t* at = name; *at; at++ )
		if ( *at == L'/' || *at == L'\\' )
			start = at + 1;

	while ( start [ n ] && start [ n ] != L'.' && n < 127 ) {

		stem [ n ] = start [ n ];
		n++;

	}

	pbr_material shown;
	bool has = false;

	shown.match = base::text ( stem );

	for ( const pbr_material& item : model_pbr )
		if ( !item.match.empty ( ) && base::contains_folded ( name, item.match.get ( ) ) ) {

			shown = item;
			has = true;

		}

	uint64_t key = 0xCBF29CE484222325ull;

	hash_bytes ( key, name, static_cast < size_t > ( base::text_length ( name ) ) * sizeof ( wchar_t ) );

	for ( int32_t f = 0; f < material_field_count; f++ )
		hash_bytes ( key, material_field_value ( shown, f ), sizeof ( float ) * static_cast < size_t > ( material_field_infos [ f ].numbers ) );

	if ( key != model_material_fields_key ) {

		for ( int32_t f = 0; f < material_field_count; f++ ) {

			base::writer text;
			const float* value = material_field_value ( shown, f );

			for ( int32_t k = 0; k < material_field_infos [ f ].numbers; k++ )
				text.add ( k ? L" " : L"" ).fixed ( value [ k ], 2 );

			set_field_text ( model_material_fields [ f ], text.text ( ) );

		}

		model_material_fields_key = key;

	}

	y = section ( left, right, y, L"MATERIAL", has ? L"set here" : L"the file's own values" );

	float half = math::floor ( ( right - left - 6.0f ) * 0.5f );
	bool entered = false;

	for ( int32_t f = 0; f < material_field_count; f++ ) {

		float fx = left + static_cast < float > ( f % 2 ) * ( half + 6.0f );
		float fy = y + static_cast < float > ( f / 2 ) * material_field_row;
		uint64_t id = make_id ( "model_material_field", f );
		math::rect box ( fx, fy + 14.0f, half, 24.0f );

		c.text ( material_field_infos [ f ].caption, render::font::TINY, math::vec2 ( fx, fy + 6.0f ), ink ( tone::INK_SOFT ), render::align::LEFT, half );
		entered = text_field ( id, model_material_fields [ f ], box, material_field_infos [ f ].numbers == 3 ? L"0 0 0" : L"0", 0, render::font::SMALL ) || entered;
		tip ( id, material_field_infos [ f ].about, math::rect ( fx, fy, half, material_field_row ) );

	}

	y += static_cast < float > ( ( material_field_count + 1 ) / 2 ) * material_field_row + 4.0f;

	if ( entered ) {

		base::writer note;

		for ( int32_t f = 0; f < material_field_count; f++ )
			parse_floats ( model_material_fields [ f ].text, material_field_value ( shown, f ), material_field_infos [ f ].numbers );

		model_material_set ( L"set", shown, note );
		model_material_fields_key = 0;
		model_save_note = base::text ( note.text ( ) );

	}

	c.paragraph ( L"Press Enter in a field to apply. The Lit view shows color, roughness and metal at once; glass, clearcoat, subsurface and media show in the Traced view and in renders.", render::font::TINY, math::vec2 ( left, y ), right - left, ink ( tone::INK_FAINT ) );

	return y + 34.0f;

}