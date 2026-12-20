#include "editor/tools/scene_nodes/scene_nodes.h"
#include "editor/tools/scene/scene.h"
#include "editor/tools/physmesh/physmesh.h"
#include "assets/mesh_import/mesh_import.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const wchar_t* const models::scene_kind_names [ 5 ] = { L"none", L"object", L"camera", L"light", L"empty" };

void models::matrix_local ( const float* position, const float* turn, float scale, scene_matrix& out ) {

	for ( int32_t c = 0; c < 3; c++ ) {

		float axis [ 3 ] = { c == 0 ? 1.0f : 0.0f, c == 1 ? 1.0f : 0.0f, c == 2 ? 1.0f : 0.0f };
		float turned [ 3 ] = { };

		turn_scene_point ( turn, axis, turned );

		for ( int32_t r = 0; r < 3; r++ )
			out.m [ r * 4 + c ] = turned [ r ] * scale;

	}

	for ( int32_t r = 0; r < 3; r++ )
		out.m [ r * 4 + 3 ] = position [ r ];

}

void models::matrix_multiply ( const scene_matrix& outer, const scene_matrix& inner, scene_matrix& out ) {

	scene_matrix made;

	for ( int32_t r = 0; r < 3; r++ ) {

		for ( int32_t c = 0; c < 4; c++ ) {

			float sum = c == 3 ? outer.m [ r * 4 + 3 ] : 0.0f;

			for ( int32_t k = 0; k < 3; k++ )
				sum += outer.m [ r * 4 + k ] * inner.m [ k * 4 + c ];

			made.m [ r * 4 + c ] = sum;

		}

	}

	out = made;

}

void models::matrix_point ( const scene_matrix& matrix, const float* in, float* out ) {

	float made [ 3 ];

	for ( int32_t r = 0; r < 3; r++ )
		made [ r ] = matrix.m [ r * 4 ] * in [ 0 ] + matrix.m [ r * 4 + 1 ] * in [ 1 ] + matrix.m [ r * 4 + 2 ] * in [ 2 ] + matrix.m [ r * 4 + 3 ];

	for ( int32_t r = 0; r < 3; r++ )
		out [ r ] = made [ r ];

}

void models::matrix_vector ( const scene_matrix& matrix, const float* in, float* out ) {

	float made [ 3 ];

	for ( int32_t r = 0; r < 3; r++ )
		made [ r ] = matrix.m [ r * 4 ] * in [ 0 ] + matrix.m [ r * 4 + 1 ] * in [ 1 ] + matrix.m [ r * 4 + 2 ] * in [ 2 ];

	for ( int32_t r = 0; r < 3; r++ )
		out [ r ] = made [ r ];

}

bool models::matrix_invert ( const scene_matrix& matrix, scene_matrix& out ) {

	const float* m = matrix.m;
	float a = m [ 0 ];
	float b = m [ 1 ];
	float c = m [ 2 ];
	float d = m [ 4 ];
	float e = m [ 5 ];
	float f = m [ 6 ];
	float g = m [ 8 ];
	float h = m [ 9 ];
	float i = m [ 10 ];
	float co0 = e * i - f * h;
	float co1 = f * g - d * i;
	float co2 = d * h - e * g;
	float det = a * co0 + b * co1 + c * co2;

	if ( math::abs ( det ) < 1e-12f )
		return false;

	float inv = 1.0f / det;
	scene_matrix made;

	made.m [ 0 ] = co0 * inv;
	made.m [ 1 ] = ( c * h - b * i ) * inv;
	made.m [ 2 ] = ( b * f - c * e ) * inv;
	made.m [ 4 ] = co1 * inv;
	made.m [ 5 ] = ( a * i - c * g ) * inv;
	made.m [ 6 ] = ( c * d - a * f ) * inv;
	made.m [ 8 ] = co2 * inv;
	made.m [ 9 ] = ( b * g - a * h ) * inv;
	made.m [ 10 ] = ( a * e - b * d ) * inv;

	for ( int32_t r = 0; r < 3; r++ )
		made.m [ r * 4 + 3 ] = -( made.m [ r * 4 ] * m [ 3 ] + made.m [ r * 4 + 1 ] * m [ 7 ] + made.m [ r * 4 + 2 ] * m [ 11 ] );

	out = made;

	return true;

}

