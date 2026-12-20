#include "editor/tools/bone_constraints/bone_constraints.h"
#include "editor/tools/pose_library/pose_library.h"
#include "editor/tools/modifiers/modifiers.h"
#include "editor/tools/hitbox/hitbox.h"
#include "editor/views/skeleton/skeleton.h"
#include "assets/anim/anim.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

const wchar_t* const models::bone_constraint_names [ bone_constraint_kind_count ] = { L"copy_location", L"copy_rotation", L"track_to", L"stretch_to", L"limit_location", L"child_of", L"ik", L"limit_rotation", L"damped_track", L"spline_ik" };

const wchar_t* const models::bone_constraint_about [ bone_constraint_kind_count ] = {
	L"Moves the bone to the target",
	L"Turns the bone to match the target's turn",
	L"Aims the bone's length axis at the target and keeps its side axis level, so it does not roll",
	L"Aims at the target and stretches to reach it",
	L"Keeps the bone inside a box: min x y z, max x y z",
	L"Follows the target as if parented to it",
	L"Bends the two bones above so this bone reaches the target, the knee or elbow toward the pole",
	L"Keeps the bone within an angle of its parent's direction (values: the widest angle in degrees), or its turn about each axis within a range (values: min x, max x, min y, max y, min z, max z)",
	L"Aims the bone's length axis at the target by the shortest turn, keeping whatever roll that leaves",
	L"Lays this bone and the bones above it along a curve object: values are how many bones (0 for the whole chain), stretch (1 to stretch the chain over the whole curve, 0 to keep lengths), and the twist in degrees at the root and at the tip"
};

int32_t models::find_bone_constraint_kind ( const wchar_t* name ) {

	for ( int32_t k = 0; name && k < bone_constraint_kind_count; k++ )
		if ( !base::compare_folded ( name, bone_constraint_names [ k ] ) )
			return k;

	return -1;

}

void models::multiply_bone_matrix ( const float* a, const float* b, float* out ) {

	float result [ 16 ];

	for ( int32_t c = 0; c < 4; c++ )
		for ( int32_t r = 0; r < 4; r++ ) {

			float sum = 0.0f;

			for ( int32_t k = 0; k < 4; k++ )
				sum += a [ k * 4 + r ] * b [ c * 4 + k ];

			result [ c * 4 + r ] = sum;

		}

	for ( int32_t k = 0; k < 16; k++ )
		out [ k ] = result [ k ];

}

void models::turn_bone_frame ( float* matrix, const float* pivot, const float* from, const float* to, float amount ) {

	float u [ 3 ] = { from [ 0 ], from [ 1 ], from [ 2 ] };
	float v [ 3 ] = { to [ 0 ], to [ 1 ], to [ 2 ] };
	float lu = math::sqrt ( u [ 0 ] * u [ 0 ] + u [ 1 ] * u [ 1 ] + u [ 2 ] * u [ 2 ] );
	float lv = math::sqrt ( v [ 0 ] * v [ 0 ] + v [ 1 ] * v [ 1 ] + v [ 2 ] * v [ 2 ] );

	if ( lu < 1e-9f || lv < 1e-9f )
		return;

	for ( int32_t k = 0; k < 3; k++ ) {

		u [ k ] /= lu;
		v [ k ] /= lv;

	}

	float axis [ 3 ] = { u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ], u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ], u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ] };
	float sine = math::sqrt ( axis [ 0 ] * axis [ 0 ] + axis [ 1 ] * axis [ 1 ] + axis [ 2 ] * axis [ 2 ] );
	float cosine = base::clamp ( u [ 0 ] * v [ 0 ] + u [ 1 ] * v [ 1 ] + u [ 2 ] * v [ 2 ], -1.0f, 1.0f );

	if ( sine < 1e-7f ) {

		if ( cosine > 0.0f )
			return;

		float helper [ 3 ] = { math::abs ( u [ 0 ] ) < 0.9f ? 1.0f : 0.0f, math::abs ( u [ 0 ] ) < 0.9f ? 0.0f : 1.0f, 0.0f };

		axis [ 0 ] = u [ 1 ] * helper [ 2 ] - u [ 2 ] * helper [ 1 ];
		axis [ 1 ] = u [ 2 ] * helper [ 0 ] - u [ 0 ] * helper [ 2 ];
		axis [ 2 ] = u [ 0 ] * helper [ 1 ] - u [ 1 ] * helper [ 0 ];
		sine = math::sqrt ( axis [ 0 ] * axis [ 0 ] + axis [ 1 ] * axis [ 1 ] + axis [ 2 ] * axis [ 2 ] );

	}

	for ( float& value : axis )
		value /= sine;

	float angle = math::atan2 ( math::sqrt ( base::max ( 1.0f - cosine * cosine, 0.0f ) ), cosine ) * amount;
	float s = 0.0f;
	float c = 1.0f;

	math::sin_cos ( angle, s, c );

	auto spin = [ & ] ( float* vector ) {

		float along = axis [ 0 ] * vector [ 0 ] + axis [ 1 ] * vector [ 1 ] + axis [ 2 ] * vector [ 2 ];
		float across [ 3 ] = { axis [ 1 ] * vector [ 2 ] - axis [ 2 ] * vector [ 1 ], axis [ 2 ] * vector [ 0 ] - axis [ 0 ] * vector [ 2 ], axis [ 0 ] * vector [ 1 ] - axis [ 1 ] * vector [ 0 ] };
		float turned [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			turned [ k ] = vector [ k ] * c + across [ k ] * s + axis [ k ] * along * ( 1.0f - c );

		for ( int32_t k = 0; k < 3; k++ )
			vector [ k ] = turned [ k ];

	};

	for ( int32_t column = 0; column < 3; column++ )
		spin ( matrix + column * 4 );

	float offset [ 3 ] = { matrix [ 12 ] - pivot [ 0 ], matrix [ 13 ] - pivot [ 1 ], matrix [ 14 ] - pivot [ 2 ] };

	spin ( offset );

	for ( int32_t k = 0; k < 3; k++ )
		matrix [ 12 + k ] = pivot [ k ] + offset [ k ];

}

