#include "editor/tools/compositor_ops/compositor_ops.h"
#include "editor/tools/graph_ops/graph_ops.h"
#include "assets/compositor/compositor.h"
#include "assets/exr_read/exr_read.h"
#include "assets/jpeg_read/jpeg_read.h"
#include "render/trace/scene/scene.h"
#include "render/exr/exr.h"
#include "render/png/png.h"
#include "render/jpeg/jpeg.h"
#include "loader/images/images.h"
#include "editor/shared/disk/disk.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool models::frame_name_before ( const wchar_t* a, const wchar_t* b ) {

	while ( *a && *b ) {

		if ( *a >= L'0' && *a <= L'9' && *b >= L'0' && *b <= L'9' ) {

			uint64_t left = 0;
			uint64_t right = 0;

			while ( *a >= L'0' && *a <= L'9' )
				left = left * 10 + static_cast < uint64_t > ( *a++ - L'0' );

			while ( *b >= L'0' && *b <= L'9' )
				right = right * 10 + static_cast < uint64_t > ( *b++ - L'0' );

			if ( left != right )
				return left < right;

			continue;

		}

		wchar_t x = base::fold_case ( *a++ );
		wchar_t y = base::fold_case ( *b++ );

		if ( x != y )
			return x < y;

	}

	return !*a && *b;

}

bool models::is_pass_picture ( const wchar_t* name ) {

	return base::ends_with_folded ( name, L"_depth.png" ) || base::ends_with_folded ( name, L"_normal.png" ) || base::ends_with_folded ( name, L"_albedo.png" );

}

bool models::load_linear_picture ( const wchar_t* path, int32_t& width, int32_t& height, base::list < float >& rgb ) {

	base::writer native;
	base::list < uint8_t > bytes;

	width = height = 0;
	rgb.clear ( );
	disk::native_path ( path, native );

	if ( !disk::read_bytes_from_disk ( native.text ( ), bytes ) || bytes.empty ( ) )
		return false;

	uint64_t size = static_cast < uint64_t > ( bytes.count ( ) );

	if ( base::ends_with_folded ( path, L".exr" ) )
		return assets::read_exr ( bytes.data ( ), size, width, height, rgb );

	loader::picture picture;
	bool decoded = assets::is_jpeg ( bytes.data ( ), size ) ? assets::decode_jpeg ( bytes.data ( ), size, picture ) : loader::decode_png ( bytes.data ( ), size, picture );

	if ( !decoded || picture.width <= 0 || picture.height <= 0 || picture.bgra.count ( ) < picture.width * picture.height * 4 )
		return false;

	width = picture.width;
	height = picture.height;
	rgb.resize ( static_cast < size_t > ( width ) * static_cast < size_t > ( height ) * 3 );

	for ( size_t i = 0; i < rgb.count ( ) / 3; i++ )
		for ( size_t k = 0; k < 3; k++ )
			rgb [ i * 3 + k ] = render::srgb_to_linear ( static_cast < float > ( picture.bgra [ i * 4 + 2 - k ] ) / 255.0f );

	return true;

}

bool models::compositor_is_plain ( const assets::node_graph& graph ) {

	if ( graph.nodes.count ( ) != 2 || graph.links.count ( ) != 1 )
		return false;

	const assets::graph_link& link = graph.links [ 0 ];

	return graph.nodes [ static_cast < size_t > ( link.from ) ].kind == static_cast < int32_t > ( assets::comp_kind::RENDER ) && graph.nodes [ static_cast < size_t > ( link.to ) ].kind == static_cast < int32_t > ( assets::comp_kind::OUTPUT );

}

void models::editor::ensure_compositor ( ) {

	if ( model_compositor_ready )
		return;

	assets::comp_default_graph ( model_compositor );
	model_compositor_ready = true;

}

