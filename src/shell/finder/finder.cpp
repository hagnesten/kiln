#include "shell/finder/finder.h"
#include "editor/tools/addons/addons.h"
#include "shell/app/app.h"
#include "shell/theme/theme.h"
#include "shell/workspaces/workspaces.h"
#include "shell/style/icons/icons.h"
#include "shell/actions/actions.h"
#include "base/files/files.h"
#include "editor/core/core.h"
#include "platform/keys/keys.h"
#include "platform/files/files.h"
#include "base/utf8/utf8.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const char* const shell::finder_suggestions [ 9 ] = {
	"model_starter,model_new_empty,model_import_new,model_project,model_scene_object,model_scene_light,model_scene_camera,model_material,model_render,model_overlay,model_view",
	"model_select_mode,model_select,model_transform_selection,model_gizmo,model_geometry,model_subdivide,model_remesh,model_boolean,model_decimate,model_quad_remesh,model_shrinkwrap,model_uv,model_delete_faces",
	"model_sculpt,model_multires,model_remesh,model_subdivide,model_bake,model_view",
	"model_weights,model_bone_weights,model_bind_vertices,model_brush",
	"model_add_bone,model_rename_bone,model_reparent_bone,model_remove_bone,model_bind_pose,model_attachment,model_fit_hitbox,model_body,model_bones",
	"model_new_clip,model_key,model_keys,model_curve,model_onion,model_blend_clip,model_retarget,model_root_motion,model_events,model_clip_save,model_ik,model_pose",
	"model_hull,model_physics_mesh,model_transform_physics,model_joints,model_joint,model_ragdoll",
	"model_checks,model_save,model_verify,model_export_file,model_export_gltf,model_export_vmdl,model_save_vpk,model_render,model_turntable,model_project",
	"particle_new,particle_open,particle_effect,particle_set,particle_add_module,particle_add_child,particle_preset,particle_simulate,particle_checks,particle_save,particle_verify"
};

const wchar_t* const shell::finder_acronyms [ finder_acronym_count ] [ 2 ] = {
	{ L"gpu", L"GPU" }, { L"uv", L"UV" }, { L"ik", L"IK" }, { L"udim", L"UDIM" }, { L"ab", L"A/B" }, { L"gltf", L"glTF" }, { L"vmdl", L"VMDL" }, { L"vpk", L"VPK" },
	{ L"lod", L"LOD" }, { L"lods", L"LODs" }, { L"fbx", L"FBX" }, { L"usd", L"USD" }, { L"nurbs", L"NURBS" }, { L"hdr", L"HDR" }, { L"mcp", L"MCP" }, { L"source1", L"Source 1" }
};

const wchar_t* const shell::finder_tag_names [ 4 ] = { L"", L"Recent", L"Pinned", L"Suggested" };

void shell::finder_wide ( const char* in, base::text& out ) {

	int32_t length = base::wide_from_utf8 ( in ? in : "", -1, nullptr, 0 );
	base::list < wchar_t > chars;

	chars.resize ( static_cast < size_t > ( base::max ( length, 1 ) ) );
	chars [ 0 ] = 0;
	base::wide_from_utf8 ( in ? in : "", -1, chars.data ( ), length );
	out = base::text ( chars.data ( ) );

}

void shell::finder_parse_inputs ( const char* params, base::list < finder_input >& out ) {

	out.clear ( );

	const char* at = params ? params : "";

	while ( *at ) {

		char name [ 64 ] = { };
		char about [ 512 ] = { };
		int32_t n = 0;
		finder_input made;

		while ( *at && *at != '!' && *at != '#' && *at != '?' && *at != ':' && *at != '|' && n < 63 )
			name [ n++ ] = *at++;

		while ( *at == '!' || *at == '#' || *at == '?' ) {

			made.needed = made.needed || *at == '!';
			made.number = made.number || *at == '#';
			made.flag = made.flag || *at == '?';
			at++;

		}

		n = 0;

		if ( *at == ':' ) {

			at++;

			while ( *at && *at != '|' && n < 511 )
				about [ n++ ] = *at++;

		}

		if ( *at == '|' )
			at++;

		if ( !name [ 0 ] )
			continue;

		finder_wide ( name, made.name );
		finder_wide ( about, made.about );
		shape_input ( made.about.get ( ), made.number, made.flag, made.shape );
		out.push ( made );

	}

}

