#include "editor/tools/scene_anim_ops/scene_anim_ops.h"
#include "editor/tools/scene_anim/scene_anim.h"
#include "editor/tools/modifiers/modifiers.h"
#include "assets/expression/expression.h"
#include "assets/modifiers/basic/basic.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

int32_t models::scene_property_group ( const wchar_t* property, const wchar_t** out ) {

	if ( base::same_text ( property, L"location" ) ) {

		out [ 0 ] = L"x";
		out [ 1 ] = L"y";
		out [ 2 ] = L"z";

		return 3;

	}

	if ( base::same_text ( property, L"rotation" ) ) {

		out [ 0 ] = L"turn_x";
		out [ 1 ] = L"turn_y";
		out [ 2 ] = L"turn_z";

		return 3;

	}

	if ( base::same_text ( property, L"target" ) ) {

		out [ 0 ] = L"target_x";
		out [ 1 ] = L"target_y";
		out [ 2 ] = L"target_z";

		return 3;

	}

	if ( base::same_text ( property, L"color" ) ) {

		out [ 0 ] = L"red";
		out [ 1 ] = L"green";
		out [ 2 ] = L"blue";

		return 3;

	}

	out [ 0 ] = property;

	return 1;

}

int32_t models::scene_read_numbers ( const wchar_t* text, float* out, int32_t room ) {

	int32_t read = 0;

	for ( const wchar_t* at = text ? text : L""; *at && read < room; ) {

		wchar_t piece [ 48 ] = { };
		int32_t n = 0;
		double value = 0.0;

		while ( *at == L' ' || *at == L',' )
			at++;

		while ( *at && *at != L' ' && *at != L',' && n < 47 )
			piece [ n++ ] = *at++;

		if ( n && base::parse_real ( piece, value ) )
			out [ read++ ] = static_cast < float > ( value );
		else if ( n )
			break;

	}

	return read;

}

void models::scene_first_word ( const wchar_t* text, wchar_t* word, int32_t room, const wchar_t*& rest ) {

	const wchar_t* at = text ? text : L"";
	int32_t n = 0;

	while ( *at == L' ' )
		at++;

	while ( *at && *at != L' ' && n < room - 1 )
		word [ n++ ] = *at++;

	word [ n ] = 0;

	while ( *at == L' ' )
		at++;

	rest = at;

}

