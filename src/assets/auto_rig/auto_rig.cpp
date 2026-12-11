#include "assets/auto_rig/auto_rig.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/sort/sort.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

int32_t assets::rig_add ( rig_plan& plan, const wchar_t* name, int32_t parent, float x, float y, float z ) {

	rig_joint& joint = plan.joints.emplace ( );

	joint.name = base::text ( name );
	joint.parent = parent;
	joint.position [ 0 ] = x;
	joint.position [ 1 ] = y;
	joint.position [ 2 ] = z;

	return plan.joints.count ( ) - 1;

}

int32_t assets::rig_find ( const rig_plan& plan, const wchar_t* name ) {

	for ( int32_t i = 0; i < plan.joints.count ( ); i++ )
		if ( base::same_text ( plan.joints [ static_cast < size_t > ( i ) ].name.get ( ), name ) )
			return i;

	return -1;

}

void assets::rig_bounds ( const base::list < float >& points, float* low, float* high ) {

	for ( int32_t k = 0; k < 3; k++ ) {

		low [ k ] = 1e30f;
		high [ k ] = -1e30f;

	}

	for ( int32_t i = 0; i + 2 < points.count ( ); i += 3 )
		for ( int32_t k = 0; k < 3; k++ ) {

			low [ k ] = base::min ( low [ k ], points [ static_cast < size_t > ( i + k ) ] );
			high [ k ] = base::max ( high [ k ], points [ static_cast < size_t > ( i + k ) ] );

		}

}

bool assets::rig_guess_body ( const base::list < float >& points, rig_body& body ) {

	float low [ 3 ];
	float high [ 3 ];

	if ( points.count ( ) < 9 )
		return false;

	rig_bounds ( points, low, high );

	float tall = high [ 2 ] - low [ 2 ];
	float long_side = base::max ( high [ 0 ] - low [ 0 ], high [ 1 ] - low [ 1 ] );

	body = long_side > tall * 1.15f && high [ 0 ] - low [ 0 ] >= ( high [ 1 ] - low [ 1 ] ) * 0.9f ? rig_body::QUADRUPED : rig_body::BIPED;

	return true;

}

int32_t assets::rig_clusters ( const base::list < float >& points, float z0, float z1, int32_t axis, float gap, float* first_low, float* first_high, float center, float* middle_low, float* middle_high ) {

	base::list < float > values;

	for ( int32_t i = 0; i + 2 < points.count ( ); i += 3 )
		if ( points [ static_cast < size_t > ( i + 2 ) ] >= z0 && points [ static_cast < size_t > ( i + 2 ) ] < z1 )
			values.push ( points [ static_cast < size_t > ( i + axis ) ] );

	if ( values.empty ( ) )
		return 0;

	base::sort ( values.data ( ), values.count ( ), [ ] ( float a, float b ) { return a < b; } );


	int32_t clusters = 1;
	float start = values [ 0 ];
	float best = 1e30f;

	if ( first_low )
		*first_low = values [ 0 ];

	for ( int32_t i = 1; i <= values.count ( ); i++ ) {

		bool split = i == values.count ( ) || values [ static_cast < size_t > ( i ) ] - values [ static_cast < size_t > ( i - 1 ) ] > gap;

		if ( !split )
			continue;

		float end = values [ static_cast < size_t > ( i - 1 ) ];

		if ( clusters == 1 && first_high )
			*first_high = end;

		float distance = center < start ? start - center : ( center > end ? center - end : 0.0f );

		if ( middle_low && distance < best ) {

			best = distance;
			*middle_low = start;
			*middle_high = end;

		}

		if ( i < values.count ( ) ) {

			clusters++;
			start = values [ static_cast < size_t > ( i ) ];

		}

	}

	return clusters;

}

