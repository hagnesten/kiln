#include "editor/tools/bake/bake.h"
#include "editor/tools/paint/paint.h"
#include "editor/tools/importer/importer.h"
#include "editor/shared/disk/disk.h"
#include "assets/material_slot/material_slot.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "render/trace/bvh/bvh.h"
#include "render/png/png.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

bool models::bake_high_from_mesh ( const assets::model_mesh& mesh, int32_t want_mesh, int32_t want_call, render::trace_scene& out ) {

	out = render::trace_scene ( );

	int32_t seen = 0;
	const assets::model_part* source = nullptr;

	for ( const assets::model_part& part : mesh.parts )
		if ( part.mesh == want_mesh && ( part.lod_mask & 1u ) && seen++ == want_call )
			source = &part;

	if ( !source || !source->index_count )
		return false;

	out.positions.resize ( static_cast < size_t > ( mesh.vertices.count ( ) ) * 3 );
	out.normals.resize ( static_cast < size_t > ( mesh.vertices.count ( ) ) * 3 );

	for ( int32_t v = 0; v < mesh.vertices.count ( ); v++ ) {

		assets::view_to_source ( mesh.vertices [ static_cast < size_t > ( v ) ].position, out.positions.data ( ) + static_cast < size_t > ( v ) * 3 );
		assets::view_to_source ( mesh.vertices [ static_cast < size_t > ( v ) ].normal, out.normals.data ( ) + static_cast < size_t > ( v ) * 3 );

	}

	for ( uint32_t i = 0; i + 2 < source->index_count; i += 3 ) {

		for ( int32_t k = 0; k < 3; k++ )
			out.indices.push ( mesh.indices [ static_cast < size_t > ( source->first_index + i + static_cast < uint32_t > ( k ) ) ] );

		out.triangle_materials.push ( 0 );

	}

	render::build_trace_bvh ( out );

	return !out.nodes.empty ( );

}

bool models::bake_texture_path ( const wchar_t* material, const wchar_t* kind, base::writer& out ) {

	int32_t length = base::text_length ( material );

	if ( length < 6 || !base::ends_with_folded ( material, L".vmat" ) )
		return false;

	for ( int32_t i = 0; i < length - 5; i++ )
		out.add ( material [ i ] );

	out.add ( L"_" ).add ( kind ).add ( L".png" );

	return true;

}

void models::bake_vmat_text ( const wchar_t* material, base::writer& out ) {

	base::writer color;
	base::writer normal;
	base::writer occlusion;

	bake_texture_path ( material, L"color", color );
	bake_texture_path ( material, L"normal", normal );
	bake_texture_path ( material, L"ao", occlusion );
	out.add ( L"Layer0\n{\n\tshader \"csgo_complex.vfx\"\n\n\tTextureColor \"" ).add ( color.text ( ) ).add ( L"\"\n\tTextureNormal \"" ).add ( normal.text ( ) ).add ( L"\"\n\tTextureAmbientOcclusion \"" ).add ( occlusion.text ( ) ).add ( L"\"\n\n\tF_AMBIENT_OCCLUSION_TEXTURE 1\n\tg_flAmbientOcclusionDirectDiffuse \"0.000\"\n\tg_flModelTintAmount \"1.000\"\n\tg_vColorTint \"[1.000000 1.000000 1.000000 0.000000]\"\n}\n" );

}

void models::rgba_to_bgra ( const base::list < uint8_t >& rgba, base::list < uint8_t >& out ) {

	out = rgba;

	for ( int32_t i = 0; i + 3 < out.count ( ); i += 4 )
		base::swap ( out [ static_cast < size_t > ( i ) ], out [ static_cast < size_t > ( i + 2 ) ] );

}

bool models::editor::model_bake ( const wchar_t* high, int32_t mesh, int32_t call, int32_t size, int32_t samples, const wchar_t* folder, const wchar_t* material, base::writer& note, bool nearest ) {

	if ( model.blocks.empty ( ) || model_mesh.vertices.empty ( ) ) {

		note.add ( L"Open a model first." );

		return false;

	}

	const assets::model_part* target = nullptr;
	int32_t seen = 0;

	for ( const assets::model_part& part : model_mesh.parts )
		if ( part.mesh == mesh && ( part.lod_mask & 1u ) && seen++ == call )
			target = &part;

	if ( !target || !target->index_count ) {

		note.add ( L"There is no such mesh and draw call with triangles." );

		return false;

	}

	render::trace_scene scene;

	if ( !model_spec_scene ( high, scene, note ) )
		return false;

	return model_bake_scene ( scene, mesh, call, size, samples, folder, material, note, nearest );

}

