#include "assets/mtl_io/mtl_io.h"
#include "assets/obj_io/obj_io.h"
#include "base/scan/scan.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

float assets::mtl_roughness ( const obj_material& material ) {

	if ( material.roughness >= 0.0f )
		return base::min ( material.roughness, 1.0f );

	return base::max ( 0.02f, base::min ( 1.0f, math::sqrt ( 2.0f / ( base::max ( material.shininess, 0.0f ) + 2.0f ) ) ) );

}

void assets::write_mtl ( const base::list < obj_material >& materials, base::list < char >& out ) {

	base::writer line;

	auto emit = [ & ] ( ) {

		narrow_text ( line.text ( ), out );
		line.clear ( );

	};

	auto triple = [ & ] ( const wchar_t* tag, const float* value ) {

		line.add ( tag );

		for ( int32_t k = 0; k < 3; k++ ) {

			line.add ( L" " );
			write_real ( line, value [ k ] );

		}

		line.add ( L"\n" );
		emit ( );

	};

	auto single = [ & ] ( const wchar_t* tag, float value ) {

		line.add ( tag ).add ( L" " );
		write_real ( line, value );
		line.add ( L"\n" );
		emit ( );

	};

	line.add ( L"# Kiln materials\n" );
	emit ( );

	for ( const obj_material& material : materials ) {

		line.add ( L"\nnewmtl " ).add ( material.name.get ( ) && *material.name.get ( ) ? material.name.get ( ) : L"default" ).add ( L"\n" );
		emit ( );
		triple ( L"Kd", material.diffuse );
		triple ( L"Ks", material.specular );
		triple ( L"Ke", material.emission );
		single ( L"Ns", material.shininess );
		single ( L"d", material.opacity );
		single ( L"Ni", material.ior );

		if ( material.roughness >= 0.0f )
			single ( L"Pr", material.roughness );

		if ( material.metallic >= 0.0f )
			single ( L"Pm", material.metallic );

		line.add ( L"illum " ).number ( material.opacity < 1.0f ? 4 : 2 ).add ( L"\n" );
		emit ( );

		if ( material.color_map.get ( ) && *material.color_map.get ( ) ) {

			line.add ( L"map_Kd " ).add ( material.color_map.get ( ) ).add ( L"\n" );
			emit ( );

		}

	}

}

bool assets::read_mtl ( const uint8_t* data, uint64_t size, base::list < obj_material >& out ) {

	out.clear ( );

	base::scanner text;

	text.at = reinterpret_cast < const char* > ( data );
	text.end = text.at + size;

	auto wide = [ ] ( const char* name, base::text& into ) {

		base::writer made;

		for ( const char* at = name; *at; at++ )
			made.add ( static_cast < wchar_t > ( static_cast < uint8_t > ( *at ) ) );

		into = base::text ( made.text ( ) );

	};

	while ( !base::scan_done ( text ) ) {

		base::scan_spaces ( text );

		if ( base::scan_word ( text, "newmtl" ) ) {

			char name [ 256 ] = { };

			base::scan_token ( text, name, 256 );
			wide ( name, out.emplace ( ).name );

		} else if ( !out.empty ( ) ) {

			obj_material& material = out [ static_cast < size_t > ( out.count ( ) - 1 ) ];
			float* target = nullptr;
			float* scalar = nullptr;

			if ( base::scan_word ( text, "Kd" ) )
				target = material.diffuse;
			else if ( base::scan_word ( text, "Ks" ) )
				target = material.specular;
			else if ( base::scan_word ( text, "Ke" ) )
				target = material.emission;
			else if ( base::scan_word ( text, "Ns" ) )
				scalar = &material.shininess;
			else if ( base::scan_word ( text, "Ni" ) )
				scalar = &material.ior;
			else if ( base::scan_word ( text, "Pr" ) )
				scalar = &material.roughness;
			else if ( base::scan_word ( text, "Pm" ) )
				scalar = &material.metallic;
			else if ( base::scan_word ( text, "d" ) )
				scalar = &material.opacity;
			else if ( base::scan_word ( text, "Tr" ) ) {

				float clear = 0.0f;

				if ( base::scan_float ( text, clear ) )
					material.opacity = 1.0f - clear;

			} else if ( base::scan_word ( text, "map_Kd" ) ) {

				char name [ 512 ] = { };

				while ( text.at < text.end && *text.at == '-' ) {

					char option [ 64 ] = { };
					float skipped = 0.0f;

					base::scan_token ( text, option, 64 );

					while ( base::scan_float ( text, skipped ) ) {

					}

					base::scan_spaces ( text );

				}

				base::scan_token ( text, name, 512 );
				wide ( name, material.color_map );

			}

			for ( int32_t k = 0; target && k < 3; k++ ) {

				float value = 0.0f;

				if ( base::scan_float ( text, value ) )
					target [ k ] = value;
				else if ( k > 0 )
					target [ k ] = target [ 0 ];

			}

			if ( scalar )
				base::scan_float ( text, *scalar );

		}

		base::scan_line_end ( text );

	}

	return !out.empty ( );

}

int32_t assets::find_obj_material ( const base::list < obj_material >& materials, const wchar_t* name ) {

	for ( int32_t m = 0; name && m < materials.count ( ); m++ )
		if ( base::same_text ( materials [ static_cast < size_t > ( m ) ].name.get ( ), name ) )
			return m;

	return -1;

}