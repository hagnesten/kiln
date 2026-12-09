#include "assets/modifiers/reshape/reshape.h"
#include "assets/modifiers/basic/basic.h"
#include "assets/mesh_topology/mesh_topology.h"
#include "assets/subdivide/subdivide.h"
#include "assets/remesh/remesh.h"
#include "assets/decimate/decimate.h"
#include "assets/shrinkwrap/shrinkwrap.h"
#include "assets/quad_remesh/quad_remesh.h"
#include "render/trace/scene/scene.h"
#include "base/math/math.h"

void assets::to_topology ( const mod_mesh& mesh, topology_mesh& out ) {

	out.positions = mesh.positions;
	out.triangles = mesh.triangles;
	out.vertex_count = mesh.positions.count ( ) / 3;

}

void assets::compact_mesh ( mod_mesh& mesh ) {

	int32_t count = mesh.positions.count ( ) / 3;
	bool uvs = mesh.uvs.count ( ) == count * 2;
	base::list < int32_t > fresh;
	mod_mesh out;

	fresh.fill ( static_cast < size_t > ( count ), -1 );

	for ( uint32_t index : mesh.triangles ) {

		if ( index >= static_cast < uint32_t > ( count ) || fresh [ index ] >= 0 )
			continue;

		fresh [ index ] = out.positions.count ( ) / 3;

		for ( int32_t k = 0; k < 3; k++ )
			out.positions.push ( mesh.positions [ index * 3 + k ] );

		for ( int32_t k = 0; uvs && k < 2; k++ )
			out.uvs.push ( mesh.uvs [ index * 2 + k ] );

	}

	for ( uint32_t index : mesh.triangles )
		out.triangles.push ( index < static_cast < uint32_t > ( count ) ? static_cast < uint32_t > ( fresh [ index ] ) : 0u );

	mesh = static_cast < mod_mesh&& > ( out );

}

void assets::from_edit ( mod_mesh& mesh, const topology_edit& edit ) {

	int32_t old_count = mesh.positions.count ( ) / 3;
	int32_t added = edit.positions.count ( ) / 3;
	bool uvs = mesh.uvs.count ( ) == old_count * 2;
	bool blends = edit.blend_with.count ( ) == added && edit.blend_weight.count ( ) == added;
	bool thirds = edit.blend_third.count ( ) == added && edit.blend_third_weight.count ( ) == added;
	bool sourced = edit.sources.count ( ) == added;

	for ( float value : edit.positions )
		mesh.positions.push ( value );

	for ( int32_t k = 0; uvs && k < added; k++ ) {

		float uv [ 2 ] = { };
		int32_t from [ 3 ] = { sourced ? edit.sources [ static_cast < size_t > ( k ) ] : -1, blends ? edit.blend_with [ static_cast < size_t > ( k ) ] : -1, thirds ? edit.blend_third [ static_cast < size_t > ( k ) ] : -1 };
		float share [ 3 ] = { 1.0f, blends ? edit.blend_weight [ static_cast < size_t > ( k ) ] : 0.0f, thirds ? edit.blend_third_weight [ static_cast < size_t > ( k ) ] : 0.0f };

		share [ 0 ] = base::max ( 1.0f - share [ 1 ] - share [ 2 ], 0.0f );

		for ( int32_t side = 0; side < 3; side++ )
			if ( from [ side ] >= 0 && from [ side ] < old_count )
				for ( int32_t c = 0; c < 2; c++ )
					uv [ c ] += mesh.uvs [ static_cast < size_t > ( from [ side ] * 2 + c ) ] * share [ side ];

		mesh.uvs.push ( uv [ 0 ] );
		mesh.uvs.push ( uv [ 1 ] );

	}

	mesh.triangles = edit.triangles;
	compact_mesh ( mesh );

}

