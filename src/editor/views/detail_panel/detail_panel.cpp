#include "editor/views/detail_panel/detail_panel.h"
#include "editor/views/skeleton/skeleton.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void models::detail_pair ( const wchar_t* text, int32_t first, int32_t second, int32_t* out ) {

	float read [ 2 ] = { static_cast < float > ( first ), static_cast < float > ( second ) };

	if ( text && *text )
		parse_floats ( text, read, 2 );

	out [ 0 ] = static_cast < int32_t > ( read [ 0 ] + 0.5f );
	out [ 1 ] = static_cast < int32_t > ( read [ 1 ] + 0.5f );

}

float models::editor::draw_detail_panel ( float y, float left, float right ) {

	plugin::painter& c = paint ( );
	base::writer note;
	int32_t mesh = model_mesh_number ( outline_pick );
	int32_t levels = model_levels.count ( );

	y = section ( left, right, y, L"MULTIRES", levels ? base::writer ( ).number ( levels - 1 ).add ( levels == 2 ? L" level, on " : L" levels, on " ).number ( model_level ).text ( ) : L"no levels" );

	float x = left;

	for ( int32_t level = 0; level < levels; level++ ) {

		base::writer label;

		label.add ( level ? L"level " : L"base " ).number ( level );

		float chip_w = math::ceil ( chip_width ( label.text ( ) ) );
		uint64_t id = make_id ( "model_detail_level", level );
		math::rect box ( x, y, chip_w, detail_chip );

		if ( x + chip_w > right ) {

			x = left;
			y += detail_chip + 4.0f;
			box = math::rect ( x, y, chip_w, detail_chip );

		}

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, label.text ( ), model_level == level, true ) )
			model_multires_level ( level, note );

		tip ( id, level ? L"Sculpt on this subdivision level; detail carries up and down between levels" : L"Go back to the base mesh; changes here reshape every level above", box );
		x += chip_w + 4.0f;

	}

	if ( levels )
		y += detail_chip + 8.0f;

	float third = math::floor ( ( right - left - 12.0f ) / 3.0f );
	uint64_t add_id = make_id ( "model_detail_add" );
	uint64_t keep_id = make_id ( "model_detail_bake_levels" );
	uint64_t clear_id = make_id ( "model_detail_clear" );
	math::rect add_box ( left, y, third, 26.0f );
	math::rect keep_box ( left + third + 6.0f, y, third, 26.0f );
	math::rect clear_box ( left + ( third + 6.0f ) * 2.0f, y, third, 26.0f );

	if ( button ( add_id, add_box, L"Add level", icons::ADD, false ) )
		model_multires_add ( mesh, 0, 1, note );

	tip ( add_id, L"Subdivide once more and keep the coarser mesh as a level to go back to", add_box );

	if ( levels ) {

		if ( button ( keep_id, keep_box, L"Bake", icons::EXPORT, false ) ) {

			int32_t sizes [ 2 ];

			detail_pair ( model_detail_size.text, detail_bake_size, detail_bake_samples, sizes );
			model_multires_bake ( sizes [ 0 ], sizes [ 1 ], model_detail_folder.text, nullptr, note );

		}

		tip ( keep_id, L"Bake the top level's detail into a normal map for the base mesh, into the folder below", keep_box );

		if ( button ( clear_id, clear_box, L"Clear", icons::REMOVE, false ) ) {

			model_multires_clear ( );
			note.add ( L"Multires levels cleared; the mesh stays as it is now" );

		}

		tip ( clear_id, L"Forget the levels and keep the mesh as it is now", clear_box );

	}

	y += 34.0f;
	y = section ( left, right, y, L"RETOPOLOGY", L"quads from any mesh" );

	math::rect remesh_field ( left, y, right - left - third - 6.0f, 26.0f );
	uint64_t remesh_id = make_id ( "model_detail_remesh" );
	math::rect remesh_box ( right - third, y, third, 26.0f );

	text_field ( make_id ( "model_detail_remesh_field" ), model_detail_remesh, remesh_field, L"resolution relax, like 64 30", icons::GRID, render::font::SMALL );

	if ( button ( remesh_id, remesh_box, L"Remesh", icons::GRID, false ) ) {

		int32_t values [ 2 ];

		detail_pair ( model_detail_remesh.text, detail_remesh_resolution, detail_remesh_relax, values );
		model_quad_remesh ( mesh, 0, values [ 0 ], values [ 1 ], note );

	}

	tip ( remesh_id, L"Rebuild this mesh as even quads that follow its shape: resolution is the cells across, relax the smoothing passes", remesh_box );
	y += 34.0f;
	y = section ( left, right, y, L"BAKE", L"detail from a high mesh" );
	model_detail_high.browse = plugin::browse_file;
	model_detail_high.browse_types = L"*.obj;*.fbx;*.glb;*.gltf";
	model_detail_folder.browse = plugin::browse_folder;
	text_field ( make_id ( "model_detail_high" ), model_detail_high, math::rect ( left, y, right - left, 26.0f ), L"High-detail mesh file", icons::IMPORT, render::font::SMALL );
	y += 32.0f;
	text_field ( make_id ( "model_detail_folder" ), model_detail_folder, math::rect ( left, y, right - left, 26.0f ), L"Folder for the baked maps", icons::FOLDER, render::font::SMALL );
	y += 32.0f;

	math::rect size_field ( left, y, right - left - third - 6.0f, 26.0f );
	uint64_t bake_id = make_id ( "model_detail_bake" );
	math::rect bake_box ( right - third, y, third, 26.0f );

	text_field ( make_id ( "model_detail_size" ), model_detail_size, size_field, L"size samples, like 1024 48", icons::GAUGE, render::font::SMALL );

	if ( button ( bake_id, bake_box, L"Bake", icons::EXPORT, false ) ) {

		int32_t sizes [ 2 ];

		detail_pair ( model_detail_size.text, detail_bake_size, detail_bake_samples, sizes );
		model_bake ( model_detail_high.text, mesh, 0, sizes [ 0 ], sizes [ 1 ], model_detail_folder.text, nullptr, note );

	}

	tip ( bake_id, L"Trace from this mesh to the high-detail one and write normal and occlusion maps into the folder", bake_box );
	y += 38.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}