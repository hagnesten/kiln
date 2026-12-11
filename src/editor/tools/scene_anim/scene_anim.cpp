#include "editor/tools/scene_anim/scene_anim.h"
#include "editor/tools/scene_nodes/scene_nodes.h"
#include "assets/expression/expression.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

const wchar_t* const models::constraint_kind_names [ constraint_kind_count ] = { L"copy_location", L"copy_rotation", L"copy_scale", L"track_to", L"follow_path", L"limit_location", L"floor", L"damped_track" };

const wchar_t* const models::constraint_kind_abouts [ constraint_kind_count ] = {
	L"Stays where the target is, plus an offset of values x y z",
	L"Turns the same way as the target",
	L"Takes the target's scale",
	L"Points at the target: cameras and lights aim their target, objects turn their x axis toward it",
	L"Travels along a path through the targets (a comma list of empties or objects): values start frame, frames, follow (1 turns along the path), offset 0 to 1",
	L"Keeps the position inside min and max on each axis: values x min, x max, y min, y max, z min, z max",
	L"Never goes below the target's height plus values[0]",
	L"Like track_to but keeps its own roll"
};

void models::scene_aim_turn ( const float* from, const float* to, float* turn ) {

	float d [ 3 ] = { to [ 0 ] - from [ 0 ], to [ 1 ] - from [ 1 ], to [ 2 ] - from [ 2 ] };
	float flat = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] );

	turn [ 1 ] = -math::atan2 ( d [ 2 ], flat ) * 57.2957795f;
	turn [ 2 ] = math::atan2 ( d [ 1 ], d [ 0 ] ) * 57.2957795f;

}

bool models::scene_driver_lookup ( void* context, const wchar_t* name, double& value ) {

	editor* owner = static_cast < editor* > ( context );

	if ( base::same_text ( name, L"frame" ) ) {

		value = owner->model_scene_time;

		return true;

	}

	if ( base::same_text ( name, L"time" ) ) {

		value = owner->model_scene_time / base::max ( owner->model_scene_fps, 1.0f );

		return true;

	}

	wchar_t item [ 128 ] = { };
	int32_t n = 0;
	const wchar_t* at = name;

	while ( *at && *at != L'.' && n < 127 )
		item [ n++ ] = *at++;

	if ( *at != L'.' )
		return false;

	float* found = owner->scene_property ( owner->scene_find ( item ), at + 1 );

	if ( !found )
		return false;

	value = *found;

	return true;

}

float* models::editor::scene_property ( scene_ref ref, const wchar_t* name ) {

	if ( ref.kind == scene_kind::NONE || ref.index < 0 || !name )
		return nullptr;

	const wchar_t* axes [ 3 ] = { L"x", L"y", L"z" };
	const wchar_t* turns [ 3 ] = { L"turn_x", L"turn_y", L"turn_z" };
	const wchar_t* targets [ 3 ] = { L"target_x", L"target_y", L"target_z" };
	const wchar_t* colors [ 3 ] = { L"red", L"green", L"blue" };

	if ( ref.kind == scene_kind::OBJECT || ref.kind == scene_kind::EMPTY ) {

		bool object = ref.kind == scene_kind::OBJECT;
		float* position = object ? model_objects [ static_cast < size_t > ( ref.index ) ].position : model_empties [ static_cast < size_t > ( ref.index ) ].position;
		float* turn = object ? model_objects [ static_cast < size_t > ( ref.index ) ].turn : model_empties [ static_cast < size_t > ( ref.index ) ].turn;

		for ( int32_t k = 0; k < 3; k++ ) {

			if ( base::same_text ( name, axes [ k ] ) )
				return position + k;

			if ( base::same_text ( name, turns [ k ] ) )
				return turn + k;

			if ( object && base::same_text ( name, colors [ k ] ) )
				return model_objects [ static_cast < size_t > ( ref.index ) ].color + k;

		}

		if ( base::same_text ( name, L"scale" ) )
			return object ? &model_objects [ static_cast < size_t > ( ref.index ) ].scale : &model_empties [ static_cast < size_t > ( ref.index ) ].scale;

		if ( object && base::same_text ( name, L"roughness" ) )
			return &model_objects [ static_cast < size_t > ( ref.index ) ].roughness;

		if ( object && base::starts_with ( name, base::text_length ( name ), L"shape:" ) )
			for ( scene_shape& shape : model_objects [ static_cast < size_t > ( ref.index ) ].shapes )
				if ( base::same_text ( shape.name.get ( ), name + 6 ) )
					return &shape.weight;

		return nullptr;

	}

	if ( ref.kind == scene_kind::CAMERA ) {

		scene_camera& camera = model_cameras [ static_cast < size_t > ( ref.index ) ];

		for ( int32_t k = 0; k < 3; k++ ) {

			if ( base::same_text ( name, axes [ k ] ) )
				return camera.eye + k;

			if ( base::same_text ( name, targets [ k ] ) )
				return camera.target + k;

		}

		return base::same_text ( name, L"field" ) ? &camera.field : nullptr;

	}

	scene_light& light = model_lights [ static_cast < size_t > ( ref.index ) ];

	for ( int32_t k = 0; k < 3; k++ ) {

		if ( base::same_text ( name, axes [ k ] ) )
			return light.position + k;

		if ( base::same_text ( name, targets [ k ] ) )
			return light.target + k;

		if ( base::same_text ( name, colors [ k ] ) )
			return light.color + k;

	}

	if ( base::same_text ( name, L"power" ) )
		return &light.power;

	if ( base::same_text ( name, L"size" ) )
		return &light.size;

	if ( base::same_text ( name, L"cone" ) )
		return &light.cone;

	return nullptr;

}

