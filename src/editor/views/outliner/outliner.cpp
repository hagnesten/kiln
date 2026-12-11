#include "editor/views/outliner/outliner.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

uint32_t models::outline_glyph ( assets::outline_kind kind ) {

	switch ( kind ) {

		case assets::outline_kind::MESH: return icons::GRID;
		case assets::outline_kind::MATERIAL: return icons::COLOR;
		case assets::outline_kind::BODY_GROUP: return icons::LAYERS;
		case assets::outline_kind::LOD: return icons::ZOOM_IN;
		case assets::outline_kind::BONE: return icons::BRANCH;
		case assets::outline_kind::ATTACHMENT: return icons::PIN;
		case assets::outline_kind::HITBOX_SET: return icons::FORM;
		case assets::outline_kind::HITBOX: return icons::FORM;
		case assets::outline_kind::PHYSICS: return icons::BOLT;
		case assets::outline_kind::ANIMATION: return icons::PLAY;
		case assets::outline_kind::SEQUENCE: return icons::VIDEO;
		default: return icons::CHEVRON_DOWN;

	}

}

uint32_t models::scene_glyph ( scene_kind kind ) {

	switch ( kind ) {

		case scene_kind::OBJECT: return icons::PACKAGE;
		case scene_kind::CAMERA: return icons::VIDEO;
		case scene_kind::LIGHT: return icons::SUN;
		case scene_kind::EMPTY: return icons::PIN;
		default: return icons::CHEVRON_DOWN;

	}

}

void models::editor::scene_rows ( base::list < scene_row >& out ) {

	out.clear ( );

	auto add = [ & ] ( scene_ref item, int32_t depth, auto& self ) -> void {

		out.push ( scene_row { item, depth } );

		for ( int32_t kind = 1; kind <= 4 && depth < scene_depth_limit; kind++ ) {

			int32_t count = kind == 1 ? model_objects.count ( ) : kind == 2 ? model_cameras.count ( ) : kind == 3 ? model_lights.count ( ) : model_empties.count ( );

			for ( int32_t i = 0; i < count; i++ ) {

				scene_ref child { static_cast < scene_kind > ( kind ), i };
				const scene_links* links = scene_links_of ( child );

				if ( links && base::same_text ( links->parent.get ( ), scene_name_of ( item ) ) )
					self ( child, depth + 1, self );

			}

		}

	};

	for ( int32_t kind = 1; kind <= 4; kind++ ) {

		int32_t count = kind == 1 ? model_objects.count ( ) : kind == 2 ? model_cameras.count ( ) : kind == 3 ? model_lights.count ( ) : model_empties.count ( );

		for ( int32_t i = 0; i < count; i++ ) {

			scene_ref item { static_cast < scene_kind > ( kind ), i };
			const scene_links* links = scene_links_of ( item );

			if ( !links || links->parent.empty ( ) || scene_find ( links->parent.get ( ) ).kind == scene_kind::NONE )
				add ( item, 0, add );

		}

	}

}

bool models::editor::outline_hidden ( int32_t row ) const {

	for ( int32_t at = model_outline [ static_cast < size_t > ( row ) ].parent; at >= 0; at = model_outline [ static_cast < size_t > ( at ) ].parent ) {

		const assets::outline_item& above = model_outline [ static_cast < size_t > ( at ) ];

		for ( const base::text& closed : outline_closed )
			if ( base::same_text ( closed.get ( ), above.name.get ( ) ) && above.kind == assets::outline_kind::GROUP )
				return true;

	}

	return false;

}