void models::matrix_from_columns ( const float* columns, scene_matrix& out ) {

	for ( int32_t r = 0; r < 3; r++ )
		for ( int32_t c = 0; c < 4; c++ )
			out.m [ r * 4 + c ] = columns [ c * 4 + r ];

}

void models::matrix_view_to_source ( const scene_matrix& view, scene_matrix& out ) {

	scene_matrix to_view;
	scene_matrix to_source;

	to_view.m [ 0 ] = 1.0f; to_view.m [ 1 ] = 0.0f; to_view.m [ 2 ] = 0.0f;
	to_view.m [ 4 ] = 0.0f; to_view.m [ 5 ] = 0.0f; to_view.m [ 6 ] = 1.0f;
	to_view.m [ 8 ] = 0.0f; to_view.m [ 9 ] = -1.0f; to_view.m [ 10 ] = 0.0f;
	matrix_invert ( to_view, to_source );
	matrix_multiply ( view, to_view, out );
	matrix_multiply ( to_source, out, out );

}

models::scene_ref models::editor::scene_find ( const wchar_t* name ) {

	scene_ref found;

	if ( !name || !*name )
		return found;

	for ( int32_t i = 0; i < model_objects.count ( ); i++ )
		if ( base::same_text ( model_objects [ static_cast < size_t > ( i ) ].name.get ( ), name ) )
			return scene_ref { scene_kind::OBJECT, i };

	for ( int32_t i = 0; i < model_cameras.count ( ); i++ )
		if ( base::same_text ( model_cameras [ static_cast < size_t > ( i ) ].name.get ( ), name ) )
			return scene_ref { scene_kind::CAMERA, i };

	for ( int32_t i = 0; i < model_lights.count ( ); i++ )
		if ( base::same_text ( model_lights [ static_cast < size_t > ( i ) ].name.get ( ), name ) )
			return scene_ref { scene_kind::LIGHT, i };

	for ( int32_t i = 0; i < model_empties.count ( ); i++ )
		if ( base::same_text ( model_empties [ static_cast < size_t > ( i ) ].name.get ( ), name ) )
			return scene_ref { scene_kind::EMPTY, i };

	return found;

}

models::scene_links* models::editor::scene_links_of ( scene_ref ref ) {

	switch ( ref.kind ) {

		case scene_kind::OBJECT: return ref.index >= 0 && ref.index < model_objects.count ( ) ? &model_objects [ static_cast < size_t > ( ref.index ) ].links : nullptr;
		case scene_kind::CAMERA: return ref.index >= 0 && ref.index < model_cameras.count ( ) ? &model_cameras [ static_cast < size_t > ( ref.index ) ].links : nullptr;
		case scene_kind::LIGHT: return ref.index >= 0 && ref.index < model_lights.count ( ) ? &model_lights [ static_cast < size_t > ( ref.index ) ].links : nullptr;
		case scene_kind::EMPTY: return ref.index >= 0 && ref.index < model_empties.count ( ) ? &model_empties [ static_cast < size_t > ( ref.index ) ].links : nullptr;
		default: return nullptr;

	}

}

const wchar_t* models::editor::scene_name_of ( scene_ref ref ) {

	switch ( ref.kind ) {

		case scene_kind::OBJECT: return ref.index >= 0 && ref.index < model_objects.count ( ) ? model_objects [ static_cast < size_t > ( ref.index ) ].name.get ( ) : L"";
		case scene_kind::CAMERA: return ref.index >= 0 && ref.index < model_cameras.count ( ) ? model_cameras [ static_cast < size_t > ( ref.index ) ].name.get ( ) : L"";
		case scene_kind::LIGHT: return ref.index >= 0 && ref.index < model_lights.count ( ) ? model_lights [ static_cast < size_t > ( ref.index ) ].name.get ( ) : L"";
		case scene_kind::EMPTY: return ref.index >= 0 && ref.index < model_empties.count ( ) ? model_empties [ static_cast < size_t > ( ref.index ) ].name.get ( ) : L"";
		default: return L"";

	}

}

