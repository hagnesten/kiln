#include "editor/tools/object_paint/object_paint.h"
#include "editor/tools/paint_brush_ops/paint_brush_ops.h"
#include "editor/tools/scene_nodes/scene_nodes.h"
#include "editor/tools/scene/scene.h"
#include "render/trace/bvh/bvh.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void models::object_paint_surface ( const assets::mod_mesh& mesh, const scene_matrix& world, assets::paint_surface& out ) {

	out = assets::paint_surface ( );

	int32_t count = mesh.positions.count ( ) / 3;
	bool shaded = mesh.normals.count ( ) == count * 3;

	for ( int32_t v = 0; v < count; v++ ) {

		float placed [ 3 ];
		float turned [ 3 ] = { 0.0f, 0.0f, 1.0f };

		matrix_point ( world, mesh.positions.data ( ) + static_cast < size_t > ( v ) * 3, placed );

		if ( shaded ) {

			float raw [ 3 ];

			matrix_vector ( world, mesh.normals.data ( ) + static_cast < size_t > ( v ) * 3, raw );

			float length = math::sqrt ( raw [ 0 ] * raw [ 0 ] + raw [ 1 ] * raw [ 1 ] + raw [ 2 ] * raw [ 2 ] );

			for ( int32_t k = 0; length > 1e-12f && k < 3; k++ )
				turned [ k ] = raw [ k ] / length;

		}

		for ( int32_t k = 0; k < 3; k++ ) {

			out.positions.push ( placed [ k ] );
			out.normals.push ( turned [ k ] );

		}

		out.uvs.push ( mesh.uvs [ static_cast < size_t > ( v ) * 2 ] );
		out.uvs.push ( mesh.uvs [ static_cast < size_t > ( v ) * 2 + 1 ] );
		out.bones.push ( -1 );

	}

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

		uint32_t corners [ 3 ] = { mesh.triangles [ static_cast < size_t > ( t ) ], mesh.triangles [ static_cast < size_t > ( t + 1 ) ], mesh.triangles [ static_cast < size_t > ( t + 2 ) ] };

		if ( corners [ 0 ] >= static_cast < uint32_t > ( count ) || corners [ 1 ] >= static_cast < uint32_t > ( count ) || corners [ 2 ] >= static_cast < uint32_t > ( count ) )
			continue;

		for ( uint32_t corner : corners )
			out.triangles.push ( corner );

	}

}

void models::object_paint_scene ( const assets::paint_surface& surface, render::trace_scene& out ) {

	out = render::trace_scene ( );
	out.positions = surface.positions;

	for ( int32_t t = 0; t + 2 < surface.triangles.count ( ); t += 3 ) {

		uint32_t a = surface.triangles [ static_cast < size_t > ( t ) ];
		uint32_t b = surface.triangles [ static_cast < size_t > ( t + 1 ) ];
		uint32_t c = surface.triangles [ static_cast < size_t > ( t + 2 ) ];

		if ( a == b || b == c || a == c )
			continue;

		out.indices.push ( a );
		out.indices.push ( b );
		out.indices.push ( c );
		out.triangle_materials.push ( 0 );

	}

	render::build_trace_bvh ( out );

}

bool models::editor::tex_paint_object ( const wchar_t* name, base::writer& note ) {

	scene_ref ref = scene_find ( name );

	if ( ref.kind != scene_kind::OBJECT ) {

		note.add ( L"Give a scene object to paint." );

		return false;

	}

	const scene_object& object = model_objects [ static_cast < size_t > ( ref.index ) ];
	const assets::mod_mesh& mesh = scene_mesh ( ref.index );
	int32_t count = mesh.positions.count ( ) / 3;

	if ( count < 3 || mesh.triangles.count ( ) < 3 ) {

		note.add ( object.name.get ( ) ).add ( L" has no faces to paint." );

		return false;

	}

	if ( mesh.uvs.count ( ) != count * 2 ) {

		note.add ( object.name.get ( ) ).add ( L" has no UVs: open it with Edit mesh, unwrap it in the UV menu, press Done, then paint it." );

		return false;

	}

	scene_matrix world;
	assets::paint_surface surface;
	base::writer material;
	int32_t existing = -1;

	scene_world ( ref, world );
	object_paint_surface ( mesh, world, surface );
	material.add ( scene_part_prefix ).add ( object.name.get ( ) );

	for ( int32_t c = 0; c < model_canvases.count ( ); c++ )
		if ( !base::compare_folded ( model_canvases [ static_cast < size_t > ( c ) ].material.get ( ), material.text ( ) ) )
			existing = c;

	int32_t size = existing >= 0 ? model_canvases [ static_cast < size_t > ( existing ) ].size : brush_canvas_size;
	assets::paint_canvas made;

	if ( !assets::build_paint_canvas ( surface, size, made ) ) {

		note.add ( object.name.get ( ) ).add ( L"'s UVs do not cover any texels; unwrap it again." );

		return false;

	}

	made.material = base::text ( material.text ( ) );

	if ( existing >= 0 && model_canvases [ static_cast < size_t > ( existing ) ].color.count ( ) == made.color.count ( ) ) {

		const assets::paint_canvas& old = model_canvases [ static_cast < size_t > ( existing ) ];

		made.color = old.color;
		made.base = old.base;
		made.mask = old.mask;
		made.height = old.height;
		made.detail = old.detail;

	} else {

		uint8_t tint [ 4 ] = { };

		for ( int32_t k = 0; k < 3; k++ )
			tint [ k ] = static_cast < uint8_t > ( render::linear_to_srgb ( base::clamp ( object.color [ k ], 0.0f, 1.0f ) ) * 255.0f + 0.5f );

		tint [ 3 ] = 255;
		assets::set_paint_base ( made, tint, 1, 1 );

	}

	if ( existing >= 0 )
		model_canvases [ static_cast < size_t > ( existing ) ] = static_cast < assets::paint_canvas&& > ( made );
	else {

		model_canvases.push ( static_cast < assets::paint_canvas&& > ( made ) );
		existing = model_canvases.count ( ) - 1;

	}

	assets::brush_ready ( model_canvases [ static_cast < size_t > ( existing ) ] );
	object_paint_scene ( surface, model_tex_scene );
	model_tex_canvas = existing;
	model_tex_bound = true;
	model_tex_revision = model_mesh_revision;
	model_tex_object = object.name;
	model_tex_object_revision = model_scene_revision;
	model_tint_key = 0;
	model_show_canvas ( model_canvases [ static_cast < size_t > ( existing ) ] );

	return true;

}