bool models::editor::model_spec_scene ( const wchar_t* high, render::trace_scene& scene, base::writer& note ) {

	base::text problem;

	if ( high && base::starts_with ( high, base::text_length ( high ), L"call " ) ) {

		double values [ 2 ] = { -1.0, -1.0 };
		plugin::words words = { high + 5 };

		for ( double& value : values ) {

			wchar_t field [ 32 ] = { };

			if ( words.next ( field, 32 ) )
				base::parse_real ( field, value );

		}

		if ( !bake_high_from_mesh ( model_mesh, static_cast < int32_t > ( values [ 0 ] ), static_cast < int32_t > ( values [ 1 ] ), scene ) ) {

			note.add ( L"The high mesh draw call does not exist." );

			return false;

		}

	} else if ( high && high [ 0 ] ) {

		assets::import_mesh source;

		if ( !read_import_file ( high, source, problem ) ) {

			note.add ( L"Cannot read the high mesh: " ).add ( problem.get ( ) );

			return false;

		}

		scene.positions = source.positions;

		if ( source.normals.count ( ) == source.positions.count ( ) )
			scene.normals = source.normals;

		scene.indices = source.triangles;

		for ( int32_t t = 0; t + 2 < scene.indices.count ( ); t += 3 )
			scene.triangle_materials.push ( 0 );

		render::build_trace_bvh ( scene );

	} else {

		note.add ( L"Name the mesh: call <mesh> <call>, or a .fbx, .glb, .obj, .smd or .dmx file." );

		return false;

	}

	return true;

}