void models::editor::scene_world ( scene_ref ref, scene_matrix& out ) {

	out = scene_matrix ( );

	for ( int32_t depth = 0; ref.kind != scene_kind::NONE && depth < scene_depth_limit; depth++ ) {

		scene_matrix local;

		if ( ref.kind == scene_kind::OBJECT ) {

			const scene_object& item = model_objects [ static_cast < size_t > ( ref.index ) ];

			if ( sim_rigid_matrix ( ref.index, local ) ) {

				matrix_multiply ( local, out, out );

				return;

			}

			matrix_local ( item.position, item.turn, item.scale, local );

		} else if ( ref.kind == scene_kind::EMPTY ) {

			const scene_empty& item = model_empties [ static_cast < size_t > ( ref.index ) ];

			matrix_local ( item.position, item.turn, item.scale, local );

		}

		matrix_multiply ( local, out, out );

		const scene_links* links = scene_links_of ( ref );

		ref = links && !links->parent.empty ( ) ? scene_find ( links->parent.get ( ) ) : scene_ref ( );

	}

}

const models::scene_object* models::editor::scene_geometry ( const scene_object& object ) {

	const scene_object* owner = &object;

	for ( int32_t depth = 0; !owner->source.empty ( ) && depth < scene_depth_limit; depth++ ) {

		scene_ref found = scene_find ( owner->source.get ( ) );

		if ( found.kind != scene_kind::OBJECT )
			break;

		owner = &model_objects [ static_cast < size_t > ( found.index ) ];

	}

	return owner;

}

