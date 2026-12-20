#include "editor/tools/key_select/key_select.h"
#include "editor/tools/selection/selection.h"
#include "base/math/math.h"

float models::clamp_key_shift ( const assets::anim_curve& curve, const base::list < int32_t >& picked, const base::list < float >& start, float frames ) {

	float least = -1e30f;
	float most = 1e30f;
	int32_t count = curve.keys.count ( );
	base::list < uint8_t > chosen;

	chosen.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t k : picked )
		if ( k >= 0 && k < count )
			chosen [ static_cast < size_t > ( k ) ] = 1;

	for ( int32_t p = 0; p < picked.count ( ); p++ ) {

		int32_t k = picked [ static_cast < size_t > ( p ) ];

		if ( k < 0 || k >= count || static_cast < size_t > ( p ) * 2 + 1 >= static_cast < size_t > ( start.count ( ) ) )
			continue;

		float from = start [ static_cast < size_t > ( p ) * 2 ];

		for ( int32_t before = k - 1; before >= 0; before-- )
			if ( !chosen [ static_cast < size_t > ( before ) ] ) {

				least = base::max ( least, curve.keys [ static_cast < size_t > ( before ) ].frame + 1.0f - from );

				break;

			}

		for ( int32_t after = k + 1; after < count; after++ )
			if ( !chosen [ static_cast < size_t > ( after ) ] ) {

				most = base::min ( most, curve.keys [ static_cast < size_t > ( after ) ].frame - 1.0f - from );

				break;

			}

	}

	return least > most ? 0.0f : base::clamp ( frames, least, most );

}

bool models::editor::graph_key_picked ( int32_t key ) const {

	for ( int32_t k : model_graph_keys )
		if ( k == key )
			return true;

	return false;

}

int32_t models::editor::graph_box_keys ( int32_t channel, float frame_low, float frame_high, float value_low, float value_high, bool add ) {

	if ( channel < 0 || channel >= model_channels.count ( ) )
		return 0;

	if ( channel != model_timeline_pick || !add )
		model_graph_keys.clear ( );

	model_timeline_pick = channel;

	const assets::anim_curve& curve = model_channels [ static_cast < size_t > ( channel ) ].curve;
	float f0 = base::min ( frame_low, frame_high );
	float f1 = base::max ( frame_low, frame_high );
	float v0 = base::min ( value_low, value_high );
	float v1 = base::max ( value_low, value_high );

	for ( int32_t k = 0; k < curve.keys.count ( ); k++ ) {

		const assets::curve_key& key = curve.keys [ static_cast < size_t > ( k ) ];

		if ( key.frame >= f0 && key.frame <= f1 && key.value >= v0 && key.value <= v1 )
			model_graph_keys.push ( k );

	}

	sort_unique ( model_graph_keys );
	model_timeline_key = model_graph_keys.empty ( ) ? -1 : model_graph_keys [ 0 ];
	redraw ( 2 );

	return model_graph_keys.count ( );

}

bool models::editor::graph_keys_begin_drag ( ) {

	model_graph_drag_start.clear ( );

	if ( model_timeline_pick < 0 || model_timeline_pick >= model_channels.count ( ) || model_graph_keys.empty ( ) )
		return false;

	const assets::anim_curve& curve = model_channels [ static_cast < size_t > ( model_timeline_pick ) ].curve;

	for ( int32_t k : model_graph_keys ) {

		bool valid = k >= 0 && k < curve.keys.count ( );

		model_graph_drag_start.push ( valid ? curve.keys [ static_cast < size_t > ( k ) ].frame : 0.0f );
		model_graph_drag_start.push ( valid ? curve.keys [ static_cast < size_t > ( k ) ].value : 0.0f );

	}

	return true;

}

void models::editor::graph_keys_drag ( float frames, float value ) {

	if ( model_timeline_pick < 0 || model_timeline_pick >= model_channels.count ( ) || model_graph_drag_start.count ( ) != model_graph_keys.count ( ) * 2 )
		return;

	assets::anim_curve& curve = model_channels [ static_cast < size_t > ( model_timeline_pick ) ].curve;
	float shift = clamp_key_shift ( curve, model_graph_keys, model_graph_drag_start, math::round ( frames ) );

	for ( int32_t p = 0; p < model_graph_keys.count ( ); p++ ) {

		int32_t k = model_graph_keys [ static_cast < size_t > ( p ) ];

		if ( k < 0 || k >= curve.keys.count ( ) )
			continue;

		curve.keys [ static_cast < size_t > ( k ) ].frame = model_graph_drag_start [ static_cast < size_t > ( p ) * 2 ] + shift;
		curve.keys [ static_cast < size_t > ( k ) ].value = model_graph_drag_start [ static_cast < size_t > ( p ) * 2 + 1 ] + value;

	}

	assets::curve_slopes ( curve );
	redraw ( 2 );

}

int32_t models::editor::graph_delete_keys ( ) {

	if ( model_timeline_pick < 0 || model_timeline_pick >= model_channels.count ( ) || model_graph_keys.empty ( ) )
		return 0;

	scene_channel& channel = model_channels [ static_cast < size_t > ( model_timeline_pick ) ];
	int32_t removed = 0;

	sort_unique ( model_graph_keys );

	for ( int32_t p = model_graph_keys.count ( ) - 1; p >= 0; p-- ) {

		int32_t k = model_graph_keys [ static_cast < size_t > ( p ) ];

		if ( k < 0 || k >= channel.curve.keys.count ( ) )
			continue;

		channel.curve.keys.remove_at ( static_cast < size_t > ( k ) );
		removed++;

	}

	model_graph_keys.clear ( );
	model_timeline_key = -1;
	assets::curve_slopes ( channel.curve );

	if ( channel.curve.keys.empty ( ) && channel.driver.empty ( ) ) {

		model_channels.remove_at ( static_cast < size_t > ( model_timeline_pick ) );
		model_timeline_pick = -1;

	}

	scene_evaluate ( model_scene_time );

	return removed;

}