bool assets::subdivide_mesh ( mod_mesh& mesh, int32_t levels, base::text& problem ) {

	for ( int32_t level = 0; level < base::clamp ( levels, 1, subdivide_level_limit ); level++ ) {

		topology_mesh source;
		topology_edit edit;
		subdivide_report report;

		to_topology ( mesh, source );

		if ( static_cast < int64_t > ( source.triangles.count ( ) ) * 4 > static_cast < int64_t > ( modifier_vertex_limit ) * 6 ) {

			problem = base::text ( L"the mesh is too dense to subdivide again" );

			return false;

		}

		base::list < float > next_marks;

		if ( !loop_subdivide ( source, edit, report, problem, &mesh.edge_marks, &next_marks ) )
			return false;

		from_edit ( mesh, edit );
		mesh.edge_marks = static_cast < base::list < float >&& > ( next_marks );

	}

	return true;

}

bool assets::remesh_mesh ( mod_mesh& mesh, int32_t resolution, int32_t smooth, base::text& problem ) {

	topology_mesh source;
	topology_edit edit;
	remesh_settings settings;
	remesh_report report;

	settings.resolution = base::clamp ( resolution, remesh_resolution_low, remesh_resolution_high );
	settings.smooth = base::clamp ( smooth, 0, 20 );
	to_topology ( mesh, source );

	if ( !voxel_remesh ( source, settings, edit, report, problem ) )
		return false;

	from_edit ( mesh, edit );

	return true;

}

bool assets::decimate_mesh ( mod_mesh& mesh, float keep, base::text& problem ) {

	decimate_result result;
	base::list < uint32_t > indices = mesh.triangles;

	if ( !decimate_indices ( mesh.positions.data ( ), mesh.positions.count ( ) / 3, indices, base::clamp ( keep, 0.01f, 1.0f ), result ) ) {

		problem = base::text ( L"decimation could not run on this mesh" );

		return false;

	}

	mesh.triangles = indices;
	compact_mesh ( mesh );

	return true;

}

bool assets::boolean_mesh ( mod_mesh& mesh, const mod_mesh& other, int32_t op, int32_t resolution, base::text& problem ) {

	if ( other.triangles.empty ( ) ) {

		problem = base::text ( L"the boolean target has no triangles" );

		return false;

	}

	topology_mesh source;
	topology_edit edit;
	remesh_settings settings;
	remesh_report report;
	base::list < uint32_t > second;
	mod_mesh merged = mesh;
	uint32_t shift = static_cast < uint32_t > ( mesh.positions.count ( ) / 3 );

	for ( float value : other.positions )
		merged.positions.push ( value );

	if ( merged.uvs.count ( ) == static_cast < int32_t > ( shift ) * 2 )
		for ( int32_t v = 0; v < other.positions.count ( ) / 3; v++ ) {

			merged.uvs.push ( 0.0f );
			merged.uvs.push ( 0.0f );

		}

	for ( uint32_t index : other.triangles )
		second.push ( index + shift );

	settings.resolution = base::clamp ( resolution, remesh_resolution_low, remesh_resolution_high );
	to_topology ( merged, source );

	boolean_op kind = op == 0 ? boolean_op::UNION : op == 2 ? boolean_op::INTERSECT : boolean_op::SUBTRACT;

	if ( !voxel_combine ( source, second, boolean_shape ( ), kind, settings, edit, report, problem ) )
		return false;

	mesh = static_cast < mod_mesh&& > ( merged );
	from_edit ( mesh, edit );

	return true;

}

bool assets::shrinkwrap_mesh ( mod_mesh& mesh, const mod_mesh& target, float offset, base::text& problem ) {

	if ( target.triangles.empty ( ) ) {

		problem = base::text ( L"the shrinkwrap target has no triangles" );

		return false;

	}

	topology_mesh surface;
	render::trace_scene scene;
	shrinkwrap_report report;

	to_topology ( target, surface );
	surface_scene ( surface, scene );

	if ( !shrinkwrap_points ( mesh.positions.data ( ), mesh.positions.count ( ) / 3, nullptr, scene, offset, 0, report ) ) {

		problem = base::text ( L"shrinkwrap could not run" );

		return false;

	}

	return true;

}