bool models::editor::model_scene_node ( const wchar_t* op, const wchar_t* name, const wchar_t* value, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";
	scene_ref ref = scene_find ( name );
	scene_links* links = scene_links_of ( ref );
	double numbers [ 8 ] = { };
	int32_t given = 0;

	for ( const wchar_t* at = value ? value : L""; *at && given < 8; ) {

		wchar_t piece [ 48 ] = { };
		int32_t n = 0;

		while ( *at == L' ' || *at == L',' )
			at++;

		while ( *at && *at != L' ' && *at != L',' && n < 47 )
			piece [ n++ ] = *at++;

		if ( n && base::parse_real ( piece, numbers [ given ] ) )
			given++;

	}

	if ( base::same_text ( verb, L"list" ) ) {

		int32_t total = model_objects.count ( ) + model_cameras.count ( ) + model_lights.count ( ) + model_empties.count ( );

		note.add ( L"Scene " ).number ( total );

		auto describe = [ & ] ( scene_ref item, int32_t depth, auto& self ) -> void {

			const scene_links* own = scene_links_of ( item );

			note.add ( L"\n" );

			for ( int32_t d = 0; d < depth; d++ )
				note.add ( L"  " );

			note.add ( scene_kind_names [ static_cast < int32_t > ( item.kind ) ] ).add ( L" " ).add ( scene_name_of ( item ) );

			if ( own && !own->collection.empty ( ) )
				note.add ( L" [" ).add ( own->collection.get ( ) ).add ( L"]" );

			if ( own && own->hidden )
				note.add ( L" hidden" );

			if ( own && own->locked )
				note.add ( L" locked" );

			if ( item.kind == scene_kind::OBJECT && !model_objects [ static_cast < size_t > ( item.index ) ].source.empty ( ) )
				note.add ( L" instance of " ).add ( model_objects [ static_cast < size_t > ( item.index ) ].source.get ( ) );

			for ( int32_t kind = 1; kind <= 4 && depth < scene_depth_limit; kind++ ) {

				int32_t count = kind == 1 ? model_objects.count ( ) : kind == 2 ? model_cameras.count ( ) : kind == 3 ? model_lights.count ( ) : model_empties.count ( );

				for ( int32_t i = 0; i < count; i++ ) {

					scene_ref child { static_cast < scene_kind > ( kind ), i };
					const scene_links* child_links = scene_links_of ( child );

					if ( child_links && base::same_text ( child_links->parent.get ( ), scene_name_of ( item ) ) )
						self ( child, depth + 1, self );

				}

			}

		};

		for ( int32_t kind = 1; kind <= 4; kind++ ) {

			int32_t count = kind == 1 ? model_objects.count ( ) : kind == 2 ? model_cameras.count ( ) : kind == 3 ? model_lights.count ( ) : model_empties.count ( );

			for ( int32_t i = 0; i < count; i++ ) {

				scene_ref item { static_cast < scene_kind > ( kind ), i };
				const scene_links* own = scene_links_of ( item );

				if ( !own || own->parent.empty ( ) || scene_find ( own->parent.get ( ) ).kind == scene_kind::NONE )
					describe ( item, 0, describe );

			}

		}

		return true;

	}

	if ( base::same_text ( verb, L"empty" ) ) {

		if ( !name || !*name || ref.kind != scene_kind::NONE || model_empties.count ( ) >= scene_item_limit ) {

			note.add ( L"An empty needs a new, unused name." );

			return false;

		}

		scene_empty& made = model_empties.emplace ( );

		made.name = base::text ( name );

		for ( int32_t k = 0; k < 3; k++ )
			made.position [ k ] = k < given ? static_cast < float > ( numbers [ k ] ) : model_cursor_point [ k ];

		model_scene_revision++;
		note.add ( L"Empty " ).add ( name ).add ( L" added" );

		return true;

	}

	if ( base::same_text ( verb, L"separate" ) )
		return model_scene_separate ( name, note );

	if ( !links ) {

		note.add ( L"No scene item named " ).add ( name ? name : L"" ).add ( L". Use op list to see them." );

		return false;

	}

	if ( base::same_text ( verb, L"pick" ) ) {

		bool adding = value && base::same_text ( value, L"add" );

		if ( !adding || !scene_picked ( ref ) )
			scene_pick_set ( ref, adding );

		note.add ( L"Picked " ).add ( scene_name_of ( ref ) );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"hide" ) || base::same_text ( verb, L"show" ) || base::same_text ( verb, L"lock" ) || base::same_text ( verb, L"unlock" ) ) {

		if ( verb [ 0 ] == L'h' || verb [ 0 ] == L's' )
			links->hidden = verb [ 0 ] == L'h';
		else
			links->locked = verb [ 0 ] == L'l';

		model_scene_revision++;
		model_overlay_pick = -2;
		note.add ( scene_name_of ( ref ) ).add ( links->hidden ? L" hidden" : L" shown" ).add ( links->locked ? L", locked" : L", unlocked" );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"collection" ) ) {

		links->collection = base::text ( value ? value : L"" );
		note.add ( scene_name_of ( ref ) ).add ( L" is in collection " ).add ( links->collection.empty ( ) ? L"(none)" : links->collection.get ( ) );

		return true;

	}

	if ( base::same_text ( verb, L"parent" ) || base::same_text ( verb, L"unparent" ) ) {

		bool clearing = base::same_text ( verb, L"unparent" ) || !value || !*value;

		if ( !clearing ) {

			scene_ref parent = scene_find ( value );
			bool loops = false;

			for ( scene_ref walk = parent; walk.kind != scene_kind::NONE && !loops; ) {

				loops = walk.kind == ref.kind && walk.index == ref.index;

				const scene_links* up = scene_links_of ( walk );

				walk = up && !up->parent.empty ( ) ? scene_find ( up->parent.get ( ) ) : scene_ref ( );

			}

			if ( parent.kind == scene_kind::NONE || loops ) {

				note.add ( loops ? L"That would make a loop of parents." : L"No scene item to parent to." );

				return false;

			}

		}

		links->parent = base::text ( clearing ? L"" : value );
		model_scene_revision++;
		note.add ( scene_name_of ( ref ) ).add ( clearing ? L" has no parent" : L" now follows " ).add ( clearing ? L"" : value );

		return true;

	}

	if ( links->locked && !base::same_text ( verb, L"look" ) ) {

		note.add ( scene_name_of ( ref ) ).add ( L" is locked. Unlock it first." );

		return false;

	}

	if ( base::same_text ( verb, L"rename" ) ) {

		if ( !value || !*value || scene_find ( value ).kind != scene_kind::NONE ) {

			note.add ( L"Give a new name that is not used yet." );

			return false;

		}

		base::text old ( scene_name_of ( ref ) );
		base::text renamed ( value );

		for ( int32_t kind = 1; kind <= 4; kind++ ) {

			int32_t count = kind == 1 ? model_objects.count ( ) : kind == 2 ? model_cameras.count ( ) : kind == 3 ? model_lights.count ( ) : model_empties.count ( );

			for ( int32_t i = 0; i < count; i++ ) {

				scene_links* other = scene_links_of ( scene_ref { static_cast < scene_kind > ( kind ), i } );

				if ( other && base::same_text ( other->parent.get ( ), old.get ( ) ) )
					other->parent = renamed;

			}

		}

		for ( scene_object& item : model_objects )
			if ( base::same_text ( item.source.get ( ), old.get ( ) ) )
				item.source = renamed;

		if ( ref.kind == scene_kind::OBJECT )
			model_objects [ static_cast < size_t > ( ref.index ) ].name = renamed;
		else if ( ref.kind == scene_kind::CAMERA )
			model_cameras [ static_cast < size_t > ( ref.index ) ].name = renamed;
		else if ( ref.kind == scene_kind::LIGHT )
			model_lights [ static_cast < size_t > ( ref.index ) ].name = renamed;
		else
			model_empties [ static_cast < size_t > ( ref.index ) ].name = renamed;

		model_scene_revision++;
		note.add ( old.get ( ) ).add ( L" is now " ).add ( value );

		return true;

	}

	if ( base::same_text ( verb, L"place" ) ) {

		float values [ 7 ] = { };

		for ( int32_t k = 0; k < 7; k++ )
			values [ k ] = static_cast < float > ( numbers [ k ] );

		if ( given < 3 ) {

			note.add ( L"place takes x y z, then optionally turn x y z and a scale." );

			return false;

		}

		float* position = ref.kind == scene_kind::OBJECT ? model_objects [ static_cast < size_t > ( ref.index ) ].position : ref.kind == scene_kind::EMPTY ? model_empties [ static_cast < size_t > ( ref.index ) ].position : ref.kind == scene_kind::CAMERA ? model_cameras [ static_cast < size_t > ( ref.index ) ].eye : model_lights [ static_cast < size_t > ( ref.index ) ].position;
		float* turn = ref.kind == scene_kind::OBJECT ? model_objects [ static_cast < size_t > ( ref.index ) ].turn : ref.kind == scene_kind::EMPTY ? model_empties [ static_cast < size_t > ( ref.index ) ].turn : nullptr;
		float* scale = ref.kind == scene_kind::OBJECT ? &model_objects [ static_cast < size_t > ( ref.index ) ].scale : ref.kind == scene_kind::EMPTY ? &model_empties [ static_cast < size_t > ( ref.index ) ].scale : nullptr;

		for ( int32_t k = 0; k < 3; k++ )
			position [ k ] = values [ k ];

		for ( int32_t k = 0; turn && given >= 6 && k < 3; k++ )
			turn [ k ] = values [ 3 + k ];

		if ( scale && given >= 7 && values [ 6 ] > 0.0f )
			*scale = values [ 6 ];

		model_scene_revision++;
		model_overlay_pick = -2;
		note.add ( scene_name_of ( ref ) ).add ( L" placed at " ).fixed ( values [ 0 ], 2 ).add ( L" " ).fixed ( values [ 1 ], 2 ).add ( L" " ).fixed ( values [ 2 ], 2 );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"duplicate" ) || base::same_text ( verb, L"instance" ) ) {

		base::writer fresh;

		for ( int32_t n = 1; ( !value || !*value ) && n < 1000; n++ ) {

			fresh.clear ( );
			fresh.add ( name ).add ( L"_" ).number ( n );

			if ( scene_find ( fresh.text ( ) ).kind == scene_kind::NONE )
				value = fresh.text ( );

		}

		if ( !value || !*value || scene_find ( value ).kind != scene_kind::NONE || ( ref.kind != scene_kind::OBJECT && ref.kind != scene_kind::EMPTY ) ) {

			note.add ( L"Duplicates need an object or empty and a new, unused name." );

			return false;

		}

		if ( ref.kind == scene_kind::EMPTY ) {

			scene_empty made = model_empties [ static_cast < size_t > ( ref.index ) ];

			made.name = base::text ( value );
			model_empties.push ( made );

		} else {

			scene_object made = model_objects [ static_cast < size_t > ( ref.index ) ];

			made.name = base::text ( value );

			if ( base::same_text ( verb, L"instance" ) ) {

				const scene_object* owner = scene_geometry ( model_objects [ static_cast < size_t > ( ref.index ) ] );

				made.source = owner->name;
				made.positions.clear ( );
				made.normals.clear ( );
				made.uvs.clear ( );
				made.triangles.clear ( );

			}

			model_objects.push ( static_cast < scene_object&& > ( made ) );

		}

		model_scene_revision++;
		note.add ( value ).add ( base::same_text ( verb, L"instance" ) ? L" shares the geometry of " : L" is a copy of " ).add ( name );

		return true;

	}

	if ( base::same_text ( verb, L"remove" ) ) {

		base::text gone ( scene_name_of ( ref ) );
		base::text above ( links->parent.get ( ) );

		for ( int32_t kind = 1; kind <= 4; kind++ ) {

			int32_t count = kind == 1 ? model_objects.count ( ) : kind == 2 ? model_cameras.count ( ) : kind == 3 ? model_lights.count ( ) : model_empties.count ( );

			for ( int32_t i = 0; i < count; i++ ) {

				scene_links* other = scene_links_of ( scene_ref { static_cast < scene_kind > ( kind ), i } );

				if ( other && base::same_text ( other->parent.get ( ), gone.get ( ) ) )
					other->parent = above;

			}

		}

		if ( ref.kind == scene_kind::OBJECT ) {

			const scene_object& removed = model_objects [ static_cast < size_t > ( ref.index ) ];

			for ( scene_object& item : model_objects )
				if ( base::same_text ( item.source.get ( ), gone.get ( ) ) ) {

					item.source = removed.source;

					if ( removed.source.empty ( ) ) {

						item.positions = removed.positions;
						item.normals = removed.normals;
						item.uvs = removed.uvs;
						item.triangles = removed.triangles;

					}

				}

			model_objects.remove_at ( static_cast < size_t > ( ref.index ) );

		} else if ( ref.kind == scene_kind::CAMERA )
			model_cameras.remove_at ( static_cast < size_t > ( ref.index ) );
		else if ( ref.kind == scene_kind::LIGHT )
			model_lights.remove_at ( static_cast < size_t > ( ref.index ) );
		else
			model_empties.remove_at ( static_cast < size_t > ( ref.index ) );

		model_scene_pick = scene_ref ( );
		model_scene_more.clear ( );
		model_scene_revision++;
		model_overlay_pick = -2;
		note.add ( gone.get ( ) ).add ( L" removed" );

		return true;

	}

	if ( base::same_text ( verb, L"look" ) ) {

		if ( ref.kind != scene_kind::CAMERA ) {

			note.add ( L"Only a camera can be looked through." );

			return false;

		}

		const scene_camera& camera = model_cameras [ static_cast < size_t > ( ref.index ) ];
		scene_matrix world;
		float eye [ 3 ];
		float target [ 3 ];

		scene_world ( ref, world );
		matrix_point ( world, camera.eye, eye );
		matrix_point ( world, camera.target, target );

		float view_eye [ 3 ] = { eye [ 0 ], eye [ 2 ], -eye [ 1 ] };
		float view_target [ 3 ] = { target [ 0 ], target [ 2 ], -target [ 1 ] };
		float away [ 3 ] = { view_eye [ 0 ] - view_target [ 0 ], view_eye [ 1 ] - view_target [ 1 ], view_eye [ 2 ] - view_target [ 2 ] };
		float length = math::sqrt ( away [ 0 ] * away [ 0 ] + away [ 1 ] * away [ 1 ] + away [ 2 ] * away [ 2 ] );

		if ( length < 1e-4f ) {

			note.add ( L"The camera's eye and target are the same point." );

			return false;

		}

		for ( int32_t k = 0; k < 3; k++ ) {

			model_camera.center [ k ] = view_target [ k ];
			away [ k ] /= length;

		}

		model_camera.distance = length;
		model_camera.pitch = math::atan2 ( away [ 1 ], math::sqrt ( away [ 0 ] * away [ 0 ] + away [ 2 ] * away [ 2 ] ) );
		model_camera.yaw = math::atan2 ( away [ 0 ], away [ 2 ] );
		model_camera.field = math::radians ( camera.field );
		note.add ( L"Looking through " ).add ( camera.name.get ( ) );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"join" ) )
		return model_scene_join ( name, given > 0 ? static_cast < int32_t > ( numbers [ 0 ] ) : 0, given > 1 ? static_cast < int32_t > ( numbers [ 1 ] ) : 0, note );

	note.add ( L"Scene ops: list, pick, place, parent, unparent, hide, show, lock, unlock, collection, rename, duplicate, instance, remove, look, empty, join, separate." );

	return false;

}

