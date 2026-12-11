#include "editor/tools/geometry_ops/geometry_ops.h"
#include "editor/tools/graph_ops/graph_ops.h"
#include "assets/geometry_nodes/geometry_nodes.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const wchar_t* const models::geo_presets [ geo_preset_count ] = { L"scatter", L"rocky", L"beads", L"terrain", L"sparse" };

bool models::geo_preset ( assets::node_graph& graph, const wchar_t* name ) {

	using assets::geo_kind;

	auto add = [ & ] ( geo_kind kind, float x, float y ) {

		return assets::graph_add ( graph, assets::geo_kinds, assets::geo_kind_count, static_cast < int32_t > ( kind ), x, y );

	};

	auto set = [ & ] ( int32_t node, int32_t field, float value ) {

		graph.nodes [ static_cast < size_t > ( node ) ].values [ field ] = value;

	};

	auto link = [ & ] ( int32_t from, int32_t to, int32_t socket ) {

		assets::graph_connect ( graph, assets::geo_kinds, from, to, socket );

	};

	if ( base::same_text ( name, L"scatter" ) ) {

		graph = assets::node_graph ( );

		int32_t object = add ( geo_kind::OBJECT, 20.0f, 20.0f );
		int32_t scatter = add ( geo_kind::SCATTER, 200.0f, 60.0f );
		int32_t cube = add ( geo_kind::CUBE, 200.0f, 170.0f );
		int32_t instance = add ( geo_kind::INSTANCE, 380.0f, 100.0f );
		int32_t join = add ( geo_kind::JOIN, 560.0f, 20.0f );
		int32_t output = add ( geo_kind::OUTPUT, 740.0f, 20.0f );

		set ( scatter, 0, 60.0f );
		set ( cube, 0, 1.2f );
		set ( instance, 2, 0.5f );
		link ( object, scatter, 0 );
		link ( scatter, instance, 0 );
		link ( cube, instance, 1 );
		link ( object, join, 0 );
		link ( instance, join, 1 );
		link ( join, output, 0 );

		return true;

	}

	if ( base::same_text ( name, L"rocky" ) ) {

		graph = assets::node_graph ( );

		int32_t object = add ( geo_kind::OBJECT, 20.0f, 20.0f );
		int32_t subdivide = add ( geo_kind::SUBDIVIDE, 200.0f, 20.0f );
		int32_t noise = add ( geo_kind::NOISE, 380.0f, 20.0f );
		int32_t output = add ( geo_kind::OUTPUT, 560.0f, 20.0f );

		set ( subdivide, 0, 2.0f );
		set ( noise, 0, 1.5f );
		set ( noise, 1, 0.25f );
		link ( object, subdivide, 0 );
		link ( subdivide, noise, 0 );
		link ( noise, output, 0 );

		return true;

	}

	if ( base::same_text ( name, L"beads" ) ) {

		graph = assets::node_graph ( );

		int32_t object = add ( geo_kind::OBJECT, 20.0f, 20.0f );
		int32_t scatter = add ( geo_kind::SCATTER, 200.0f, 60.0f );
		int32_t sphere = add ( geo_kind::SPHERE, 200.0f, 170.0f );
		int32_t stretch = add ( geo_kind::TRANSFORM, 380.0f, 170.0f );
		int32_t instance = add ( geo_kind::INSTANCE, 560.0f, 100.0f );
		int32_t join = add ( geo_kind::JOIN, 740.0f, 20.0f );
		int32_t output = add ( geo_kind::OUTPUT, 920.0f, 20.0f );

		set ( scatter, 0, 80.0f );
		set ( sphere, 0, 0.5f );
		set ( sphere, 1, 6.0f );
		set ( stretch, 2, 1.0f );
		set ( stretch, 4, 1.0f );
		link ( object, scatter, 0 );
		link ( scatter, instance, 0 );
		link ( sphere, stretch, 0 );
		link ( stretch, instance, 1 );
		link ( object, join, 0 );
		link ( instance, join, 1 );
		link ( join, output, 0 );

		return true;

	}

	if ( base::same_text ( name, L"terrain" ) ) {

		graph = assets::node_graph ( );

		int32_t grid = add ( geo_kind::GRID, 20.0f, 20.0f );
		int32_t noise = add ( geo_kind::NOISE_FIELD, 20.0f, 170.0f );
		int32_t up = add ( geo_kind::FIELD_MATH, 200.0f, 170.0f );
		int32_t lift = add ( geo_kind::SET_POSITION, 380.0f, 20.0f );
		int32_t output = add ( geo_kind::OUTPUT, 560.0f, 20.0f );

		set ( grid, 0, 30.0f );
		set ( grid, 1, 40.0f );
		set ( noise, 0, 0.15f );
		set ( up, 0, 2.0f );
		set ( up, 3, 8.0f );
		link ( noise, up, 0 );
		link ( grid, lift, 0 );
		link ( up, lift, 1 );
		link ( lift, output, 0 );

		return true;

	}

	if ( base::same_text ( name, L"sparse" ) ) {

		graph = assets::node_graph ( );

		int32_t object = add ( geo_kind::OBJECT, 20.0f, 20.0f );
		int32_t scatter = add ( geo_kind::SCATTER, 200.0f, 60.0f );
		int32_t chance = add ( geo_kind::RANDOM, 200.0f, 200.0f );
		int32_t thin = add ( geo_kind::DELETE_WHERE, 380.0f, 60.0f );
		int32_t cube = add ( geo_kind::CUBE, 380.0f, 200.0f );
		int32_t instance = add ( geo_kind::INSTANCE, 560.0f, 100.0f );
		int32_t join = add ( geo_kind::JOIN, 740.0f, 20.0f );
		int32_t output = add ( geo_kind::OUTPUT, 920.0f, 20.0f );

		set ( scatter, 0, 160.0f );
		set ( thin, 0, 0.6f );
		set ( cube, 0, 1.0f );
		set ( instance, 2, 0.4f );
		link ( object, scatter, 0 );
		link ( scatter, thin, 0 );
		link ( chance, thin, 1 );
		link ( thin, instance, 0 );
		link ( cube, instance, 1 );
		link ( object, join, 0 );
		link ( instance, join, 1 );
		link ( join, output, 0 );

		return true;

	}

	return false;

}