void shell::finder_title ( const char* name, base::text& out ) {

	base::text wide;
	base::writer made;
	const wchar_t* at = nullptr;

	finder_wide ( name, wide );
	at = wide.get ( );

	if ( base::starts_with ( at, wide.size ( ), L"model_" ) )
		at += 6;

	for ( bool first = true; *at; first = false ) {

		wchar_t word [ 48 ] = { };
		int32_t n = 0;

		while ( *at && *at != L'_' && n < 47 )
			word [ n++ ] = *at++;

		if ( *at == L'_' )
			at++;

		const wchar_t* shown = word;

		for ( int32_t i = 0; i < finder_acronym_count; i++ )
			if ( base::same_text ( word, finder_acronyms [ i ] [ 0 ] ) )
				shown = finder_acronyms [ i ] [ 1 ];

		if ( shown == word && first && word [ 0 ] >= L'a' && word [ 0 ] <= L'z' )
			word [ 0 ] = static_cast < wchar_t > ( word [ 0 ] - L'a' + L'A' );

		if ( !first )
			made.add ( L" " );

		made.add ( shown );

	}

	out = base::text ( made.text ( ) );

}

void shell::finder_summary ( const wchar_t* about, base::text& out ) {

	wchar_t made [ finder_summary_room + 2 ] = { };
	int32_t n = 0;
	int32_t last_space = -1;
	const wchar_t* at = about ? about : L"";

	for ( ; *at && n < finder_summary_room; at++ ) {

		if ( *at == L'.' && ( at [ 1 ] == L' ' || !at [ 1 ] ) )
			break;

		if ( *at == L' ' )
			last_space = n;

		made [ n++ ] = *at;

	}

	if ( n >= finder_summary_room && *at && *at != L'.' ) {

		n = last_space > 0 ? last_space : n;
		made [ n++ ] = L'\x2026';

	}

	made [ n ] = 0;
	out = base::text ( made );

}

int32_t shell::finder_score ( const finder_entry& entry, const wchar_t* query ) {

	int32_t score = 0;
	const wchar_t* at = query ? query : L"";

	while ( *at ) {

		wchar_t word [ 64 ] = { };
		int32_t n = 0;

		while ( *at == L' ' )
			at++;

		while ( *at && *at != L' ' && n < 63 )
			word [ n++ ] = *at++;

		if ( !n )
			continue;

		int32_t hit = 0;

		if ( base::contains_folded ( entry.title.get ( ), word ) )
			hit += 6;

		if ( base::contains_folded ( entry.name.get ( ), word ) )
			hit += 3;

		if ( base::contains_folded ( entry.about.get ( ), word ) )
			hit += 1;

		if ( !hit )
			return 0;

		score += hit;

	}

	return score;

}

bool shell::finder_listed ( const char* list, const wchar_t* name ) {

	const char* at = list ? list : "";

	while ( *at ) {

		int32_t n = 0;

		while ( at [ n ] && at [ n ] != ',' && name [ n ] && static_cast < wchar_t > ( at [ n ] ) == name [ n ] )
			n++;

		if ( ( !at [ n ] || at [ n ] == ',' ) && !name [ n ] )
			return true;

		while ( *at && *at != ',' )
			at++;

		if ( *at == ',' )
			at++;

	}

	return false;

}

