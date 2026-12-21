#include "editor/tools/paint/paint.h"
#include "editor/tools/body/body.h"
#include "editor/shared/disk/disk.h"
#include "render/trace/bvh/bvh.h"
#include "render/png/png.h"
#include "assets/udim/udim.h"
#include "base/strings/strings.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

void models::paint_bones_from_mesh ( const assets::model_mesh& mesh, base::list < assets::paint_bone >& out ) {

	out.clear ( );

	for ( const assets::model_bone& bone : mesh.bones ) {

		assets::paint_bone& made = out.emplace ( );

		made.name = base::text ( bone.name.get ( ) );
		made.parent = bone.parent;
		assets::view_to_source ( bone.world + 12, made.position );

	}

}

void models::paint_surface_from ( const assets::model_mesh& mesh, const assets::model_part& part, assets::paint_surface& out ) {

	out = assets::paint_surface ( );
	out.positions.resize ( static_cast < size_t > ( mesh.vertices.count ( ) ) * 3 );
	out.normals.resize ( static_cast < size_t > ( mesh.vertices.count ( ) ) * 3 );
	out.uvs.resize ( static_cast < size_t > ( mesh.vertices.count ( ) ) * 2 );
	out.bones.resize ( static_cast < size_t > ( mesh.vertices.count ( ) ) );

	for ( int32_t v = 0; v < mesh.vertices.count ( ); v++ ) {

		const assets::model_vertex& vertex = mesh.vertices [ static_cast < size_t > ( v ) ];
		size_t at = static_cast < size_t > ( v );
		int32_t strongest = 0;

		assets::view_to_source ( vertex.position, out.positions.data ( ) + at * 3 );
		assets::view_to_source ( vertex.normal, out.normals.data ( ) + at * 3 );
		out.uvs [ at * 2 ] = vertex.uv [ 0 ];
		out.uvs [ at * 2 + 1 ] = vertex.uv [ 1 ];

		for ( int32_t k = 1; k < 4; k++ )
			if ( vertex.weights [ k ] > vertex.weights [ strongest ] )
				strongest = k;

		out.bones [ at ] = mesh.skinned ? static_cast < int32_t > ( vertex.bones [ strongest ] ) : -1;

	}

	for ( uint32_t i = 0; i < part.index_count; i++ )
		out.triangles.push ( mesh.indices [ static_cast < size_t > ( part.first_index + i ) ] );

}

void models::model_trace_bind ( const assets::model_mesh& mesh, render::trace_scene& out ) {

	out = render::trace_scene ( );
	out.positions.resize ( static_cast < size_t > ( mesh.vertices.count ( ) ) * 3 );

	for ( int32_t v = 0; v < mesh.vertices.count ( ); v++ )
		assets::view_to_source ( mesh.vertices [ static_cast < size_t > ( v ) ].position, out.positions.data ( ) + static_cast < size_t > ( v ) * 3 );

	for ( const assets::model_part& part : mesh.parts ) {

		if ( !( part.lod_mask & 1u ) || !( part.group_mask & mesh.default_groups ) )
			continue;

		for ( uint32_t i = 0; i + 2 < part.index_count; i += 3 ) {

			uint32_t a = mesh.indices [ static_cast < size_t > ( part.first_index + i ) ];
			uint32_t b = mesh.indices [ static_cast < size_t > ( part.first_index + i + 1 ) ];
			uint32_t c = mesh.indices [ static_cast < size_t > ( part.first_index + i + 2 ) ];

			if ( a == b || b == c || a == c )
				continue;

			out.indices.push ( a );
			out.indices.push ( b );
			out.indices.push ( c );
			out.triangle_materials.push ( 0 );

		}

	}

	render::build_trace_bvh ( out );

}

void models::editor::model_show_canvas ( const assets::paint_canvas& canvas ) {

	model_canvas_revision++;

	for ( stage::model_texture& texture : model_stage.textures ) {

		if ( base::compare_folded ( texture.material.get ( ), canvas.material.get ( ) ) )
			continue;

		assets::paint_canvas_bgra ( canvas, texture.pixels );

		size_t texels = static_cast < size_t > ( canvas.size ) * static_cast < size_t > ( canvas.size );

		for ( size_t i = 0; model_tex_on && canvas.mask.size ( ) == texels && i < texels && texture.pixels.size ( ) == texels * 4; i++ ) {

			float shade = ( 1.0f - canvas.mask [ i ] ) * 0.55f;

			if ( shade <= 0.0f )
				continue;

			uint8_t* pixel = texture.pixels.data ( ) + i * 4;
			const float pink [ 3 ] = { 200.0f, 80.0f, 255.0f };

			for ( int32_t k = 0; k < 3; k++ )
				pixel [ k ] = static_cast < uint8_t > ( static_cast < float > ( pixel [ k ] ) + ( pink [ k ] - static_cast < float > ( pixel [ k ] ) ) * shade );

		}
		texture.width = canvas.size;
		texture.height = canvas.size;
		texture.format = 9;
		model_stage.textures_revision++;

	}

	redraw ( 2 );

}

