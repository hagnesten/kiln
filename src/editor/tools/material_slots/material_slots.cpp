#include "editor/tools/material_slots/material_slots.h"
#include "editor/tools/modifiers/modifiers.h"
#include "editor/tools/scene/scene.h"
#include "editor/tools/element_pick/element_pick.h"
#include "editor/views/skeleton/skeleton.h"
#include "render/trace/scene/scene.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool models::parse_slot_color ( const wchar_t* text, float* out ) {

	if ( !text || !*text )
		return false;

	const wchar_t* at = text;

	while ( *at == L' ' || *at == L'#' )
		at++;

	uint64_t packed = 0;
	int32_t digits = 0;
	bool hex = true;

	for ( const wchar_t* p = at; *p && *p != L' '; p++, digits++ )
		hex = hex && ( ( *p >= L'0' && *p <= L'9' ) || ( *p >= L'a' && *p <= L'f' ) || ( *p >= L'A' && *p <= L'F' ) );

	if ( hex && digits == 6 && base::parse_hex ( at, packed ) ) {

		out [ 0 ] = static_cast < float > ( ( packed >> 16 ) & 0xFF ) / 255.0f;
		out [ 1 ] = static_cast < float > ( ( packed >> 8 ) & 0xFF ) / 255.0f;
		out [ 2 ] = static_cast < float > ( packed & 0xFF ) / 255.0f;

		return true;

	}

	float values [ 3 ] = { };

	if ( parse_floats ( text, values, 3 ) < 3 )
		return false;

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = base::clamp ( values [ k ] > 1.0f ? values [ k ] / 255.0f : values [ k ], 0.0f, 1.0f );

	return true;

}

int32_t models::find_object_slot ( const scene_object& object, const wchar_t* name ) {

	if ( !name || !*name || !base::compare_folded ( name, L"base" ) )
		return 0;

	for ( int32_t s = 0; s < object.slots.count ( ); s++ )
		if ( !base::compare_folded ( object.slots [ static_cast < size_t > ( s ) ].name.get ( ), name ) )
			return s + 1;

	return -1;

}

bool models::face_matches_rule ( const float* a, const float* b, const float* c, const wchar_t* rule, const float* numbers, int32_t given ) {

	float u [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
	float v [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
	float n [ 3 ] = { u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ], u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ], u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ] };
	float length = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );
	float center [ 3 ] = { ( a [ 0 ] + b [ 0 ] + c [ 0 ] ) / 3.0f, ( a [ 1 ] + b [ 1 ] + c [ 1 ] ) / 3.0f, ( a [ 2 ] + b [ 2 ] + c [ 2 ] ) / 3.0f };

	for ( int32_t k = 0; length > 1e-12f && k < 3; k++ )
		n [ k ] /= length;

	if ( !rule || !*rule || base::same_text ( rule, L"all" ) )
		return true;

	if ( base::same_text ( rule, L"up" ) )
		return n [ 2 ] > 0.5f;

	if ( base::same_text ( rule, L"down" ) )
		return n [ 2 ] < -0.5f;

	if ( base::same_text ( rule, L"sides" ) )
		return math::abs ( n [ 2 ] ) <= 0.5f;

	if ( base::same_text ( rule, L"facing" ) && given >= 3 ) {

		float d [ 3 ] = { numbers [ 0 ], numbers [ 1 ], numbers [ 2 ] };
		float dl = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );
		float angle = given >= 4 ? numbers [ 3 ] : 45.0f;

		return dl > 1e-9f && ( n [ 0 ] * d [ 0 ] + n [ 1 ] * d [ 1 ] + n [ 2 ] * d [ 2 ] ) / dl >= math::cos ( math::radians ( angle ) );

	}

	if ( ( base::same_text ( rule, L"above" ) || base::same_text ( rule, L"below" ) ) && given >= 2 ) {

		int32_t axis = base::clamp ( static_cast < int32_t > ( numbers [ 0 ] ), 0, 2 );

		return base::same_text ( rule, L"above" ) ? center [ axis ] > numbers [ 1 ] : center [ axis ] < numbers [ 1 ];

	}

	return false;

}