bool models::editor::model_scene_animate ( const wchar_t* op, const wchar_t* name, const wchar_t* property, const wchar_t* values, double number, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";
	scene_ref ref = scene_find ( name );
	const wchar_t* group [ 3 ] = { };
	int32_t members = property && *property ? scene_property_group ( property, group ) : 0;

	auto channel_of = [ & ] ( const wchar_t* member, bool make ) -> scene_channel* {

		for ( scene_channel& channel : model_channels )
			if ( base::same_text ( channel.owner.get ( ), scene_name_of ( ref ) ) && base::same_text ( channel.property.get ( ), member ) )
				return &channel;

		if ( !make )
			return nullptr;

		scene_channel& made = model_channels.emplace ( );

		made.owner = base::text ( scene_name_of ( ref ) );
		made.property = base::text ( member );

		return &made;

	};

	auto needs_property = [ & ] ( ) {

		if ( ref.kind == scene_kind::NONE ) {

			note.add ( L"Give a scene item name." );

			return false;

		}

		for ( int32_t m = 0; m < members; m++ )
			if ( !scene_property ( ref, group [ m ] ) ) {

				note.add ( L"Properties: x y z (or location), turn_x turn_y turn_z (rotation), scale, red green blue, roughness and shape:<name> on objects; target_x.. (target) and field on cameras; power, size, cone and color on lights." );

				return false;

			}

		if ( !members ) {

			note.add ( L"Give a property, like location or z." );

			return false;

		}

		return true;

	};

	if ( base::same_text ( verb, L"list" ) ) {

		note.add ( L"Scene animation: frames " ).number ( model_scene_start ).add ( L" to " ).number ( model_scene_end ).add ( L" at " ).fixed ( model_scene_fps, 0 ).add ( L" fps, now " ).fixed ( model_scene_time, 1 ).add ( model_scene_playing ? L", playing" : L"" );

		for ( const scene_channel& channel : model_channels ) {

			note.add ( L"\n" ).add ( channel.owner.get ( ) ).add ( L"." ).add ( channel.property.get ( ) );

			if ( !channel.driver.empty ( ) )
				note.add ( L" = " ).add ( channel.driver.get ( ) );
			else
				note.add ( L": " ).number ( channel.curve.keys.count ( ) ).add ( L" keys, " ).add ( assets::curve_extend_names [ static_cast < int32_t > ( channel.curve.extend ) ] );

			if ( !channel.action.empty ( ) )
				note.add ( L", action " ).add ( channel.action.get ( ) );

		}

		for ( const scene_constraint& constraint : model_constraints )
			note.add ( L"\n" ).add ( constraint.owner.get ( ) ).add ( L" " ).add ( constraint_kind_names [ static_cast < int32_t > ( constraint.kind ) ] ).add ( L" " ).add ( constraint.target.get ( ) ? constraint.target.get ( ) : L"" );

		for ( int32_t s = 0; s < model_strips.count ( ); s++ ) {

			const scene_strip& strip = model_strips [ static_cast < size_t > ( s ) ];

			note.add ( L"\nStrip " ).number ( s ).add ( L": " ).add ( strip.action.get ( ) ).add ( L" from " ).fixed ( strip.start, 1 ).add ( L", x" ).fixed ( strip.scale, 2 ).add ( L", " ).number ( strip.repeat ).add ( L" times" ).add ( strip.add ? L", added" : L"" );

		}

		for ( const scene_marker& marker : model_markers )
			note.add ( L"\nMarker " ).add ( marker.name.get ( ) ).add ( L" at " ).fixed ( marker.frame, 1 );

		return true;

	}

	if ( base::same_text ( verb, L"frame" ) ) {

		scene_evaluate ( static_cast < float > ( number ) );
		note.add ( L"Frame " ).fixed ( model_scene_time, 1 );

		return true;

	}

	if ( base::same_text ( verb, L"range" ) ) {

		float read [ 3 ] = { static_cast < float > ( model_scene_start ), static_cast < float > ( model_scene_end ), model_scene_fps };

		scene_read_numbers ( values, read, 3 );
		model_scene_start = static_cast < int32_t > ( read [ 0 ] );
		model_scene_end = base::max ( static_cast < int32_t > ( read [ 1 ] ), model_scene_start + 1 );
		model_scene_fps = base::clamp ( read [ 2 ], 1.0f, 240.0f );
		note.add ( L"Frames " ).number ( model_scene_start ).add ( L" to " ).number ( model_scene_end ).add ( L" at " ).fixed ( model_scene_fps, 0 ).add ( L" fps" );

		return true;

	}

	if ( base::same_text ( verb, L"play" ) || base::same_text ( verb, L"stop" ) ) {

		model_scene_playing = base::same_text ( verb, L"play" );
		model_scene_clock = 0.0;
		model_sound_stop ( );
		note.add ( model_scene_playing ? L"Playing the scene animation" : L"Stopped" );

		return true;

	}

	if ( base::same_text ( verb, L"clear" ) ) {

		model_channels.clear ( );
		model_constraints.clear ( );
		model_strips.clear ( );
		model_markers.clear ( );
		model_scene_playing = false;
		note.add ( L"Removed every key, driver, constraint, strip and marker." );

		return true;

	}

	if ( base::same_text ( verb, L"marker" ) || base::same_text ( verb, L"unmarker" ) ) {

		for ( int32_t m = 0; m < model_markers.count ( ); m++ )
			if ( base::same_text ( model_markers [ static_cast < size_t > ( m ) ].name.get ( ), name ? name : L"" ) ) {

				model_markers.remove_at ( static_cast < size_t > ( m ) );

				break;

			}

		if ( base::same_text ( verb, L"marker" ) ) {

			scene_marker& made = model_markers.emplace ( );

			made.name = base::text ( name && *name ? name : L"marker" );
			made.frame = number >= 0.0 ? static_cast < float > ( number ) : model_scene_time;

		}

		note.add ( base::same_text ( verb, L"marker" ) ? L"Marker set" : L"Marker removed" );

		return true;

	}

	if ( base::same_text ( verb, L"strip" ) ) {

		wchar_t action [ scene_word_room ];
		const wchar_t* rest = nullptr;
		float read [ 5 ] = { 0.0f, 1.0f, 1.0f, 1.0f, 0.0f };

		scene_first_word ( values, action, scene_word_room, rest );

		if ( !action [ 0 ] ) {

			note.add ( L"strip needs values: action start scale repeat influence add(0 or 1)." );

			return false;

		}

		scene_read_numbers ( rest, read, 5 );

		scene_strip& strip = model_strips.emplace ( );

		strip.action = base::text ( action );
		strip.start = read [ 0 ];
		strip.scale = base::max ( read [ 1 ], 0.01f );
		strip.repeat = base::max ( static_cast < int32_t > ( read [ 2 ] ), 1 );
		strip.influence = read [ 3 ];
		strip.add = read [ 4 ] > 0.5f;
		scene_evaluate ( model_scene_time );
		note.add ( L"Strip " ).number ( model_strips.count ( ) - 1 ).add ( L" plays " ).add ( action ).add ( L" from frame " ).fixed ( strip.start, 1 );

		return true;

	}

	if ( base::same_text ( verb, L"unstrip" ) ) {

		int32_t index = static_cast < int32_t > ( number );

		if ( index < 0 || index >= model_strips.count ( ) ) {

			note.add ( L"Give the strip number." );

			return false;

		}

		model_strips.remove_at ( static_cast < size_t > ( index ) );
		note.add ( L"Strip removed" );

		return true;

	}

	if ( base::same_text ( verb, L"constrain" ) ) {

		int32_t kind = -1;

		for ( int32_t k = 0; k < constraint_kind_count; k++ )
			if ( property && base::same_text ( property, constraint_kind_names [ k ] ) )
				kind = k;

		if ( ref.kind == scene_kind::NONE || kind < 0 ) {

			note.add ( L"Constraints:" );

			for ( int32_t k = 0; k < constraint_kind_count; k++ )
				note.add ( L"\n" ).add ( constraint_kind_names [ k ] ).add ( L": " ).add ( constraint_kind_abouts [ k ] );

			return ref.kind == scene_kind::NONE && ( !name || !*name );

		}

		wchar_t target [ 512 ];
		const wchar_t* rest = nullptr;

		scene_first_word ( values, target, 512, rest );

		scene_constraint& made = model_constraints.emplace ( );

		made.owner = base::text ( scene_name_of ( ref ) );
		made.kind = static_cast < constraint_kind > ( kind );
		made.target = base::text ( target );

		if ( made.kind == constraint_kind::LIMIT_LOCATION ) {

			made.target = base::text ( L"" );
			scene_read_numbers ( values, made.values, constraint_value_count );

		} else
			scene_read_numbers ( rest, made.values, constraint_value_count );

		scene_evaluate ( model_scene_time );
		note.add ( scene_name_of ( ref ) ).add ( L" now has " ).add ( constraint_kind_names [ kind ] ).add ( made.target.empty ( ) ? L"" : L" on " ).add ( made.target.get ( ) ? made.target.get ( ) : L"" );

		return true;

	}

	if ( base::same_text ( verb, L"unconstrain" ) ) {

		int32_t removed = 0;

		for ( int32_t c = model_constraints.count ( ) - 1; c >= 0; c-- ) {

			const scene_constraint& constraint = model_constraints [ static_cast < size_t > ( c ) ];

			if ( base::same_text ( constraint.owner.get ( ), name ? name : L"" ) && ( !property || !*property || base::same_text ( constraint_kind_names [ static_cast < int32_t > ( constraint.kind ) ], property ) ) ) {

				model_constraints.remove_at ( static_cast < size_t > ( c ) );
				removed++;

			}

		}

		note.add ( L"Removed " ).number ( removed ).add ( removed == 1 ? L" constraint" : L" constraints" );

		return removed > 0;

	}

	if ( base::same_text ( verb, L"shape_add" ) ) {

		if ( ref.kind != scene_kind::OBJECT || !property || !*property ) {

			note.add ( L"shape_add needs an object and a shape name; values give another object with the same vertices, or inflate N, squash N or twist N." );

			return false;

		}

		scene_object& item = model_objects [ static_cast < size_t > ( ref.index ) ];
		wchar_t how [ scene_word_room ];
		const wchar_t* rest = nullptr;
		scene_shape made;

		scene_first_word ( values, how, scene_word_room, rest );
		made.name = base::text ( property );
		made.positions = scene_geometry ( item )->positions;

		float amount = 0.0f;
		int32_t count = made.positions.count ( ) / 3;

		scene_read_numbers ( rest, &amount, 1 );

		if ( base::same_text ( how, L"inflate" ) || base::same_text ( how, L"squash" ) || base::same_text ( how, L"twist" ) ) {

			assets::mod_mesh base_mesh;

			geometry_mesh ( *scene_geometry ( item ), base_mesh );

			if ( base_mesh.normals.count ( ) != base_mesh.positions.count ( ) )
				assets::mesh_normals ( base_mesh );

			float low = 1e30f;
			float high = -1e30f;

			for ( int32_t v = 0; v < count; v++ ) {

				low = base::min ( low, made.positions [ static_cast < size_t > ( v * 3 + 2 ) ] );
				high = base::max ( high, made.positions [ static_cast < size_t > ( v * 3 + 2 ) ] );

			}

			for ( int32_t v = 0; v < count; v++ ) {

				float* p = made.positions.data ( ) + v * 3;

				if ( base::same_text ( how, L"inflate" ) )
					for ( int32_t k = 0; k < 3 && base_mesh.normals.count ( ) == base_mesh.positions.count ( ); k++ )
						p [ k ] += base_mesh.normals [ static_cast < size_t > ( v * 3 + k ) ] * amount;
				else if ( base::same_text ( how, L"squash" ) )
					p [ 2 ] = low + ( p [ 2 ] - low ) * amount;
				else {

					float share = high > low ? ( p [ 2 ] - low ) / ( high - low ) : 0.0f;
					float angle = amount * share * 0.0174532925f;
					float c = math::cos ( angle );
					float s = math::sin ( angle );
					float x = p [ 0 ] * c - p [ 1 ] * s;
					float y = p [ 0 ] * s + p [ 1 ] * c;

					p [ 0 ] = x;
					p [ 1 ] = y;

				}

			}

		} else {

			scene_ref source = scene_find ( how );

			if ( source.kind != scene_kind::OBJECT || scene_geometry ( model_objects [ static_cast < size_t > ( source.index ) ] )->positions.count ( ) != made.positions.count ( ) ) {

				note.add ( L"The source object must have the same number of vertices. Or use inflate N, squash N or twist N." );

				return false;

			}

			made.positions = scene_geometry ( model_objects [ static_cast < size_t > ( source.index ) ] )->positions;

		}

		for ( int32_t s = item.shapes.count ( ) - 1; s >= 0; s-- )
			if ( base::same_text ( item.shapes [ static_cast < size_t > ( s ) ].name.get ( ), property ) )
				item.shapes.remove_at ( static_cast < size_t > ( s ) );

		item.shapes.push ( made );
		model_scene_revision++;
		note.add ( item.name.get ( ) ).add ( L" has shape key " ).add ( property ).add ( L"; animate it with key " ).add ( item.name.get ( ) ).add ( L" shape:" ).add ( property );

		return true;

	}

	if ( base::same_text ( verb, L"action" ) ) {

		int32_t moved = 0;

		for ( scene_channel& channel : model_channels )
			if ( base::same_text ( channel.owner.get ( ), name ? name : L"" ) && ( !members || base::same_text ( channel.property.get ( ), group [ 0 ] ) ) ) {

				channel.action = base::text ( values ? values : L"" );
				moved++;

			}

		scene_evaluate ( model_scene_time );
		note.add ( L"Moved " ).number ( moved ).add ( L" channels into action " ).add ( values ? values : L"" ).add ( L"; place it with strip" );

		return moved > 0;

	}

	if ( base::same_text ( verb, L"movekeys" ) || base::same_text ( verb, L"deletekeys" ) ) {

		if ( model_graph_keys.empty ( ) || model_timeline_pick < 0 || model_timeline_pick >= model_channels.count ( ) ) {

			note.add ( L"Pick keys first with selectkeys, or Ctrl+drag a box in the graph editor." );

			return false;

		}

		if ( base::same_text ( verb, L"deletekeys" ) ) {

			int32_t removed = graph_delete_keys ( );

			note.add ( L"Removed " ).number ( removed ).add ( removed == 1 ? L" key" : L" keys" );

			return removed > 0;

		}

		float shift [ 2 ] = { };

		if ( scene_read_numbers ( values, shift, 2 ) < 1 ) {

			note.add ( L"Give frames and an optional value change, like 5 0.5." );

			return false;

		}

		graph_keys_begin_drag ( );
		graph_keys_drag ( shift [ 0 ], shift [ 1 ] );
		model_graph_drag_start.clear ( );
		scene_evaluate ( model_scene_time );
		note.add ( L"Moved " ).number ( model_graph_keys.count ( ) ).add ( model_graph_keys.count ( ) == 1 ? L" key" : L" keys" );

		return true;

	}

	if ( !needs_property ( ) )
		return false;

	if ( base::same_text ( verb, L"selectkeys" ) ) {

		scene_channel* channel = channel_of ( group [ 0 ], false );
		float box [ 4 ] = { -1e30f, 1e30f, -1e30f, 1e30f };

		if ( !channel ) {

			note.add ( L"That property has no keys." );

			return false;

		}

		scene_read_numbers ( values, box, 4 );

		int32_t got = graph_box_keys ( static_cast < int32_t > ( channel - model_channels.data ( ) ), box [ 0 ], box [ 1 ], box [ 2 ], box [ 3 ], number > 0.0 );

		note.add ( L"Picked " ).number ( got ).add ( got == 1 ? L" key of " : L" keys of " ).add ( channel->owner.get ( ) ).add ( L"." ).add ( channel->property.get ( ) );

		return true;

	}

	if ( base::same_text ( verb, L"key" ) || base::same_text ( verb, L"unkey" ) ) {

		float read [ 2 ] = { model_scene_time, 0.0f };
		int32_t given = scene_read_numbers ( values, read, 2 );
		wchar_t shape_word [ 32 ] = { };
		int32_t shape = static_cast < int32_t > ( assets::curve_shape::smooth );

		if ( !given && number >= 0.0 ) {

			read [ 0 ] = static_cast < float > ( number );
			given = 1;

		}

		for ( const wchar_t* at = values ? values : L""; *at; at++ )
			if ( ( *at >= L'a' && *at <= L'z' ) && ( at == values || at [ -1 ] == L' ' ) ) {

				int32_t n = 0;

				while ( at [ n ] && at [ n ] != L' ' && n < 31 ) {

					shape_word [ n ] = at [ n ];
					n++;

				}

				break;

			}

		for ( int32_t k = 0; shape_word [ 0 ] && k < assets::curve_shape_count; k++ )
			if ( base::same_text ( shape_word, assets::curve_shape_names [ k ] ) )
				shape = k;

		int32_t done = 0;

		for ( int32_t m = 0; m < members; m++ ) {

			float* value = scene_property ( ref, group [ m ] );
			scene_channel* channel = channel_of ( group [ m ], base::same_text ( verb, L"key" ) );

			if ( !channel )
				continue;

			if ( base::same_text ( verb, L"unkey" ) ) {

				done += assets::curve_remove_key ( channel->curve, read [ 0 ] ) ? 1 : 0;

				continue;

			}

			assets::curve_set_key ( channel->curve, read [ 0 ], given >= 2 && members == 1 ? read [ 1 ] : *value, static_cast < assets::curve_shape > ( shape ) );
			done++;

		}

		for ( int32_t c = model_channels.count ( ) - 1; c >= 0; c-- )
			if ( model_channels [ static_cast < size_t > ( c ) ].curve.keys.empty ( ) && model_channels [ static_cast < size_t > ( c ) ].driver.empty ( ) )
				model_channels.remove_at ( static_cast < size_t > ( c ) );

		scene_evaluate ( model_scene_time );
		note.add ( base::same_text ( verb, L"key" ) ? L"Keyed " : L"Removed keys from " ).number ( done ).add ( done == 1 ? L" channel" : L" channels" ).add ( L" of " ).add ( scene_name_of ( ref ) ).add ( L" at frame " ).fixed ( read [ 0 ], 1 );

		return done > 0;

	}

	if ( base::same_text ( verb, L"interpolate" ) || base::same_text ( verb, L"extend" ) || base::same_text ( verb, L"noise" ) || base::same_text ( verb, L"driver" ) || base::same_text ( verb, L"mute" ) || base::same_text ( verb, L"unmute" ) || base::same_text ( verb, L"handles" ) ) {

		int32_t done = 0;

		for ( int32_t m = 0; m < members; m++ ) {

			scene_channel* channel = channel_of ( group [ m ], base::same_text ( verb, L"driver" ) );

			if ( !channel )
				continue;

			if ( base::same_text ( verb, L"interpolate" ) ) {

				int32_t shape = assets::parse_curve_name ( values, assets::curve_shape_names, assets::curve_shape_count );

				if ( shape < 0 ) {

					note.add ( L"Interpolations: constant, linear, smooth, ease_in, ease_out, bounce." );

					return false;

				}

				for ( assets::curve_key& key : channel->curve.keys )
					if ( number < 0.0 || math::abs ( key.frame - static_cast < float > ( number ) ) < 1e-3f )
						key.shape = static_cast < assets::curve_shape > ( shape );

			} else if ( base::same_text ( verb, L"extend" ) ) {

				int32_t extend = assets::parse_curve_name ( values, assets::curve_extend_names, assets::curve_extend_count );

				if ( extend < 0 ) {

					note.add ( L"Extrapolation: hold, cycle, cycle_offset, linear." );

					return false;

				}

				channel->curve.extend = static_cast < assets::curve_extend > ( extend );

			} else if ( base::same_text ( verb, L"handles" ) ) {

				bool reset = values && base::contains_folded ( values, L"auto" );
				float read [ 2 ] = { 0.0f, 0.0f };
				int32_t given = reset ? 0 : scene_read_numbers ( values, read, 2 );
				int32_t touched = 0;

				if ( !reset && given < 1 ) {

					note.add ( L"Give the in and out slopes in units per frame, like 0.5 0.5, or auto to let the curve set them." );

					return false;

				}

				if ( given == 1 )
					read [ 1 ] = read [ 0 ];

				for ( assets::curve_key& key : channel->curve.keys ) {

					if ( number >= 0.0 && math::abs ( key.frame - static_cast < float > ( number ) ) >= 1e-3f )
						continue;

					key.free_handles = !reset;

					if ( !reset ) {

						key.in_slope = read [ 0 ];
						key.out_slope = read [ 1 ];

					}

					touched++;

				}

				assets::curve_slopes ( channel->curve );

				if ( !touched ) {

					note.add ( L"No key at that frame." );

					return false;

				}

			} else if ( base::same_text ( verb, L"noise" ) ) {

				float read [ 2 ] = { 0.0f, channel->curve.noise_scale };

				scene_read_numbers ( values, read, 2 );
				channel->curve.noise_amount = read [ 0 ];
				channel->curve.noise_scale = base::max ( read [ 1 ], 0.01f );

			} else if ( base::same_text ( verb, L"driver" ) ) {

				double test = 0.0;
				base::text problem;

				if ( values && *values && !assets::evaluate_expression ( values, scene_driver_lookup, this, test, problem ) ) {

					note.add ( L"The driver does not work: " ).add ( problem.get ( ) ).add ( L". Use numbers, + - * / ^, frame, time, Item.property, and sin, cos, abs, min, max, clamp, lerp, noise." );

					return false;

				}

				channel->driver = base::text ( values ? values : L"" );

			} else
				channel->muted = base::same_text ( verb, L"mute" );

			done++;

		}

		for ( int32_t c = model_channels.count ( ) - 1; c >= 0; c-- )
			if ( model_channels [ static_cast < size_t > ( c ) ].curve.keys.empty ( ) && model_channels [ static_cast < size_t > ( c ) ].driver.empty ( ) )
				model_channels.remove_at ( static_cast < size_t > ( c ) );

		scene_evaluate ( model_scene_time );
		note.add ( verb ).add ( L" set on " ).number ( done ).add ( done == 1 ? L" channel" : L" channels" );

		return done > 0;

	}

	note.add ( L"Scene animation ops: list, key, unkey, interpolate, handles, extend, noise, driver, mute, unmute, constrain, unconstrain, shape_add, action, strip, unstrip, marker, unmarker, selectkeys, movekeys, deletekeys, frame, range, play, stop, clear." );

	return false;

}