int32_t models::editor::model_ensure_canvas ( const assets::model_part& part, int32_t size, bool fresh, base::writer& note ) {

	const assets::model_part* target = &part;
	int32_t found = -1;

	for ( int32_t c = 0; c < model_canvases.count ( ); c++ )
		if ( !base::compare_folded ( model_canvases [ static_cast < size_t > ( c ) ].material.get ( ), target->material.get ( ) ) )
			found = c;

	if ( found < 0 || fresh || model_canvases [ static_cast < size_t > ( found ) ].size != size ) {

		assets::paint_surface surface;

		paint_surface_from ( model_mesh, *target, surface );

		const udim_set* tiled = udim_for ( target->material.get ( ) );

		if ( tiled )
			assets::udim_remap ( surface.uvs.data ( ), 2, surface.uvs.count ( ) / 2, surface.triangles.data ( ), surface.triangles.count ( ), tiled->grid );

		assets::paint_canvas made;

		if ( !assets::build_paint_canvas ( surface, size, made ) ) {

			note.add ( L"The draw call has no UVs to paint into; unwrap it first (16 to 4096 texels)." );

			return -1;

		}

		made.material = base::text ( target->material.get ( ) );

		if ( found >= 0 && model_canvases [ static_cast < size_t > ( found ) ].size == size )
			made.detail = model_canvases [ static_cast < size_t > ( found ) ].detail;

		assets::texture_image original;
		int32_t mode = 0;

		if ( model_material_image ( target->material.get ( ), false, original, mode ) )
			assets::set_paint_base ( made, original.rgba.data ( ), original.width, original.height );
		else
			assets::set_paint_base ( made, nullptr, 0, 0 );

		if ( found < 0 ) {

			model_canvases.push ( static_cast < assets::paint_canvas&& > ( made ) );
			found = model_canvases.count ( ) - 1;

		} else
			model_canvases [ static_cast < size_t > ( found ) ] = static_cast < assets::paint_canvas&& > ( made );

	}

	return found;

}

bool models::editor::model_paint ( const wchar_t* spec, int32_t mesh, int32_t call, int32_t size, bool fresh, base::writer& note ) {

	if ( model.blocks.empty ( ) || model_mesh.vertices.empty ( ) ) {

		note.add ( L"Open a model first." );

		return false;

	}

	const assets::model_part* target = nullptr;
	int32_t seen = 0;

	for ( const assets::model_part& part : model_mesh.parts ) {

		if ( part.mesh != mesh || !( part.lod_mask & 1u ) )
			continue;

		if ( seen++ == call ) {

			target = &part;

			break;

		}

	}

	if ( !target || !target->index_count ) {

		note.add ( L"There is no such mesh and draw call with triangles." );

		return false;

	}

	base::list < wchar_t > text;

	if ( !read_body_spec ( spec, text ) ) {

		note.add ( L"Give a paint description: a .txt file or lines separated by ;" );

		return false;

	}

	for ( const wchar_t* at = text.data ( ); *at; at++ ) {

		if ( at == text.data ( ) || at [ -1 ] == L'\n' ) {

			if ( at [ 0 ] == L's' && at [ 1 ] == L'i' && at [ 2 ] == L'z' && at [ 3 ] == L'e' && at [ 4 ] == L' ' ) {

				double value = 0.0;
				wchar_t digits [ 16 ] = { };

				for ( int32_t k = 0; k < 15 && at [ 5 + k ] >= L'0' && at [ 5 + k ] <= L'9'; k++ )
					digits [ k ] = at [ 5 + k ];

				if ( base::parse_real ( digits, value ) )
					size = static_cast < int32_t > ( value );

			}

		}

	}

	int32_t found = model_ensure_canvas ( *target, size, fresh, note );

	if ( found < 0 )
		return false;

	assets::paint_canvas& canvas = model_canvases [ static_cast < size_t > ( found ) ];
	base::list < assets::paint_bone > bones;
	render::trace_scene scene;
	assets::paint_report report;
	base::list < base::text > saves;
	base::text problem;

	paint_bones_from_mesh ( model_mesh, bones );
	model_trace_bind ( model_mesh, scene );

	if ( !assets::run_paint_spec ( text.data ( ), bones, &scene, canvas, report, saves, problem ) ) {

		note.add ( L"Paint failed: " ).add ( problem.get ( ) );

		return false;

	}

	model_show_canvas ( canvas );

	base::list < uint8_t > bgra;
	base::list < uint8_t > normals;
	int32_t written = 0;

	for ( const base::text& save : saves ) {

		base::writer native;
		const wchar_t* path = save.get ( );
		bool normal = base::starts_with_folded ( path, L"normal " );

		if ( normal )
			path += 7;

		if ( !base::ends_with_folded ( path, L".png" ) )
			continue;

		if ( normal && normals.empty ( ) ) {

			base::list < uint8_t > rgba;

			if ( !assets::paint_canvas_normals ( canvas, rgba ) )
				continue;

			normals.resize ( rgba.count ( ) );

			for ( int32_t i = 0; i + 3 < rgba.count ( ); i += 4 ) {

				normals [ static_cast < size_t > ( i ) ] = rgba [ static_cast < size_t > ( i + 2 ) ];
				normals [ static_cast < size_t > ( i + 1 ) ] = rgba [ static_cast < size_t > ( i + 1 ) ];
				normals [ static_cast < size_t > ( i + 2 ) ] = rgba [ static_cast < size_t > ( i ) ];
				normals [ static_cast < size_t > ( i + 3 ) ] = rgba [ static_cast < size_t > ( i + 3 ) ];

			}

		}

		if ( !normal && bgra.empty ( ) )
			assets::paint_canvas_bgra ( canvas, bgra );

		disk::native_path ( path, native );
		disk::make_folders ( native.text ( ) );
		written += render::write_png ( native.text ( ), normal ? normals.data ( ) : bgra.data ( ), canvas.size, canvas.size ) ? 1 : 0;

	}

	note.add ( L"Painted " ).number ( report.ops ).add ( L" operations onto a " ).number ( canvas.size ).add ( L"\x00D7" ).number ( canvas.size ).add ( L" canvas for " ).add ( canvas.material.get ( ) ).add ( L": " ).number ( report.texels ).add ( L" texels on the surface" );

	if ( written )
		note.add ( L", " ).number ( written ).add ( written == 1 ? L" image written" : L" images written" );

	return true;

}