void shell::app::build_finder ( ) {

	finder.entries.clear ( );

	for ( int32_t k = 0; tool && k < tool->mcp_tool_count ( ); k++ ) {

		const plugin::mcp_tool_info* info = tool->mcp_tool ( k );

		if ( !info )
			continue;

		finder_entry& made = finder.entries.emplace ( );

		made.index = k;
		finder_wide ( info->name, made.name );
		finder_title ( info->name, made.title );
		finder_wide ( info->description, made.about );
		finder_summary ( made.about.get ( ), made.summary );
		finder_parse_inputs ( info->params, made.inputs );

	}

	for ( int32_t k = 0; effects && k < effects->mcp_tool_count ( ); k++ ) {

		const plugin::mcp_tool_info* info = effects->mcp_tool ( k );

		if ( !info )
			continue;

		finder_entry& made = finder.entries.emplace ( );

		made.index = effects_index_base + k;
		finder_wide ( info->name, made.name );
		finder_title ( info->name, made.title );
		finder_wide ( info->description, made.about );
		finder_summary ( made.about.get ( ), made.summary );
		finder_parse_inputs ( info->params, made.inputs );

	}

	models::editor* editor = tool ? static_cast < models::editor* > ( tool ) : nullptr;

	if ( editor && !editor->model_addons_loaded ) {

		base::writer folder;
		base::writer note;

		if ( settings_file ( L"addons", folder ) ) {

			platform::make_folder ( folder.text ( ) );
			editor->model_addon_load ( folder.text ( ), note );

		}

	}

	for ( int32_t a = 0; editor && a < editor->model_addons.count ( ); a++ ) {

		const models::addon_entry& addon = editor->model_addons [ static_cast < size_t > ( a ) ];
		finder_entry& made = finder.entries.emplace ( );
		base::writer named;

		named.add ( L"addon_" );

		for ( const wchar_t* at = addon.name.get ( ); *at; at++ )
			named.add ( *at == L' ' ? L'_' : *at );

		made.index = models::addon_index_base + a;
		made.name = base::text ( named.text ( ) );
		made.title = base::text ( base::writer ( ).add ( L"Add-on: " ).add ( addon.name.get ( ) ).text ( ) );
		made.about = base::text ( base::writer ( ).add ( addon.about.get ( ) ? addon.about.get ( ) : L"" ).add ( L" (an add-on from " ).add ( addon.path.get ( ) ).add ( L")" ).text ( ) );
		finder_summary ( made.about.get ( ), made.summary );

		for ( const models::addon_input& input : addon.inputs ) {

			finder_input& field = made.inputs.emplace ( );

			field.name = input.name;
			field.about = base::text ( base::writer ( ).add ( input.about.get ( ) ? input.about.get ( ) : L"" ).add ( L", default " ).add ( input.fallback.get ( ) ).text ( ) );

		}

	}

	finder.addons_seen = editor ? editor->model_addon_revision : 0;
	finder.built = true;
	load_finder_marks ( );

}

void shell::app::load_finder_marks ( ) {

	base::writer path;
	base::list < char > text;

	if ( !settings_file ( L"finder.txt", path ) || !files::read_limited ( path.text ( ), text, finder_marks_room ) )
		return;

	const char* at = text.data ( );
	int32_t recents = 0;

	finder.favorites.clear ( );

	while ( at && *at ) {

		char kind [ 16 ] = { };
		char name [ 64 ] = { };
		int32_t n = 0;

		while ( *at && *at != ' ' && *at != '\n' && n < 15 )
			kind [ n++ ] = *at++;

		n = 0;

		while ( *at == ' ' )
			at++;

		while ( *at && *at != '\n' && *at != '\r' && n < 63 )
			name [ n++ ] = *at++;

		while ( *at == '\n' || *at == '\r' )
			at++;

		int32_t entry = finder_entry_of ( name );

		if ( entry < 0 )
			continue;

		if ( base::same_text ( kind, "pin" ) && finder.favorites.count ( ) < finder_favorite_room )
			finder.favorites.push ( entry );
		else if ( base::same_text ( kind, "recent" ) && recents < finder_recent_room )
			finder.recent [ recents++ ] = entry;

	}

	finder.marks++;

}

void shell::app::save_finder_marks ( ) {

	base::writer path;
	base::list < char > body;

	if ( !settings_file ( L"finder.txt", path ) )
		return;

	auto line = [ & ] ( const char* kind, int32_t entry ) {

		if ( entry < 0 || entry >= finder.entries.count ( ) )
			return;

		const wchar_t* name = finder.entries [ static_cast < size_t > ( entry ) ].name.get ( );

		for ( const char* c = kind; *c; c++ )
			body.push ( *c );

		body.push ( ' ' );

		for ( const wchar_t* c = name; *c; c++ )
			body.push ( static_cast < char > ( *c ) );

		body.push ( '\n' );

	};

	for ( int32_t entry : finder.favorites )
		line ( "pin", entry );

	for ( int32_t entry : finder.recent )
		line ( "recent", entry );

	body.push ( 0 );
	files::write_later ( path.text ( ), body.data ( ), body.count ( ) - 1 );

}