void models::editor::tint_scene_parts ( ) {

	uint64_t key = 0xCBF29CE484222325ull;
	int32_t sizes [ 3 ] = { model_stage.textures.count ( ), model_objects.count ( ), model_canvases.count ( ) };

	hash_bytes ( key, sizes, sizeof ( sizes ) );

	for ( const scene_object& object : model_objects ) {

		const scene_object& owner = *scene_geometry ( object );

		hash_bytes ( key, object.name.get ( ), static_cast < size_t > ( object.name.size ( ) ) * sizeof ( wchar_t ) );
		hash_bytes ( key, object.color, sizeof ( object.color ) );

		for ( const object_slot& slot : owner.slots ) {

			hash_bytes ( key, slot.name.get ( ), static_cast < size_t > ( slot.name.size ( ) ) * sizeof ( wchar_t ) );
			hash_bytes ( key, slot.color, sizeof ( slot.color ) );

		}

	}

	for ( const pbr_material& item : model_pbr ) {

		hash_bytes ( key, item.color, sizeof ( item.color ) );
		hash_bytes ( key, &item.roughness, sizeof ( item.roughness ) );
		hash_bytes ( key, &item.metallic, sizeof ( item.metallic ) );
		hash_bytes ( key, item.match.get ( ), static_cast < size_t > ( item.match.size ( ) ) * sizeof ( wchar_t ) );

	}

	if ( key == model_tint_key )
		return;

	model_tint_key = key;

	for ( const scene_object& object : model_objects ) {

		const scene_object& owner = *scene_geometry ( object );

		for ( int32_t s = 0; s <= owner.slots.count ( ); s++ ) {

			base::writer name;
			const float* color = s ? owner.slots [ static_cast < size_t > ( s - 1 ) ].color : object.color;
			float shown [ 3 ] = { color [ 0 ], color [ 1 ], color [ 2 ] };

			name.add ( scene_part_prefix ).add ( object.name.get ( ) );

			if ( s )
				name.add ( L"/" ).add ( owner.slots [ static_cast < size_t > ( s - 1 ) ].name.get ( ) );

			for ( const pbr_material& item : model_pbr )
				if ( base::contains_folded ( name.text ( ), item.match.get ( ) ) )
					for ( int32_t k = 0; k < 3; k++ )
						shown [ k ] = item.color [ k ];

			int32_t slot = model_stage.material_slot ( name.text ( ) );

			if ( slot < 0 )
				continue;

			stage::model_texture& texture = model_stage.textures [ static_cast < size_t > ( slot ) ];
			const assets::paint_canvas* painted = nullptr;

			for ( const assets::paint_canvas& canvas : model_canvases )
				if ( !s && !base::compare_folded ( canvas.material.get ( ), name.text ( ) ) )
					painted = &canvas;

			if ( painted ) {

				assets::paint_canvas_bgra ( *painted, texture.pixels );
				texture.width = painted->size;
				texture.height = painted->size;
				texture.format = 9;

				continue;

			}

			texture.pixels.clear ( );

			for ( int32_t p = 0; p < tint_texture_size * tint_texture_size; p++ ) {

				texture.pixels.push ( static_cast < uint8_t > ( base::clamp ( shown [ 2 ], 0.0f, 1.0f ) * 255.0f + 0.5f ) );
				texture.pixels.push ( static_cast < uint8_t > ( base::clamp ( shown [ 1 ], 0.0f, 1.0f ) * 255.0f + 0.5f ) );
				texture.pixels.push ( static_cast < uint8_t > ( base::clamp ( shown [ 0 ], 0.0f, 1.0f ) * 255.0f + 0.5f ) );
				texture.pixels.push ( 255 );

			}

			texture.width = tint_texture_size;
			texture.height = tint_texture_size;
			texture.format = 9;

		}

	}

	for ( stage::model_texture& texture : model_stage.textures ) {

		const wchar_t* name = texture.material.get ( );

		if ( !name || base::starts_with ( name, base::text_length ( name ), scene_part_prefix ) )
			continue;

		const pbr_material* found = nullptr;

		for ( const pbr_material& item : model_pbr )
			if ( !item.match.empty ( ) && base::contains_folded ( name, item.match.get ( ) ) )
				found = &item;

		if ( !found ) {

			if ( texture.plain_flags >= 0 ) {

				texture.pixels = texture.plain;
				texture.width = texture.plain_width;
				texture.height = texture.plain_height;
				texture.format = texture.plain_format;

				texture.maps [ 1 ] = texture.plain_material;
				texture.flags = texture.plain_flags;
				texture.plain_flags = -1;
				texture.plain.clear ( );

			}

			continue;

		}

		if ( texture.plain_flags < 0 ) {

			texture.plain_flags = texture.flags;
			texture.plain_material = texture.maps [ 1 ];
			texture.plain = texture.pixels;
			texture.plain_width = texture.width;
			texture.plain_height = texture.height;
			texture.plain_format = texture.format;

		}

		if ( texture.plain.empty ( ) || texture.plain_width <= 0 ) {

			texture.pixels.clear ( );

			for ( int32_t p = 0; p < tint_texture_size * tint_texture_size; p++ )
				for ( int32_t k = 0; k < 4; k++ )
					texture.pixels.push ( static_cast < uint8_t > ( k == 3 ? 255.0f : render::linear_to_srgb ( base::clamp ( found->color [ 2 - k ], 0.0f, 1.0f ) ) * 255.0f + 0.5f ) );

			texture.width = tint_texture_size;
			texture.height = tint_texture_size;
			texture.format = 9;

		} else if ( texture.plain_format == 9 && !texture.plain.empty ( ) ) {

			float tint [ 3 ] = { render::linear_to_srgb ( base::clamp ( found->color [ 2 ], 0.0f, 1.0f ) ), render::linear_to_srgb ( base::clamp ( found->color [ 1 ], 0.0f, 1.0f ) ), render::linear_to_srgb ( base::clamp ( found->color [ 0 ], 0.0f, 1.0f ) ) };

			texture.pixels = texture.plain;

			for ( size_t p = 0; p + 3 < texture.pixels.size ( ); p += 4 )
				for ( int32_t k = 0; k < 3; k++ )
					texture.pixels [ p + static_cast < size_t > ( k ) ] = static_cast < uint8_t > ( static_cast < float > ( texture.plain [ p + static_cast < size_t > ( k ) ] ) * tint [ k ] + 0.5f );

		}

		stage::model_map& packed = texture.maps [ 1 ];

		packed.pixels.clear ( );

		for ( int32_t p = 0; p < tint_texture_size * tint_texture_size; p++ ) {

			packed.pixels.push ( 0 );
			packed.pixels.push ( static_cast < uint8_t > ( base::clamp ( found->metallic, 0.0f, 1.0f ) * 255.0f + 0.5f ) );
			packed.pixels.push ( static_cast < uint8_t > ( base::clamp ( found->roughness, 0.0f, 1.0f ) * 255.0f + 0.5f ) );
			packed.pixels.push ( 255 );

		}

		packed.width = tint_texture_size;
		packed.height = tint_texture_size;
		packed.format = 9;
		packed.hemi = false;
		texture.flags = ( texture.flags | plugin::scene_flag_material ) & ~plugin::scene_flag_rough_only;

	}

	model_stage.textures_revision++;
	redraw ( 2 );

}

