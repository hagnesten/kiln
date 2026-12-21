#include "editor/tools/material_compile/material_compile.h"
#include "editor/tools/game_clips/game_clips.h"
#include "editor/views/skeleton/skeleton.h"
#include "editor/shared/disk/disk.h"
#include "assets/vtex_write/vtex_write.h"
#include "assets/source2/source2.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/material_slot/material_slot.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/model_build/model_build.h"
#include "assets/jpeg_read/jpeg_read.h"
#include "loader/images/images.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool models::material_picture ( const wchar_t* path, assets::texture_image& out, base::writer& note ) {

	base::writer native;
	base::list < uint8_t > bytes;
	loader::picture picture;

	disk::native_path ( path, native );

	bool read = disk::read_bytes_from_disk ( native.text ( ), bytes ) && !bytes.empty ( );
	bool decoded = read && ( assets::is_jpeg ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ) ) ? assets::decode_jpeg ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), picture ) : loader::decode_png ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), picture ) );

	if ( !decoded || picture.width < 1 || picture.height < 1 || picture.bgra.count ( ) < picture.width * picture.height * 4 ) {

		note.add ( L"Could not read " ).add ( path ).add ( L" as a .png or .jpg picture." );

		return false;

	}

	out = assets::texture_image ( );
	out.width = picture.width;
	out.height = picture.height;
	out.rgba.resize ( static_cast < size_t > ( picture.width ) * static_cast < size_t > ( picture.height ) * 4 );

	for ( size_t i = 0; i < out.rgba.count ( ); i += 4 ) {

		out.rgba [ i ] = picture.bgra [ i + 2 ];
		out.rgba [ i + 1 ] = picture.bgra [ i + 1 ];
		out.rgba [ i + 2 ] = picture.bgra [ i ];
		out.rgba [ i + 3 ] = picture.bgra [ i + 3 ];

	}

	return true;

}

int32_t models::material_power_of_two ( int32_t value, int32_t cap ) {

	int32_t size = material_compile_smallest;

	while ( size * 2 <= value && size * 2 <= cap )
		size *= 2;

	return size;

}

void models::material_pairs ( const wchar_t* text, base::list < base::text >& names, base::list < base::text >& values ) {

	names.clear ( );
	values.clear ( );

	const wchar_t* at = text;

	while ( at && *at ) {

		base::writer name;
		base::writer value;
		bool after = false;

		while ( *at && *at != L';' ) {

			if ( !after && *at == L'=' )
				after = true;
			else if ( after )
				value.add ( *at );
			else if ( *at != L' ' )
				name.add ( *at );

			at++;

		}

		if ( *at == L';' )
			at++;

		const wchar_t* trimmed = value.text ( );

		while ( *trimmed == L' ' )
			trimmed++;

		if ( name.size ( ) && after ) {

			names.push ( base::text ( name.text ( ) ) );
			values.push ( base::text ( trimmed ) );

		}

	}

}

bool models::material_hex ( const wchar_t* text, base::list < uint8_t >& out ) {

	out.clear ( );

	int32_t nibble = -1;

	for ( const wchar_t* at = text; at && *at; at++ ) {

		int32_t digit = *at >= L'0' && *at <= L'9' ? *at - L'0' : ( *at >= L'a' && *at <= L'f' ? *at - L'a' + 10 : ( *at >= L'A' && *at <= L'F' ? *at - L'A' + 10 : -1 ) );

		if ( digit < 0 ) {

			if ( *at != L' ' )
				return false;

			continue;

		}

		if ( nibble < 0 )
			nibble = digit;
		else {

			out.push ( static_cast < uint8_t > ( nibble * 16 + digit ) );
			nibble = -1;

		}

	}

	return nibble < 0 && !out.empty ( );

}