bool models::editor::composite_buffers ( render::trace_buffers& buffers ) {

	ensure_compositor ( );

	if ( compositor_is_plain ( model_compositor ) )
		return false;

	size_t pixels = static_cast < size_t > ( buffers.width ) * static_cast < size_t > ( buffers.height );
	assets::comp_input input;
	base::list < float > out;

	input.width = buffers.width;
	input.height = buffers.height;
	input.color = buffers.color.count ( ) == pixels * 3 ? buffers.color.data ( ) : nullptr;
	input.albedo = buffers.albedo.count ( ) == pixels * 3 ? buffers.albedo.data ( ) : nullptr;
	input.depth = buffers.depth.count ( ) == pixels ? buffers.depth.data ( ) : nullptr;

	if ( !assets::comp_evaluate ( model_compositor, input, out ) )
		return false;

	buffers.color = static_cast < base::list < float >&& > ( out );

	return true;

}

bool models::editor::model_compositor_sequence ( const wchar_t* from, const wchar_t* to, base::writer& note ) {

	ensure_compositor ( );

	base::list < platform::folder_entry > entries;
	base::list < base::text > frames;
	base::writer source_native;

	if ( !from || !*from ) {

		note.add ( L"Give the folder that holds the saved frames." );

		return false;

	}

	disk::native_path ( from, source_native );

	if ( !platform::list_folder ( source_native.text ( ), entries ) ) {

		note.add ( L"Cannot read the folder " ).add ( from );

		return false;

	}

	for ( const platform::folder_entry& entry : entries ) {

		const wchar_t* name = entry.name.get ( );

		if ( entry.folder || is_pass_picture ( name ) || !( base::ends_with_folded ( name, L".png" ) || base::ends_with_folded ( name, L".jpg" ) || base::ends_with_folded ( name, L".jpeg" ) || base::ends_with_folded ( name, L".exr" ) ) )
			continue;

		if ( frames.count ( ) >= comp_sequence_limit )
			break;

		int32_t at = frames.count ( );

		frames.push ( entry.name );

		while ( at > 0 && frame_name_before ( frames [ static_cast < size_t > ( at ) ].get ( ), frames [ static_cast < size_t > ( at - 1 ) ].get ( ) ) ) {

			base::text swap = frames [ static_cast < size_t > ( at ) ];

			frames [ static_cast < size_t > ( at ) ] = frames [ static_cast < size_t > ( at - 1 ) ];
			frames [ static_cast < size_t > ( at - 1 ) ] = swap;
			at--;

		}

	}

	if ( frames.empty ( ) ) {

		note.add ( L"No .png, .jpg or .exr frames in " ).add ( from );

		return false;

	}

	base::writer target_folder;
	int32_t from_length = base::text_length ( from );
	bool slash = from_length && ( from [ from_length - 1 ] == L'\\' || from [ from_length - 1 ] == L'/' );

	if ( to && *to )
		target_folder.add ( to );
	else
		target_folder.add ( from ).add ( slash ? L"" : L"/" ).add ( L"composited" );

	int32_t written = 0;
	int32_t with_albedo = 0;
	base::text first_failure;

	for ( const base::text& frame : frames ) {

		base::writer source;
		base::writer albedo_path;
		base::writer target;
		base::writer native;
		base::list < float > color;
		base::list < float > albedo;
		base::list < float > out;
		base::list < uint8_t > file;
		int32_t width = 0;
		int32_t height = 0;
		int32_t albedo_width = 0;
		int32_t albedo_height = 0;
		const wchar_t* name = frame.get ( );
		const wchar_t* dot = nullptr;

		for ( const wchar_t* at = name; *at; at++ )
			if ( *at == L'.' )
				dot = at;

		source.add ( from ).add ( slash ? L"" : L"/" ).add ( name );
		albedo_path.add ( from ).add ( slash ? L"" : L"/" );

		for ( const wchar_t* at = name; *at && at != dot; at++ )
			albedo_path.add ( *at );

		albedo_path.add ( L"_albedo.png" );

		if ( !load_linear_picture ( source.text ( ), width, height, color ) ) {

			if ( first_failure.empty ( ) )
				first_failure = frame;

			continue;

		}

		assets::comp_input input;

		input.width = width;
		input.height = height;
		input.color = color.data ( );

		if ( load_linear_picture ( albedo_path.text ( ), albedo_width, albedo_height, albedo ) && albedo_width == width && albedo_height == height ) {

			input.albedo = albedo.data ( );
			with_albedo++;

		}

		if ( !assets::comp_evaluate ( model_compositor, input, out ) ) {

			if ( first_failure.empty ( ) )
				first_failure = frame;

			continue;

		}

		target.add ( target_folder.text ( ) ).add ( L"/" ).add ( name );
		disk::native_path ( target.text ( ), native );
		disk::make_folders ( native.text ( ) );

		if ( base::ends_with_folded ( name, L".exr" ) )
			render::exr_bytes ( width, height, out.data ( ), 1.0f, file );
		else {

			base::list < uint8_t > bgra;

			bgra.resize ( static_cast < size_t > ( width ) * static_cast < size_t > ( height ) * 4 );

			for ( size_t i = 0; i < bgra.count ( ) / 4; i++ ) {

				for ( size_t k = 0; k < 3; k++ )
					bgra [ i * 4 + 2 - k ] = static_cast < uint8_t > ( render::linear_to_srgb ( base::clamp ( out [ i * 3 + k ], 0.0f, 1.0f ) ) * 255.0f + 0.5f );

				bgra [ i * 4 + 3 ] = 255;

			}

			if ( base::ends_with_folded ( name, L".png" ) )
				render::encode_png ( bgra.data ( ), width, height, file );
			else
				render::jpeg_bytes ( bgra.data ( ), width, height, 92, file );

		}

		if ( !disk::write_bytes ( native.text ( ), file ) ) {

			note.add ( L"Could not write " ).add ( native.text ( ) );

			return false;

		}

		written++;

	}

	note.add ( L"Composited " ).number ( written ).add ( written == 1 ? L" frame" : L" frames" ).add ( L" into " ).add ( target_folder.text ( ) );

	if ( with_albedo )
		note.add ( L", " ).number ( with_albedo ).add ( L" with their albedo pass" );

	if ( !first_failure.empty ( ) )
		note.add ( L"; could not read " ).number ( frames.count ( ) - written ).add ( L", the first being " ).add ( first_failure.get ( ) );

	return written > 0;

}

