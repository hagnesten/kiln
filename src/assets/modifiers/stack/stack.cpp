#include "assets/modifiers/stack/stack.h"
#include "assets/face_slots/face_slots.h"
#include "assets/modifiers/basic/basic.h"
#include "assets/modifiers/generate/generate.h"
#include "assets/modifiers/deform/deform.h"
#include "assets/modifiers/reshape/reshape.h"
#include "assets/modifiers/bevel/bevel.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

const assets::modifier_info assets::modifier_infos [ modifier_kind_count ] = {
	{ L"mirror", L"Adds a mirrored copy across the object's own x, y or z plane and welds the seam.", { L"axis", L"merge", nullptr, nullptr, nullptr, nullptr }, { 0.0f, 0.001f, 0, 0, 0, 0 }, nullptr },
	{ L"array", L"Repeats the mesh a number of times, each copy shifted by the offset.", { L"count", L"offset x", L"offset y", L"offset z", nullptr, nullptr }, { 3.0f, 10.0f, 0.0f, 0.0f, 0, 0 }, nullptr },
	{ L"solidify", L"Gives a surface thickness: an inner shell along the normals, joined at open edges.", { L"thickness", nullptr, nullptr, nullptr, nullptr, nullptr }, { 1.0f, 0, 0, 0, 0, 0 }, nullptr },
	{ L"bevel", L"Chamfers every edge whose faces meet at more than the angle, with corner caps. With weights at 1, only edges given a bevel weight are chamfered, each by width times its weight.", { L"width", L"angle", L"weights", nullptr, nullptr, nullptr }, { 0.5f, 30.0f, 0.0f, 0, 0, 0 }, nullptr },
	{ L"boolean", L"Combines with another object: 0 union, 1 subtract, 2 intersect, through a voxel grid.", { L"operation", L"resolution", nullptr, nullptr, nullptr, nullptr }, { 1.0f, 96.0f, 0, 0, 0, 0 }, L"object to combine with" },
	{ L"subdivision", L"Loop subdivision: smooths and refines every triangle into four, one to three times. Edges with a crease weight stay sharper, fully sharp at 1.", { L"levels", nullptr, nullptr, nullptr, nullptr, nullptr }, { 1.0f, 0, 0, 0, 0, 0 }, nullptr },
	{ L"decimate", L"Quadric edge collapse down to a share of the triangles.", { L"keep", nullptr, nullptr, nullptr, nullptr, nullptr }, { 0.5f, 0, 0, 0, 0, 0 }, nullptr },
	{ L"remesh", L"Rebuilds the mesh as one even, closed voxel surface.", { L"resolution", L"smooth", nullptr, nullptr, nullptr, nullptr }, { 96.0f, 0.0f, 0, 0, 0, 0 }, nullptr },
	{ L"shrinkwrap", L"Moves every vertex onto the nearest point of another object, plus an offset.", { L"offset", nullptr, nullptr, nullptr, nullptr, nullptr }, { 0.0f, 0, 0, 0, 0, 0 }, L"object to wrap onto" },
	{ L"displace", L"Pushes vertices along their normals by a strength, shaped by noise when the scale is above 0.", { L"strength", L"scale", L"seed", nullptr, nullptr, nullptr }, { 1.0f, 0.2f, 0.0f, 0, 0, 0 }, nullptr },
	{ L"smooth", L"Moves each vertex toward the average of its neighbours.", { L"factor", L"iterations", nullptr, nullptr, nullptr, nullptr }, { 0.5f, 5.0f, 0, 0, 0, 0 }, nullptr },
	{ L"weld", L"Merges vertices closer than the distance.", { L"distance", nullptr, nullptr, nullptr, nullptr, nullptr }, { 0.01f, 0, 0, 0, 0, 0 }, nullptr },
	{ L"screw", L"Sweeps every edge around an axis (0 x, 1 y, 2 z) by the angle in steps, rising along the axis.", { L"angle", L"steps", L"axis", L"rise", nullptr, nullptr }, { 360.0f, 32.0f, 2.0f, 0.0f, 0, 0 }, nullptr },
	{ L"skin", L"Wraps every edge in a round tube and every vertex in a joint.", { L"radius", nullptr, nullptr, nullptr, nullptr, nullptr }, { 0.5f, 0, 0, 0, 0, 0 }, nullptr },
	{ L"wireframe", L"Replaces the faces with square struts along every edge.", { L"thickness", nullptr, nullptr, nullptr, nullptr, nullptr }, { 0.3f, 0, 0, 0, 0, 0 }, nullptr },
	{ L"triangulate", L"Kiln meshes are always triangles, so this keeps the mesh as it is. It is here so stacks from other tools keep their order.", { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr }, { 0, 0, 0, 0, 0, 0 }, nullptr },
	{ L"curve", L"Bends the mesh along a path through empties: its length along the axis (0 x, 1 y, 2 z) follows the path.", { L"axis", nullptr, nullptr, nullptr, nullptr, nullptr }, { 0.0f, 0, 0, 0, 0, 0 }, L"empties along the path, in order, separated by commas" },
	{ L"lattice", L"Deforms the mesh inside a 2 by 2 by 2 cage whose corners follow eight empties.", { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr }, { 0, 0, 0, 0, 0, 0 }, L"eight empties for the corners: low x low y low z first, x changing fastest" },
	{ L"armature", L"Moves the mesh with a bone of the model's skeleton as it is posed.", { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr }, { 0, 0, 0, 0, 0, 0 }, L"bone name" }
};

int32_t assets::find_modifier_kind ( const wchar_t* name ) {

	for ( int32_t k = 0; name && k < modifier_kind_count; k++ )
		if ( base::same_text ( modifier_infos [ k ].name, name ) )
			return k;

	return -1;

}