bool models::material_encode ( const wchar_t* param, const wchar_t* file, int32_t cap, base::list < uint8_t >& out, base::writer& note ) {

	assets::texture_image picture;

	if ( !material_picture ( file, picture, note ) )
		return false;

	bool color = base::contains_folded ( param, L"color" );
	bool normal = base::same_text ( param, L"g_tNormal" );
	int32_t width = material_power_of_two ( picture.width, cap );
	int32_t height = material_power_of_two ( picture.height, cap );

	if ( width != picture.width || height != picture.height ) {

		assets::texture_image resized;

		assets::vtex_resample ( picture, width, height, color, resized );
		picture = static_cast < assets::texture_image&& > ( resized );

	}

	if ( normal ) {

		for ( size_t i = 0; i + 3 < picture.rgba.count ( ); i += 4 ) {

			float x = static_cast < float > ( picture.rgba [ i ] ) / 127.5f - 1.0f;
			float y = static_cast < float > ( picture.rgba [ i + 1 ] ) / 127.5f - 1.0f;
			float z = base::max ( static_cast < float > ( picture.rgba [ i + 2 ] ) / 127.5f - 1.0f, 0.0f );
			float sum = base::max ( math::abs ( x ) + math::abs ( y ) + z, 1e-5f );
			float px = x / sum;
			float py = y / sum;

			picture.rgba [ i ] = static_cast < uint8_t > ( base::clamp ( math::round_int ( ( ( px + py ) * 0.5f + 0.5f ) * 255.0f ), 0, 255 ) );
			picture.rgba [ i + 1 ] = static_cast < uint8_t > ( base::clamp ( math::round_int ( ( ( px - py ) * 0.5f + 0.5f ) * 255.0f ), 0, 255 ) );
			picture.rgba [ i + 2 ] = material_normal_roughness;
			picture.rgba [ i + 3 ] = 255;

		}

	}

	base::writer source;
	base::text problem;
	assets::vtex_write_options options;

	source.add ( file );

	if ( normal )
		source.add ( L" " ).add ( material_hemi_marker );

	options.format = assets::vtex_bc7;
	options.srgb = color;
	options.source = source.text ( );

	if ( !assets::write_vtex ( picture, options, out, problem ) ) {

		note.add ( L"Could not encode " ).add ( file ).add ( L": " ).add ( problem.get ( ) );

		return false;

	}

	return true;

}