bool assets::plan_biped ( const base::list < float >& points, rig_plan& plan ) {

	float low [ 3 ];
	float high [ 3 ];

	plan = rig_plan ( );
	plan.body = rig_body::BIPED;

	if ( points.count ( ) < 9 )
		return false;

	rig_bounds ( points, low, high );

	float h = high [ 2 ] - low [ 2 ];

	if ( h <= 1e-4f )
		return false;

	float cx = ( low [ 0 ] + high [ 0 ] ) * 0.5f;
	float cy = ( low [ 1 ] + high [ 1 ] ) * 0.5f;
	float gap = h * 0.03f;
	float crotch = low [ 2 ] + h * 0.47f;
	bool legs_seen = false;

	for ( int32_t s = 1; s < rig_slices; s++ ) {

		float z0 = low [ 2 ] + h * static_cast < float > ( s ) / static_cast < float > ( rig_slices );
		float z1 = z0 + h / static_cast < float > ( rig_slices );

		if ( z0 > low [ 2 ] + h * 0.65f )
			break;

		int32_t count = rig_clusters ( points, z0, z1, 1, gap, nullptr, nullptr, cy, nullptr, nullptr );

		if ( count >= 2 )
			legs_seen = true;
		else if ( count == 1 && legs_seen ) {

			crotch = z0;

			break;

		}

	}

	float torso_low = cy - h * 0.1f;
	float torso_high = cy + h * 0.1f;

	rig_clusters ( points, low [ 2 ] + h * 0.6f, low [ 2 ] + h * 0.64f, 1, gap, nullptr, nullptr, cy, &torso_low, &torso_high );

	float half = base::max ( ( torso_high - torso_low ) * 0.5f, h * 0.06f );
	float hand_l [ 3 ] = { cx, cy + half * 3.0f, low [ 2 ] + h * 0.6f };
	float hand_r [ 3 ] = { cx, cy - half * 3.0f, low [ 2 ] + h * 0.6f };
	float most = -1e30f;
	float least = 1e30f;

	for ( int32_t i = 0; i + 2 < points.count ( ); i += 3 ) {

		const float* p = points.data ( ) + i;

		if ( p [ 2 ] < crotch + h * 0.05f )
			continue;

		if ( p [ 1 ] > most ) {

			most = p [ 1 ];
			hand_l [ 0 ] = p [ 0 ];
			hand_l [ 1 ] = p [ 1 ];
			hand_l [ 2 ] = p [ 2 ];

		}

		if ( p [ 1 ] < least ) {

			least = p [ 1 ];
			hand_r [ 0 ] = p [ 0 ];
			hand_r [ 1 ] = p [ 1 ];
			hand_r [ 2 ] = p [ 2 ];

		}

	}

	float shoulder_z = low [ 2 ] + h * 0.81f;
	float chest_z = low [ 2 ] + h * 0.72f;
	float neck_z = low [ 2 ] + h * 0.86f;
	float head_z = low [ 2 ] + h * 0.9f;
	float pelvis_z = crotch + h * 0.04f;
	float spine_z = pelvis_z + ( chest_z - pelvis_z ) * 0.5f;

	plan.height = h;
	plan.crotch = crotch;

	int32_t pelvis = rig_add ( plan, L"pelvis", -1, cx, cy, pelvis_z );
	int32_t spine = rig_add ( plan, L"spine_01", pelvis, cx, cy, spine_z );
	int32_t chest = rig_add ( plan, L"spine_02", spine, cx, cy, chest_z );
	int32_t neck = rig_add ( plan, L"neck", chest, cx, cy, neck_z );
	int32_t head = rig_add ( plan, L"head", neck, cx, cy, head_z );

	rig_add ( plan, L"head_end", head, cx, cy, high [ 2 ] );
	plan.joints.back ( ).deform = false;

	for ( int32_t side = 0; side < 2; side++ ) {

		float sign = side == 0 ? 1.0f : -1.0f;
		const float* hand = side == 0 ? hand_l : hand_r;
		const wchar_t* tag = side == 0 ? L"_l" : L"_r";
		base::writer name;
		float shoulder [ 3 ] = { cx, cy + sign * half * 1.05f, shoulder_z };
		float wrist [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			wrist [ k ] = hand [ k ] + ( shoulder [ k ] - hand [ k ] ) * 0.1f;

		name.add ( L"clavicle" ).add ( tag );
		int32_t clavicle = rig_add ( plan, name.text ( ), chest, cx, cy + sign * half * 0.3f, shoulder_z - h * 0.01f );

		name.clear ( );
		name.add ( L"upperarm" ).add ( tag );
		int32_t upper = rig_add ( plan, name.text ( ), clavicle, shoulder [ 0 ], shoulder [ 1 ], shoulder [ 2 ] );

		name.clear ( );
		name.add ( L"lowerarm" ).add ( tag );
		int32_t lower = rig_add ( plan, name.text ( ), upper, ( shoulder [ 0 ] + wrist [ 0 ] ) * 0.5f - h * 0.01f, ( shoulder [ 1 ] + wrist [ 1 ] ) * 0.5f, ( shoulder [ 2 ] + wrist [ 2 ] ) * 0.5f );

		name.clear ( );
		name.add ( L"hand" ).add ( tag );
		int32_t hand_bone = rig_add ( plan, name.text ( ), lower, wrist [ 0 ], wrist [ 1 ], wrist [ 2 ] );

		name.clear ( );
		name.add ( L"hand_end" ).add ( tag );
		rig_add ( plan, name.text ( ), hand_bone, hand [ 0 ], hand [ 1 ], hand [ 2 ] );
		plan.joints.back ( ).deform = false;

		rig_limb& arm = plan.limbs.emplace ( );

		arm.end = plan.joints [ static_cast < size_t > ( hand_bone ) ].name;
		name.clear ( );
		name.add ( L"pole_elbow" ).add ( tag );
		arm.pole_name = base::text ( name.text ( ) );

		for ( int32_t k = 0; k < 3; k++ )
			arm.pole [ k ] = plan.joints [ static_cast < size_t > ( lower ) ].position [ k ];

		arm.pole [ 0 ] -= h * 0.3f;

		float leg_low = sign > 0.0f ? cy : low [ 1 ];
		float leg_high = sign > 0.0f ? high [ 1 ] : cy;
		float foot [ 3 ] = { 0.0f, 0.0f, low [ 2 ] };
		float ahead = -1e30f;
		int32_t counted = 0;

		for ( int32_t i = 0; i + 2 < points.count ( ); i += 3 ) {

			const float* p = points.data ( ) + i;

			if ( p [ 2 ] > low [ 2 ] + h * 0.06f || p [ 1 ] < leg_low || p [ 1 ] > leg_high )
				continue;

			foot [ 0 ] += p [ 0 ];
			foot [ 1 ] += p [ 1 ];
			ahead = base::max ( ahead, p [ 0 ] );
			counted++;

		}

		if ( counted ) {

			foot [ 0 ] /= static_cast < float > ( counted );
			foot [ 1 ] /= static_cast < float > ( counted );

		} else {

			foot [ 0 ] = cx;
			foot [ 1 ] = cy + sign * half * 0.6f;
			ahead = cx + h * 0.08f;

		}

		float hip [ 3 ] = { cx, foot [ 1 ] * 0.7f + ( cy + sign * half * 0.55f ) * 0.3f, crotch - h * 0.01f };
		float ankle [ 3 ] = { foot [ 0 ] - h * 0.02f, foot [ 1 ], low [ 2 ] + h * 0.05f };

		name.clear ( );
		name.add ( L"thigh" ).add ( tag );
		int32_t thigh = rig_add ( plan, name.text ( ), pelvis, hip [ 0 ], hip [ 1 ], hip [ 2 ] );

		name.clear ( );
		name.add ( L"calf" ).add ( tag );
		int32_t calf = rig_add ( plan, name.text ( ), thigh, ( hip [ 0 ] + ankle [ 0 ] ) * 0.5f + h * 0.01f, ( hip [ 1 ] + ankle [ 1 ] ) * 0.5f, ( hip [ 2 ] + ankle [ 2 ] ) * 0.5f );

		name.clear ( );
		name.add ( L"foot" ).add ( tag );
		int32_t foot_bone = rig_add ( plan, name.text ( ), calf, ankle [ 0 ], ankle [ 1 ], ankle [ 2 ] );

		name.clear ( );
		name.add ( L"toe" ).add ( tag );
		rig_add ( plan, name.text ( ), foot_bone, base::max ( ahead, ankle [ 0 ] + h * 0.05f ), ankle [ 1 ], low [ 2 ] + h * 0.01f );

		rig_limb& leg = plan.limbs.emplace ( );

		leg.end = plan.joints [ static_cast < size_t > ( foot_bone ) ].name;
		name.clear ( );
		name.add ( L"pole_knee" ).add ( tag );
		leg.pole_name = base::text ( name.text ( ) );

		for ( int32_t k = 0; k < 3; k++ )
			leg.pole [ k ] = plan.joints [ static_cast < size_t > ( calf ) ].position [ k ];

		leg.pole [ 0 ] += h * 0.3f;

	}

	return true;

}

bool assets::plan_quadruped ( const base::list < float >& points, rig_plan& plan ) {

	float low [ 3 ];
	float high [ 3 ];

	plan = rig_plan ( );
	plan.body = rig_body::QUADRUPED;

	if ( points.count ( ) < 9 )
		return false;

	rig_bounds ( points, low, high );

	float h = high [ 2 ] - low [ 2 ];
	float length = high [ 0 ] - low [ 0 ];

	if ( h <= 1e-4f || length <= 1e-4f )
		return false;

	float cy = ( low [ 1 ] + high [ 1 ] ) * 0.5f;
	float front_top = -1e30f;
	float back_top = -1e30f;

	for ( int32_t i = 0; i + 2 < points.count ( ); i += 3 ) {

		const float* p = points.data ( ) + i;

		if ( p [ 0 ] > high [ 0 ] - length * 0.2f )
			front_top = base::max ( front_top, p [ 2 ] );

		if ( p [ 0 ] < low [ 0 ] + length * 0.2f )
			back_top = base::max ( back_top, p [ 2 ] );

	}

	float face = front_top >= back_top ? 1.0f : -1.0f;
	float head_x = face > 0.0f ? high [ 0 ] : low [ 0 ];
	float tail_x = face > 0.0f ? low [ 0 ] : high [ 0 ];
	float feet [ 4 ] [ 3 ] = { };
	int32_t counts [ 4 ] = { };
	float mid_x = ( low [ 0 ] + high [ 0 ] ) * 0.5f;

	for ( int32_t i = 0; i + 2 < points.count ( ); i += 3 ) {

		const float* p = points.data ( ) + i;

		if ( p [ 2 ] > low [ 2 ] + h * 0.08f )
			continue;

		int32_t slot = ( ( p [ 0 ] - mid_x ) * face > 0.0f ? 0 : 2 ) + ( p [ 1 ] > cy ? 0 : 1 );

		for ( int32_t k = 0; k < 3; k++ )
			feet [ slot ] [ k ] += p [ k ];

		counts [ slot ]++;

	}

	for ( int32_t f = 0; f < 4; f++ ) {

		if ( counts [ f ] ) {

			for ( int32_t k = 0; k < 3; k++ )
				feet [ f ] [ k ] /= static_cast < float > ( counts [ f ] );

		} else {

			feet [ f ] [ 0 ] = mid_x + face * length * ( f < 2 ? 0.3f : -0.3f );
			feet [ f ] [ 1 ] = cy + ( f % 2 == 0 ? 1.0f : -1.0f ) * ( high [ 1 ] - low [ 1 ] ) * 0.3f;
			feet [ f ] [ 2 ] = low [ 2 ];

		}

	}

	float body_z = low [ 2 ] + h * 0.62f;
	float hips_x = ( feet [ 2 ] [ 0 ] + feet [ 3 ] [ 0 ] ) * 0.5f;
	float shoulders_x = ( feet [ 0 ] [ 0 ] + feet [ 1 ] [ 0 ] ) * 0.5f;

	plan.height = h;
	plan.crotch = body_z;

	int32_t pelvis = rig_add ( plan, L"pelvis", -1, hips_x, cy, body_z );
	int32_t spine = rig_add ( plan, L"spine_01", pelvis, hips_x + ( shoulders_x - hips_x ) * 0.35f, cy, body_z + h * 0.02f );
	int32_t chest = rig_add ( plan, L"spine_02", spine, hips_x + ( shoulders_x - hips_x ) * 0.7f, cy, body_z + h * 0.03f );
	int32_t withers = rig_add ( plan, L"spine_03", chest, shoulders_x, cy, body_z + h * 0.04f );
	int32_t neck = rig_add ( plan, L"neck", withers, shoulders_x + ( head_x - shoulders_x ) * 0.45f, cy, body_z + ( front_top - body_z ) * 0.5f );
	int32_t head = rig_add ( plan, L"head", neck, shoulders_x + ( head_x - shoulders_x ) * 0.8f, cy, front_top - h * 0.08f );

	rig_add ( plan, L"head_end", head, head_x, cy, front_top - h * 0.1f );
	plan.joints.back ( ).deform = false;

	int32_t tail = rig_add ( plan, L"tail_01", pelvis, hips_x + ( tail_x - hips_x ) * 0.4f, cy, body_z + h * 0.02f );
	int32_t tail_mid = rig_add ( plan, L"tail_02", tail, hips_x + ( tail_x - hips_x ) * 0.75f, cy, body_z );

	rig_add ( plan, L"tail_end", tail_mid, tail_x, cy, body_z - h * 0.05f );
	plan.joints.back ( ).deform = false;

	const wchar_t* prefixes [ 4 ] = { L"front", L"front", L"back", L"back" };
	const wchar_t* sides [ 4 ] = { L"_l", L"_r", L"_l", L"_r" };

	for ( int32_t f = 0; f < 4; f++ ) {

		const float* foot = feet [ f ];
		bool front = f < 2;
		int32_t anchor = front ? withers : pelvis;
		float top [ 3 ] = { foot [ 0 ], foot [ 1 ] * 0.8f + cy * 0.2f, body_z - h * 0.05f };
		float knee [ 3 ] = { foot [ 0 ] + face * h * ( front ? -0.02f : 0.04f ), foot [ 1 ], low [ 2 ] + ( body_z - low [ 2 ] ) * 0.5f };
		float ankle [ 3 ] = { foot [ 0 ], foot [ 1 ], low [ 2 ] + h * 0.08f };
		base::writer name;

		name.add ( prefixes [ f ] ).add ( L"_upper" ).add ( sides [ f ] );
		int32_t upper = rig_add ( plan, name.text ( ), anchor, top [ 0 ], top [ 1 ], top [ 2 ] );

		name.clear ( );
		name.add ( prefixes [ f ] ).add ( L"_lower" ).add ( sides [ f ] );
		int32_t lower = rig_add ( plan, name.text ( ), upper, knee [ 0 ], knee [ 1 ], knee [ 2 ] );

		name.clear ( );
		name.add ( prefixes [ f ] ).add ( L"_paw" ).add ( sides [ f ] );
		int32_t paw = rig_add ( plan, name.text ( ), lower, ankle [ 0 ], ankle [ 1 ], ankle [ 2 ] );

		name.clear ( );
		name.add ( prefixes [ f ] ).add ( L"_paw_end" ).add ( sides [ f ] );
		rig_add ( plan, name.text ( ), paw, foot [ 0 ] + face * h * 0.05f, foot [ 1 ], low [ 2 ] );
		plan.joints.back ( ).deform = false;

		rig_limb& leg = plan.limbs.emplace ( );

		leg.end = plan.joints [ static_cast < size_t > ( paw ) ].name;
		name.clear ( );
		name.add ( L"pole_" ).add ( prefixes [ f ] ).add ( sides [ f ] );
		leg.pole_name = base::text ( name.text ( ) );

		for ( int32_t k = 0; k < 3; k++ )
			leg.pole [ k ] = knee [ k ];

		leg.pole [ 0 ] += face * h * ( front ? -0.4f : 0.4f );

	}

	return true;

}