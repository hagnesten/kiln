#pragma once

#include "assets/node_graph/node_graph.h"
#include "assets/modifiers/modifier_types/modifier_types.h"
#include "base/text/text.h"

namespace assets {

	enum class geo_kind : int32_t {

		OBJECT,
		GRID,
		CUBE,
		SPHERE,
		TRANSFORM,
		JOIN,
		SUBDIVIDE,
		SMOOTH,
		SOLIDIFY,
		WIREFRAME,
		NOISE,
		SCATTER,
		INSTANCE,
		MERGE,
		OUTPUT,
		POSITION,
		NORMAL,
		INDEX,
		RANDOM,
		NOISE_FIELD,
		FIELD_MATH,
		SET_POSITION,
		DELETE_WHERE

	};

	constexpr int32_t geo_kind_count = 23;

	bool geo_is_field ( int32_t kind );

	bool geo_field_socket ( int32_t kind, int32_t socket );

	bool geo_field ( const node_graph& graph, int32_t node, const mod_mesh& context, base::list < float >& out, int32_t depth, base::text& problem );

	void geo_keep_points ( const mod_mesh& from, const base::list < uint8_t >& keep, mod_mesh& out );

	constexpr int32_t geo_instance_limit = 20000;

	constexpr int32_t geo_vertex_limit = 2000000;

	extern const node_kind_info geo_kinds [ geo_kind_count ];

	void geo_default_graph ( node_graph& graph );

	bool geo_is_plain ( const node_graph& graph );

	void geo_join ( mod_mesh& into, const mod_mesh& from );

	void geo_grid ( float size, int32_t cuts, mod_mesh& out );

	void geo_cube ( float size, mod_mesh& out );

	void geo_sphere ( float radius, int32_t rings, mod_mesh& out );

	void geo_scatter ( const mod_mesh& surface, int32_t count, uint32_t seed, mod_mesh& out );

	void geo_instance ( const mod_mesh& points, const mod_mesh& shape, float scale, bool align, float spread, mod_mesh& out );

	bool geo_node ( const node_graph& graph, int32_t node, const mod_mesh& object, base::list < mod_mesh >& results, base::list < int32_t >& state, int32_t depth, base::text& problem );

	bool geo_evaluate ( const node_graph& graph, const mod_mesh& object, mod_mesh& out, base::text& problem );

}