bool models::paint_self_test ( base::writer& report ) {

	assets::paint_surface surface;
	const float corners [ 4 ] [ 3 ] = { { 0.0f, -10.0f, 0.0f }, { 0.0f, 10.0f, 0.0f }, { 0.0f, 10.0f, 20.0f }, { 0.0f, -10.0f, 20.0f } };
	const float uvs [ 4 ] [ 2 ] = { { 0.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 0.0f }, { 0.0f, 0.0f } };
	const uint32_t faces [ 6 ] = { 0, 1, 2, 0, 2, 3 };

	for ( int32_t v = 0; v < 4; v++ ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			surface.positions.push ( corners [ v ] [ k ] );
			surface.normals.push ( k == 0 ? 1.0f : 0.0f );

		}

		surface.uvs.push ( uvs [ v ] [ 0 ] );
		surface.uvs.push ( uvs [ v ] [ 1 ] );
		surface.bones.push ( corners [ v ] [ 1 ] > 0.0f ? 1 : 0 );

	}

	for ( uint32_t index : faces )
		surface.triangles.push ( index );

	assets::paint_canvas canvas;

	if ( !assets::build_paint_canvas ( surface, 64, canvas ) || canvas.texels != 64 * 64 ) {

		report.add ( L"a unit quad does not cover its whole paint canvas" );

		return false;

	}

	base::list < assets::paint_bone > bones;
	assets::paint_bone& root = bones.emplace ( );
	assets::paint_bone& left = bones.emplace ( );

	root.name = base::text ( L"spot_R" );
	left.name = base::text ( L"spot_L" );
	left.parent = -1;
	root.position [ 1 ] = -5.0f;
	root.position [ 2 ] = 10.0f;
	left.position [ 1 ] = 5.0f;
	left.position [ 2 ] = 10.0f;

	assets::paint_report painted;
	base::list < base::text > saves;
	base::text problem;

	if ( !assets::run_paint_spec ( L"fill 000000\nmirror\nsphere ffffff spot_R 0 0 0 2 0.01\nmirror off\nband ff0000 z 18 30 0.01\n", bones, nullptr, canvas, painted, saves, problem ) || painted.ops != 3 ) {

		report.add ( L"a paint description does not run" );

		return false;

	}

	base::list < uint8_t > rgba;

	assets::paint_canvas_rgba ( canvas, rgba );

	auto texel = [ & ] ( float y, float z, int32_t channel ) {

		int32_t x = base::clamp ( static_cast < int32_t > ( ( y + 10.0f ) / 20.0f * 64.0f ), 0, 63 );
		int32_t row = base::clamp ( static_cast < int32_t > ( ( 1.0f - z / 20.0f ) * 64.0f ), 0, 63 );

		return static_cast < int32_t > ( rgba [ ( static_cast < size_t > ( row ) * 64 + static_cast < size_t > ( x ) ) * 4 + static_cast < size_t > ( channel ) ] );

	};

	if ( texel ( -5.0f, 10.0f, 1 ) < 250 || texel ( 5.0f, 10.0f, 1 ) < 250 || texel ( 0.0f, 10.0f, 1 ) > 5 || texel ( 0.0f, 19.5f, 0 ) < 250 || texel ( 0.0f, 19.5f, 1 ) > 5 ) {

		report.add ( L"painted spheres, mirroring or bands land in the wrong texels" );

		return false;

	}

	return true;

}