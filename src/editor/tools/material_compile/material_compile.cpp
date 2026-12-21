#include "editor/tools/material_compile/material_compile.h"
#include "editor/tools/game_clips/game_clips.h"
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

bool models::editor::model_material_compile ( const wchar_t* material, const wchar_t* color, const wchar_t* template_material, const wchar_t* folder, int32_t mesh, int32_t call, int32_t size, base::writer& note ) {

	if ( !material || !base::ends_with_folded ( material, L".vmat" ) ) {

		note.add ( L"Give the new material's game path, ending in .vmat." );

		return false;

	}

	if ( !color || !*color || !folder || !*folder ) {

		note.add ( L"Give a color picture (.png or .jpg) and a folder to write into." );

		return false;

	}

	services::archive_access* archive = archive_service ( );

	if ( !archive ) {

		note.add ( L"Open the game archive first (model_archive): the new material is built from a game material." );

		return false;

	}

	assets::texture_image picture;

	if ( !material_picture ( color, picture, note ) )
		return false;

	int32_t cap = size > 0 ? size : material_compile_default_size;
	int32_t width = material_power_of_two ( picture.width, cap );
	int32_t height = material_power_of_two ( picture.height, cap );

	if ( width != picture.width || height != picture.height ) {

		assets::texture_image resized;

		assets::vtex_resample ( picture, width, height, true, resized );
		picture = static_cast < assets::texture_image&& > ( resized );

	}

	base::writer stem;

	for ( const wchar_t* at = material; *at && !( at [ 0 ] == L'.' && base::same_text ( at, L".vmat" ) ); at++ )
		stem.add ( *at == L'\\' ? L'/' : *at );

	base::writer color_path;

	color_path.add ( stem.text ( ) ).add ( L"_color.vtex" );

	assets::vtex_write_options options;
	base::list < uint8_t > color_bytes;
	base::text problem;

	options.format = assets::vtex_bc7;
	options.srgb = true;
	options.source = color;

	if ( !assets::write_vtex ( picture, options, color_bytes, problem ) ) {

		note.add ( L"Could not encode the color texture: " ).add ( problem.get ( ) );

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

	assets::kv3_tree& tree = doc.blocks [ static_cast < size_t > ( data ) ].tree;
	int32_t name_slot = assets::tree_child ( tree, tree.root, L"m_materialName" );
	int32_t textures = assets::tree_child ( tree, tree.root, L"m_textureParams" );
	base::list < base::text > dropped;
	base::list < base::text > added;
	int32_t swapped = 0;

	if ( name_slot >= 0 )
		assets::tree_set_string ( tree, name_slot, material );

	for ( int32_t i = 0; textures >= 0 && i < tree.items [ static_cast < size_t > ( textures ) ].children.count ( ); i++ ) {

		int32_t item = tree.items [ static_cast < size_t > ( textures ) ].children [ static_cast < size_t > ( i ) ];
		int32_t key = assets::tree_child ( tree, item, L"m_name" );
		int32_t value = assets::tree_child ( tree, item, L"m_pValue" );

		if ( key < 0 || value < 0 )
			continue;

		const wchar_t* name = tree.items [ static_cast < size_t > ( key ) ].text.get ( );
		const wchar_t* replacement = nullptr;

		if ( base::same_text ( name, L"g_tColor" ) )
			replacement = color_path.text ( );
		else if ( base::same_text ( name, L"g_tNormal" ) )
			replacement = material_flat_normal;
		else if ( base::same_text ( name, L"g_tAmbientOcclusion" ) )
			replacement = material_white_ao;

		if ( !replacement )
			continue;

		dropped.push ( base::text ( tree.items [ static_cast < size_t > ( value ) ].text.get ( ) ? tree.items [ static_cast < size_t > ( value ) ].text.get ( ) : L"" ) );
		added.push ( base::text ( replacement ) );
		assets::tree_set_string ( tree, value, replacement );
		swapped++;

	}

	if ( !swapped ) {

		note.add ( L"The template material has no color, normal or occlusion texture to replace." );

		return false;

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

	if ( !assets::save_editable_doc ( doc, material_bytes ) ) {

		note.add ( L"Could not write the material resource." );

		return false;

	}

	base::writer color_file;
	base::writer material_file;
	base::writer native;

	color_file.add ( folder ).add ( L"/" ).add ( color_path.text ( ) ).add ( L"_c" );
	material_file.add ( folder ).add ( L"/" ).add ( material ).add ( L"_c" );
	disk::native_path ( color_file.text ( ), native );
	disk::make_folders ( native.text ( ) );

	if ( !disk::write_bytes ( native.text ( ), color_bytes ) ) {

		note.add ( L"Could not write " ).add ( native.text ( ) );

		return false;

	}

	native.clear ( );
	disk::native_path ( material_file.text ( ), native );
	disk::make_folders ( native.text ( ) );

	if ( !disk::write_bytes ( native.text ( ), material_bytes ) ) {

		note.add ( L"Could not write " ).add ( native.text ( ) );

		return false;

	}

	note.add ( L"Wrote " ).add ( material ).add ( L"_c from " ).add ( source_material ).add ( L" with a " ).number ( width ).add ( L"\x00D7" ).number ( height ).add ( L" BC7 color texture (" ).number ( color_bytes.count ( ) / 1024 ).add ( L" KB), the flat game normal and white occlusion" );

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