void models::editor::scene_world_point ( scene_ref ref, float* out ) {

	scene_matrix world;
	float local [ 3 ] = { };

	out [ 0 ] = out [ 1 ] = out [ 2 ] = 0.0f;

	if ( ref.kind == scene_kind::NONE )
		return;

	scene_world ( ref, world );

	if ( ref.kind == scene_kind::CAMERA ) {

		for ( int32_t k = 0; k < 3; k++ )
			local [ k ] = model_cameras [ static_cast < size_t > ( ref.index ) ].eye [ k ];

	} else if ( ref.kind == scene_kind::LIGHT ) {

		for ( int32_t k = 0; k < 3; k++ )
			local [ k ] = model_lights [ static_cast < size_t > ( ref.index ) ].position [ k ];

	}

	matrix_point ( world, local, out );

}

bool models::editor::scene_animated ( ) const {

	if ( !model_channels.empty ( ) || !model_constraints.empty ( ) )
		return true;

	for ( const scene_object& object : model_objects )
		if ( object.generator.kind == generator_kind::OCEAN )
			return true;

	return false;

}

void models::editor::scene_constrain ( const scene_constraint& constraint, float frame ) {

	scene_ref owner = scene_find ( constraint.owner.get ( ) );
	scene_links* links = scene_links_of ( owner );

	if ( !links || !constraint.enabled )
		return;

	float* position = scene_property ( owner, L"x" );
	float influence = base::clamp ( constraint.influence, 0.0f, 1.0f );
	scene_matrix parent_world;
	scene_matrix parent_inverse;
	scene_ref parent = links->parent.empty ( ) ? scene_ref ( ) : scene_find ( links->parent.get ( ) );
	bool has_parent = parent.kind != scene_kind::NONE;

	if ( has_parent ) {

		scene_world ( parent, parent_world );
		has_parent = matrix_invert ( parent_world, parent_inverse );

	}

	auto to_local = [ & ] ( const float* world, float* local ) {

		if ( has_parent )
			matrix_point ( parent_inverse, world, local );
		else
			for ( int32_t k = 0; k < 3; k++ )
				local [ k ] = world [ k ];

	};

	auto move_to = [ & ] ( const float* world ) {

		float local [ 3 ];

		to_local ( world, local );

		for ( int32_t k = 0; position && k < 3; k++ )
			position [ k ] += ( local [ k ] - position [ k ] ) * influence;

	};

	float here [ 3 ];

	scene_world_point ( owner, here );

	if ( constraint.kind == constraint_kind::FOLLOW_PATH ) {

		float points [ scene_path_point_limit ] [ 3 ];
		int32_t count = 0;

		for ( const wchar_t* at = constraint.target.get ( ) ? constraint.target.get ( ) : L""; *at && count < scene_path_point_limit; ) {

			wchar_t item [ 128 ] = { };
			int32_t n = 0;

			while ( *at == L' ' || *at == L',' )
				at++;

			while ( *at && *at != L',' && n < 127 )
				item [ n++ ] = *at++;

			while ( n > 0 && item [ n - 1 ] == L' ' )
				item [ --n ] = 0;

			scene_ref stop = scene_find ( item );

			if ( stop.kind != scene_kind::NONE )
				scene_world_point ( stop, points [ count++ ] );

		}

		if ( count < 2 )
			return;

		float frames = constraint.values [ 1 ] > 0.0f ? constraint.values [ 1 ] : 100.0f;
		float share = base::clamp ( ( frame - constraint.values [ 0 ] ) / frames + constraint.values [ 3 ], 0.0f, 1.0f );

		auto sample = [ & ] ( float s, float* out ) {

			float place = s * static_cast < float > ( count - 1 );
			int32_t i = base::clamp ( static_cast < int32_t > ( place ), 0, count - 2 );
			float t = place - static_cast < float > ( i );
			const float* p0 = points [ base::max ( i - 1, 0 ) ];
			const float* p1 = points [ i ];
			const float* p2 = points [ i + 1 ];
			const float* p3 = points [ base::min ( i + 2, count - 1 ) ];
			float t2 = t * t;
			float t3 = t2 * t;

			for ( int32_t k = 0; k < 3; k++ )
				out [ k ] = 0.5f * ( 2.0f * p1 [ k ] + ( -p0 [ k ] + p2 [ k ] ) * t + ( 2.0f * p0 [ k ] - 5.0f * p1 [ k ] + 4.0f * p2 [ k ] - p3 [ k ] ) * t2 + ( -p0 [ k ] + 3.0f * p1 [ k ] - 3.0f * p2 [ k ] + p3 [ k ] ) * t3 );

		};

		float point [ 3 ];

		sample ( share, point );
		move_to ( point );

		float* turn = scene_property ( owner, L"turn_x" );

		if ( constraint.values [ 2 ] > 0.5f && turn ) {

			float ahead [ 3 ];
			float behind [ 3 ];
			float aim [ 3 ] = { turn [ 0 ], turn [ 1 ], turn [ 2 ] };

			sample ( base::min ( share + 0.01f, 1.0f ), ahead );
			sample ( base::max ( share - 0.01f, 0.0f ), behind );
			scene_aim_turn ( behind, ahead, aim );
			turn [ 1 ] += ( aim [ 1 ] - turn [ 1 ] ) * influence;
			turn [ 2 ] += ( aim [ 2 ] - turn [ 2 ] ) * influence;

		}

		return;

	}

	if ( constraint.kind == constraint_kind::LIMIT_LOCATION ) {

		for ( int32_t k = 0; position && k < 3; k++ ) {

			float low = constraint.values [ k * 2 ];
			float high = constraint.values [ k * 2 + 1 ];

			if ( low < high )
				position [ k ] += ( base::clamp ( position [ k ], low, high ) - position [ k ] ) * influence;

		}

		return;

	}

	scene_ref target = scene_find ( constraint.target.get ( ) );

	if ( target.kind == scene_kind::NONE )
		return;

	float there [ 3 ];

	scene_world_point ( target, there );

	switch ( constraint.kind ) {

		case constraint_kind::COPY_LOCATION: {

			float aim [ 3 ] = { there [ 0 ] + constraint.values [ 0 ], there [ 1 ] + constraint.values [ 1 ], there [ 2 ] + constraint.values [ 2 ] };

			move_to ( aim );

			break;

		}

		case constraint_kind::COPY_ROTATION: {

			float* turn = scene_property ( owner, L"turn_x" );
			float* source = scene_property ( target, L"turn_x" );

			for ( int32_t k = 0; turn && source && k < 3; k++ )
				turn [ k ] += ( source [ k ] - turn [ k ] ) * influence;

			break;

		}

		case constraint_kind::COPY_SCALE: {

			float* size = scene_property ( owner, L"scale" );
			float* source = scene_property ( target, L"scale" );

			if ( size && source )
				*size += ( *source - *size ) * influence;

			break;

		}

		case constraint_kind::FLOOR: {

			float floor = there [ 2 ] + constraint.values [ 0 ];

			if ( here [ 2 ] < floor ) {

				float aim [ 3 ] = { here [ 0 ], here [ 1 ], floor };

				move_to ( aim );

			}

			break;

		}

		default: {

			if ( owner.kind == scene_kind::CAMERA || owner.kind == scene_kind::LIGHT ) {

				float* aim = scene_property ( owner, L"target_x" );
				float local [ 3 ];

				to_local ( there, local );

				for ( int32_t k = 0; aim && k < 3; k++ )
					aim [ k ] += ( local [ k ] - aim [ k ] ) * influence;

				break;

			}

			float* turn = scene_property ( owner, L"turn_x" );
			float wanted [ 3 ] = { turn ? turn [ 0 ] : 0.0f, 0.0f, 0.0f };

			if ( !turn )
				break;

			scene_aim_turn ( here, there, wanted );

			if ( constraint.kind == constraint_kind::TRACK_TO )
				wanted [ 0 ] = 0.0f;

			for ( int32_t k = 0; k < 3; k++ ) {

				float change = wanted [ k ] - turn [ k ];

				while ( change > 180.0f )
					change -= 360.0f;

				while ( change < -180.0f )
					change += 360.0f;

				turn [ k ] += change * influence;

			}

			break;

		}

	}

}