void shell::app::filter_finder ( ) {

	finder.shown.clear ( );
	finder.tags.clear ( );
	finder.query_seen = finder.query.revision;
	finder.workspace_seen = current_workspace;
	finder.marks_seen = finder.marks;
	finder.pick = 0;
	finder.list_scroll.offset = 0.0f;

	int32_t count = finder.entries.count ( );
	auto has = [ & ] ( int32_t entry ) {

		for ( int32_t shown : finder.shown )
			if ( shown == entry )
				return true;

		return false;

	};
	auto pinned = [ & ] ( int32_t entry ) {

		for ( int32_t item : finder.favorites )
			if ( item == entry )
				return true;

		return false;

	};

	if ( !finder.query.length ) {

		for ( int32_t entry : finder.recent )
			if ( entry >= 0 && entry < count && !has ( entry ) ) {

				finder.shown.push ( entry );
				finder.tags.push ( 1 );

			}

		for ( int32_t entry : finder.favorites )
			if ( entry >= 0 && entry < count && !has ( entry ) ) {

				finder.shown.push ( entry );
				finder.tags.push ( 2 );

			}

		const char* suggested = finder_suggestions [ base::clamp ( current_workspace, 0, 8 ) ];

		while ( *suggested ) {

			char token [ 64 ] = { };
			int32_t n = 0;

			while ( *suggested && *suggested != ',' && n < 63 )
				token [ n++ ] = *suggested++;

			if ( *suggested == ',' )
				suggested++;

			for ( int32_t e = 0; e < count; e++ )
				if ( !has ( e ) && finder_listed ( token, finder.entries [ static_cast < size_t > ( e ) ].name.get ( ) ) ) {

					finder.shown.push ( e );
					finder.tags.push ( 3 );

				}

		}

		for ( int32_t e = 0; e < count; e++ )
			if ( !has ( e ) ) {

				finder.shown.push ( e );
				finder.tags.push ( pinned ( e ) ? 2 : 0 );

			}

		return;

	}

	base::list < int32_t > scores;

	for ( int32_t e = 0; e < count; e++ ) {

		int32_t score = finder_score ( finder.entries [ static_cast < size_t > ( e ) ], finder.query.text );

		if ( score <= 0 )
			continue;

		size_t at = static_cast < size_t > ( scores.count ( ) );

		finder.shown.push ( e );
		scores.push ( score );

		while ( at > 0 && scores [ at - 1 ] < scores [ at ] ) {

			base::swap ( scores [ at - 1 ], scores [ at ] );
			base::swap ( finder.shown [ at - 1 ], finder.shown [ at ] );
			at--;

		}

	}

	for ( int32_t shown : finder.shown )
		finder.tags.push ( pinned ( shown ) ? 2 : 0 );

	for ( int32_t i = 0; finder.want_entry >= 0 && i < finder.shown.count ( ); i++ )
		if ( finder.shown [ static_cast < size_t > ( i ) ] == finder.want_entry )
			finder.pick = i;

}

void shell::app::open_finder ( const wchar_t* query ) {

	finder.open = true;
	finder.focus_query = true;
	set_field_text ( finder.query, query ? query : L"" );
	pending = base::max ( pending, 3 );

}

void shell::app::close_finder ( ) {

	finder.open = false;
	finder.focus_value = -1;

	if ( focused_field == &finder.query )
		focused_field = nullptr;

	for ( plugin::field& value : finder.values )
		if ( focused_field == &value )
			focused_field = nullptr;

	if ( !focused_field )
		focus_id = 0;

	pending = base::max ( pending, 3 );

}

void shell::app::finder_form ( int32_t entry ) {

	if ( finder.form == entry )
		return;

	finder.form = entry;
	finder.reply = base::text ( L"" );
	finder.reply_ok = true;
	finder.form_scroll.offset = 0.0f;

	for ( plugin::field& value : finder.values )
		set_field_text ( value, L"" );

}

bool shell::app::run_finder ( ) {

	if ( !tool || finder.form < 0 || finder.form >= finder.entries.count ( ) )
		return false;

	const finder_entry& entry = finder.entries [ static_cast < size_t > ( finder.form ) ];
	base::list < plugin::mcp_argument > passed;

	for ( int32_t k = 0; k < entry.inputs.count ( ) && k < finder_input_room; k++ )
		if ( finder.values [ k ].length > 0 )
			passed.push ( plugin::mcp_argument { entry.inputs [ static_cast < size_t > ( k ) ].name.get ( ), finder.values [ k ].text } );

	bool ok = call_tool ( finder.form, passed.data ( ), passed.count ( ), finder.reply );

	finder.reply_ok = ok;

	int32_t kept = finder.form;

	for ( int32_t i = 0; i < finder_recent_room; i++ ) {

		int32_t previous = finder.recent [ i ];

		finder.recent [ i ] = kept;

		if ( previous == finder.form )
			break;

		kept = previous;

	}

	save_finder_marks ( );
	pending = base::max ( pending, 3 );

	return ok;

}

