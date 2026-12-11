#include "editor/tools/udim_ops/udim_ops.h"
#include "editor/shared/disk/disk.h"
#include "loader/images/images.h"
#include "render/png/png.h"
#include "render/trace/scene/scene.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

const models::udim_set* models::editor::udim_for ( const wchar_t* material ) const {

	for ( const udim_set& set : model_udims )
		if ( material && !base::compare_folded ( set.material.get ( ), material ) )
			return &set;

	return nullptr;

}

void models::editor::udim_display_remap ( ) {

	if ( model_udims.empty ( ) )
		return;

	base::list < float > uvs;
	int32_t count = model_display.vertices.count ( );

	uvs.resize ( static_cast < size_t > ( count ) * 2 );

	for ( int32_t v = 0; v < count; v++ ) {

		uvs [ static_cast < size_t > ( v ) * 2 ] = model_display.vertices [ static_cast < size_t > ( v ) ].uv [ 0 ];
		uvs [ static_cast < size_t > ( v ) * 2 + 1 ] = model_display.vertices [ static_cast < size_t > ( v ) ].uv [ 1 ];

	}

	base::list < uint32_t > ordered;
	int32_t grid = 0;

	for ( int32_t pass = 0; pass < 2; pass++ )
		for ( const assets::model_part& part : model_display.parts ) {

			const udim_set* tiled = udim_for ( part.material.get ( ) );
			bool first_lod = ( part.lod_mask & 1u ) != 0;

			if ( !tiled || first_lod != ( pass == 0 ) || part.first_index + part.index_count > static_cast < uint32_t > ( model_display.indices.count ( ) ) )
				continue;

			grid = base::max ( grid, tiled->grid );

			for ( uint32_t i = 0; i < part.index_count; i++ )
				ordered.push ( model_display.indices [ static_cast < size_t > ( part.first_index + i ) ] );

		}

	if ( grid > 0 )
		assets::udim_remap ( uvs.data ( ), 2, count, ordered.data ( ), ordered.count ( ), grid );

	for ( int32_t v = 0; v < count; v++ ) {

		model_display.vertices [ static_cast < size_t > ( v ) ].uv [ 0 ] = uvs [ static_cast < size_t > ( v ) * 2 ];
		model_display.vertices [ static_cast < size_t > ( v ) ].uv [ 1 ] = uvs [ static_cast < size_t > ( v ) * 2 + 1 ];

	}

}

const assets::model_part* models::editor::udim_part ( const wchar_t* material ) const {

	for ( const assets::model_part& part : model_mesh.parts )
		if ( ( part.lod_mask & 1u ) && part.index_count && ( !material || !*material || !base::compare_folded ( part.material.get ( ), material ) ) )
			return &part;

	return nullptr;

}

int32_t models::editor::udim_tiles_of ( const wchar_t* material, base::list < int32_t >& tiles ) const {

	base::list < float > uvs;
	base::list < uint32_t > triangles;
	int32_t count = model_mesh.vertices.count ( );

	uvs.resize ( static_cast < size_t > ( count ) * 2 );

	for ( int32_t v = 0; v < count; v++ ) {

		uvs [ static_cast < size_t > ( v ) * 2 ] = model_mesh.vertices [ static_cast < size_t > ( v ) ].uv [ 0 ];
		uvs [ static_cast < size_t > ( v ) * 2 + 1 ] = model_mesh.vertices [ static_cast < size_t > ( v ) ].uv [ 1 ];

	}

	for ( const assets::model_part& part : model_mesh.parts ) {

		if ( !( part.lod_mask & 1u ) || base::compare_folded ( part.material.get ( ), material ) )
			continue;

		for ( uint32_t i = 0; i < part.index_count && part.first_index + i < static_cast < uint32_t > ( model_mesh.indices.count ( ) ); i++ )
			triangles.push ( model_mesh.indices [ static_cast < size_t > ( part.first_index + i ) ] );

	}

	return assets::udim_tiles_used ( uvs.data ( ), 2, count, triangles.data ( ), triangles.count ( ), tiles );

}