void models::source_matrix_to_view ( const scene_matrix& source, float* out ) {

	const int32_t view_of [ 3 ] = { 0, 2, 1 };
	const float sign_of [ 3 ] = { 1.0f, 1.0f, -1.0f };

	for ( int32_t k = 0; k < 16; k++ )
		out [ k ] = k % 5 == 0 ? 1.0f : 0.0f;

	for ( int32_t r = 0; r < 3; r++ ) {

		for ( int32_t c = 0; c < 3; c++ )
			out [ c * 4 + r ] = sign_of [ r ] * sign_of [ c ] * source.m [ view_of [ r ] * 4 + view_of [ c ] ];

		out [ 12 + r ] = sign_of [ r ] * source.m [ view_of [ r ] * 4 + 3 ];

	}

}

void models::rotation_of ( const float* matrix, float* out ) {

	for ( int32_t c = 0; c < 3; c++ ) {

		const float* column = matrix + c * 4;
		float length = math::sqrt ( column [ 0 ] * column [ 0 ] + column [ 1 ] * column [ 1 ] + column [ 2 ] * column [ 2 ] );

		for ( int32_t r = 0; r < 3; r++ )
			out [ c * 3 + r ] = length > 1e-12f ? column [ r ] / length : ( r == c ? 1.0f : 0.0f );

	}

}

void models::rotation_multiply ( const float* a, const float* b, float* out ) {

	float made [ 9 ];

	for ( int32_t c = 0; c < 3; c++ )
		for ( int32_t r = 0; r < 3; r++ )
			made [ c * 3 + r ] = a [ r ] * b [ c * 3 ] + a [ 3 + r ] * b [ c * 3 + 1 ] + a [ 6 + r ] * b [ c * 3 + 2 ];

	for ( int32_t k = 0; k < 9; k++ )
		out [ k ] = made [ k ];

}

void models::rotation_transpose ( const float* a, float* out ) {

	float made [ 9 ];

	for ( int32_t c = 0; c < 3; c++ )
		for ( int32_t r = 0; r < 3; r++ )
			made [ c * 3 + r ] = a [ r * 3 + c ];

	for ( int32_t k = 0; k < 9; k++ )
		out [ k ] = made [ k ];

}

void models::rotation_to_euler ( const float* rotation, float* angles ) {

	float r00 = rotation [ 0 ];
	float r10 = rotation [ 1 ];
	float r20 = rotation [ 2 ];
	float r11 = rotation [ 4 ];
	float r21 = rotation [ 5 ];
	float r12 = rotation [ 7 ];
	float r22 = rotation [ 8 ];

	angles [ 1 ] = math::asin ( base::clamp ( -r20, -1.0f, 1.0f ) );

	if ( math::abs ( r20 ) < 0.99999f ) {

		angles [ 0 ] = math::atan2 ( r21, r22 );
		angles [ 2 ] = math::atan2 ( r10, r00 );

	} else {

		angles [ 0 ] = math::atan2 ( -r12, r11 );
		angles [ 2 ] = 0.0f;

	}

}

void models::euler_to_rotation ( const float* angles, float* rotation ) {

	float sx = 0.0f;
	float cx = 1.0f;
	float sy = 0.0f;
	float cy = 1.0f;
	float sz = 0.0f;
	float cz = 1.0f;

	math::sin_cos ( angles [ 0 ], sx, cx );
	math::sin_cos ( angles [ 1 ], sy, cy );
	math::sin_cos ( angles [ 2 ], sz, cz );

	rotation [ 0 ] = cy * cz;
	rotation [ 1 ] = cy * sz;
	rotation [ 2 ] = -sy;
	rotation [ 3 ] = cz * sy * sx - sz * cx;
	rotation [ 4 ] = sz * sy * sx + cz * cx;
	rotation [ 5 ] = cy * sx;
	rotation [ 6 ] = cz * sy * cx + sz * sx;
	rotation [ 7 ] = sz * sy * cx - cz * sx;
	rotation [ 8 ] = cy * cx;

}

void models::limit_rotation_axes ( float* here, const float* parent_now, const float* parent_rest, const float* rest, const float* limits, float amount ) {

	float now [ 9 ];
	float held [ 9 ];
	float base [ 9 ];
	float home [ 9 ];
	float back [ 9 ];
	float local [ 9 ];
	float rest_local [ 9 ];
	float pose [ 9 ];
	float angles [ 3 ];
	float scales [ 3 ];

	for ( int32_t c = 0; c < 3; c++ )
		scales [ c ] = math::sqrt ( here [ c * 4 ] * here [ c * 4 ] + here [ c * 4 + 1 ] * here [ c * 4 + 1 ] + here [ c * 4 + 2 ] * here [ c * 4 + 2 ] );

	rotation_of ( here, now );
	rotation_of ( parent_now, held );
	rotation_of ( parent_rest, base );
	rotation_of ( rest, home );
	rotation_transpose ( held, back );
	rotation_multiply ( back, now, local );
	rotation_transpose ( base, back );
	rotation_multiply ( back, home, rest_local );
	rotation_transpose ( rest_local, back );
	rotation_multiply ( back, local, pose );
	rotation_to_euler ( pose, angles );

	bool moved = false;

	for ( int32_t a = 0; a < 3; a++ ) {

		float low = base::min ( limits [ a * 2 ], limits [ a * 2 + 1 ] ) * 0.01745329252f;
		float high = base::max ( limits [ a * 2 ], limits [ a * 2 + 1 ] ) * 0.01745329252f;
		float kept = base::clamp ( angles [ a ], low, high );

		moved = moved || kept != angles [ a ];
		angles [ a ] = kept;

	}

	if ( !moved )
		return;

	float wanted [ 16 ];
	float limited [ 9 ];

	euler_to_rotation ( angles, pose );
	rotation_multiply ( rest_local, pose, limited );
	rotation_multiply ( held, limited, limited );

	for ( int32_t c = 0; c < 3; c++ ) {

		for ( int32_t r = 0; r < 3; r++ )
			wanted [ c * 4 + r ] = limited [ c * 3 + r ] * scales [ c ];

		wanted [ c * 4 + 3 ] = 0.0f;

	}

	for ( int32_t k = 12; k < 16; k++ )
		wanted [ k ] = here [ k ];

	blend_pose_matrix ( here, wanted, amount, here );

}

