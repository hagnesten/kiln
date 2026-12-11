#include "editor/views/inspector/inspector.h"
#include "editor/views/outliner/outliner.h"
#include "editor/tools/effects/effects.h"
#include "editor/views/selection/selection.h"
#include "editor/views/sculpt_tools/sculpt_tools.h"
#include "editor/views/scene_inspector/scene_inspector.h"
#include "editor/views/here_panel/here_panel.h"
#include "editor/views/send_panel/send_panel.h"
#include "editor/views/sound_panel/sound_panel.h"
#include "editor/views/motion_panel/motion_panel.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

void models::kv3_value_text ( const assets::kv3_tree& tree, int32_t item, base::writer& out ) {

	const assets::kv3_item& node = tree.items [ static_cast < size_t > ( item ) ];

	switch ( node.kind ) {

		case assets::kv3_kind::BOOLEAN: out.add ( node.integer ? L"true" : L"false" ); break;
		case assets::kv3_kind::INTEGER: out.add ( node.integer < 0 ? L"-" : L"" ).number ( node.integer < 0 ? -node.integer : node.integer ); break;
		case assets::kv3_kind::REAL: out.add ( node.real < 0.0 ? L"-" : L"" ).fixed ( node.real < 0.0 ? -node.real : node.real, 3 ); break;
		case assets::kv3_kind::STRING: out.add ( node.text.get ( ) ? node.text.get ( ) : L"" ); break;
		case assets::kv3_kind::BLOB: out.number ( node.blob.count ( ) ).add ( L" bytes" ); break;
		case assets::kv3_kind::ARRAY: out.number ( node.children.count ( ) ).add ( node.children.count ( ) == 1 ? L" item" : L" items" ); break;
		case assets::kv3_kind::OBJECT: out.number ( node.children.count ( ) ).add ( L" fields" ); break;
		default: out.add ( L"null" ); break;

	}

}