void shell::app::finder_pin ( int32_t entry ) {

	for ( int32_t i = 0; i < finder.favorites.count ( ); i++ )
		if ( finder.favorites [ static_cast < size_t > ( i ) ] == entry ) {

			finder.favorites.remove_at ( static_cast < size_t > ( i ) );
			finder.marks++;
			save_finder_marks ( );

			return;

		}

	if ( finder.favorites.count ( ) < finder_favorite_room ) {

		finder.favorites.push ( entry );
		finder.marks++;
		save_finder_marks ( );

	}

}

bool shell::app::finder_key ( uint32_t code ) {

	int32_t action = action_for_key ( code );

	if ( action >= 0 && key_app_action ( key_actions [ action ].id ) == app_action::FINDER ) {

		if ( finder.open )
			close_finder ( );
		else
			open_finder ( nullptr );

		return true;

	}

	if ( !finder.open )
		return false;

	if ( code == keys::ESCAPE ) {

		close_finder ( );

		return true;

	}

	if ( code == keys::TAB && finder.form >= 0 && finder.form < finder.entries.count ( ) ) {

		int32_t inputs = base::min ( finder.entries [ static_cast < size_t > ( finder.form ) ].inputs.count ( ), finder_input_room );
		int32_t at = -1;

		for ( int32_t k = 0; k < inputs; k++ )
			if ( focused_field == &finder.values [ k ] )
				at = k;

		at += key_shift ? -1 : 1;

		if ( at >= 0 && at < inputs )
			finder.focus_value = at;
		else
			finder.focus_query = true;

		pending = base::max ( pending, 2 );

		return true;

	}

	int32_t step = code == keys::UP ? -1 : code == keys::DOWN ? 1 : code == keys::PRIOR ? -8 : code == keys::NEXT ? 8 : 0;

	if ( !step || ( focused_field && focused_field != &finder.query ) )
		return false;

	finder.pick = base::clamp ( finder.pick + step, 0, base::max ( finder.shown.count ( ) - 1, 0 ) );

	float row_top = static_cast < float > ( finder.pick ) * finder_row;

	if ( row_top < finder.list_scroll.offset )
		finder.list_scroll.offset = row_top;
	else if ( row_top + finder_row > finder.list_scroll.offset + finder.list_height )
		finder.list_scroll.offset = row_top + finder_row - finder.list_height;

	pending = base::max ( pending, 2 );

	return true;

}

void shell::app::draw_finder_button ( math::rect area ) {

	uint64_t id = make_id ( "finder_button" );
	plugin::widget& item = state ( id );
	bool wide = area.w > 60.0f;

	if ( interact ( id, area, item ) )
		open_finder ( nullptr );

	canvas.outline ( area, theme::radius, ink ( plugin::tone::SUNKEN ), 1.0f, item.hover > 0.5f ? ink ( plugin::tone::LINE_STRONG ) : ink ( plugin::tone::LINE ) );
	canvas.icon ( icons::SEARCH, math::vec2 ( area.x + ( wide ? 14.0f : area.w * 0.5f ), area.center ( ).y ), 11.0f, ink ( plugin::tone::INK_SOFT ) );

	if ( wide ) {

		base::writer keys_text;
		key_chord first = bindings_ready ? bindings [ base::max ( find_key_action ( L"finder" ), 0 ) ] [ 0 ] : key_actions [ 0 ].first;

		chord_text ( first, keys_text );
		canvas.text ( keys_text.text ( ), render::font::TINY, math::vec2 ( area.right ( ) - 10.0f, area.center ( ).y ), ink ( plugin::tone::INK_FAINT ), render::align::RIGHT );
		canvas.text ( L"Search commands", render::font::SMALL, math::vec2 ( area.x + 28.0f, area.center ( ).y ), ink ( plugin::tone::INK_FAINT ), render::align::LEFT, area.w - 76.0f );

	}

	if ( item.hover > 0.5f )
		wanted_cursor = plugin::pointer::HAND;

	tip ( id, L"Find any command by describing it in plain words, read what it does and run it with labeled inputs (Ctrl+K or F3)", area );

}

