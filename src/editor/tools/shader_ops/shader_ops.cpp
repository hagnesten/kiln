#include "editor/tools/shader_ops/shader_ops.h"
#include "editor/tools/graph_ops/graph_ops.h"
#include "assets/shader_nodes/shader_nodes.h"
#include "assets/compositor/compositor.h"
#include "assets/geometry_nodes/geometry_nodes.h"
#include "assets/jpeg_read/jpeg_read.h"
#include "loader/images/images.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const wchar_t* const models::shader_presets [ shader_preset_count ] = { L"marble", L"checker", L"rust", L"rim", L"hammered" };

bool models::shader_preset ( assets::node_graph& graph, const wchar_t* name ) {

	using assets::shader_kind;

	auto add = [ & ] ( shader_kind kind, float x, float y ) {

		return assets::graph_add ( graph, assets::shader_kinds, assets::shader_kind_count, static_cast < int32_t > ( kind ), x, y );

	};

	auto set = [ & ] ( int32_t node, int32_t field, float value ) {

		graph.nodes [ static_cast < size_t > ( node ) ].values [ field ] = value;

	};

	auto link = [ & ] ( int32_t from, int32_t to, int32_t socket ) {

		assets::graph_connect ( graph, assets::shader_kinds, from, to, socket );

	};

	if ( base::same_text ( name, L"marble" ) ) {

		assets::shader_default_graph ( graph );

		int32_t wave = add ( shader_kind::WAVE, 20.0f, 30.0f );
		int32_t ramp = add ( shader_kind::RAMP, 220.0f, 30.0f );

		set ( wave, 0, 2.0f );
		set ( wave, 1, 2.5f );
		set ( ramp, 0, 0.92f );
		set ( ramp, 1, 0.9f );
		set ( ramp, 2, 0.86f );
		set ( ramp, 3, 0.25f );
		set ( ramp, 4, 0.24f );
		set ( ramp, 5, 0.28f );
		link ( wave, ramp, 0 );
		link ( ramp, 0, 0 );

		return true;

	}

	if ( base::same_text ( name, L"checker" ) ) {

		assets::shader_default_graph ( graph );

		int32_t checker = add ( shader_kind::CHECKER, 220.0f, 30.0f );

		link ( checker, 0, 0 );

		return true;

	}

	if ( base::same_text ( name, L"rust" ) ) {

		assets::shader_default_graph ( graph );

		int32_t noise = add ( shader_kind::NOISE, 20.0f, 30.0f );
		int32_t ramp = add ( shader_kind::RAMP, 220.0f, 10.0f );
		int32_t rough = add ( shader_kind::MATH, 220.0f, 150.0f );

		set ( noise, 0, 6.0f );
		set ( noise, 1, 6.0f );
		set ( noise, 2, 0.6f );
		set ( ramp, 0, 0.18f );
		set ( ramp, 1, 0.07f );
		set ( ramp, 2, 0.03f );
		set ( ramp, 3, 0.72f );
		set ( ramp, 4, 0.33f );
		set ( ramp, 5, 0.12f );
		set ( rough, 0, 0.0f );
		set ( rough, 2, 0.4f );
		link ( noise, ramp, 0 );
		link ( noise, rough, 0 );
		link ( ramp, 0, 0 );
		link ( rough, 0, 1 );

		return true;

	}

	if ( base::same_text ( name, L"rim" ) ) {

		assets::shader_default_graph ( graph );

		int32_t facing = add ( shader_kind::FACING, 20.0f, 120.0f );
		int32_t ramp = add ( shader_kind::RAMP, 220.0f, 120.0f );

		set ( facing, 0, 3.0f );
		set ( ramp, 0, 0.0f );
		set ( ramp, 1, 0.0f );
		set ( ramp, 2, 0.0f );
		set ( ramp, 3, 0.2f );
		set ( ramp, 4, 0.7f );
		set ( ramp, 5, 1.6f );
		link ( facing, ramp, 0 );
		link ( ramp, 0, 3 );

		return true;

	}

	if ( base::same_text ( name, L"hammered" ) ) {

		assets::shader_default_graph ( graph );

		int32_t cells = add ( shader_kind::VORONOI, 20.0f, 150.0f );
		int32_t bump = add ( shader_kind::BUMP, 220.0f, 150.0f );

		set ( cells, 0, 6.0f );
		set ( bump, 0, 1.2f );
		set ( bump, 1, 0.05f );
		link ( cells, bump, 0 );
		link ( bump, 0, 4 );

		return true;

	}

	return false;

}