int32_t models::editor::udim_canvas ( const wchar_t* material ) const {

	for ( int32_t c = 0; c < model_canvases.count ( ); c++ )
		if ( !base::compare_folded ( model_canvases [ static_cast < size_t > ( c ) ].material.get ( ), material ) )
			return c;

	return -1;

}

bool models::editor::udim_prepare ( const wchar_t* material, int32_t tile, base::writer& note ) {

	const assets::model_part* part = udim_part ( material );

	if ( !part ) {

		note.add ( L"Open a model with a draw call using that material." );

		return false;

	}

	const wchar_t* name = part->material.get ( );
	base::list < int32_t > tiles;

	if ( !udim_tiles_of ( name, tiles ) ) {

		note.add ( L"That material's draw calls have no UVs; unwrap them first." );

		return false;

	}

	int32_t grid = assets::udim_grid_for ( tiles );
	int32_t size = base::clamp ( tile, 16, udim_tile_limit ) * grid;

	while ( size > udim_canvas_limit && tile > 16 ) {

		tile /= 2;
		size = tile * grid;

	}

	udim_set* found = nullptr;

	for ( udim_set& set : model_udims )
		if ( !base::compare_folded ( set.material.get ( ), name ) )
			found = &set;

	if ( !found ) {

		found = &model_udims.emplace ( );
		found->material = base::text ( name );

	}

	found->grid = grid;
	found->tile = size / grid;

	if ( model_ensure_canvas ( *part, size, true, note ) < 0 )
		return false;

	model_display_scene = -1;
	model_refresh_display ( );

	return true;

}

void models::editor::udim_tile_cell ( const udim_set& set, int32_t number, int32_t& x, int32_t& y ) const {

	int32_t column = 0;
	int32_t row = 0;

	assets::udim_cell ( number, column, row );
	x = column * set.tile;
	y = row * set.tile;

}