void shell::app::draw_finder ( ) {

	if ( !tool ) {

		finder.open = false;

		return;

	}

	if ( !finder.built )
		build_finder ( );

	if ( finder.query.revision != finder.query_seen || finder.workspace_seen != current_workspace || finder.marks != finder.marks_seen )
		filter_finder ( );

	math::rect scrim ( 0.0f, title_area.bottom ( ), w, h - title_area.bottom ( ) );
	uint64_t scrim_id = make_id ( "finder_scrim" );

	if ( interact ( scrim_id, scrim, state ( scrim_id ) ) ) {

		close_finder ( );

		return;

	}

	canvas.fill ( scrim, 0.0f, ink ( plugin::tone::BASE ).fade ( 0.6f ) );

	float panel_w = math::floor ( base::min ( finder_width, w - 32.0f ) );
	float panel_h = math::floor ( base::min ( finder_height, scrim.h - 32.0f ) );
	math::rect panel ( math::round ( w * 0.5f - panel_w * 0.5f ), title_area.bottom ( ) + 12.0f, panel_w, panel_h );
	uint64_t panel_id = make_id ( "finder_panel" );

	interact ( panel_id, panel, state ( panel_id ) );
	canvas.outline ( panel, 8.0f, ink ( plugin::tone::PANEL ), 1.0f, ink ( plugin::tone::LINE_STRONG ) );

	math::rect search ( panel.x + 12.0f, panel.y + 12.0f, panel.w - 24.0f, 34.0f );
	uint64_t search_id = make_id ( "finder_query" );

	if ( finder.focus_query ) {

		focus ( search_id, finder.query, true );
		finder.focus_query = false;

	}

	bool entered = text_field ( search_id, finder.query, search, L"Search commands in plain words: light, export, smooth, bone, render", icons::SEARCH, render::font::UI );

	if ( finder.query.revision != finder.query_seen )
		filter_finder ( );

	float top = search.bottom ( ) + 12.0f;
	float list_w = math::floor ( panel.w * 0.4f );
	math::rect list_area ( panel.x + 8.0f, top + 18.0f, list_w, panel.bottom ( ) - top - 26.0f );
	base::writer caption;

	if ( finder.query.length )
		caption.number ( finder.shown.count ( ) ).add ( finder.shown.count ( ) == 1 ? L" MATCH" : L" MATCHES" );
	else
		caption.add ( L"START HERE IN " ).add ( workspace_names [ base::clamp ( current_workspace, 0, workspace_count - 1 ) ] ).add ( L", THEN EVERY COMMAND" );

	canvas.text ( caption.text ( ), render::font::TINY, math::vec2 ( panel.x + 16.0f, top + 6.0f ), ink ( plugin::tone::INK_FAINT ), render::align::LEFT, list_w - 8.0f );

	uint64_t list_id = make_id ( "finder_list" );
	float content = static_cast < float > ( finder.shown.count ( ) ) * finder_row;

	finder.list_height = list_area.h;
	scroll_region ( list_id, list_area );
	finder.list_scroll.offset = base::clamp ( finder.list_scroll.offset - take_wheel ( list_id ) * finder_row * 2.0f, 0.0f, base::max ( content - list_area.h, 0.0f ) );
	canvas.push_clip ( list_area );

	int32_t first = static_cast < int32_t > ( finder.list_scroll.offset / finder_row );

	for ( int32_t i = base::max ( first, 0 ); i < finder.shown.count ( ); i++ ) {

		math::rect row ( list_area.x, list_area.y + static_cast < float > ( i ) * finder_row - finder.list_scroll.offset, list_area.w, finder_row - 2.0f );

		if ( row.y > list_area.bottom ( ) )
			break;

		const finder_entry& entry = finder.entries [ static_cast < size_t > ( finder.shown [ static_cast < size_t > ( i ) ] ) ];
		uint64_t row_id = make_id ( "finder_row", i );
		plugin::widget& item = state ( row_id );

		if ( interact ( row_id, row, item ) )
			finder.pick = i;

		if ( i == finder.pick )
			canvas.fill ( row, theme::radius, ink ( plugin::tone::SELECT ) );
		else if ( item.hover > 0.5f )
			canvas.fill ( row, theme::radius, ink ( plugin::tone::HOVER ) );

		const wchar_t* tag = finder_tag_names [ base::clamp ( finder.tags [ static_cast < size_t > ( i ) ], 0, 3 ) ];
		float tag_w = tag [ 0 ] ? math::ceil ( canvas.measure ( tag, render::font::TINY ) ) + 12.0f : 0.0f;

		canvas.text ( entry.title.get ( ), render::font::UI_STRONG, math::vec2 ( row.x + 10.0f, row.y + 14.0f ), ink ( plugin::tone::INK ), render::align::LEFT, row.w - 20.0f - tag_w );

		if ( tag [ 0 ] )
			canvas.text ( tag, render::font::TINY, math::vec2 ( row.right ( ) - 10.0f, row.y + 14.0f ), ink ( plugin::tone::ACCENT ), render::align::RIGHT );

		canvas.preview = true;
		canvas.text ( entry.summary.get ( ), render::font::SMALL, math::vec2 ( row.x + 10.0f, row.y + 30.0f ), ink ( plugin::tone::INK_FAINT ), render::align::LEFT, row.w - 20.0f );
		canvas.preview = false;

	}

	canvas.pop_clip ( );

	math::rect detail ( list_area.right ( ) + 14.0f, top, panel.right ( ) - list_area.right ( ) - 26.0f, panel.bottom ( ) - top - 12.0f );

	canvas.fill ( math::rect ( detail.x - 7.0f, top, 1.0f, detail.h ), 0.0f, ink ( plugin::tone::LINE ) );

	if ( finder.shown.empty ( ) ) {

		canvas.paragraph ( L"Nothing matches. Try fewer or simpler words, such as \"light\", \"smooth\" or \"export\".", render::font::UI, math::vec2 ( detail.x, detail.y + 4.0f ), detail.w, ink ( plugin::tone::INK_SOFT ) );

		return;

	}

	finder.pick = base::clamp ( finder.pick, 0, finder.shown.count ( ) - 1 );
	finder_form ( finder.shown [ static_cast < size_t > ( finder.pick ) ] );

	const finder_entry& entry = finder.entries [ static_cast < size_t > ( finder.form ) ];
	bool run = false;

	if ( finder.want_entry >= 0 && finder.want_entry == finder.form ) {

		base::list < base::text > names;
		base::list < base::text > given;
		int32_t first_empty = -1;

		split_action_args ( finder.prefill.get ( ), names, given );

		for ( int32_t k = 0; k < entry.inputs.count ( ) && k < finder_input_room; k++ ) {

			for ( int32_t a = 0; a < names.count ( ); a++ )
				if ( base::same_text ( names [ static_cast < size_t > ( a ) ].get ( ), entry.inputs [ static_cast < size_t > ( k ) ].name.get ( ) ) )
					set_field_text ( finder.values [ k ], given [ static_cast < size_t > ( a ) ].get ( ) );

			if ( first_empty < 0 && !finder.values [ k ].length && entry.inputs [ static_cast < size_t > ( k ) ].needed )
				first_empty = k;

		}

		finder.focus_value = first_empty >= 0 ? first_empty : ( entry.inputs.empty ( ) ? -1 : 0 );
		finder.want_entry = -1;
		finder.prefill = base::text ( L"" );

	}

	if ( entered && ( entry.inputs.empty ( ) || finder.values [ 0 ].length > 0 ) )
		run = true;
	else if ( entered )
		finder.focus_value = 0;

	math::rect footer ( detail.x, detail.bottom ( ) - 34.0f, detail.w, 34.0f );
	float body_bottom = footer.y - 10.0f;
	math::rect reply_area;

	if ( !finder.reply.empty ( ) ) {

		reply_area = math::rect ( detail.x, footer.y - 106.0f, detail.w, 96.0f );
		body_bottom = reply_area.y - 10.0f;

	}

	math::rect body ( detail.x, detail.y, detail.w, base::max ( body_bottom - detail.y, 40.0f ) );
	uint64_t body_id = make_id ( "finder_body" );

	scroll_region ( body_id, body );

	float wheel = take_wheel ( body_id );

	canvas.push_clip ( body );

	float y = body.y - finder.form_scroll.offset;
	bool pinned = false;

	for ( int32_t item : finder.favorites )
		pinned = pinned || item == finder.form;

	canvas.text ( entry.title.get ( ), render::font::UI_STRONG, math::vec2 ( body.x, y + 12.0f ), ink ( plugin::tone::INK ), render::align::LEFT, body.w - 40.0f );

	if ( pinned )
		canvas.fill ( math::rect ( body.right ( ) - 26.0f, y, 24.0f, 24.0f ), theme::radius, ink ( plugin::tone::SELECT ) );

	if ( icon_button ( make_id ( "finder_pin" ), math::vec2 ( body.right ( ) - 14.0f, y + 12.0f ), 24.0f, icons::PIN, 12.0f, pinned ? L"Unpin: stop keeping this command at the top of the list" : L"Pin: keep this command at the top of the list" ) )
		finder_pin ( finder.form );

	y += 28.0f;

	base::writer name;

	if ( entry.index >= models::addon_index_base )
		name.add ( L"Also a console command: " ).add ( entry.name.get ( ) ).add ( L"; model_addons runs it over MCP" );
	else
		name.add ( L"Also an MCP tool: " ).add ( entry.name.get ( ) );
	canvas.text ( name.text ( ), render::font::SMALL, math::vec2 ( body.x, y + 6.0f ), ink ( plugin::tone::INK_FAINT ), render::align::LEFT, body.w );
	y += 22.0f;
	y += canvas.paragraph ( entry.about.get ( ), render::font::SMALL, math::vec2 ( body.x, y ), body.w, ink ( plugin::tone::INK_SOFT ) ) + 14.0f;

	if ( entry.inputs.empty ( ) ) {

		canvas.text ( L"No inputs. Press Run or Enter.", render::font::SMALL, math::vec2 ( body.x, y + 6.0f ), ink ( plugin::tone::INK_FAINT ) );
		y += 22.0f;

	} else {

		canvas.text ( L"INPUTS", render::font::TINY, math::vec2 ( body.x, y + 4.0f ), ink ( plugin::tone::INK_FAINT ) );
		y += 16.0f;

	}

	for ( int32_t k = 0; k < entry.inputs.count ( ) && k < finder_input_room; k++ ) {

		const finder_input& input = entry.inputs [ static_cast < size_t > ( k ) ];
		float label_w = math::ceil ( canvas.measure ( input.name.get ( ), render::font::UI_STRONG ) );

		canvas.text ( input.name.get ( ), render::font::UI_STRONG, math::vec2 ( body.x, y + 8.0f ), ink ( plugin::tone::INK ) );

		if ( input.needed )
			canvas.text ( L"required", render::font::SMALL, math::vec2 ( body.x + label_w + 8.0f, y + 8.0f ), ink ( plugin::tone::ACCENT ) );

		y += 18.0f;

		if ( !input.about.empty ( ) )
			y += canvas.paragraph ( input.about.get ( ), render::font::SMALL, math::vec2 ( body.x, y ), body.w, ink ( plugin::tone::INK_FAINT ) ) + 4.0f;

		uint64_t value_id = make_id ( "finder_value", k );

		if ( finder.focus_value == k ) {

			focus ( value_id, finder.values [ k ], true );
			finder.focus_value = -1;

		}

		bool submitted = false;

		y += draw_input ( value_id, input, finder.values [ k ], math::rect ( body.x, y, body.w, finder_field ), submitted ) + 12.0f;

		if ( submitted )
			run = true;

	}

	float form_content = y + finder.form_scroll.offset - body.y;

	finder.form_scroll.offset = base::clamp ( finder.form_scroll.offset - wheel * 40.0f, 0.0f, base::max ( form_content - body.h, 0.0f ) );
	canvas.pop_clip ( );

	if ( !finder.reply.empty ( ) ) {

		canvas.outline ( reply_area, theme::radius, ink ( plugin::tone::SUNKEN ), 1.0f, finder.reply_ok ? ink ( plugin::tone::LINE ) : ink ( plugin::tone::DANGER ) );
		canvas.push_clip ( math::rect ( reply_area.x + 8.0f, reply_area.y + 6.0f, reply_area.w - 16.0f, reply_area.h - 12.0f ) );
		canvas.paragraph ( finder.reply.get ( ), render::font::SMALL, math::vec2 ( reply_area.x + 8.0f, reply_area.y + 6.0f ), reply_area.w - 16.0f, finder.reply_ok ? ink ( plugin::tone::INK_SOFT ) : ink ( plugin::tone::DANGER ) );
		canvas.pop_clip ( );

	}

	canvas.text ( L"Enter runs   Up Down pick   Esc closes", render::font::SMALL, math::vec2 ( footer.x, footer.center ( ).y ), ink ( plugin::tone::INK_FAINT ), render::align::LEFT, footer.w - 130.0f );

	if ( button ( make_id ( "finder_run" ), math::rect ( footer.right ( ) - 110.0f, footer.y, 110.0f, footer.h ), L"Run", icons::PLAY, true ) )
		run = true;

	if ( run )
		run_finder ( );

}