int32_t models::editor::model_shader_program ( const pbr_material& item, render::trace_scene& scene ) {

	if ( item.shader.nodes.count ( ) < 2 )
		return -1;

	assets::shader_program program;

	if ( !assets::shader_compile ( item.shader, program ) )
		return -1;

	base::list < base::text > paths;

	assets::split_pictures ( item.picture.get ( ), paths );

	for ( const base::text& path : paths ) {

		platform::mapping file;
		assets::shader_picture& made = program.pictures.emplace ( );

		if ( path.empty ( ) || !platform::map_file ( path.get ( ), false, file ) )
			continue;

		loader::picture decoded;

		if ( ( loader::is_png ( file.data, file.size ) && loader::decode_png ( file.data, file.size, decoded ) ) || ( assets::is_jpeg ( file.data, file.size ) && assets::decode_jpeg ( file.data, file.size, decoded ) ) )
			assets::shader_picture_from ( decoded.bgra.data ( ), decoded.width, decoded.height, made );

		platform::unmap_file ( file );

	}

	scene.shaders.push ( static_cast < assets::shader_program&& > ( program ) );

	return scene.shaders.count ( ) - 1;

}

assets::node_graph* models::editor::node_view_graph ( const assets::node_kind_info*& kinds, int32_t& kind_count ) {

	if ( model_node_target == 2 && model_geo_object >= 0 && model_geo_object < model_objects.count ( ) ) {

		assets::node_graph& graph = model_objects [ static_cast < size_t > ( model_geo_object ) ].geometry;

		if ( graph.nodes.empty ( ) )
			assets::geo_default_graph ( graph );

		kinds = assets::geo_kinds;
		kind_count = assets::geo_kind_count;

		return &graph;

	}

	if ( model_node_target == 1 && model_shader_material >= 0 && model_shader_material < model_pbr.count ( ) ) {

		assets::node_graph& graph = model_pbr [ static_cast < size_t > ( model_shader_material ) ].shader;

		if ( graph.nodes.empty ( ) )
			assets::shader_default_graph ( graph );

		kinds = assets::shader_kinds;
		kind_count = assets::shader_kind_count;

		return &graph;

	}

	ensure_compositor ( );
	model_node_target = 0;
	kinds = assets::comp_kinds;
	kind_count = assets::comp_kind_count;

	return &model_compositor;

}

bool models::editor::node_view_op ( const wchar_t* op, const wchar_t* kind, int32_t node, int32_t target, int32_t socket, double x, double y, base::writer& note ) {

	if ( model_node_target == 2 )
		return model_geometry_nodes ( op, nullptr, kind, node, target, socket, nullptr, x, y, note );

	if ( model_node_target == 1 )
		return model_shader_op ( op, nullptr, kind, node, target, socket, nullptr, x, y, note );

	return model_compositor_op ( op, kind, node, target, socket, nullptr, x, y, note );

}