bool models::editor::model_udim ( const wchar_t* op, const wchar_t* material, const wchar_t* pattern, double value, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";
	const assets::model_part* part = udim_part ( material );
	const wchar_t* name = part ? part->material.get ( ) : nullptr;

	if ( base::same_text ( verb, L"state" ) || base::same_text ( verb, L"tiles" ) ) {

		if ( !name ) {

			note.add ( L"Open a model to see its UDIM tiles." );

			return base::same_text ( verb, L"state" );

		}

		base::list < int32_t > tiles;

		udim_tiles_of ( name, tiles );
		note.add ( name ).add ( L" uses " ).number ( tiles.count ( ) ).add ( tiles.count ( ) == 1 ? L" UV tile:" : L" UV tiles:" );

		for ( int32_t number : tiles )
			note.add ( L" " ).number ( number );

		const udim_set* tiled = udim_for ( name );

		if ( tiled )
			note.add ( L"; painting a " ).number ( tiled->grid ).add ( L"\x00D7" ).number ( tiled->grid ).add ( L" grid of " ).number ( tiled->tile ).add ( L"-texel tiles" ).add ( tiled->pattern.empty ( ) ? L"." : L" from " ).add ( tiled->pattern.empty ( ) ? L"" : tiled->pattern.get ( ) );
		else
			note.add ( L"; not tiled yet." );

		return true;

	}

	if ( base::same_text ( verb, L"move" ) ) {

		int32_t column = 0;
		int32_t row = 0;

		if ( !assets::udim_cell ( static_cast < int32_t > ( value ), column, row ) || model_selection.empty ( ) ) {

			note.add ( L"Select vertices and give a tile number from 1001, like 1002 for the next tile to the right." );

			return false;

		}

		float u = 0.0f;
		float v = 0.0f;
		int32_t counted = 0;

		for ( int32_t index : model_selection )
			if ( index >= 0 && index < model_mesh.vertices.count ( ) ) {

				u += model_mesh.vertices [ static_cast < size_t > ( index ) ].uv [ 0 ];
				v += model_mesh.vertices [ static_cast < size_t > ( index ) ].uv [ 1 ];
				counted++;

			}

		if ( !counted ) {

			note.add ( L"Select vertices first." );

			return false;

		}

		float du = static_cast < float > ( column ) - math::floor ( u / static_cast < float > ( counted ) );
		float dv = static_cast < float > ( row ) - math::floor ( v / static_cast < float > ( counted ) );

		if ( !model_move_uvs ( du, dv, 1.0f, 0.0f, note ) )
			return false;

		note.add ( L" into tile " ).number ( static_cast < int32_t > ( value ) );

		return true;

	}

	if ( !name ) {

		note.add ( L"Open a model with a draw call using that material." );

		return false;

	}

	if ( base::same_text ( verb, L"spread" ) ) {

		int32_t count = model_mesh.vertices.count ( );
		base::list < int32_t > group;

		group.fill ( static_cast < size_t > ( count ), -1 );

		for ( int32_t v = 0; v < count; v++ )
			group [ static_cast < size_t > ( v ) ] = v;

		auto root = [ & ] ( int32_t v ) {

			while ( group [ static_cast < size_t > ( v ) ] != v )
				v = group [ static_cast < size_t > ( v ) ] = group [ static_cast < size_t > ( group [ static_cast < size_t > ( v ) ] ) ];

			return v;

		};

		base::list < uint8_t > used;

		used.fill ( static_cast < size_t > ( count ), 0 );

		for ( const assets::model_part& item : model_mesh.parts ) {

			if ( !( item.lod_mask & 1u ) || base::compare_folded ( item.material.get ( ), name ) )
				continue;

			for ( uint32_t i = 0; i + 2 < item.index_count; i += 3 ) {

				int32_t a = static_cast < int32_t > ( model_mesh.indices [ static_cast < size_t > ( item.first_index + i ) ] );

				for ( uint32_t k = 0; k < 3; k++ ) {

					int32_t b = static_cast < int32_t > ( model_mesh.indices [ static_cast < size_t > ( item.first_index + i + k ) ] );

					used [ static_cast < size_t > ( b ) ] = 1;
					group [ static_cast < size_t > ( root ( b ) ) ] = root ( a );

				}

			}

		}

		base::list < int32_t > islands;

		for ( int32_t v = 0; v < count; v++ ) {

			if ( !used [ static_cast < size_t > ( v ) ] )
				continue;

			int32_t r = root ( v );
			bool known = false;

			for ( int32_t item : islands )
				known = known || item == r;

			if ( !known )
				islands.push ( r );

		}

		if ( islands.count ( ) > assets::udim_columns * assets::udim_grid_limit ) {

			note.add ( L"There are more than 100 UV islands; join some first." );

			return false;

		}

		base::list < int32_t > kept = model_selection;
		int32_t moved = 0;

		for ( int32_t i = 0; i < islands.count ( ); i++ ) {

			base::writer quiet;
			float low [ 2 ] = { 1e30f, 1e30f };
			float high [ 2 ] = { -1e30f, -1e30f };

			model_selection.clear ( );

			for ( int32_t v = 0; v < count; v++ )
				if ( used [ static_cast < size_t > ( v ) ] && root ( v ) == islands [ static_cast < size_t > ( i ) ] ) {

					model_selection.push ( v );

					for ( int32_t k = 0; k < 2; k++ ) {

						low [ k ] = base::min ( low [ k ], model_mesh.vertices [ static_cast < size_t > ( v ) ].uv [ k ] );
						high [ k ] = base::max ( high [ k ], model_mesh.vertices [ static_cast < size_t > ( v ) ].uv [ k ] );

					}

				}

			float column = static_cast < float > ( i % assets::udim_columns );
			float row = static_cast < float > ( i / assets::udim_columns );

			moved += model_move_uvs ( column + 0.5f - ( low [ 0 ] + high [ 0 ] ) * 0.5f, row + 0.5f - ( low [ 1 ] + high [ 1 ] ) * 0.5f, 1.0f, 0.0f, quiet ) ? 1 : 0;

		}

		model_selection = kept;
		note.add ( L"Spread " ).number ( moved ).add ( L" UV islands of " ).add ( name ).add ( L" over tiles 1001 to " ).number ( assets::udim_number ( ( moved - 1 ) % assets::udim_columns, ( moved - 1 ) / assets::udim_columns ) ).add ( L", one island per tile." );

		return moved > 0;

	}

	if ( base::same_text ( verb, L"clear" ) ) {

		for ( int32_t i = model_udims.count ( ) - 1; i >= 0; i-- )
			if ( !base::compare_folded ( model_udims [ static_cast < size_t > ( i ) ].material.get ( ), name ) )
				model_udims.remove_at ( static_cast < size_t > ( i ) );

		model_display_scene = -1;
		model_refresh_display ( );
		note.add ( name ).add ( L" uses plain UVs again." );

		return true;

	}

	if ( base::same_text ( verb, L"new" ) || base::same_text ( verb, L"load" ) ) {

		int32_t tile = value > 0.0 ? static_cast < int32_t > ( value ) : udim_tile_default;

		if ( !udim_prepare ( name, tile, note ) )
			return false;

		const udim_set& set = *udim_for ( name );
		int32_t index = udim_canvas ( name );
		assets::paint_canvas& canvas = model_canvases [ static_cast < size_t > ( index ) ];
		base::list < int32_t > tiles;
		int32_t loaded = 0;
		int32_t missing = 0;

		udim_tiles_of ( name, tiles );

		for ( int32_t number : tiles ) {

			int32_t x0 = 0;
			int32_t y0 = 0;
			int32_t column = 0;
			int32_t row = 0;
			loader::picture picture;
			bool have = false;

			udim_tile_cell ( set, number, x0, y0 );
			assets::udim_cell ( number, column, row );

			if ( base::same_text ( verb, L"load" ) ) {

				base::writer path;
				base::writer native;
				base::list < uint8_t > bytes;

				have = assets::udim_path ( pattern, number, path ) && ( disk::native_path ( path.text ( ), native ), disk::read_bytes_from_disk ( native.text ( ), bytes ) ) && loader::decode_png ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), picture ) && picture.width > 0 && picture.height > 0;
				loaded += have ? 1 : 0;
				missing += have ? 0 : 1;

			}

			float tint [ 3 ] = { 0.55f + 0.08f * static_cast < float > ( column % 3 ), 0.55f + 0.06f * static_cast < float > ( row % 3 ), 0.6f };

			for ( int32_t y = 0; y < set.tile; y++ )
				for ( int32_t x = 0; x < set.tile; x++ ) {

					size_t at = static_cast < size_t > ( y0 + y ) * static_cast < size_t > ( canvas.size ) + static_cast < size_t > ( x0 + x );

					if ( at * 3 + 2 >= canvas.color.size ( ) )
						continue;

					for ( int32_t k = 0; k < 3; k++ ) {

						float value_k = tint [ k ];

						if ( have ) {

							int32_t px = base::min ( picture.width - 1, x * picture.width / set.tile );
							int32_t py = base::min ( picture.height - 1, y * picture.height / set.tile );

							value_k = render::srgb_to_linear ( static_cast < float > ( picture.bgra [ ( static_cast < size_t > ( py ) * static_cast < size_t > ( picture.width ) + static_cast < size_t > ( px ) ) * 4 + static_cast < size_t > ( 2 - k ) ] ) / 255.0f );

						} else if ( base::same_text ( verb, L"load" ) )
							continue;

						canvas.color [ at * 3 + static_cast < size_t > ( k ) ] = value_k;

						if ( canvas.base.size ( ) == canvas.color.size ( ) )
							canvas.base [ at * 3 + static_cast < size_t > ( k ) ] = value_k;

					}

				}

		}

		if ( base::same_text ( verb, L"load" ) )
			model_udims [ static_cast < size_t > ( udim_for ( name ) - model_udims.data ( ) ) ].pattern = base::text ( pattern ? pattern : L"" );

		model_show_canvas ( canvas );
		model_canvas_revision++;
		note.add ( base::same_text ( verb, L"load" ) ? L"Loaded " : L"Made " ).number ( base::same_text ( verb, L"load" ) ? loaded : tiles.count ( ) ).add ( L" UDIM tiles for " ).add ( name ).add ( L" in a " ).number ( set.grid ).add ( L"\x00D7" ).number ( set.grid ).add ( L" grid of " ).number ( set.tile ).add ( L"-texel tiles" );

		if ( missing )
			note.add ( L"; " ).number ( missing ).add ( missing == 1 ? L" tile file was missing and stays blank" : L" tile files were missing and stay blank" );

		note.add ( L"." );

		if ( base::same_text ( verb, L"load" ) && !loaded ) {

			note.add ( L" Give a pattern with <UDIM> or 1001 in it, such as C:\\art\\body.<UDIM>.png." );

			return false;

		}

		return true;

	}

	if ( base::same_text ( verb, L"save" ) ) {

		const udim_set* set = udim_for ( name );
		int32_t index = udim_canvas ( name );
		base::writer probe;

		if ( !set || index < 0 ) {

			note.add ( L"Make or load UDIM tiles for that material first." );

			return false;

		}

		const wchar_t* target = pattern && *pattern ? pattern : set->pattern.get ( );

		if ( !assets::udim_path ( target, udim_first_tile, probe ) ) {

			note.add ( L"Give a pattern with <UDIM> or 1001 in it, such as C:\\art\\body.<UDIM>.png." );

			return false;

		}

		const assets::paint_canvas& canvas = model_canvases [ static_cast < size_t > ( index ) ];
		base::list < int32_t > tiles;
		base::list < uint8_t > bgra;
		int32_t written = 0;

		udim_tiles_of ( name, tiles );
		bgra.resize ( static_cast < size_t > ( set->tile ) * static_cast < size_t > ( set->tile ) * 4 );

		for ( int32_t number : tiles ) {

			int32_t x0 = 0;
			int32_t y0 = 0;
			base::writer path;
			base::writer native;

			udim_tile_cell ( *set, number, x0, y0 );

			for ( int32_t y = 0; y < set->tile; y++ )
				for ( int32_t x = 0; x < set->tile; x++ ) {

					size_t at = static_cast < size_t > ( y0 + y ) * static_cast < size_t > ( canvas.size ) + static_cast < size_t > ( x0 + x );
					size_t out = ( static_cast < size_t > ( y ) * static_cast < size_t > ( set->tile ) + static_cast < size_t > ( x ) ) * 4;

					for ( int32_t k = 0; k < 3; k++ )
						bgra [ out + static_cast < size_t > ( 2 - k ) ] = at * 3 + 2 < canvas.color.size ( ) ? static_cast < uint8_t > ( base::clamp ( render::linear_to_srgb ( canvas.color [ at * 3 + static_cast < size_t > ( k ) ] ) * 255.0f + 0.5f, 0.0f, 255.0f ) ) : 0;

					bgra [ out + 3 ] = 255;

				}

			assets::udim_path ( target, number, path );
			disk::native_path ( path.text ( ), native );
			disk::make_folders ( native.text ( ) );
			written += render::write_png ( native.text ( ), bgra.data ( ), set->tile, set->tile ) ? 1 : 0;

		}

		note.add ( L"Saved " ).number ( written ).add ( L" of " ).number ( tiles.count ( ) ).add ( L" UDIM tiles to " ).add ( target ).add ( L"." );

		return written == tiles.count ( );

	}

	note.add ( L"Unknown op " ).add ( verb ).add ( L"; use state, tiles, new, load, save, move, spread or clear." );

	return false;

}