bool models::editor::model_scene_join ( const wchar_t* name, int32_t mesh, int32_t call, base::writer& note ) {

	scene_ref ref = scene_find ( name );

	if ( ref.kind != scene_kind::OBJECT ) {

		note.add ( L"Join takes a mesh object." );

		return false;

	}

	int32_t seen = 0;
	int32_t part_index = -1;

	for ( int32_t p = 0; p < model_mesh.parts.count ( ) && part_index < 0; p++ ) {

		const assets::model_part& part = model_mesh.parts [ static_cast < size_t > ( p ) ];

		if ( part.mesh != mesh || !( part.lod_mask & 1u ) )
			continue;

		if ( seen == call )
			part_index = p;

		seen++;

	}

	if ( part_index < 0 ) {

		note.add ( L"There is no such mesh and draw call." );

		return false;

	}

	const assets::model_part& part = model_mesh.parts [ static_cast < size_t > ( part_index ) ];
	assets::import_mesh source;
	base::list < int32_t > remap;

	remap.fill ( static_cast < size_t > ( model_mesh.vertices.count ( ) ), -1 );

	for ( const assets::model_bone& bone : model_mesh.bones )
		source.bone_names.push ( bone.name );

	for ( uint32_t i = 0; i < part.index_count; i++ ) {

		uint32_t vertex = model_mesh.indices [ static_cast < size_t > ( part.first_index + i ) ];

		if ( vertex >= static_cast < uint32_t > ( model_mesh.vertices.count ( ) ) )
			continue;

		if ( remap [ vertex ] < 0 ) {

			const assets::model_vertex& item = model_mesh.vertices [ vertex ];

			remap [ vertex ] = source.positions.count ( ) / 3;
			source.positions.push ( item.position [ 0 ] );
			source.positions.push ( -item.position [ 2 ] );
			source.positions.push ( item.position [ 1 ] );
			source.normals.push ( item.normal [ 0 ] );
			source.normals.push ( -item.normal [ 2 ] );
			source.normals.push ( item.normal [ 1 ] );
			source.uvs.push ( item.uv [ 0 ] );
			source.uvs.push ( item.uv [ 1 ] );

			for ( int32_t k = 0; k < 4; k++ ) {

				source.joints.push ( item.bones [ k ] );
				source.weights.push ( item.weights [ k ] );

			}

		}

		source.triangles.push ( static_cast < uint32_t > ( remap [ vertex ] ) );

	}

	const scene_object& object = model_objects [ static_cast < size_t > ( ref.index ) ];
	const assets::mod_mesh* owner = &scene_mesh ( ref.index );
	scene_matrix world;
	uint32_t first = static_cast < uint32_t > ( source.positions.count ( ) / 3 );
	int32_t count = owner->positions.count ( ) / 3;

	scene_world ( ref, world );

	for ( int32_t v = 0; v < count; v++ ) {

		float placed [ 3 ];
		float normal [ 3 ] = { 0.0f, 0.0f, 1.0f };

		matrix_point ( world, owner->positions.data ( ) + v * 3, placed );

		if ( owner->normals.count ( ) == count * 3 )
			matrix_vector ( world, owner->normals.data ( ) + v * 3, normal );

		float length = math::sqrt ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ ) {

			source.positions.push ( placed [ k ] );
			source.normals.push ( length > 1e-12f ? normal [ k ] / length : ( k == 2 ? 1.0f : 0.0f ) );

		}

		source.uvs.push ( owner->uvs.count ( ) == count * 2 ? owner->uvs [ static_cast < size_t > ( v * 2 ) ] : 0.0f );
		source.uvs.push ( owner->uvs.count ( ) == count * 2 ? owner->uvs [ static_cast < size_t > ( v * 2 + 1 ) ] : 0.0f );

		for ( int32_t k = 0; k < 4; k++ ) {

			source.joints.push ( 0 );
			source.weights.push ( k == 0 ? 1.0f : 0.0f );

		}

	}

	for ( uint32_t index : owner->triangles )
		if ( index < static_cast < uint32_t > ( count ) )
			source.triangles.push ( first + index );

	base::text joined ( object.name.get ( ) );

	if ( !model_import_source ( source, mesh, call, false, note ) )
		return false;

	base::writer removed;

	model_scene_node ( L"remove", joined.get ( ), nullptr, removed );
	note.add ( L". Joined " ).add ( joined.get ( ) ).add ( L" into mesh " ).number ( mesh ).add ( L" draw call " ).number ( call );

	return true;

}