bool models::editor::model_geometry_nodes ( const wchar_t* op, const wchar_t* name, const wchar_t* kind, int32_t node, int32_t target, int32_t socket, const wchar_t* values, double x, double y, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";

	if ( base::same_text ( verb, L"hide" ) ) {

		if ( model_node_target == 2 )
			model_node_view_open = false;

		note.add ( L"Closed the geometry nodes" );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"kinds" ) ) {

		assets::node_graph empty;

		model_graph_op ( empty, assets::geo_kinds, assets::geo_kind_count, L"Geometry", verb, nullptr, -1, -1, 0, nullptr, 0.0, 0.0, note );
		note.add ( L"\nPresets: scatter, rocky, beads, terrain, sparse" );

		return true;

	}

	int32_t index = -1;

	if ( name && *name ) {

		scene_ref ref = scene_find ( name );

		if ( ref.kind == scene_kind::OBJECT )
			index = ref.index;

	} else if ( model_geo_object >= 0 && model_geo_object < model_objects.count ( ) )
		index = model_geo_object;
	else if ( model_scene_pick.kind == scene_kind::OBJECT )
		index = model_scene_pick.index;

	if ( index < 0 || index >= model_objects.count ( ) ) {

		note.add ( L"Give a scene object's name, or pick one." );

		return false;

	}

	scene_object& item = model_objects [ static_cast < size_t > ( index ) ];
	assets::node_graph& graph = item.geometry;

	if ( model_geo_object != index )
		model_node_pick = -1;

	model_geo_object = index;

	auto changed = [ & ] ( ) {

		model_object_caches.clear ( );
		model_scene_revision++;
		model_node_fields_for = -1;
		redraw ( 2 );

	};

	if ( base::same_text ( verb, L"clear" ) ) {

		graph = assets::node_graph ( );
		model_node_pick = -1;
		changed ( );
		note.add ( item.name.get ( ) ).add ( L" has no geometry nodes now" );

		return true;

	}

	if ( base::same_text ( verb, L"apply" ) ) {

		if ( assets::geo_is_plain ( graph ) ) {

			note.add ( item.name.get ( ) ).add ( L" has no geometry nodes to apply." );

			return false;

		}

		assets::node_graph kept = graph;
		base::list < assets::modifier_spec > modifiers = item.modifiers;

		item.modifiers.clear ( );
		model_object_caches.clear ( );

		const assets::mod_mesh built = scene_mesh ( index );

		item.modifiers = modifiers;

		if ( built.triangles.empty ( ) ) {

			note.add ( L"The nodes make no faces to keep." );

			return false;

		}

		item.positions = built.positions;
		item.normals = built.normals;
		item.uvs = built.uvs;
		item.triangles = built.triangles;
		item.source = base::text ( L"" );
		item.generator = scene_generator ( );
		item.edge_marks.clear ( );
		item.face_slots.clear ( );
		item.shapes.clear ( );
		graph = assets::node_graph ( );
		changed ( );
		note.add ( L"Applied the geometry nodes of " ).add ( item.name.get ( ) ).add ( L": " ).number ( item.triangles.count ( ) / 3 ).add ( L" triangles are its own mesh now" );

		return true;

	}

	if ( graph.nodes.empty ( ) )
		assets::geo_default_graph ( graph );

	if ( base::same_text ( verb, L"show" ) || base::same_text ( verb, L"toggle" ) ) {

		model_node_view_open = base::same_text ( verb, L"show" ) || !( model_node_view_open && model_node_target == 2 );
		model_node_target = 2;
		model_node_fields_for = -1;
		note.add ( L"Geometry nodes of " ).add ( item.name.get ( ) ).add ( model_node_view_open ? L" show under the viewport" : L" closed" );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"preset" ) || base::same_text ( verb, L"reset" ) ) {

		if ( base::same_text ( verb, L"reset" ) )
			assets::geo_default_graph ( graph );
		else if ( !geo_preset ( graph, kind ) ) {

			note.add ( L"Presets: scatter, rocky, beads, terrain, sparse." );

			return false;

		}

		model_node_pick = -1;
		changed ( );
		note.add ( L"Geometry of " ).add ( item.name.get ( ) ).add ( base::same_text ( verb, L"reset" ) ? L" is back to just the object" : L" is now " ).add ( base::same_text ( verb, L"reset" ) ? L"" : kind );

		return true;

	}

	int32_t done = model_graph_op ( graph, assets::geo_kinds, assets::geo_kind_count, L"The geometry nodes", verb, kind, node, target, socket, values, x, y, note );

	if ( done != graph_op_unknown ) {

		if ( done == graph_op_done && !base::same_text ( verb, L"list" ) )
			changed ( );

		return done == graph_op_done;

	}

	note.add ( L"Geometry node ops: show, hide, toggle, kinds, list, add, set, move, link, unlink, remove, preset, reset, apply, clear." );

	return false;

}