bool assets::modifier_needs_target ( modifier_kind kind ) {

	return modifier_infos [ static_cast < int32_t > ( kind ) ].target != nullptr;

}

bool assets::run_modifier ( mod_mesh& mesh, const modifier_spec& spec, const modifier_input& input, base::text& problem ) {

	const float* v = spec.values;

	switch ( spec.kind ) {

		case modifier_kind::MIRROR: mirror_mesh ( mesh, static_cast < int32_t > ( v [ 0 ] ), v [ 1 ] ); return true;
		case modifier_kind::ARRAY: array_mesh ( mesh, static_cast < int32_t > ( v [ 0 ] ), v + 1 ); return true;
		case modifier_kind::SOLIDIFY: solidify_mesh ( mesh, v [ 0 ] ); return true;
		case modifier_kind::BEVEL:

			if ( !bevel_mesh ( mesh, v [ 0 ], v [ 1 ], v [ 2 ] > 0.5f ) ) {

				problem = base::text ( L"bevel needs a width above 0" );

				return false;

			}

			return true;

		case modifier_kind::BOOLEAN:

			if ( !input.has_target ) {

				problem = base::text ( L"boolean needs an object to combine with" );

				return false;

			}

			return boolean_mesh ( mesh, input.target, static_cast < int32_t > ( v [ 0 ] ), static_cast < int32_t > ( v [ 1 ] ), problem );

		case modifier_kind::SUBDIVISION: return subdivide_mesh ( mesh, static_cast < int32_t > ( v [ 0 ] ), problem );
		case modifier_kind::DECIMATE: return decimate_mesh ( mesh, v [ 0 ], problem );
		case modifier_kind::REMESH: return remesh_mesh ( mesh, static_cast < int32_t > ( v [ 0 ] ), static_cast < int32_t > ( v [ 1 ] ), problem );
		case modifier_kind::SHRINKWRAP:

			if ( !input.has_target ) {

				problem = base::text ( L"shrinkwrap needs an object to wrap onto" );

				return false;

			}

			return shrinkwrap_mesh ( mesh, input.target, v [ 0 ], problem );

		case modifier_kind::DISPLACE: displace_mesh ( mesh, v [ 0 ], v [ 1 ], v [ 2 ] ); return true;
		case modifier_kind::SMOOTH: smooth_mesh ( mesh, v [ 0 ], static_cast < int32_t > ( v [ 1 ] ) ); return true;
		case modifier_kind::WELD: weld_mesh ( mesh, v [ 0 ] ); return true;
		case modifier_kind::SCREW: screw_mesh ( mesh, v [ 0 ], static_cast < int32_t > ( v [ 1 ] ), static_cast < int32_t > ( v [ 2 ] ), v [ 3 ] ); return true;
		case modifier_kind::SKIN: skin_mesh ( mesh, v [ 0 ] ); return true;
		case modifier_kind::WIREFRAME: wireframe_mesh ( mesh, v [ 0 ] ); return true;
		case modifier_kind::TRIANGULATE: return true;
		case modifier_kind::CURVE:

			if ( !curve_mesh ( mesh, input.points, static_cast < int32_t > ( v [ 0 ] ) ) ) {

				problem = base::text ( L"curve needs at least two empties along the path" );

				return false;

			}

			return true;

		case modifier_kind::LATTICE:

			if ( !lattice_mesh ( mesh, input.points ) ) {

				problem = base::text ( L"lattice needs eight corner empties" );

				return false;

			}

			return true;

		case modifier_kind::ARMATURE:

			if ( !input.has_matrix ) {

				problem = base::text ( L"armature needs a bone of the model's skeleton" );

				return false;

			}

			matrix_mesh ( mesh, input.matrix );

			return true;

		default:

			problem = base::text ( L"unknown modifier" );

			return false;

	}

}

int32_t assets::evaluate_stack ( mod_mesh& mesh, const base::list < modifier_spec >& stack, const base::list < modifier_input >& inputs, base::text& problem ) {

	int32_t applied = 0;

	for ( int32_t m = 0; m < stack.count ( ) && m < modifier_stack_limit; m++ ) {

		const modifier_spec& spec = stack [ static_cast < size_t > ( m ) ];

		if ( !spec.enabled )
			continue;

		modifier_input none;
		const modifier_input& input = m < inputs.count ( ) ? inputs [ static_cast < size_t > ( m ) ] : none;
		mod_mesh before = mesh;
		base::text why;

		if ( !run_modifier ( mesh, spec, input, why ) || mesh.positions.count ( ) / 3 > modifier_vertex_limit ) {

			mesh = static_cast < mod_mesh&& > ( before );

			if ( problem.empty ( ) ) {

				base::writer note;

				note.add ( modifier_infos [ static_cast < int32_t > ( spec.kind ) ].name ).add ( L": " ).add ( why.empty ( ) ? L"the result is too large" : why.get ( ) );
				problem = base::text ( note.text ( ) );

			}

			continue;

		}

		if ( mesh.edge_marks.empty ( ) )
			mesh.edge_marks = before.edge_marks;

		if ( face_slots_used ( before ) && mesh.face_slots.count ( ) != mesh.triangles.count ( ) / 3 ) {

			base::list < float > centers;

			face_centers ( before, centers );
			transfer_face_slots ( centers, before.face_slots, mesh );

		}

		applied++;

	}

	if ( mesh.uvs.count ( ) != mesh.positions.count ( ) / 3 * 2 )
		mesh.uvs.clear ( );

	mesh_normals ( mesh );

	return applied;

}