bool models::editor::model_compositor_op ( const wchar_t* op, const wchar_t* kind, int32_t node, int32_t target, int32_t socket, const wchar_t* values, double x, double y, base::writer& note ) {

	ensure_compositor ( );

	const wchar_t* verb = op && *op ? op : L"list";
	assets::node_graph& graph = model_compositor;

	auto changed = [ & ] ( ) {

		model_node_fields_for = -1;
		redraw ( 2 );

		return true;

	};

	if ( base::same_text ( verb, L"show" ) || base::same_text ( verb, L"hide" ) || base::same_text ( verb, L"toggle" ) ) {

		model_node_view_open = base::same_text ( verb, L"toggle" ) ? !( model_node_view_open && model_node_target == 0 ) : base::same_text ( verb, L"show" );
		model_node_target = 0;
		model_node_pick = -1;
		note.add ( model_node_view_open ? L"The compositor's nodes show under the viewport" : L"Closed the compositor" );

		return changed ( );

	}

	if ( base::same_text ( verb, L"reset" ) ) {

		assets::comp_default_graph ( graph );
		model_node_pick = -1;
		note.add ( L"The compositor is back to render into output" );

		return changed ( );

	}

	int32_t done = model_graph_op ( graph, assets::comp_kinds, assets::comp_kind_count, L"The compositor", verb, kind, node, target, socket, values, x, y, note );

	if ( done != graph_op_unknown )
		return done == graph_op_done;

	note.add ( L"Compositor ops: show, hide, toggle, kinds, list, add, set, move, link, unlink, remove, reset." );

	return false;

}