bool models::editor::model_shader_op ( const wchar_t* op, const wchar_t* material, const wchar_t* kind, int32_t node, int32_t target, int32_t socket, const wchar_t* values, double x, double y, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";

	if ( base::same_text ( verb, L"hide" ) ) {

		if ( model_node_target == 1 )
			model_node_view_open = false;

		note.add ( L"Closed the shader editor" );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"kinds" ) ) {

		assets::node_graph empty;

		model_graph_op ( empty, assets::shader_kinds, assets::shader_kind_count, L"Shader", verb, nullptr, -1, -1, 0, nullptr, 0.0, 0.0, note );
		note.add ( L"\nPresets:" );

		for ( int32_t p = 0; p < shader_preset_count; p++ )
			note.add ( L" " ).add ( shader_presets [ p ] );

		return true;

	}

	if ( base::same_text ( verb, L"materials" ) ) {

		note.add ( L"Materials " ).number ( model_pbr.count ( ) );

		for ( const pbr_material& item : model_pbr )
			note.add ( L"\n" ).add ( item.match.get ( ) ).add ( L": " ).number ( item.shader.nodes.count ( ) ).add ( L" shader nodes" );

		return true;

	}

	int32_t index = -1;

	if ( material && *material ) {

		for ( int32_t m = 0; m < model_pbr.count ( ) && index < 0; m++ )
			if ( base::same_text ( model_pbr [ static_cast < size_t > ( m ) ].match.get ( ), material ) )
				index = m;

		if ( index < 0 ) {

			if ( model_pbr.count ( ) >= scene_item_limit ) {

				note.add ( L"There are too many materials." );

				return false;

			}

			pbr_material made;

			made.match = base::text ( material );
			model_pbr.push ( made );
			index = model_pbr.count ( ) - 1;
			note.add ( L"New material " ).add ( material ).add ( L". " );

		}

	} else
		index = model_shader_material < 0 && !model_pbr.empty ( ) ? 0 : model_shader_material;

	if ( index < 0 || index >= model_pbr.count ( ) ) {

		note.add ( L"Give a material: the part of a material or object name it matches, such as scene/torus." );

		return false;

	}

	pbr_material& owner = model_pbr [ static_cast < size_t > ( index ) ];
	assets::node_graph& graph = owner.shader;

	if ( model_shader_material != index )
		model_node_pick = -1;

	model_shader_material = index;

	if ( base::same_text ( verb, L"clear" ) ) {

		graph = assets::node_graph ( );
		model_node_pick = -1;
		note.add ( L"Material " ).add ( owner.match.get ( ) ).add ( L" has no shader nodes now" );
		redraw ( 2 );

		return true;

	}

	if ( graph.nodes.empty ( ) )
		assets::shader_default_graph ( graph );

	if ( base::same_text ( verb, L"show" ) || base::same_text ( verb, L"toggle" ) ) {

		model_node_view_open = base::same_text ( verb, L"show" ) || !( model_node_view_open && model_node_target == 1 );
		model_node_target = 1;
		model_node_fields_for = -1;
		note.add ( L"Shader nodes of " ).add ( owner.match.get ( ) ).add ( model_node_view_open ? L" show under the viewport" : L" closed" );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"image" ) ) {

		const wchar_t* path = values ? values : L"";
		base::list < base::text > paths;
		int32_t slot = 0;

		if ( node >= 0 && node < graph.nodes.count ( ) && graph.nodes [ static_cast < size_t > ( node ) ].kind == static_cast < int32_t > ( assets::shader_kind::IMAGE ) )
			slot = base::clamp ( static_cast < int32_t > ( graph.nodes [ static_cast < size_t > ( node ) ].values [ 1 ] + 0.5f ), 0, assets::shader_picture_limit - 1 );
		else if ( socket > 0 )
			slot = base::min ( socket, assets::shader_picture_limit - 1 );

		if ( *path && !platform::exists ( path ) ) {

			note.add ( L"There is no file at " ).add ( path ).add ( L". Give a .png or .jpg picture." );

			return false;

		}

		assets::split_pictures ( owner.picture.get ( ), paths );

		while ( paths.count ( ) <= slot )
			paths.push ( base::text ( ) );

		paths [ static_cast < size_t > ( slot ) ] = base::text ( path );
		assets::join_pictures ( paths, owner.picture );
		assets::split_pictures ( owner.picture.get ( ), paths );
		note.add ( L"Material " ).add ( owner.match.get ( ) );

		if ( *path )
			note.add ( L" reads picture " ).number ( slot ).add ( L" from " ).add ( path ).add ( L". Image nodes set to picture " ).number ( slot ).add ( L" show it in renders." );
		else
			note.add ( L" has no picture " ).number ( slot ).add ( L" now" );

		note.add ( L" It holds " ).number ( paths.count ( ) ).add ( paths.count ( ) == 1 ? L" picture." : L" pictures." );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"preset" ) || base::same_text ( verb, L"reset" ) ) {

		const wchar_t* name = base::same_text ( verb, L"reset" ) ? L"none" : kind;

		if ( base::same_text ( verb, L"reset" ) )
			assets::shader_default_graph ( graph );
		else if ( !shader_preset ( graph, name ) ) {

			note.add ( L"Presets: marble, checker, rust, rim, hammered." );

			return false;

		}

		model_node_pick = -1;
		model_node_fields_for = -1;
		note.add ( L"Shader of " ).add ( owner.match.get ( ) ).add ( base::same_text ( verb, L"reset" ) ? L" is back to just the output" : L" is now " ).add ( base::same_text ( verb, L"reset" ) ? L"" : name );
		redraw ( 2 );

		return true;

	}

	int32_t done = model_graph_op ( graph, assets::shader_kinds, assets::shader_kind_count, L"The shader", verb, kind, node, target, socket, values, x, y, note );

	if ( done != graph_op_unknown )
		return done == graph_op_done;

	note.add ( L"Shader ops: show, hide, toggle, kinds, materials, list, add, set, move, link, unlink, remove, preset, reset, clear, image." );

	return false;

}