void models::editor::draw_model_outliner ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + 8.0f;
	float right = area.right ( ) - 8.0f;
	uint64_t scroll_id = make_id ( "model_outline_scroll" );

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.right ( ) - 1.0f, area.y, 1.0f, area.h ), 0.0f, ink ( tone::LINE ) );
	scroll_region ( scroll_id, area );
	outline_scroll.target = base::max ( outline_scroll.target - take_wheel ( scroll_id ) * 40.0f, 0.0f );
	outline_scroll.offset += ( outline_scroll.target - outline_scroll.offset ) * 0.35f;
	c.push_clip ( area );

	float y = area.y + 6.0f - outline_scroll.offset;

	for ( int32_t r = 0; r < model_outline.count ( ); r++ ) {

		const assets::outline_item& item = model_outline [ static_cast < size_t > ( r ) ];

		if ( outline_hidden ( r ) )
			continue;

		bool group = item.kind == assets::outline_kind::GROUP;
		math::rect line ( area.x, y, area.w, row_h );
		float indent = left + static_cast < float > ( item.depth ) * outliner_indent;
		uint64_t id = make_id ( "model_outline_row", r );
		plugin::widget& state_of = state ( id );
		bool clicked = y + row_h > area.y && y < area.bottom ( ) && interact ( id, line, state_of );

		if ( r == outline_pick )
			c.fill ( math::rect ( area.x + 4.0f, y, area.w - 8.0f, row_h ), metric::radius, ink ( tone::SELECT ) );
		else if ( state_of.hover > 0.5f )
			c.fill ( math::rect ( area.x + 4.0f, y, area.w - 8.0f, row_h ), metric::radius, ink ( tone::HOVER ) );

		if ( group ) {

			bool closed = false;

			for ( const base::text& name : outline_closed )
				closed = closed || base::same_text ( name.get ( ), item.name.get ( ) );

			c.icon ( closed ? icons::CHEVRON_RIGHT : icons::CHEVRON_DOWN, math::vec2 ( indent + 5.0f, y + row_h * 0.5f ), 9.0f, ink ( tone::INK_SOFT ) );
			float w = c.text ( item.name.get ( ), render::font::SMALL_STRONG, math::vec2 ( indent + 16.0f, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );
			c.text ( base::writer ( ).number ( item.count ).text ( ), render::font::SMALL, math::vec2 ( indent + 22.0f + w, y + row_h * 0.5f ), ink ( tone::INK_FAINT ) );

			if ( clicked ) {

				base::list < base::text > kept;

				for ( const base::text& name : outline_closed )
					if ( !base::same_text ( name.get ( ), item.name.get ( ) ) )
						kept.push ( name );

				if ( kept.count ( ) == outline_closed.count ( ) )
					kept.push ( item.name );

				outline_closed = kept;

			}

		} else {

			base::writer stat;

			if ( item.stat >= 0 && item.kind == assets::outline_kind::MESH )
				stat.number ( item.stat ).add ( L" verts" );
			else if ( item.count > 0 )
				stat.number ( item.count );

			float stat_w = stat.size ( ) ? c.measure ( stat.text ( ), render::font::SMALL ) + 6.0f : 0.0f;

			c.icon ( outline_glyph ( item.kind ), math::vec2 ( indent + 6.0f, y + row_h * 0.5f ), 10.0f, ink ( tone::INK_FAINT ) );
			const wchar_t* full_name = item.name.get ( ) && *item.name.get ( ) ? item.name.get ( ) : L"(unnamed)";
			const wchar_t* shown_name = full_name;
			float name_room = right - indent - 18.0f - stat_w;
			base::writer tail;

			if ( c.measure ( full_name, render::font::SMALL ) > name_room ) {

				for ( const wchar_t* at = full_name; *at; at++ ) {

					if ( *at != L'/' && *at != L'\\' )
						continue;

					tail.clear ( );
					tail.add ( L"\x2026" ).add ( at );

					if ( c.measure ( tail.text ( ), render::font::SMALL ) <= name_room ) {

						shown_name = tail.text ( );

						break;

					}

				}

				tip ( make_id ( "model_outline_name", r ), full_name, math::rect ( indent, y, right - indent, row_h ) );

			}

			c.name_text ( shown_name, render::font::SMALL, math::vec2 ( indent + 18.0f, y + row_h * 0.5f ), ink ( tone::INK ), name_room );

			if ( stat.size ( ) )
				c.text ( stat.text ( ), render::font::SMALL, math::vec2 ( right, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::RIGHT );

			if ( clicked ) {

				outline_pick = r;
				model_scene_pick = scene_ref ( );

			}

		}

		y += row_h;

	}

	base::list < scene_row > rows;

	scene_rows ( rows );

	if ( !rows.empty ( ) ) {

		bool closed = false;

		for ( const base::text& name : outline_closed )
			closed = closed || base::same_text ( name.get ( ), L"Scene" );

		math::rect head ( area.x, y, area.w, row_h );
		uint64_t head_id = make_id ( "model_scene_head" );
		plugin::widget& head_state = state ( head_id );

		if ( y + row_h > area.y && y < area.bottom ( ) && interact ( head_id, head, head_state ) ) {

			base::list < base::text > kept;

			for ( const base::text& name : outline_closed )
				if ( !base::same_text ( name.get ( ), L"Scene" ) )
					kept.push ( name );

			if ( kept.count ( ) == outline_closed.count ( ) )
				kept.push ( base::text ( L"Scene" ) );

			outline_closed = kept;

		}

		if ( head_state.hover > 0.5f )
			c.fill ( math::rect ( area.x + 4.0f, y, area.w - 8.0f, row_h ), metric::radius, ink ( tone::HOVER ) );

		c.icon ( closed ? icons::CHEVRON_RIGHT : icons::CHEVRON_DOWN, math::vec2 ( left + 5.0f, y + row_h * 0.5f ), 9.0f, ink ( tone::INK_SOFT ) );

		float label_w = c.text ( L"Scene", render::font::SMALL_STRONG, math::vec2 ( left + 16.0f, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );

		c.text ( base::writer ( ).number ( rows.count ( ) ).text ( ), render::font::SMALL, math::vec2 ( left + 22.0f + label_w, y + row_h * 0.5f ), ink ( tone::INK_FAINT ) );
		tip ( head_id, L"Objects, cameras, lights and empties placed around the model. Children follow their parent.", head );
		y += row_h;

		for ( int32_t r = 0; !closed && r < rows.count ( ); r++ ) {

			const scene_row& row = rows [ static_cast < size_t > ( r ) ];
			scene_links* links = scene_links_of ( row.ref );
			float indent = left + static_cast < float > ( row.depth + 1 ) * outliner_indent;
			int64_t key = static_cast < int64_t > ( row.ref.kind ) * 1000 + row.ref.index;
			uint64_t id = make_id ( "model_scene_row", key );
			plugin::widget& row_state = state ( id );
			bool visible = y + row_h > area.y && y < area.bottom ( );
			bool picked = model_scene_pick.kind == row.ref.kind && model_scene_pick.index == row.ref.index;
			float toggles = right - outliner_toggle * 2.0f;
			bool hidden = links && links->hidden;
			bool locked = links && links->locked;

			if ( visible && interact ( id, math::rect ( area.x, y, toggles - area.x, row_h ), row_state ) ) {

				model_scene_pick = row.ref;
				outline_pick = -1;
				redraw ( 2 );

			}

			if ( picked )
				c.fill ( math::rect ( area.x + 4.0f, y, area.w - 8.0f, row_h ), metric::radius, ink ( tone::SELECT ) );
			else if ( row_state.hover > 0.5f )
				c.fill ( math::rect ( area.x + 4.0f, y, area.w - 8.0f, row_h ), metric::radius, ink ( tone::HOVER ) );

			c.icon ( scene_glyph ( row.ref.kind ), math::vec2 ( indent + 6.0f, y + row_h * 0.5f ), 10.0f, ink ( tone::INK_FAINT ) );

			bool layered_out = links && !hidden && !scene_shown ( *links );
			float name_w = c.text ( scene_name_of ( row.ref ), render::font::SMALL, math::vec2 ( indent + 18.0f, y + row_h * 0.5f ), hidden || layered_out ? ink ( tone::INK_FAINT ) : ink ( tone::INK ), render::align::LEFT, toggles - indent - 24.0f );

			if ( visible && layered_out )
				tip ( make_id ( "model_scene_layered", key ), L"Hidden by the current view layer, which hides its collection", math::rect ( indent, y, toggles - indent, row_h ) );

			if ( links && !links->collection.empty ( ) )
				c.text ( links->collection.get ( ), render::font::TINY, math::vec2 ( indent + 24.0f + name_w, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, base::max ( toggles - indent - 30.0f - name_w, 0.0f ) );

			if ( visible && icon_button ( make_id ( "model_scene_eye", key ), math::vec2 ( toggles + outliner_toggle * 0.5f, y + row_h * 0.5f ), outliner_toggle, icons::VIEW, 10.0f, hidden ? L"Hidden: click to show it in the viewport and renders" : L"Shown: click to hide it from the viewport and renders" ) ) {

				base::writer note;

				model_scene_node ( hidden ? L"show" : L"hide", scene_name_of ( row.ref ), nullptr, note );
				model_save_note = base::text ( note.text ( ) );

			}

			if ( hidden )
				c.fill ( math::rect ( toggles + 4.0f, y + row_h * 0.5f, outliner_toggle - 8.0f, 1.5f ), 0.0f, ink ( tone::INK_SOFT ) );

			if ( locked )
				c.fill ( math::rect ( toggles + outliner_toggle + 2.0f, y + 3.0f, outliner_toggle - 4.0f, row_h - 6.0f ), metric::radius, ink ( tone::SELECT ) );

			if ( visible && icon_button ( make_id ( "model_scene_lock", key ), math::vec2 ( toggles + outliner_toggle * 1.5f, y + row_h * 0.5f ), outliner_toggle, icons::LOCK, 10.0f, locked ? L"Locked: click to allow moving, renaming and removing it" : L"Unlocked: click to protect it from changes" ) ) {

				base::writer note;

				model_scene_node ( locked ? L"unlock" : L"lock", scene_name_of ( row.ref ), nullptr, note );
				model_save_note = base::text ( note.text ( ) );

			}

			y += row_h;

		}

	}

	c.pop_clip ( );

}