void models::roll_bone_frame ( float* matrix, float degrees ) {

	float axis [ 3 ] = { matrix [ 0 ], matrix [ 1 ], matrix [ 2 ] };
	float length = math::sqrt ( axis [ 0 ] * axis [ 0 ] + axis [ 1 ] * axis [ 1 ] + axis [ 2 ] * axis [ 2 ] );

	if ( length < 1e-12f || degrees == 0.0f )
		return;

	for ( float& value : axis )
		value /= length;

	float s = 0.0f;
	float c = 1.0f;

	math::sin_cos ( degrees * 0.01745329252f, s, c );

	for ( int32_t column = 1; column < 3; column++ ) {

		float* vector = matrix + column * 4;
		float along = axis [ 0 ] * vector [ 0 ] + axis [ 1 ] * vector [ 1 ] + axis [ 2 ] * vector [ 2 ];
		float across [ 3 ] = { axis [ 1 ] * vector [ 2 ] - axis [ 2 ] * vector [ 1 ], axis [ 2 ] * vector [ 0 ] - axis [ 0 ] * vector [ 2 ], axis [ 0 ] * vector [ 1 ] - axis [ 1 ] * vector [ 0 ] };
		float turned [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			turned [ k ] = vector [ k ] * c + across [ k ] * s + axis [ k ] * along * ( 1.0f - c );

		for ( int32_t k = 0; k < 3; k++ )
			vector [ k ] = turned [ k ];

	}

}

bool models::editor::constraint_target_world ( const wchar_t* name, const base::list < float >& done, int32_t limit, float* out ) {

	if ( !name || !*name )
		return false;

	int32_t bone = model_bone_index ( name );

	if ( bone >= 0 && bone < limit && static_cast < size_t > ( bone + 1 ) * 16 <= static_cast < size_t > ( done.count ( ) ) ) {

		for ( int32_t k = 0; k < 16; k++ )
			out [ k ] = done [ static_cast < size_t > ( bone ) * 16 + k ];

		return true;

	}

	if ( bone >= 0 ) {

		for ( int32_t k = 0; k < 16; k++ )
			out [ k ] = model_mesh.bones [ static_cast < size_t > ( bone ) ].world [ k ];

		return true;

	}

	scene_ref ref = scene_find ( name );

	if ( ref.kind == scene_kind::NONE )
		return false;

	scene_matrix world;
	float point [ 3 ];

	scene_world ( ref, world );
	source_matrix_to_view ( world, out );

	if ( ref.kind == scene_kind::LIGHT || ref.kind == scene_kind::CAMERA ) {

		scene_world_point ( ref, point );
		out [ 12 ] = point [ 0 ];
		out [ 13 ] = point [ 2 ];
		out [ 14 ] = -point [ 1 ];

	}

	return true;

}

bool models::spline_chain_points ( const base::list < float >& path, const float* lengths, int32_t joints, base::list < float >& out ) {

	int32_t count = path.count ( ) / 3;

	out.clear ( );

	if ( count < 2 || joints < 1 )
		return false;

	float at [ 3 ] = { path [ 0 ], path [ 1 ], path [ 2 ] };
	int32_t segment = 0;

	for ( int32_t k = 0; k < 3; k++ )
		out.push ( at [ k ] );

	for ( int32_t j = 1; j < joints; j++ ) {

		float reach = lengths [ j - 1 ];
		float next [ 3 ] = { at [ 0 ], at [ 1 ], at [ 2 ] };
		bool placed = false;

		while ( segment < count - 1 && !placed ) {

			const float* a = path.data ( ) + static_cast < size_t > ( segment ) * 3;
			const float* b = path.data ( ) + static_cast < size_t > ( segment + 1 ) * 3;
			float d [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
			float f [ 3 ] = { a [ 0 ] - at [ 0 ], a [ 1 ] - at [ 1 ], a [ 2 ] - at [ 2 ] };
			float qa = d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ];
			float qb = 2.0f * ( f [ 0 ] * d [ 0 ] + f [ 1 ] * d [ 1 ] + f [ 2 ] * d [ 2 ] );
			float qc = f [ 0 ] * f [ 0 ] + f [ 1 ] * f [ 1 ] + f [ 2 ] * f [ 2 ] - reach * reach;
			float inside = qb * qb - 4.0f * qa * qc;
			float t = qa > 1e-12f && inside >= 0.0f ? ( -qb + math::sqrt ( inside ) ) / ( 2.0f * qa ) : -1.0f;

			if ( t >= 0.0f && t <= 1.0f ) {

				for ( int32_t k = 0; k < 3; k++ )
					next [ k ] = a [ k ] + d [ k ] * t;

				placed = true;

			} else
				segment++;

		}

		if ( !placed ) {

			const float* a = path.data ( ) + static_cast < size_t > ( count - 2 ) * 3;
			const float* b = path.data ( ) + static_cast < size_t > ( count - 1 ) * 3;
			float d [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
			float from [ 3 ] = { at [ 0 ] - b [ 0 ], at [ 1 ] - b [ 1 ], at [ 2 ] - b [ 2 ] };
			float length = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

			if ( length < 1e-9f )
				return false;

			for ( float& value : d )
				value /= length;

			float along = from [ 0 ] * d [ 0 ] + from [ 1 ] * d [ 1 ] + from [ 2 ] * d [ 2 ];
			float apart = from [ 0 ] * from [ 0 ] + from [ 1 ] * from [ 1 ] + from [ 2 ] * from [ 2 ] - along * along;
			float t = along + math::sqrt ( base::max ( reach * reach - apart, 0.0f ) );

			for ( int32_t k = 0; k < 3; k++ )
				next [ k ] = b [ k ] + d [ k ] * base::max ( t, 0.0f );

		}

		for ( int32_t k = 0; k < 3; k++ ) {

			at [ k ] = next [ k ];
			out.push ( at [ k ] );

		}

	}

	return true;

}

bool models::editor::spline_target_path ( const wchar_t* name, base::list < float >& out ) {

	out.clear ( );

	scene_ref ref = name && *name ? scene_find ( name ) : scene_ref ( );
	base::list < float > source;
	scene_matrix same;

	if ( ref.kind != scene_kind::OBJECT || !generator_path ( ref.index, same, source ) )
		return false;

	for ( int32_t i = 0; i + 2 < source.count ( ); i += 3 ) {

		out.push ( source [ static_cast < size_t > ( i ) ] );
		out.push ( source [ static_cast < size_t > ( i + 2 ) ] );
		out.push ( -source [ static_cast < size_t > ( i + 1 ) ] );

	}

	return out.count ( ) >= 6;

}

void models::editor::apply_bone_constraints ( base::list < float >& world ) {

	int32_t count = model_mesh.bones.count ( );

	if ( model_bone_constraints.empty ( ) || world.count ( ) != count * 16 )
		return;

	base::list < float > base_pose = world;

	for ( int32_t b = 0; b < count; b++ ) {

		int32_t parent = model_mesh.bones [ static_cast < size_t > ( b ) ].parent;
		float* here = world.data ( ) + static_cast < size_t > ( b ) * 16;

		if ( parent >= 0 && parent < b ) {

			float inverse [ 16 ];
			float local [ 16 ];

			if ( invert_affine ( base_pose.data ( ) + static_cast < size_t > ( parent ) * 16, inverse ) ) {

				multiply_bone_matrix ( inverse, base_pose.data ( ) + static_cast < size_t > ( b ) * 16, local );
				multiply_bone_matrix ( world.data ( ) + static_cast < size_t > ( parent ) * 16, local, here );

			}

		}

		for ( const bone_constraint& constraint : model_bone_constraints ) {

			if ( !constraint.enabled || !base::same_text ( constraint.bone.get ( ), model_mesh.bones [ static_cast < size_t > ( b ) ].name.get ( ) ) )
				continue;

			float amount = base::clamp ( constraint.influence, 0.0f, 1.0f );
			float target [ 16 ];
			bool aimed = constraint_target_world ( constraint.target.get ( ), world, b, target );

			switch ( constraint.kind ) {

				case bone_constraint_kind::COPY_LOCATION:

					for ( int32_t k = 0; aimed && k < 3; k++ )
						here [ 12 + k ] += ( target [ 12 + k ] - here [ 12 + k ] ) * amount;

					break;

				case bone_constraint_kind::COPY_ROTATION: {

					if ( !aimed )
						break;

					float wanted [ 16 ];

					for ( int32_t k = 0; k < 16; k++ )
						wanted [ k ] = k >= 12 ? here [ k ] : target [ k ];

					blend_pose_matrix ( here, wanted, amount, here );

					break;

				}

				case bone_constraint_kind::LIMIT_ROTATION: {

					if ( constraint.axes ) {

						const float identity [ 16 ] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
						const float* parent_now = parent >= 0 ? world.data ( ) + static_cast < size_t > ( parent ) * 16 : identity;
						const float* parent_rest = parent >= 0 ? model_mesh.bones [ static_cast < size_t > ( parent ) ].world : identity;

						limit_rotation_axes ( here, parent_now, parent_rest, model_mesh.bones [ static_cast < size_t > ( b ) ].world, constraint.values, amount );

						break;

					}

					const float* held = parent >= 0 ? world.data ( ) + static_cast < size_t > ( parent ) * 16 : base_pose.data ( ) + static_cast < size_t > ( b ) * 16;
					float along [ 3 ] = { here [ 0 ], here [ 1 ], here [ 2 ] };
					float rest [ 3 ] = { held [ 0 ], held [ 1 ], held [ 2 ] };
					float pivot [ 3 ] = { here [ 12 ], here [ 13 ], here [ 14 ] };
					float la = math::sqrt ( along [ 0 ] * along [ 0 ] + along [ 1 ] * along [ 1 ] + along [ 2 ] * along [ 2 ] );
					float lr = math::sqrt ( rest [ 0 ] * rest [ 0 ] + rest [ 1 ] * rest [ 1 ] + rest [ 2 ] * rest [ 2 ] );

					if ( la < 1e-9f || lr < 1e-9f )
						break;

					float cosine = base::clamp ( ( along [ 0 ] * rest [ 0 ] + along [ 1 ] * rest [ 1 ] + along [ 2 ] * rest [ 2 ] ) / ( la * lr ), -1.0f, 1.0f );
					float angle = math::atan2 ( math::sqrt ( base::max ( 1.0f - cosine * cosine, 0.0f ) ), cosine );
					float widest = base::clamp ( constraint.values [ 0 ], 0.0f, 180.0f ) * 0.01745329252f;

					if ( angle > widest && angle > 1e-6f )
						turn_bone_frame ( here, pivot, along, rest, ( angle - widest ) / angle * amount );

					break;

				}

				case bone_constraint_kind::TRACK_TO:
				case bone_constraint_kind::DAMPED_TRACK:
				case bone_constraint_kind::STRETCH_TO: {

					if ( !aimed )
						break;

					float toward [ 3 ] = { target [ 12 ] - here [ 12 ], target [ 13 ] - here [ 13 ], target [ 14 ] - here [ 14 ] };
					float along [ 3 ] = { here [ 0 ], here [ 1 ], here [ 2 ] };
					float pivot [ 3 ] = { here [ 12 ], here [ 13 ], here [ 14 ] };

					turn_bone_frame ( here, pivot, along, toward, amount );

					if ( constraint.kind == bone_constraint_kind::TRACK_TO ) {

						float aim [ 3 ] = { here [ 0 ], here [ 1 ], here [ 2 ] };
						float aim_length = math::sqrt ( aim [ 0 ] * aim [ 0 ] + aim [ 1 ] * aim [ 1 ] + aim [ 2 ] * aim [ 2 ] );
						float side [ 3 ] = { here [ 4 ], here [ 5 ], here [ 6 ] };
						float level [ 3 ] = { 0.0f, 1.0f, 0.0f };

						if ( aim_length > 1e-9f ) {

							float lift = aim [ 1 ] / aim_length;

							for ( int32_t k = 0; k < 3; k++ )
								level [ k ] -= aim [ k ] / aim_length * lift;

							if ( level [ 0 ] * level [ 0 ] + level [ 1 ] * level [ 1 ] + level [ 2 ] * level [ 2 ] > 1e-6f )
								turn_bone_frame ( here, pivot, side, level, amount );

						}

					}

					if ( constraint.kind == bone_constraint_kind::STRETCH_TO && constraint.values [ 0 ] > 1e-6f ) {

						float reach = math::sqrt ( toward [ 0 ] * toward [ 0 ] + toward [ 1 ] * toward [ 1 ] + toward [ 2 ] * toward [ 2 ] );
						float stretch = 1.0f + ( reach / constraint.values [ 0 ] - 1.0f ) * amount;

						for ( int32_t k = 0; k < 3; k++ )
							here [ k ] *= stretch;

					}

					break;

				}

				case bone_constraint_kind::LIMIT_LOCATION: {

					float source [ 3 ] = { here [ 12 ], -here [ 14 ], here [ 13 ] };
					float limited [ 3 ] = { source [ 0 ], source [ 1 ], source [ 2 ] };

					for ( int32_t k = 0; k < 3; k++ )
						if ( constraint.values [ k ] < constraint.values [ 3 + k ] )
							limited [ k ] = base::clamp ( source [ k ], constraint.values [ k ], constraint.values [ 3 + k ] );

					for ( int32_t k = 0; k < 3; k++ )
						source [ k ] += ( limited [ k ] - source [ k ] ) * amount;

					here [ 12 ] = source [ 0 ];
					here [ 13 ] = source [ 2 ];
					here [ 14 ] = -source [ 1 ];

					break;

				}

				case bone_constraint_kind::CHILD_OF: {

					if ( !aimed )
						break;

					float followed [ 16 ];

					multiply_bone_matrix ( target, constraint.offset, followed );
					blend_pose_matrix ( here, followed, amount, here );

					break;

				}

				case bone_constraint_kind::IK: {

					int32_t lower = parent;
					int32_t upper = lower >= 0 ? model_mesh.bones [ static_cast < size_t > ( lower ) ].parent : -1;

					if ( !aimed || lower < 0 || upper < 0 )
						break;

					float* upper_m = world.data ( ) + static_cast < size_t > ( upper ) * 16;
					float* lower_m = world.data ( ) + static_cast < size_t > ( lower ) * 16;
					float a [ 3 ] = { upper_m [ 12 ], upper_m [ 13 ], upper_m [ 14 ] };
					float b0 [ 3 ] = { lower_m [ 12 ], lower_m [ 13 ], lower_m [ 14 ] };
					float c0 [ 3 ] = { here [ 12 ], here [ 13 ], here [ 14 ] };
					float goal [ 3 ];

					for ( int32_t k = 0; k < 3; k++ )
						goal [ k ] = c0 [ k ] + ( target [ 12 + k ] - c0 [ k ] ) * amount;

					auto length = [ ] ( const float* p, const float* q ) { return math::sqrt ( ( p [ 0 ] - q [ 0 ] ) * ( p [ 0 ] - q [ 0 ] ) + ( p [ 1 ] - q [ 1 ] ) * ( p [ 1 ] - q [ 1 ] ) + ( p [ 2 ] - q [ 2 ] ) * ( p [ 2 ] - q [ 2 ] ) ); };

					float l1 = length ( a, b0 );
					float l2 = length ( b0, c0 );
					float reach = base::clamp ( length ( a, goal ), math::abs ( l1 - l2 ) + 1e-4f, l1 + l2 - 1e-4f );

					if ( l1 < 1e-6f || l2 < 1e-6f )
						break;

					float dir [ 3 ] = { goal [ 0 ] - a [ 0 ], goal [ 1 ] - a [ 1 ], goal [ 2 ] - a [ 2 ] };
					float dir_length = math::sqrt ( dir [ 0 ] * dir [ 0 ] + dir [ 1 ] * dir [ 1 ] + dir [ 2 ] * dir [ 2 ] );

					if ( dir_length < 1e-6f )
						break;

					for ( float& value : dir )
						value /= dir_length;

					float bend [ 3 ] = { b0 [ 0 ] - a [ 0 ], b0 [ 1 ] - a [ 1 ], b0 [ 2 ] - a [ 2 ] };
					float pole [ 16 ];

					if ( constraint_target_world ( constraint.pole.get ( ), world, b, pole ) )
						for ( int32_t k = 0; k < 3; k++ )
							bend [ k ] = pole [ 12 + k ] - a [ k ];

					float projected = bend [ 0 ] * dir [ 0 ] + bend [ 1 ] * dir [ 1 ] + bend [ 2 ] * dir [ 2 ];

					for ( int32_t k = 0; k < 3; k++ )
						bend [ k ] -= dir [ k ] * projected;

					float bend_length = math::sqrt ( bend [ 0 ] * bend [ 0 ] + bend [ 1 ] * bend [ 1 ] + bend [ 2 ] * bend [ 2 ] );

					if ( bend_length < 1e-6f ) {

						float helper [ 3 ] = { math::abs ( dir [ 1 ] ) < 0.9f ? 0.0f : 1.0f, math::abs ( dir [ 1 ] ) < 0.9f ? 1.0f : 0.0f, 0.0f };

						bend [ 0 ] = helper [ 1 ] * dir [ 2 ] - helper [ 2 ] * dir [ 1 ];
						bend [ 1 ] = helper [ 2 ] * dir [ 0 ] - helper [ 0 ] * dir [ 2 ];
						bend [ 2 ] = helper [ 0 ] * dir [ 1 ] - helper [ 1 ] * dir [ 0 ];
						bend_length = math::sqrt ( bend [ 0 ] * bend [ 0 ] + bend [ 1 ] * bend [ 1 ] + bend [ 2 ] * bend [ 2 ] );

					}

					for ( float& value : bend )
						value /= bend_length;

					float x = ( l1 * l1 - l2 * l2 + reach * reach ) / ( 2.0f * reach );
					float h = math::sqrt ( base::max ( l1 * l1 - x * x, 0.0f ) );
					float elbow [ 3 ];
					float hand [ 3 ];

					for ( int32_t k = 0; k < 3; k++ ) {

						elbow [ k ] = a [ k ] + dir [ k ] * x + bend [ k ] * h;
						hand [ k ] = a [ k ] + dir [ k ] * reach;

					}

					float old_upper [ 3 ] = { b0 [ 0 ] - a [ 0 ], b0 [ 1 ] - a [ 1 ], b0 [ 2 ] - a [ 2 ] };
					float new_upper [ 3 ] = { elbow [ 0 ] - a [ 0 ], elbow [ 1 ] - a [ 1 ], elbow [ 2 ] - a [ 2 ] };

					turn_bone_frame ( upper_m, a, old_upper, new_upper, 1.0f );
					turn_bone_frame ( lower_m, a, old_upper, new_upper, 1.0f );
					turn_bone_frame ( here, a, old_upper, new_upper, 1.0f );

					float c1 [ 3 ] = { here [ 12 ], here [ 13 ], here [ 14 ] };
					float old_lower [ 3 ] = { c1 [ 0 ] - lower_m [ 12 ], c1 [ 1 ] - lower_m [ 13 ], c1 [ 2 ] - lower_m [ 14 ] };
					float new_lower [ 3 ] = { hand [ 0 ] - lower_m [ 12 ], hand [ 1 ] - lower_m [ 13 ], hand [ 2 ] - lower_m [ 14 ] };
					float knee [ 3 ] = { lower_m [ 12 ], lower_m [ 13 ], lower_m [ 14 ] };

					turn_bone_frame ( lower_m, knee, old_lower, new_lower, 1.0f );
					turn_bone_frame ( here, knee, old_lower, new_lower, 1.0f );

					break;

				}

				case bone_constraint_kind::SPLINE_IK: {

					int32_t chain [ spline_chain_limit ];
					float lengths [ spline_chain_limit ] = { };
					int32_t joints = 0;
					int32_t wanted = constraint.values [ 0 ] >= 1.0f ? static_cast < int32_t > ( constraint.values [ 0 ] ) : spline_chain_limit;
					base::list < float > path;
					base::list < float > placed;

					for ( int32_t walk = b; walk >= 0 && joints < wanted && joints < spline_chain_limit; walk = model_mesh.bones [ static_cast < size_t > ( walk ) ].parent )
						chain [ joints++ ] = walk;

					for ( int32_t i = 0; i < joints / 2; i++ ) {

						int32_t swap = chain [ i ];

						chain [ i ] = chain [ joints - 1 - i ];
						chain [ joints - 1 - i ] = swap;

					}

					if ( joints < 2 || !spline_target_path ( constraint.target.get ( ), path ) )
						break;

					for ( int32_t i = 0; i + 1 < joints; i++ ) {

						const float* p = world.data ( ) + static_cast < size_t > ( chain [ i ] ) * 16 + 12;
						const float* q = world.data ( ) + static_cast < size_t > ( chain [ i + 1 ] ) * 16 + 12;

						lengths [ i ] = math::sqrt ( ( p [ 0 ] - q [ 0 ] ) * ( p [ 0 ] - q [ 0 ] ) + ( p [ 1 ] - q [ 1 ] ) * ( p [ 1 ] - q [ 1 ] ) + ( p [ 2 ] - q [ 2 ] ) * ( p [ 2 ] - q [ 2 ] ) );

					}

					float stretch = 1.0f;

					if ( constraint.values [ 1 ] >= 0.5f ) {

						float chain_length = 0.0f;
						float curve_length = 0.0f;

						for ( int32_t i = 0; i + 1 < joints; i++ )
							chain_length += lengths [ i ];

						for ( int32_t p = 0; p + 5 < path.count ( ); p += 3 ) {

							float d [ 3 ] = { path [ static_cast < size_t > ( p + 3 ) ] - path [ static_cast < size_t > ( p ) ], path [ static_cast < size_t > ( p + 4 ) ] - path [ static_cast < size_t > ( p + 1 ) ], path [ static_cast < size_t > ( p + 5 ) ] - path [ static_cast < size_t > ( p + 2 ) ] };

							curve_length += math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

						}

						if ( chain_length > 1e-6f && curve_length > 1e-6f ) {

							stretch = curve_length / chain_length;

							for ( int32_t i = 0; i + 1 < joints; i++ )
								lengths [ i ] *= stretch;

						}

					}

					if ( !spline_chain_points ( path, lengths, joints, placed ) )
						break;

					float* root = world.data ( ) + static_cast < size_t > ( chain [ 0 ] ) * 16;
					float shift [ 3 ] = { ( placed [ 0 ] - root [ 12 ] ) * amount, ( placed [ 1 ] - root [ 13 ] ) * amount, ( placed [ 2 ] - root [ 14 ] ) * amount };

					for ( int32_t i = 0; i < joints; i++ )
						for ( int32_t k = 0; k < 3; k++ )
							world [ static_cast < size_t > ( chain [ i ] ) * 16 + 12 + k ] += shift [ k ];

					for ( int32_t i = 0; i + 1 < joints; i++ ) {

						const float* joint = world.data ( ) + static_cast < size_t > ( chain [ i ] ) * 16 + 12;
						const float* next = world.data ( ) + static_cast < size_t > ( chain [ i + 1 ] ) * 16 + 12;
						float pivot [ 3 ] = { joint [ 0 ], joint [ 1 ], joint [ 2 ] };
						float from [ 3 ] = { next [ 0 ] - pivot [ 0 ], next [ 1 ] - pivot [ 1 ], next [ 2 ] - pivot [ 2 ] };
						float to [ 3 ] = { placed [ static_cast < size_t > ( i + 1 ) * 3 ] - pivot [ 0 ], placed [ static_cast < size_t > ( i + 1 ) * 3 + 1 ] - pivot [ 1 ], placed [ static_cast < size_t > ( i + 1 ) * 3 + 2 ] - pivot [ 2 ] };

						for ( int32_t later = i; later < joints; later++ )
							turn_bone_frame ( world.data ( ) + static_cast < size_t > ( chain [ later ] ) * 16, pivot, from, to, amount );

						if ( stretch != 1.0f ) {

							float* next_joint = world.data ( ) + static_cast < size_t > ( chain [ i + 1 ] ) * 16 + 12;
							float apart [ 3 ] = { ( placed [ static_cast < size_t > ( i + 1 ) * 3 ] - next_joint [ 0 ] ) * amount, ( placed [ static_cast < size_t > ( i + 1 ) * 3 + 1 ] - next_joint [ 1 ] ) * amount, ( placed [ static_cast < size_t > ( i + 1 ) * 3 + 2 ] - next_joint [ 2 ] ) * amount };
							float* span = world.data ( ) + static_cast < size_t > ( chain [ i ] ) * 16;
							float grow = 1.0f + ( stretch - 1.0f ) * amount;

							for ( int32_t later = i + 1; later < joints; later++ )
								for ( int32_t k = 0; k < 3; k++ )
									world [ static_cast < size_t > ( chain [ later ] ) * 16 + 12 + k ] += apart [ k ];

							for ( int32_t k = 0; k < 3; k++ )
								span [ k ] *= grow;

						}

					}

					float twist_root = constraint.values [ 2 ];
					float twist_tip = constraint.values [ 3 ];

					for ( int32_t i = 0; ( twist_root != 0.0f || twist_tip != 0.0f ) && i < joints; i++ ) {

						float share = joints > 1 ? static_cast < float > ( i ) / static_cast < float > ( joints - 1 ) : 0.0f;

						roll_bone_frame ( world.data ( ) + static_cast < size_t > ( chain [ i ] ) * 16, ( twist_root + ( twist_tip - twist_root ) * share ) * amount );

					}

					break;

				}

			}

		}

	}

}

void models::editor::update_bone_constraints ( ) {

	if ( model_animating ( ) )
		return;

	if ( model_bone_constraints.empty ( ) || !model_open ) {

		if ( model_constrained ) {

			model_constrained = false;
			model_pose_world.clear ( );
			model_mesh_revision++;
			model_overlay_pick = -2;
			redraw ( 2 );

		}

		return;

	}

	if ( model_ik_active )
		return;

	uint64_t key = 0xCBF29CE484222325ull;
	int32_t numbers [ 3 ] = { model_scene_revision, model_constraint_revision, model_mesh.bones.count ( ) };

	hash_bytes ( key, numbers, sizeof ( numbers ) );
	hash_bytes ( key, &model_scene_time, sizeof ( model_scene_time ) );

	if ( model_constrained && key == model_constraint_key && model_pose_world.count ( ) == model_mesh.bones.count ( ) * 16 )
		return;

	base::list < float > posed;

	for ( const assets::model_bone& item : model_mesh.bones )
		for ( int32_t k = 0; k < 16; k++ )
			posed.push ( item.world [ k ] );

	apply_bone_constraints ( posed );
	model_pose_world = static_cast < base::list < float >&& > ( posed );
	model_constrained = true;
	model_constraint_key = key;
	model_refresh_display ( );
	assets::skin_vertices ( model_display, model_pose_world, model_skinned );
	model_skin_pending = true;
	model_overlay_pick = -2;
	redraw ( 2 );

}

bool models::editor::model_bone_constraint ( const wchar_t* op, const wchar_t* bone, const wchar_t* kind, const wchar_t* target, const wchar_t* pole, double influence, const wchar_t* values, int32_t index, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";

	if ( base::same_text ( verb, L"kinds" ) ) {

		note.add ( L"Bone constraints:" );

		for ( int32_t k = 0; k < bone_constraint_kind_count; k++ )
			note.add ( L"\n" ).add ( bone_constraint_names [ k ] ).add ( L": " ).add ( bone_constraint_about [ k ] );

		note.add ( L"\nTargets are other bones or scene items (empties, lights, cameras, objects)." );

		return true;

	}

	if ( base::same_text ( verb, L"list" ) ) {

		note.add ( L"Bone constraints: " ).number ( model_bone_constraints.count ( ) );

		for ( int32_t c = 0; c < model_bone_constraints.count ( ); c++ ) {

			const bone_constraint& item = model_bone_constraints [ static_cast < size_t > ( c ) ];

			note.add ( L"\n" ).number ( c ).add ( L" " ).add ( item.bone.get ( ) ).add ( L" " ).add ( bone_constraint_names [ static_cast < int32_t > ( item.kind ) ] );

			if ( !item.target.empty ( ) )
				note.add ( L" to " ).add ( item.target.get ( ) );

			if ( !item.pole.empty ( ) )
				note.add ( L", pole " ).add ( item.pole.get ( ) );

			note.add ( L", influence " ).fixed ( item.influence, 2 ).add ( item.enabled ? L"" : L", off" );

		}

		return true;

	}

	auto finish = [ & ] ( ) {

		model_constraint_revision++;
		update_bone_constraints ( );

		return true;

	};

	if ( base::same_text ( verb, L"clear" ) ) {

		for ( int32_t c = model_bone_constraints.count ( ) - 1; c >= 0; c-- )
			if ( !bone || !*bone || base::same_text ( model_bone_constraints [ static_cast < size_t > ( c ) ].bone.get ( ), bone ) )
				model_bone_constraints.remove_at ( static_cast < size_t > ( c ) );

		note.add ( L"Cleared bone constraints" );

		return finish ( );

	}

	if ( base::same_text ( verb, L"remove" ) || base::same_text ( verb, L"set" ) || base::same_text ( verb, L"enable" ) || base::same_text ( verb, L"disable" ) ) {

		if ( index < 0 || index >= model_bone_constraints.count ( ) ) {

			note.add ( L"Give the constraint's index from list." );

			return false;

		}

		bone_constraint& item = model_bone_constraints [ static_cast < size_t > ( index ) ];

		if ( base::same_text ( verb, L"remove" ) ) {

			model_bone_constraints.remove_at ( static_cast < size_t > ( index ) );
			note.add ( L"Removed constraint " ).number ( index );

			return finish ( );

		}

		if ( base::same_text ( verb, L"enable" ) || base::same_text ( verb, L"disable" ) ) {

			item.enabled = base::same_text ( verb, L"enable" );
			note.add ( item.enabled ? L"Turned on constraint " : L"Turned off constraint " ).number ( index );

			return finish ( );

		}

		if ( influence >= 0.0 )
			item.influence = static_cast < float > ( base::clamp ( influence, 0.0, 1.0 ) );

		if ( target && *target )
			item.target = base::text ( target );

		if ( pole )
			item.pole = base::text ( pole );

		if ( values && *values && item.kind == bone_constraint_kind::LIMIT_LOCATION )
			parse_floats ( values, item.values, 6 );

		if ( values && *values && item.kind == bone_constraint_kind::LIMIT_ROTATION ) {

			float numbers [ 6 ] = { };
			int32_t given = parse_floats ( values, numbers, 6 );

			if ( given != 1 && given != 6 ) {

				note.add ( L"Limit rotation takes one angle (a cone), or six: min x, max x, min y, max y, min z, max z in degrees." );

				return false;

			}

			item.axes = given == 6;

			for ( int32_t k = 0; k < 6; k++ )
				item.values [ k ] = k < given ? numbers [ k ] : 0.0f;

		}

		if ( values && *values && item.kind == bone_constraint_kind::SPLINE_IK )
			parse_floats ( values, item.values, 4 );

		note.add ( L"Changed constraint " ).number ( index );

		return finish ( );

	}

	if ( !base::same_text ( verb, L"add" ) ) {

		note.add ( L"Bone constraint ops: kinds, list, add, set, enable, disable, remove, clear." );

		return false;

	}

	int32_t owner = model_bone_index ( bone );
	int32_t found = find_bone_constraint_kind ( kind );

	if ( !model_open || owner < 0 ) {

		note.add ( L"Give a bone this model has." );

		return false;

	}

	if ( found < 0 ) {

		note.add ( L"Kinds: copy_location, copy_rotation, track_to, damped_track, stretch_to, limit_location, limit_rotation, child_of, ik, spline_ik." );

		return false;

	}

	if ( model_bone_constraints.count ( ) >= bone_constraint_limit ) {

		note.add ( L"Too many bone constraints." );

		return false;

	}

	bone_constraint made;
	float aim [ 16 ];
	base::list < float > rest;

	for ( const assets::model_bone& item : model_mesh.bones )
		for ( int32_t k = 0; k < 16; k++ )
			rest.push ( item.world [ k ] );

	made.bone = base::text ( model_mesh.bones [ static_cast < size_t > ( owner ) ].name.get ( ) );
	made.kind = static_cast < bone_constraint_kind > ( found );
	made.target = base::text ( target ? target : L"" );
	made.pole = base::text ( pole ? pole : L"" );
	made.influence = static_cast < float > ( influence >= 0.0 ? base::clamp ( influence, 0.0, 1.0 ) : 1.0 );

	bool needs_target = made.kind != bone_constraint_kind::LIMIT_LOCATION && made.kind != bone_constraint_kind::LIMIT_ROTATION;

	if ( made.kind == bone_constraint_kind::LIMIT_ROTATION ) {

		int32_t given = values ? parse_floats ( values, made.values, 6 ) : 0;

		if ( given != 1 && given != 6 ) {

			note.add ( L"Give the widest angle from the parent's direction in degrees, such as 45, or six numbers for each axis: min x, max x, min y, max y, min z, max z." );

			return false;

		}

		made.axes = given == 6;

		for ( int32_t k = given; k < 6; k++ )
			made.values [ k ] = 0.0f;

	}

	if ( made.kind == bone_constraint_kind::SPLINE_IK ) {

		base::list < float > path;

		if ( !spline_target_path ( made.target.get ( ), path ) ) {

			note.add ( L"Spline IK needs a curve object as its target; add one with Add > Curve." );

			return false;

		}

		if ( model_mesh.bones [ static_cast < size_t > ( owner ) ].parent < 0 ) {

			note.add ( L"Spline IK needs the bone to have at least one bone above it." );

			return false;

		}

		if ( values && *values )
			parse_floats ( values, made.values, 4 );

	}

	if ( needs_target && !constraint_target_world ( made.target.get ( ), rest, model_mesh.bones.count ( ), aim ) ) {

		note.add ( L"The target must be a bone or a scene item." );

		return false;

	}

	if ( made.kind == bone_constraint_kind::IK && ( model_mesh.bones [ static_cast < size_t > ( owner ) ].parent < 0 || model_mesh.bones [ static_cast < size_t > ( model_mesh.bones [ static_cast < size_t > ( owner ) ].parent ) ].parent < 0 ) ) {

		note.add ( L"IK needs the bone to have a parent and a grandparent to bend." );

		return false;

	}

	if ( made.kind == bone_constraint_kind::LIMIT_LOCATION && ( !values || parse_floats ( values, made.values, 6 ) < 6 ) ) {

		note.add ( L"Give the box as six numbers: min x y z, then max x y z." );

		return false;

	}

	const float* own = rest.data ( ) + static_cast < size_t > ( owner ) * 16;

	if ( made.kind == bone_constraint_kind::STRETCH_TO )
		made.values [ 0 ] = math::sqrt ( ( aim [ 12 ] - own [ 12 ] ) * ( aim [ 12 ] - own [ 12 ] ) + ( aim [ 13 ] - own [ 13 ] ) * ( aim [ 13 ] - own [ 13 ] ) + ( aim [ 14 ] - own [ 14 ] ) * ( aim [ 14 ] - own [ 14 ] ) );

	if ( made.kind == bone_constraint_kind::CHILD_OF ) {

		float inverse [ 16 ];

		if ( invert_affine ( aim, inverse ) )
			multiply_bone_matrix ( inverse, own, made.offset );

	}

	model_bone_constraints.push ( made );
	note.add ( L"Added " ).add ( bone_constraint_names [ found ] ).add ( L" on " ).add ( made.bone.get ( ) );

	if ( needs_target )
		note.add ( L" toward " ).add ( made.target.get ( ) );

	return finish ( );

}