bool models::editor::model_material_compile ( const wchar_t* material, const wchar_t* color, const wchar_t* template_material, const wchar_t* folder, int32_t mesh, int32_t call, int32_t size, const wchar_t* textures, const wchar_t* values, const wchar_t* dynamic, base::writer& note ) {

	if ( !material || !base::ends_with_folded ( material, L".vmat" ) ) {

		note.add ( L"Give the new material's game path, ending in .vmat." );

		return false;

	}

	if ( !folder || !*folder ) {

		note.add ( L"Give a folder to write into." );

		return false;

	}

	base::list < base::text > texture_names;
	base::list < base::text > texture_files;
	base::list < base::text > value_names;
	base::list < base::text > value_texts;
	base::list < base::text > dynamic_names;
	base::list < base::text > dynamic_texts;

	material_pairs ( textures, texture_names, texture_files );
	material_pairs ( values, value_names, value_texts );
	material_pairs ( dynamic, dynamic_names, dynamic_texts );

	if ( color && *color ) {

		texture_names.push ( base::text ( L"g_tColor" ) );
		texture_files.push ( base::text ( color ) );

	}

	if ( texture_names.empty ( ) && value_names.empty ( ) && dynamic_names.empty ( ) ) {

		note.add ( L"Give a color picture, textures, values or dynamic expressions to change." );

		return false;

	}

	services::archive_access* archive = archive_service ( );

	if ( !archive ) {

		note.add ( L"Open the game archive first (model_archive): the new material is built from a game material." );

		return false;

	}

	const wchar_t* source_material = template_material && *template_material ? template_material : material_compile_template;
	base::list < uint8_t > template_bytes;
	assets::editable_doc doc;

	if ( !read_archive_file ( *archive, source_material, template_bytes ) || !assets::load_editable_doc ( template_bytes.data ( ), static_cast < uint64_t > ( template_bytes.count ( ) ), doc ) ) {

		note.add ( L"Could not read the template material " ).add ( source_material ).add ( L" from the archive." );

		return false;

	}

	int32_t data = assets::editable_doc_block ( doc, "DATA" );

	if ( data < 0 || !doc.blocks [ static_cast < size_t > ( data ) ].structured ) {

		note.add ( L"The template material has no readable data block." );

		return false;

	}

	base::writer stem;

	for ( const wchar_t* at = material; *at && !( at [ 0 ] == L'.' && base::same_text ( at, L".vmat" ) ); at++ )
		stem.add ( *at == L'\\' ? L'/' : *at );

	assets::kv3_tree& tree = doc.blocks [ static_cast < size_t > ( data ) ].tree;
	int32_t name_slot = assets::tree_child ( tree, tree.root, L"m_materialName" );
	int32_t texture_list = assets::tree_child ( tree, tree.root, L"m_textureParams" );
	int32_t cap = size > 0 ? size : material_compile_default_size;
	base::list < base::text > dropped;
	base::list < base::text > added;
	base::list < base::text > written_paths;
	base::list < base::list < uint8_t > > written_bytes;
	base::list < bool > used;

	used.fill ( static_cast < size_t > ( texture_names.count ( ) ), false );

	if ( name_slot >= 0 )
		assets::tree_set_string ( tree, name_slot, material );

	for ( int32_t i = 0; texture_list >= 0 && i < tree.items [ static_cast < size_t > ( texture_list ) ].children.count ( ); i++ ) {

		int32_t item = tree.items [ static_cast < size_t > ( texture_list ) ].children [ static_cast < size_t > ( i ) ];
		int32_t key = assets::tree_child ( tree, item, L"m_name" );
		int32_t value = assets::tree_child ( tree, item, L"m_pValue" );

		if ( key < 0 || value < 0 )
			continue;

		const wchar_t* name = tree.items [ static_cast < size_t > ( key ) ].text.get ( );
		int32_t given = -1;
		base::writer replacement;

		for ( int32_t t = 0; t < texture_names.count ( ) && given < 0; t++ )
			if ( base::same_text ( texture_names [ static_cast < size_t > ( t ) ].get ( ), name ) )
				given = t;

		if ( given >= 0 ) {

			const wchar_t* file = texture_files [ static_cast < size_t > ( given ) ].get ( );

			used [ static_cast < size_t > ( given ) ] = true;

			if ( base::ends_with_folded ( file, L".vtex" ) )
				replacement.add ( file );
			else {

				base::list < uint8_t >& bytes = written_bytes.emplace ( );
				const wchar_t* suffix = base::starts_with_folded ( name, L"g_t" ) ? name + 3 : name;

				if ( !material_encode ( name, file, cap, bytes, note ) )
					return false;

				replacement.add ( stem.text ( ) ).add ( L"_" );

				for ( const wchar_t* at = suffix; *at; at++ )
					replacement.add ( *at >= L'A' && *at <= L'Z' ? static_cast < wchar_t > ( *at + 32 ) : *at );

				replacement.add ( L".vtex" );
				written_paths.push ( base::text ( replacement.text ( ) ) );

			}

		} else if ( base::same_text ( name, L"g_tNormal" ) )
			replacement.add ( material_flat_normal );
		else if ( base::same_text ( name, L"g_tAmbientOcclusion" ) )
			replacement.add ( material_white_ao );
		else
			continue;

		dropped.push ( base::text ( tree.items [ static_cast < size_t > ( value ) ].text.get ( ) ? tree.items [ static_cast < size_t > ( value ) ].text.get ( ) : L"" ) );
		added.push ( base::text ( replacement.text ( ) ) );
		assets::tree_set_string ( tree, value, replacement.text ( ) );

	}

	for ( int32_t t = 0; t < texture_names.count ( ); t++ ) {

		if ( !used [ static_cast < size_t > ( t ) ] ) {

			note.add ( L"The template material has no texture named " ).add ( texture_names [ static_cast < size_t > ( t ) ].get ( ) ).add ( L"." );

			return false;

		}

	}

	const wchar_t* const value_lists [ 3 ] = { L"m_intParams", L"m_floatParams", L"m_vectorParams" };
	const wchar_t* const value_keys [ 3 ] = { L"m_nValue", L"m_flValue", L"m_value" };

	for ( int32_t v = 0; v < value_names.count ( ); v++ ) {

		const wchar_t* wanted = value_names [ static_cast < size_t > ( v ) ].get ( );
		float numbers [ 4 ] = { };
		int32_t given = parse_floats ( value_texts [ static_cast < size_t > ( v ) ].get ( ), numbers, 4 );
		bool set = false;

		for ( int32_t l = 0; l < 3 && !set; l++ ) {

			int32_t list = assets::tree_child ( tree, tree.root, value_lists [ l ] );

			for ( int32_t i = 0; list >= 0 && i < tree.items [ static_cast < size_t > ( list ) ].children.count ( ) && !set; i++ ) {

				int32_t item = tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( i ) ];
				int32_t key = assets::tree_child ( tree, item, L"m_name" );
				int32_t slot = assets::tree_child ( tree, item, value_keys [ l ] );

				if ( key < 0 || slot < 0 || !base::same_text ( tree.items [ static_cast < size_t > ( key ) ].text.get ( ), wanted ) || given < 1 )
					continue;

				assets::kv3_item& target = tree.items [ static_cast < size_t > ( slot ) ];

				if ( l == 0 )
					target.integer = static_cast < int64_t > ( math::round_int ( numbers [ 0 ] ) );
				else if ( l == 1 )
					target.real = static_cast < double > ( numbers [ 0 ] );
				else
					for ( int32_t c = 0; c < target.children.count ( ) && c < given; c++ )
						tree.items [ static_cast < size_t > ( target.children [ static_cast < size_t > ( c ) ] ) ].real = static_cast < double > ( numbers [ c ] );

				set = true;

			}

		}

		if ( !set ) {

			note.add ( L"The template material has no setting named " ).add ( wanted ).add ( L", or no number was given for it." );

			return false;

		}

	}

	int32_t dynamic_list = assets::tree_child ( tree, tree.root, L"m_dynamicParams" );

	for ( int32_t d = 0; d < dynamic_names.count ( ); d++ ) {

		const wchar_t* wanted = dynamic_names [ static_cast < size_t > ( d ) ].get ( );
		base::list < uint8_t > code;
		bool set = false;

		if ( !material_hex ( dynamic_texts [ static_cast < size_t > ( d ) ].get ( ), code ) ) {

			note.add ( L"The expression for " ).add ( wanted ).add ( L" is not a list of hex bytes." );

			return false;

		}

		for ( int32_t i = 0; dynamic_list >= 0 && i < tree.items [ static_cast < size_t > ( dynamic_list ) ].children.count ( ) && !set; i++ ) {

			int32_t item = tree.items [ static_cast < size_t > ( dynamic_list ) ].children [ static_cast < size_t > ( i ) ];
			int32_t key = assets::tree_child ( tree, item, L"m_name" );
			int32_t slot = assets::tree_child ( tree, item, L"m_value" );

			if ( key < 0 || slot < 0 || !base::same_text ( tree.items [ static_cast < size_t > ( key ) ].text.get ( ), wanted ) || tree.items [ static_cast < size_t > ( slot ) ].kind != assets::kv3_kind::BLOB )
				continue;

			tree.items [ static_cast < size_t > ( slot ) ].blob = static_cast < base::list < uint8_t >&& > ( code );
			set = true;

		}

		if ( !set ) {

			note.add ( L"The template material has no dynamic expression named " ).add ( wanted ).add ( L"." );

			return false;

		}

	}

	int32_t refs = assets::refs_block ( doc );

	if ( refs >= 0 ) {

		base::list < base::text > paths;
		base::list < base::text > kept;

		assets::read_resource_refs ( doc.blocks [ static_cast < size_t > ( refs ) ].raw, paths );

		for ( const base::text& path : paths ) {

			bool gone = false;

			for ( const base::text& old : dropped )
				gone = gone || !base::compare_folded ( path.get ( ), old.get ( ) );

			if ( !gone )
				kept.push ( base::text ( path.get ( ) ) );

		}

		for ( const base::text& fresh : added ) {

			bool have = false;

			for ( const base::text& path : kept )
				have = have || !base::compare_folded ( path.get ( ), fresh.get ( ) );

			if ( !have )
				kept.push ( base::text ( fresh.get ( ) ) );

		}

		assets::build_resource_refs ( kept, doc.blocks [ static_cast < size_t > ( refs ) ].raw );

	}

	base::list < uint8_t > material_bytes;
	base::text problem;

	if ( !assets::save_editable_doc ( doc, material_bytes ) ) {

		note.add ( L"Could not write the material resource." );

		return false;

	}

	int32_t kilobytes = 0;

	for ( int32_t w = 0; w < written_paths.count ( ); w++ ) {

		base::writer file;
		base::writer native;

		file.add ( folder ).add ( L"/" ).add ( written_paths [ static_cast < size_t > ( w ) ].get ( ) ).add ( L"_c" );
		disk::native_path ( file.text ( ), native );
		disk::make_folders ( native.text ( ) );

		if ( !disk::write_bytes ( native.text ( ), written_bytes [ static_cast < size_t > ( w ) ] ) ) {

			note.add ( L"Could not write " ).add ( native.text ( ) );

			return false;

		}

		kilobytes += written_bytes [ static_cast < size_t > ( w ) ].count ( ) / 1024;

	}

	base::writer material_file;
	base::writer native;

	material_file.add ( folder ).add ( L"/" ).add ( material ).add ( L"_c" );
	disk::native_path ( material_file.text ( ), native );
	disk::make_folders ( native.text ( ) );

	if ( !disk::write_bytes ( native.text ( ), material_bytes ) ) {

		note.add ( L"Could not write " ).add ( native.text ( ) );

		return false;

	}

	note.add ( L"Wrote " ).add ( material ).add ( L"_c from " ).add ( source_material ).add ( L" with " ).number ( written_paths.count ( ) ).add ( written_paths.count ( ) == 1 ? L" new BC7 texture (" : L" new BC7 textures (" ).number ( kilobytes ).add ( L" KB), " ).number ( value_names.count ( ) ).add ( L" settings and " ).number ( dynamic_names.count ( ) ).add ( L" dynamic expressions changed" );

	if ( mesh < 0 || call < 0 )
		return true;

	base::list < assets::topology_call > calls;

	if ( !assets::read_topology_calls ( model, mesh, calls ) || call >= calls.count ( ) ) {

		note.add ( L"; there is no draw call " ).number ( call ).add ( L" in mesh " ).number ( mesh ).add ( L" to point at it" );

		return false;

	}

	doc_history::doc_step step;
	int32_t control = assets::control_block ( model );
	int32_t model_data = assets::editable_doc_block ( model, "DATA" );
	int32_t model_refs = assets::refs_block ( model );
	const assets::topology_call picked = calls [ static_cast < size_t > ( call ) ];

	step.block = control;
	step.before = model.blocks [ static_cast < size_t > ( control ) ].tree;

	doc_history::doc_tree& draw = step.trees.emplace ( );

	draw.block = picked.data_block;
	draw.before = model.blocks [ static_cast < size_t > ( picked.data_block ) ].tree;

	if ( model_data >= 0 ) {

		doc_history::doc_tree& whole = step.trees.emplace ( );

		whole.block = model_data;
		whole.before = model.blocks [ static_cast < size_t > ( model_data ) ].tree;

	}

	if ( model_refs >= 0 ) {

		doc_history::doc_raw& raw = step.raws.emplace ( );

		raw.block = model_refs;
		raw.before = model.blocks [ static_cast < size_t > ( model_refs ) ].raw;

	}

	if ( !assets::set_call_material ( model, picked, material, problem ) ) {

		note.add ( L"; the draw call kept its material: " ).add ( problem.get ( ) );

		return false;

	}

	for ( doc_history::doc_tree& tree_step : step.trees )
		tree_step.after = model.blocks [ static_cast < size_t > ( tree_step.block ) ].tree;

	for ( doc_history::doc_raw& raw : step.raws )
		raw.after = model.blocks [ static_cast < size_t > ( raw.block ) ].raw;

	step.after = model.blocks [ static_cast < size_t > ( control ) ].tree;
	step.label = base::text ( L"Compile material" );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );
	note.add ( L"; mesh " ).number ( mesh ).add ( L" draw call " ).number ( call ).add ( L" now uses it" );

	return true;

}