bool models::editor::model_material_slots ( const wchar_t* op, const wchar_t* name, const wchar_t* slot, const wchar_t* color, double roughness, double metallic, const wchar_t* rule, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";
	scene_ref ref = scene_find ( name );

	if ( ref.kind != scene_kind::OBJECT ) {

		note.add ( L"Give a scene object name." );

		return false;

	}

	scene_object& item = model_objects [ static_cast < size_t > ( ref.index ) ];
	scene_object& owner = const_cast < scene_object& > ( *scene_geometry ( item ) );
	assets::mod_mesh base_mesh;
	bool has_mesh = object_base_mesh ( ref.index, base_mesh );
	int32_t faces = has_mesh ? base_mesh.triangles.count ( ) / 3 : 0;

	auto counts = [ & ] ( base::list < int32_t >& out ) {

		out.fill ( static_cast < size_t > ( owner.slots.count ( ) + 1 ), 0 );

		bool matched = owner.face_slots.count ( ) == faces;

		for ( int32_t f = 0; f < faces; f++ ) {

			int32_t s = matched ? owner.face_slots [ static_cast < size_t > ( f ) ] : 0;

			out [ static_cast < size_t > ( s >= 0 && s <= owner.slots.count ( ) ? s : 0 ) ]++;

		}

	};

	auto changed = [ & ] ( ) {

		model_scene_revision++;
		model_overlay_pick = -2;
		redraw ( 2 );

		return true;

	};

	if ( base::same_text ( verb, L"list" ) ) {

		base::list < int32_t > used;

		counts ( used );
		note.add ( item.name.get ( ) ).add ( L": base " ).number ( used [ 0 ] ).add ( L" faces" );

		for ( int32_t s = 0; s < owner.slots.count ( ); s++ ) {

			const object_slot& entry = owner.slots [ static_cast < size_t > ( s ) ];

			note.add ( L"\n" ).add ( entry.name.get ( ) ).add ( L": " ).number ( used [ static_cast < size_t > ( s + 1 ) ] ).add ( L" faces, color " ).fixed ( entry.color [ 0 ], 2 ).add ( L" " ).fixed ( entry.color [ 1 ], 2 ).add ( L" " ).fixed ( entry.color [ 2 ], 2 ).add ( L", roughness " ).fixed ( entry.roughness, 2 ).add ( L", metal " ).fixed ( entry.metallic, 2 );

		}

		return true;

	}

	if ( base::same_text ( verb, L"add" ) || base::same_text ( verb, L"set" ) ) {

		int32_t found = find_object_slot ( owner, slot );
		bool adding = base::same_text ( verb, L"add" );

		if ( !slot || !*slot || !base::compare_folded ( slot, L"base" ) || base::contains_folded ( slot, L"/" ) ) {

			note.add ( L"Give the slot a name (not base, no slashes)." );

			return false;

		}

		if ( adding && found > 0 ) {

			note.add ( L"There is already a slot named " ).add ( slot );

			return false;

		}

		if ( !adding && found <= 0 ) {

			note.add ( L"No slot named " ).add ( slot );

			return false;

		}

		if ( adding && owner.slots.count ( ) >= material_slot_limit ) {

			note.add ( L"An object holds at most 16 slots." );

			return false;

		}

		object_slot& entry = adding ? owner.slots.emplace ( ) : owner.slots [ static_cast < size_t > ( found - 1 ) ];

		if ( adding )
			entry.name = base::text ( slot );

		if ( color && *color && !parse_slot_color ( color, entry.color ) ) {

			note.add ( L"Colors are r g b from 0 to 1, or hex like e07b39." );

			if ( adding )
				owner.slots.pop ( );

			return false;

		}

		if ( roughness >= 0.0 )
			entry.roughness = static_cast < float > ( base::clamp ( roughness, 0.0, 1.0 ) );

		if ( metallic >= 0.0 )
			entry.metallic = static_cast < float > ( base::clamp ( metallic, 0.0, 1.0 ) );

		note.add ( adding ? L"Added slot " : L"Changed slot " ).add ( slot ).add ( L" on " ).add ( item.name.get ( ) );

		return changed ( );

	}

	if ( base::same_text ( verb, L"remove" ) ) {

		int32_t found = find_object_slot ( owner, slot );

		if ( found <= 0 ) {

			note.add ( L"No slot named " ).add ( slot ? slot : L"" );

			return false;

		}

		owner.slots.remove_at ( static_cast < size_t > ( found - 1 ) );

		for ( int32_t& value : owner.face_slots )
			value = value == found ? 0 : value > found ? value - 1 : value;

		note.add ( L"Removed slot " ).add ( slot ).add ( L"; its faces went back to the base material" );

		return changed ( );

	}

	if ( base::same_text ( verb, L"clear" ) ) {

		owner.face_slots.clear ( );
		note.add ( L"Every face of " ).add ( item.name.get ( ) ).add ( L" uses the base material again" );

		return changed ( );

	}

	if ( !base::same_text ( verb, L"assign" ) ) {

		note.add ( L"Material slot ops: list, add, set, remove, assign, clear." );

		return false;

	}

	int32_t target = find_object_slot ( owner, slot );

	if ( target < 0 ) {

		note.add ( L"No slot named " ).add ( slot ? slot : L"" );

		return false;

	}

	if ( !has_mesh || faces <= 0 ) {

		note.add ( item.name.get ( ) ).add ( L" has no faces." );

		return false;

	}

	wchar_t word [ 32 ] = { };
	int32_t n = 0;
	const wchar_t* at = rule ? rule : L"all";

	while ( *at == L' ' )
		at++;

	while ( *at && *at != L' ' && n < 31 )
		word [ n++ ] = *at++;

	if ( base::same_text ( word, L"selected" ) ) {

		scene_matrix into;
		base::list < float > centers;
		base::list < int32_t > chosen;

		if ( !base::same_text ( model_editing_object.get ( ), item.name.get ( ) ) || !editing_world_inverse ( into ) ) {

			note.add ( L"Open " ).add ( item.name.get ( ) ).add ( L" for editing (Edit mesh), click its faces in face mode, then give them the slot." );

			return false;

		}

		if ( !selected_faces ( model_mesh, model_selection, into, centers ) ) {

			note.add ( L"No faces are selected: click faces in the viewport in face mode, Shift+click for more." );

			return false;

		}

		match_faces ( base_mesh, centers, chosen );

		if ( owner.face_slots.count ( ) != faces )
			owner.face_slots.fill ( static_cast < size_t > ( faces ), 0 );

		for ( int32_t f : chosen )
			owner.face_slots [ static_cast < size_t > ( f ) ] = target;

		note.add ( L"Gave " ).number ( chosen.count ( ) ).add ( chosen.count ( ) == 1 ? L" selected face to " : L" selected faces to " ).add ( target ? owner.slots [ static_cast < size_t > ( target - 1 ) ].name.get ( ) : L"the base material" );

		if ( chosen.count ( ) < centers.count ( ) / 3 )
			note.add ( L"; " ).number ( centers.count ( ) / 3 - chosen.count ( ) ).add ( L" moved since editing began and were left as they were: press Done, open it again, then give them the slot" );

		return changed ( );

	}

	float numbers [ 4 ] = { };
	int32_t given = parse_floats ( at, numbers, 4 );
	const wchar_t* known [ 7 ] = { L"all", L"up", L"down", L"sides", L"facing", L"above", L"below" };
	bool valid = false;

	for ( const wchar_t* candidate : known )
		valid = valid || base::same_text ( word, candidate );

	if ( !valid || ( base::same_text ( word, L"facing" ) && given < 3 ) || ( ( base::same_text ( word, L"above" ) || base::same_text ( word, L"below" ) ) && given < 2 ) ) {

		note.add ( L"Rules: all, up, down, sides, facing x y z [angle], above axis value, below axis value (axis 0 x, 1 y, 2 z), or selected for the faces clicked while the object is open for editing." );

		return false;

	}

	if ( owner.face_slots.count ( ) != faces )
		owner.face_slots.fill ( static_cast < size_t > ( faces ), 0 );

	int32_t assigned = 0;

	for ( int32_t f = 0; f < faces; f++ ) {

		const float* p [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			p [ k ] = base_mesh.positions.data ( ) + static_cast < size_t > ( base_mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ] ) * 3;

		if ( !face_matches_rule ( p [ 0 ], p [ 1 ], p [ 2 ], word, numbers, given ) )
			continue;

		owner.face_slots [ static_cast < size_t > ( f ) ] = target;
		assigned++;

	}

	note.add ( L"Gave " ).number ( assigned ).add ( L" of " ).number ( faces ).add ( L" faces to " ).add ( target ? owner.slots [ static_cast < size_t > ( target - 1 ) ].name.get ( ) : L"the base material" );

	return changed ( );

}