void models::editor::scene_evaluate ( float frame ) {

	model_scene_time = frame;

	auto in_strip = [ & ] ( const base::text& action ) {

		if ( action.empty ( ) )
			return false;

		for ( const scene_strip& strip : model_strips )
			if ( !strip.muted && base::same_text ( strip.action.get ( ), action.get ( ) ) )
				return true;

		return false;

	};

	for ( scene_channel& channel : model_channels ) {

		if ( channel.muted || !channel.driver.empty ( ) || channel.curve.keys.empty ( ) || in_strip ( channel.action ) )
			continue;

		float* value = scene_property ( scene_find ( channel.owner.get ( ) ), channel.property.get ( ) );

		if ( value )
			*value = assets::curve_value ( channel.curve, frame );

	}

	for ( const scene_strip& strip : model_strips ) {

		if ( strip.muted )
			continue;

		float first = 1e30f;
		float last = -1e30f;

		for ( const scene_channel& channel : model_channels )
			if ( base::same_text ( channel.action.get ( ) ? channel.action.get ( ) : L"", strip.action.get ( ) ? strip.action.get ( ) : L"" ) && !channel.curve.keys.empty ( ) ) {

				first = base::min ( first, channel.curve.keys [ 0 ].frame );
				last = base::max ( last, channel.curve.keys.back ( ).frame );

			}

		if ( first > last )
			continue;

		float length = base::max ( last - first, 1.0f );
		float scale = base::max ( strip.scale, 0.01f );
		float into = ( frame - strip.start ) / scale;

		if ( into < 0.0f || into > length * static_cast < float > ( base::max ( strip.repeat, 1 ) ) )
			continue;

		float local = first + ( into >= length * static_cast < float > ( base::max ( strip.repeat, 1 ) ) ? length : into - math::floor ( into / length ) * length );

		for ( const scene_channel& channel : model_channels ) {

			if ( channel.muted || !base::same_text ( channel.action.get ( ) ? channel.action.get ( ) : L"", strip.action.get ( ) ? strip.action.get ( ) : L"" ) || channel.curve.keys.empty ( ) )
				continue;

			float* value = scene_property ( scene_find ( channel.owner.get ( ) ), channel.property.get ( ) );

			if ( !value )
				continue;

			float sampled = assets::curve_value ( channel.curve, local );

			*value = strip.add ? *value + sampled * strip.influence : *value + ( sampled - *value ) * base::clamp ( strip.influence, 0.0f, 1.0f );

		}

	}

	for ( scene_channel& channel : model_channels ) {

		if ( channel.muted || channel.driver.empty ( ) )
			continue;

		float* value = scene_property ( scene_find ( channel.owner.get ( ) ), channel.property.get ( ) );
		double result = 0.0;
		base::text problem;

		if ( value && assets::evaluate_expression ( channel.driver.get ( ), scene_driver_lookup, this, result, problem ) )
			*value = static_cast < float > ( result );

	}

	for ( const scene_constraint& constraint : model_constraints )
		scene_constrain ( constraint, frame );

	model_scene_revision++;
	redraw ( 2 );

}

void models::editor::advance_scene_animation ( ) {

	if ( !model_scene_playing || ( !scene_animated ( ) && !model_sound.loaded ) ) {

		model_scene_clock = 0.0;

		return;

	}

	double elapsed = model_scene_clock > 0.0 ? base::min ( clock - model_scene_clock, 0.25 ) : 0.0;
	float span = static_cast < float > ( base::max ( model_scene_end - model_scene_start, 1 ) );
	float next = model_scene_time + static_cast < float > ( elapsed ) * model_scene_fps;

	model_scene_clock = clock;

	if ( next > static_cast < float > ( model_scene_end ) )
		next -= span;

	scene_evaluate ( base::max ( next, static_cast < float > ( model_scene_start ) ) );
	model_sound_sync ( );

}