bool models::editor::model_bake_scene ( const render::trace_scene& scene, int32_t mesh, int32_t call, int32_t size, int32_t samples, const wchar_t* folder, const wchar_t* material, base::writer& note, bool nearest ) {

	const assets::model_part* target = nullptr;
	int32_t seen = 0;
	base::text problem;

	for ( const assets::model_part& part : model_mesh.parts )
		if ( part.mesh == mesh && ( part.lod_mask & 1u ) && seen++ == call )
			target = &part;

	if ( !target || !target->index_count ) {

		note.add ( L"There is no such mesh and draw call with triangles." );

		return false;

	}

	assets::paint_surface surface;

	paint_surface_from ( model_mesh, *target, surface );

	render::bake_low low;
	render::bake_settings settings;
	render::bake_result result;

	low.positions = surface.positions.data ( );
	low.normals = surface.normals.data ( );
	low.uvs = surface.uvs.data ( );
	low.indices = surface.triangles.data ( );
	low.vertex_count = surface.positions.count ( ) / 3;
	low.index_count = surface.triangles.count ( );
	settings.size = size > 0 ? size : bake_default_size;
	settings.ao_samples = samples >= 0 ? samples : bake_default_samples;
	settings.nearest = nearest;

	if ( !render::bake_maps ( scene, low, settings, result ) ) {

		note.add ( L"Nothing baked: the draw call needs UVs inside the unit square (unwrap it first) and the high mesh triangles." );

		return false;

	}

	int32_t found = -1;

	for ( int32_t c = 0; c < model_canvases.count ( ); c++ )
		if ( !base::compare_folded ( model_canvases [ static_cast < size_t > ( c ) ].material.get ( ), target->material.get ( ) ) )
			found = c;

	if ( found < 0 || model_canvases [ static_cast < size_t > ( found ) ].size != result.size ) {

		assets::paint_canvas made;

		if ( assets::build_paint_canvas ( surface, result.size, made ) ) {

			made.material = base::text ( target->material.get ( ) );
			assets::set_paint_base ( made, nullptr, 0, 0 );

			if ( found < 0 ) {

				model_canvases.push ( static_cast < assets::paint_canvas&& > ( made ) );
				found = model_canvases.count ( ) - 1;

			} else
				model_canvases [ static_cast < size_t > ( found ) ] = static_cast < assets::paint_canvas&& > ( made );

		}

	}

	base::list < uint8_t > color_rgba;

	color_rgba.fill ( static_cast < size_t > ( result.size ) * static_cast < size_t > ( result.size ) * 4, 255 );

	if ( found >= 0 ) {

		assets::paint_canvas& canvas = model_canvases [ static_cast < size_t > ( found ) ];
		size_t texels = static_cast < size_t > ( canvas.size ) * static_cast < size_t > ( canvas.size );

		canvas.detail = result.normal_rgba;

		for ( size_t i = 0; i < texels && i < static_cast < size_t > ( result.ao.count ( ) ); i++ )
			for ( int32_t k = 0; k < 3; k++ ) {

				canvas.color [ i * 3 + static_cast < size_t > ( k ) ] = canvas.base [ i * 3 + static_cast < size_t > ( k ) ] * result.ao [ i ];
				color_rgba [ i * 4 + static_cast < size_t > ( k ) ] = static_cast < uint8_t > ( base::clamp ( static_cast < int32_t > ( math::round ( render::linear_to_srgb ( canvas.color [ i * 3 + static_cast < size_t > ( k ) ] ) * 255.0f ) ), 0, 255 ) );

			}

		model_show_canvas ( canvas );

	}

	const wchar_t* game_material = material && material [ 0 ] ? material : nullptr;
	base::writer fallback;

	if ( !game_material ) {

		fallback.add ( L"materials/kiln/" );

		const wchar_t* name = model_game_path.get ( ) ? model_game_path.get ( ) : L"model";
		const wchar_t* slash = name;

		for ( const wchar_t* at = name; *at; at++ )
			if ( *at == L'/' || *at == L'\\' )
				slash = at + 1;

		for ( const wchar_t* at = slash; *at && *at != L'.'; at++ )
			fallback.add ( *at );

		if ( !*slash || *slash == L'.' )
			fallback.add ( L"model" );

		fallback.add ( L"_baked.vmat" );
		game_material = fallback.text ( );

	}

	int32_t written = 0;

	if ( folder && folder [ 0 ] ) {

		const wchar_t* kinds [ 3 ] = { L"color", L"normal", L"ao" };
		const base::list < uint8_t >* images [ 3 ] = { &color_rgba, &result.normal_rgba, &result.ao_rgba };
		const wchar_t* stem = game_material;

		for ( const wchar_t* at = game_material; *at; at++ )
			if ( *at == L'/' || *at == L'\\' )
				stem = at + 1;

		for ( int32_t k = 0; k < 3; k++ ) {

			base::writer file;
			base::writer native;
			base::list < uint8_t > bgra;

			file.add ( folder ).add ( L"/" );
			bake_texture_path ( stem, kinds [ k ], file );
			disk::native_path ( file.text ( ), native );
			disk::make_folders ( native.text ( ) );
			rgba_to_bgra ( *images [ k ], bgra );
			written += render::write_png ( native.text ( ), bgra.data ( ), result.size, result.size ) ? 1 : 0;

		}

		base::writer vmat_file;
		base::writer native;
		base::writer text;
		base::list < char > bytes;

		vmat_file.add ( folder ).add ( L"/" ).add ( stem );
		disk::native_path ( vmat_file.text ( ), native );
		bake_vmat_text ( game_material, text );

		for ( const wchar_t* at = text.text ( ); *at; at++ )
			bytes.push ( static_cast < char > ( *at ) );

		written += files::write ( native.text ( ), bytes.data ( ), bytes.count ( ) ) ? 1 : 0;

	}

	base::list < assets::topology_call > calls;
	bool slotted = false;

	if ( assets::read_topology_calls ( model, mesh, calls ) && call < calls.count ( ) && base::compare_folded ( target->material.get ( ), game_material ) ) {

		doc_history::doc_step step;
		int32_t control = assets::control_block ( model );
		int32_t data = assets::editable_doc_block ( model, "DATA" );
		int32_t refs = assets::refs_block ( model );
		const assets::topology_call picked = calls [ static_cast < size_t > ( call ) ];

		step.block = control;
		step.before = model.blocks [ static_cast < size_t > ( control ) ].tree;

		doc_history::doc_tree& draw = step.trees.emplace ( );

		draw.block = picked.data_block;
		draw.before = model.blocks [ static_cast < size_t > ( picked.data_block ) ].tree;

		if ( data >= 0 ) {

			doc_history::doc_tree& model_data = step.trees.emplace ( );

			model_data.block = data;
			model_data.before = model.blocks [ static_cast < size_t > ( data ) ].tree;

		}

		if ( refs >= 0 ) {

			doc_history::doc_raw& raw = step.raws.emplace ( );

			raw.block = refs;
			raw.before = model.blocks [ static_cast < size_t > ( refs ) ].raw;

		}

		if ( assets::set_call_material ( model, picked, game_material, problem ) ) {

			for ( doc_history::doc_tree& tree : step.trees )
				tree.after = model.blocks [ static_cast < size_t > ( tree.block ) ].tree;

			for ( doc_history::doc_raw& raw : step.raws )
				raw.after = model.blocks [ static_cast < size_t > ( raw.block ) ].raw;

			step.after = model.blocks [ static_cast < size_t > ( control ) ].tree;
			step.label = base::text ( L"Bake material" );
			model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
			slotted = true;

			if ( found >= 0 )
				model_canvases [ static_cast < size_t > ( found ) ].material = base::text ( game_material );

			model_rebuild ( );

		}

	}

	note.add ( L"Baked " ).number ( result.size ).add ( L"\x00D7" ).number ( result.size ).add ( L" normal and occlusion maps: " ).number ( result.texels ).add ( L" texels, " ).number ( result.hits ).add ( L" found the high mesh within " ).fixed ( result.cage, 2 ).add ( L" units" );

	if ( written )
		note.add ( L", " ).number ( written ).add ( L" files written" );

	if ( slotted )
		note.add ( L", draw call now uses " ).add ( game_material );

	return true;

}