bool models::editor::model_scene_separate ( const wchar_t* name, base::writer& note ) {

	if ( !name || !*name || scene_find ( name ).kind != scene_kind::NONE ) {

		note.add ( L"Separate needs a new, unused object name." );

		return false;

	}

	base::list < uint32_t > triangles;

	if ( selected_triangles ( model_mesh, model_selection, triangles ) <= 0 ) {

		note.add ( L"Pick whole faces to separate first." );

		return false;

	}

	scene_object made;
	base::list < int32_t > remap;

	made.name = base::text ( name );
	made.path = base::text ( L"separated" );
	remap.fill ( static_cast < size_t > ( model_mesh.vertices.count ( ) ), -1 );

	for ( uint32_t vertex : triangles ) {

		if ( vertex >= static_cast < uint32_t > ( model_mesh.vertices.count ( ) ) )
			continue;

		if ( remap [ vertex ] < 0 ) {

			const assets::model_vertex& item = model_mesh.vertices [ vertex ];

			remap [ vertex ] = made.positions.count ( ) / 3;
			made.positions.push ( item.position [ 0 ] );
			made.positions.push ( -item.position [ 2 ] );
			made.positions.push ( item.position [ 1 ] );
			made.normals.push ( item.normal [ 0 ] );
			made.normals.push ( -item.normal [ 2 ] );
			made.normals.push ( item.normal [ 1 ] );
			made.uvs.push ( item.uv [ 0 ] );
			made.uvs.push ( item.uv [ 1 ] );

		}

		made.triangles.push ( static_cast < uint32_t > ( remap [ vertex ] ) );

	}

	if ( model_delete_faces ( ) <= 0 ) {

		note.add ( L"The picked faces could not be taken out of the model." );

		return false;

	}

	int32_t faces = made.triangles.count ( ) / 3;

	model_objects.push ( static_cast < scene_object&& > ( made ) );
	model_scene_revision++;
	note.add ( L". Separated " ).number ( faces ).add ( L" faces into object " ).add ( name );

	return true;

}