void models::editor::draw_model_history ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	float y = area.y + 6.0f;
	int32_t jump = -1;

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( math::rect ( area.x, area.y, 1.0f, area.h ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::HISTORY, math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 11.0f, ink ( tone::INK_SOFT ) );
	c.text ( base::writer ( ).add ( L"History  " ).number ( model_steps.steps.count ( ) + model_scene_undo.count ( ) + model_scene_redo.count ( ) ).text ( ), render::font::SMALL_STRONG, math::vec2 ( left + 20.0f, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );

	if ( icon_button ( make_id ( "model_redo" ), math::vec2 ( right - 10.0f, y + row_h * 0.5f ), 22.0f, icons::REDO, 11.0f, L"Redo (Ctrl+Y)" ) )
		model_redo_any ( );

	if ( icon_button ( make_id ( "model_undo" ), math::vec2 ( right - 34.0f, y + row_h * 0.5f ), 22.0f, icons::UNDO, 11.0f, L"Undo (Ctrl+Z): model edits and scene changes alike" ) )
		model_undo_any ( );

	if ( icon_button ( make_id ( "model_history_keep" ), math::vec2 ( right - 58.0f, y + row_h * 0.5f ), 22.0f, model_history_saved ? icons::LOCK : icons::PIN, 11.0f, model_history_saved ? L"Saved with the project: every step comes back when it opens. Click to keep history in memory only" : L"Kept in memory only. Click to save every step with the project" ) ) {

		base::writer note;

		model_undo_history ( model_history_saved ? L"off" : L"keep", note );
		model_save_note = base::text ( note.text ( ) );

	}

	c.text ( model_history_saved ? L"saved with project" : L"memory only", render::font::SMALL, math::vec2 ( right - 74.0f, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::RIGHT );

	y += row_h + 4.0f;
	c.push_clip ( area );

	bool scene_last = !model_scene_undo.empty ( ) && model_scene_undo [ static_cast < size_t > ( model_scene_undo.count ( ) - 1 ) ].model_at == model_steps.at;

	auto label_height = [ & ] ( const wchar_t* label, float room ) {

		if ( c.measure ( label, render::font::SMALL ) <= room )
			return row_h;

		return c.paragraph ( label, render::font::SMALL, math::vec2 ( left, y ), room, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ) ) + 10.0f;

	};
	auto label_draw = [ & ] ( const wchar_t* label, float x, float room, float tall, render::color tint ) {

		if ( tall <= row_h )
			c.text ( label, render::font::SMALL, math::vec2 ( x, y + row_h * 0.5f ), tint, render::align::LEFT, room );
		else
			c.paragraph ( label, render::font::SMALL, math::vec2 ( x, y + 5.0f ), room, tint );

	};
	auto scene_row = [ & ] ( const scene_step& step, bool done, bool current ) {

		float tall = label_height ( step.label.get ( ), right - left - 16.0f );
		math::rect line ( area.x + 4.0f, y, area.w - 8.0f, tall );

		if ( current )
			c.fill ( line, metric::radius, ink ( tone::SELECT ) );

		c.icon ( step.patches.empty ( ) ? icons::LAYERS : icons::COLOR, math::vec2 ( left + 4.0f, y + row_h * 0.5f ), 10.0f, done ? ink ( tone::INK_SOFT ) : ink ( tone::INK_FAINT ) );
		label_draw ( step.label.get ( ), left + 16.0f, right - left - 16.0f, tall, done ? ink ( tone::INK ) : ink ( tone::INK_FAINT ) );
		y += tall;

	};

	for ( int32_t k = -1; k < model_steps.steps.count ( ) && y < area.bottom ( ); k++ ) {

		const wchar_t* label = k < 0 ? L"Opened" : model_steps.steps [ static_cast < size_t > ( k ) ].label.get ( );
		float tall = label_height ( label, right - left );
		math::rect line ( area.x + 4.0f, y, area.w - 8.0f, tall );
		uint64_t id = make_id ( "model_history_row", k + 1 );
		plugin::widget& row = state ( id );
		bool current = k + 1 == model_steps.at && !scene_last;
		bool future = k + 1 > model_steps.at;

		if ( interact ( id, line, row ) )
			jump = k + 1;

		if ( current )
			c.fill ( line, metric::radius, ink ( tone::SELECT ) );
		else if ( row.hover > 0.5f )
			c.fill ( line, metric::radius, ink ( tone::HOVER ) );

		label_draw ( label, left, right - left, tall, future ? ink ( tone::INK_FAINT ) : ink ( tone::INK ) );
		y += tall;

		for ( int32_t s = 0; s < model_scene_undo.count ( ) && y < area.bottom ( ); s++ )
			if ( model_scene_undo [ static_cast < size_t > ( s ) ].model_at == k + 1 )
				scene_row ( model_scene_undo [ static_cast < size_t > ( s ) ], true, scene_last && s == model_scene_undo.count ( ) - 1 );

		for ( int32_t s = model_scene_redo.count ( ) - 1; s >= 0 && y < area.bottom ( ); s-- )
			if ( model_scene_redo [ static_cast < size_t > ( s ) ].model_at == k + 1 )
				scene_row ( model_scene_redo [ static_cast < size_t > ( s ) ], false, false );

	}
	c.pop_clip ( );

	if ( jump >= 0 )
		model_go ( jump );

}

void models::editor::draw_model_inspector ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	uint64_t scroll_id = make_id ( "model_inspector_scroll" );

	if ( model_sculpt_on && area.h > sculpt_panel_height + metric::list_row * 2.0f ) {

		draw_sculpt_tools ( math::rect ( area.x, area.y, area.w, sculpt_panel_height ) );
		area.y += sculpt_panel_height;
		area.h -= sculpt_panel_height;

	}

	if ( !model_selection.empty ( ) && area.h > selection_panel_height + metric::list_row * 2.0f ) {

		draw_selection_tools ( math::rect ( area.x, area.y, area.w, selection_panel_height ) );
		area.y += selection_panel_height;
		area.h -= selection_panel_height;

	}

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, 1.0f, area.h ), 0.0f, ink ( tone::LINE ) );
	scroll_region ( scroll_id, area );
	inspector_scroll.target = base::max ( inspector_scroll.target - take_wheel ( scroll_id ) * 40.0f, 0.0f );
	inspector_scroll.offset += ( inspector_scroll.target - inspector_scroll.offset ) * 0.35f;
	c.push_clip ( area );

	float y = draw_render_queue ( area, area.y + 10.0f - inspector_scroll.offset );

	y = draw_here_panel ( area, y - 4.0f );
	y = draw_auto_rig_panel ( area, y );

	if ( model_pencil_on )
		y = draw_pencil_panel ( area, y );

	if ( model_pencil_on || !model_strokes.empty ( ) )
		y = draw_pencil_mod_panel ( area, y );

	if ( model_tex_on )
		y = draw_tex_panel ( area, y );

	if ( model_tex_on || model_uv_mesh >= 0 )
		y = draw_udim_panel ( area, y );

	if ( model_vpaint_on )
		y = draw_vertex_paint_panel ( area, y );

	if ( scene_links_of ( model_scene_pick ) ) {

		float end = draw_scene_inspector ( area, y );
		float most = base::max ( end + inspector_scroll.offset - area.bottom ( ) + 12.0f, 0.0f );

		inspector_scroll.target = base::min ( inspector_scroll.target, most );
		c.pop_clip ( );

		return;

	}

	if ( outline_pick < 0 || outline_pick >= model_outline.count ( ) ) {

		c.text ( L"Pick an item in the outline to see its fields.", render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left );

		float end = draw_tracking_panel ( area, draw_alembic_panel ( area,draw_send_panel ( area, draw_motion_panel ( area, draw_sound_panel ( area, draw_realtime_panel ( area, draw_live_panel ( area, draw_line_art_panel ( area, draw_render_settings ( area, y + row_h + 6.0f ) ) ) ) ) ) ) ) );
		float most = base::max ( end + inspector_scroll.offset - area.bottom ( ) + 12.0f, 0.0f );

		inspector_scroll.target = base::min ( inspector_scroll.target, most );
		c.pop_clip ( );

		return;

	}

	const assets::outline_item& picked = model_outline [ static_cast < size_t > ( outline_pick ) ];

	c.icon ( outline_glyph ( picked.kind ), math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 11.0f, ink ( tone::INK_SOFT ) );
	bool fits = picked.kind == assets::outline_kind::HITBOX;

	c.text ( picked.name.get ( ) && *picked.name.get ( ) ? picked.name.get ( ) : L"(unnamed)", render::font::UI_STRONG, math::vec2 ( left + 20.0f, y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, right - left - 20.0f - ( fits ? 28.0f : 0.0f ) );

	if ( fits && icon_button ( make_id ( "model_fit_hitbox" ), math::vec2 ( right - 10.0f, y + row_h * 0.5f ), 22.0f, icons::FULL_SCREEN, 11.0f, L"Fit to the vertices weighted to its bone" ) ) {

		c.pop_clip ( );
		model_fit_hitbox ( outline_pick );

		return;

	}
	y += row_h + 8.0f;

	if ( picked.kind == assets::outline_kind::ATTACHMENT ) {

		y = draw_attachment_tools ( y, left, right );
		y = draw_attachment_effect ( y, left, right );

	}

	if ( picked.kind == assets::outline_kind::BONE ) {

		y = draw_bone_tools ( y, left, right );
		y = draw_bone_constraints ( y, left, right );
		y = draw_pose_library ( y, left, right );

	}

	if ( picked.kind == assets::outline_kind::MESH || picked.kind == assets::outline_kind::PHYSICS )
		y = draw_mesh_tools ( y, left, right );

	if ( picked.kind == assets::outline_kind::MESH ) {

		y = draw_model_modifier_panel ( y, left, right );
		y = draw_detail_panel ( y, left, right );

	}

	if ( picked.kind == assets::outline_kind::MATERIAL && picked.name.get ( ) && *picked.name.get ( ) ) {

		uint64_t shader_id = make_id ( "material_shader" );
		math::rect shader_box ( left, y, right - left, 26.0f );

		if ( button ( shader_id, shader_box, L"Shader nodes", icons::COLOR, false ) ) {

			base::writer note;
			wchar_t stem [ 128 ] = { };
			const wchar_t* name = picked.name.get ( );
			const wchar_t* start = name;
			int32_t n = 0;

			for ( const wchar_t* at = name; *at; at++ )
				if ( *at == L'/' || *at == L'\\' )
					start = at + 1;

			while ( start [ n ] && start [ n ] != L'.' && n < 127 ) {

				stem [ n ] = start [ n ];
				n++;

			}

			const wchar_t* match = stem;

			for ( const pbr_material& item : model_pbr )
				if ( !item.match.empty ( ) && base::contains_folded ( name, item.match.get ( ) ) )
					match = item.match.get ( );

			model_shader_op ( L"show", match, nullptr, -1, -1, 0, nullptr, 0.0, 0.0, note );
			model_save_note = base::text ( note.text ( ) );

		}

		tip ( shader_id, L"Open this material's shader nodes under the viewport: textures, noise, ramps and maths that drive its color, roughness, metal and glow in renders", shader_box );
		y += 34.0f;
		y = draw_material_panel ( y, left, right, picked.name.get ( ) );

	}

	if ( picked.block < 0 || picked.block >= model.blocks.count ( ) || !model.blocks [ static_cast < size_t > ( picked.block ) ].structured || picked.node < 0 ) {

		c.pop_clip ( );

		return;

	}

	const assets::kv3_tree& tree = model.blocks [ static_cast < size_t > ( picked.block ) ].tree;
	float key_right = left + ( right - left ) * 0.48f;
	int32_t commit_item = -1;
	uint64_t edit_id = make_id ( "model_inspector_edit" );

	if ( picked.kind == assets::outline_kind::BONE && picked.stat >= 0 ) {

		int32_t skeleton = assets::tree_child ( tree, tree.root, L"m_modelSkeleton" );
		int32_t bone = static_cast < int32_t > ( picked.stat );

		for ( int32_t k = 0; skeleton >= 0 && k < tree.items [ static_cast < size_t > ( skeleton ) ].children.count ( ); k++ ) {

			int32_t list = tree.items [ static_cast < size_t > ( skeleton ) ].children [ static_cast < size_t > ( k ) ];
			const assets::kv3_item& column = tree.items [ static_cast < size_t > ( list ) ];

			if ( column.kind != assets::kv3_kind::ARRAY || bone >= column.children.count ( ) )
				continue;

			int32_t cell = column.children [ static_cast < size_t > ( bone ) ];
			const assets::kv3_item& value_node = tree.items [ static_cast < size_t > ( cell ) ];
			base::writer value;

			if ( value_node.kind == assets::kv3_kind::ARRAY ) {

				for ( int32_t v = 0; v < value_node.children.count ( ); v++ ) {

					if ( v )
						value.add ( L"  " );

					kv3_value_text ( tree, value_node.children [ static_cast < size_t > ( v ) ], value );

				}

			} else
				kv3_value_text ( tree, cell, value );

			if ( c.measure ( column.key.get ( ), render::font::SMALL ) > key_right - left - 6.0f )
				tip ( make_id ( "model_inspect_key", static_cast < int32_t > ( y ) ), column.key.get ( ), math::rect ( left, y, key_right - left, row_h ) );

			c.name_text ( column.key.get ( ), render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), key_right - left - 6.0f );
			c.text ( value.text ( ), render::font::SMALL, math::vec2 ( key_right, y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, right - key_right );
			y += row_h;

		}

		c.pop_clip ( );

		return;

	}
	int32_t rows = 0;
	base::list < int32_t > stack;
	base::list < int32_t > depths;

	stack.push ( picked.node );
	depths.push ( 0 );

	while ( !stack.empty ( ) && rows < inspector_row_limit ) {

		int32_t item = stack [ static_cast < size_t > ( stack.count ( ) - 1 ) ];
		int32_t depth = depths [ static_cast < size_t > ( depths.count ( ) - 1 ) ];
		const assets::kv3_item& node = tree.items [ static_cast < size_t > ( item ) ];

		stack.pop ( );
		depths.pop ( );

		if ( item != picked.node || ( node.kind != assets::kv3_kind::OBJECT && node.kind != assets::kv3_kind::ARRAY ) ) {

			base::writer key;
			base::writer value;
			float indent = left + static_cast < float > ( base::max ( depth - 1, 0 ) ) * 12.0f;

			if ( node.keyed )
				key.add ( node.key.get ( ) );
			else
				key.add ( L"Item " ).number ( assets::tree_position ( tree, item ) );

			kv3_value_text ( tree, item, value );

			if ( y + row_h > area.y && y < area.bottom ( ) ) {

				bool scalar = node.kind == assets::kv3_kind::BOOLEAN || node.kind == assets::kv3_kind::INTEGER || node.kind == assets::kv3_kind::REAL || node.kind == assets::kv3_kind::STRING;
				math::rect cell ( key_right - 4.0f, y + 1.0f, right - key_right + 4.0f, row_h - 2.0f );

				c.text ( key.text ( ), render::font::SMALL, math::vec2 ( indent, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, key_right - indent - 6.0f );

				if ( scalar && inspector_edit_block == picked.block && inspector_edit_item == item ) {

					if ( text_field ( edit_id, inspector_edit, cell, L"", 0, render::font::MONO ) )
						commit_item = item;
					else if ( !focused ( inspector_edit ) && inspector_edit_started + 0.2 < clock )
						inspector_edit_item = -1;

				} else {

					uint64_t cell_id = make_id ( "model_inspector_cell", item );
					plugin::widget& cell_state = state ( cell_id );
					bool clicked = scalar && interact ( cell_id, cell, cell_state );

					if ( scalar && cell_state.hover > 0.5f )
						c.fill ( cell, metric::radius, ink ( tone::HOVER ) );

					c.text ( value.text ( ), render::font::SMALL, math::vec2 ( key_right, y + row_h * 0.5f ), scalar ? ink ( tone::INK ) : ink ( tone::INK_FAINT ), render::align::LEFT, right - key_right );

					if ( clicked ) {

						base::writer start;

						if ( node.kind == assets::kv3_kind::REAL )
							start.add ( node.real < 0.0 ? L"-" : L"" ).fixed ( node.real < 0.0 ? -node.real : node.real, 6 );
						else
							kv3_value_text ( tree, item, start );

						inspector_edit_block = picked.block;
						inspector_edit_item = item;
						inspector_edit_started = clock;
						set_field_text ( inspector_edit, start.text ( ) );
						focus ( edit_id, inspector_edit, true );

					}

				}

			}

			y += row_h;
			rows++;

		}

		if ( node.kind == assets::kv3_kind::OBJECT || node.kind == assets::kv3_kind::ARRAY ) {

			for ( int32_t k = node.children.count ( ) - 1; k >= 0; k-- ) {

				int32_t child = node.children [ static_cast < size_t > ( k ) ];

				if ( !tree.items [ static_cast < size_t > ( child ) ].alive )
					continue;

				stack.push ( child );
				depths.push ( depth + 1 );

			}

		}

	}

	c.pop_clip ( );

	if ( commit_item >= 0 ) {

		base::writer label;

		label.add ( L"Set " ).add ( tree.items [ static_cast < size_t > ( commit_item ) ].keyed ? tree.items [ static_cast < size_t > ( commit_item ) ].key.get ( ) : L"value" );
		inspector_edit_item = -1;
		model_set_value ( picked.block, commit_item, inspector_edit.text, label.text ( ) );

	}

}