#include "shell/start/start.h"
#include "shell/app/app.h"
#include "shell/theme/theme.h"
#include "shell/chrome/chrome.h"
#include "shell/style/icons/icons.h"
#include "editor/core/core.h"
#include "assets/model_build/model_build.h"
#include "base/writer/writer.h"

const wchar_t* const shell::template_keys [ template_count ] = { L"prop", L"character", L"weapon", L"knife", L"chicken", L"hostage" };

const wchar_t* const shell::template_titles [ template_count ] = { L"Static prop", L"Character", L"Rifle", L"Knife", L"Small creature", L"Civilian" };

const wchar_t* const shell::template_notes [ template_count ] = { L"Mesh, collision hull and LODs", L"Skinned, with hitboxes and joints", L"World weapon with attachments", L"Knife with its viewmodel rig", L"Animated, skinned and ragdolled", L"Civilian character rig" };

const uint32_t shell::template_glyphs [ template_count ] = { icons::PACKAGE, icons::PERSON, icons::BOLT, icons::PENCIL, icons::STAR, icons::PERSON };

const wchar_t* const shell::start_shape_titles [ start_shape_count ] = { L"Box", L"Sphere", L"Cylinder", L"Plane", L"Cone", L"Torus" };

const uint32_t shell::start_shape_glyphs [ start_shape_count ] = { icons::PACKAGE, icons::STAR, icons::LAYERS, icons::GRID, icons::ARROW_UP, icons::REFRESH };

const wchar_t* const shell::starter_keys [ starter_count ] = { L"biped", L"quadruped", L"scene" };

const wchar_t* const shell::starter_titles [ starter_count ] = { L"Biped character", L"Four-legged animal", L"Lit scene" };

const uint32_t shell::starter_glyphs [ starter_count ] = { icons::PERSON, icons::STAR, icons::LAYERS };

void shell::app::draw_start ( math::rect area ) {

	canvas.fill ( area, 0.0f, ink ( plugin::tone::SUNKEN ) );

	math::rect inner ( area.x + 2.0f, area.y + 2.0f, area.w - 4.0f, area.h - 4.0f );

	canvas.fill ( inner, 6.0f, ink ( plugin::tone::BASE ) );

	float column = base::min ( start_column + 420.0f, inner.w - 80.0f );
	float left = math::round ( inner.center ( ).x - column * 0.5f );
	float top = math::round ( base::max ( inner.y + 48.0f, inner.center ( ).y - 250.0f ) );

	draw_logo ( math::rect ( left, top, 56.0f, 56.0f ) );
	canvas.text ( product_name, render::font::DISPLAY, math::vec2 ( left + 72.0f, top + 18.0f ), ink ( plugin::tone::TITLE ) );
	canvas.text ( L"Model, sculpt, rig, animate and render. For stills, video and any game engine.", render::font::UI, math::vec2 ( left + 72.0f, top + 44.0f ), ink ( plugin::tone::INK_SOFT ) );

	float y = top + 92.0f;
	float half = math::floor ( ( column - 12.0f ) * 0.5f );
	models::editor* editor = static_cast < models::editor* > ( tool );

	if ( button ( make_id ( "start_new" ), math::rect ( left, y, half, 34.0f ), L"New model", icons::ADD, true ) && editor ) {

		base::writer note;

		editor->model_new_empty ( L"box", 32.0f, nullptr, nullptr, note );
		editor->model_save_note = base::text ( note.text ( ) );
		pending = base::max ( pending, 3 );

	}

	if ( button ( make_id ( "start_file" ), math::rect ( left + half + 12.0f, y, half, 34.0f ), L"Open a file", icons::FOLDER_OPEN, false ) )
		pending_request = request::OPEN_FILE;

	y += 54.0f;

	canvas.text ( L"START FROM A SHAPE", render::font::TINY, math::vec2 ( left, y ), ink ( plugin::tone::INK_FAINT ) );
	y += 14.0f;

	float shape_w = math::floor ( ( column - 12.0f * static_cast < float > ( start_shape_count - 1 ) ) / static_cast < float > ( start_shape_count ) );

	for ( int32_t i = 0; i < start_shape_count; i++ ) {

		math::rect cell ( left + ( shape_w + 12.0f ) * static_cast < float > ( i ), y, shape_w, 34.0f );

		if ( button ( make_id ( "start_shape", i ), cell, start_shape_titles [ i ], start_shape_glyphs [ i ], false ) && editor ) {

			base::writer note;

			editor->model_new_empty ( assets::build_shape_names [ i ], 32.0f, nullptr, nullptr, note );
			editor->model_save_note = base::text ( note.text ( ) );
			pending = base::max ( pending, 3 );

		}

	}

	y += 54.0f;

	canvas.text ( L"START FROM A TEMPLATE", render::font::TINY, math::vec2 ( left, y ), ink ( plugin::tone::INK_FAINT ) );
	y += 14.0f;

	float starter_w = math::floor ( ( column - 12.0f * static_cast < float > ( starter_count - 1 ) ) / static_cast < float > ( starter_count ) );

	for ( int32_t i = 0; i < starter_count; i++ ) {

		math::rect cell ( left + ( starter_w + 12.0f ) * static_cast < float > ( i ), y, starter_w, 34.0f );

		if ( button ( make_id ( "start_starter", i ), cell, starter_titles [ i ], starter_glyphs [ i ], false ) && editor ) {

			base::writer note;

			editor->model_new_starter ( starter_keys [ i ], nullptr, note );
			editor->model_save_note = base::text ( note.text ( ) );
			pending = base::max ( pending, 3 );

		}

	}

	y += 54.0f;

	canvas.text ( L"GAME TEMPLATES  \x00B7  SOURCE 2", render::font::TINY, math::vec2 ( left, y ), ink ( plugin::tone::INK_FAINT ) );

	float archive_w = math::ceil ( canvas.measure ( archive.ready ? L"Change game archive" : L"Open game archive", render::font::SMALL ) ) + 40.0f;

	if ( button ( make_id ( "start_archive" ), math::rect ( left + column - archive_w, y - 11.0f, archive_w, 24.0f ), archive.ready ? L"Change game archive" : L"Open game archive", icons::LIBRARY, false ) )
		pending_request = request::OPEN_ARCHIVE;

	y += 20.0f;

	float card_w = math::floor ( ( column - 24.0f ) / 3.0f );

	for ( int32_t i = 0; i < template_count; i++ ) {

		math::rect card ( left + ( card_w + 12.0f ) * static_cast < float > ( i % 3 ), y + ( template_card + 12.0f ) * static_cast < float > ( i / 3 ), card_w, template_card );
		uint64_t id = make_id ( "start_template", i );
		plugin::widget& item = state ( id );
		bool clicked = interact ( id, card, item ) && archive.ready;

		canvas.outline ( card, 6.0f, item.hover > 0.5f && archive.ready ? ink ( plugin::tone::RAISED ) : ink ( plugin::tone::PANEL ), 1.0f, item.hover > 0.5f && archive.ready ? ink ( plugin::tone::ACCENT ) : ink ( plugin::tone::LINE ) );
		canvas.icon ( template_glyphs [ i ], math::vec2 ( card.x + 22.0f, card.center ( ).y ), 16.0f, archive.ready ? ink ( plugin::tone::ACCENT ) : ink ( plugin::tone::INK_FAINT ) );
		canvas.text ( template_titles [ i ], render::font::UI_STRONG, math::vec2 ( card.x + 44.0f, card.y + 23.0f ), archive.ready ? ink ( plugin::tone::INK ) : ink ( plugin::tone::INK_SOFT ) );
		canvas.text ( template_notes [ i ], render::font::SMALL, math::vec2 ( card.x + 44.0f, card.y + 43.0f ), ink ( plugin::tone::INK_FAINT ), render::align::LEFT, card.w - 54.0f );

		if ( item.hover > 0.5f && archive.ready )
			wanted_cursor = plugin::pointer::HAND;

		if ( clicked ) {

			tool->script ( L"modelnew", template_keys [ i ] );
			pending = base::max ( pending, 3 );

		}

	}

	y += ( template_card + 12.0f ) * 2.0f + 18.0f;

	if ( archive.ready && editor ) {

		base::writer label;

		label.add ( L"Browse the archive's models" );

		if ( button ( make_id ( "start_browse" ), math::rect ( left, y, half, 32.0f ), label.text ( ), icons::GRID, false ) ) {

			editor->model_browsing = true;
			pending = base::max ( pending, 3 );

		}

		y += 48.0f;

	}

	canvas.text ( L"Opens .kiln projects, FBX, glTF, OBJ, SMD, DMX and Source 2 models. Ctrl+K finds any command by name or description.", render::font::SMALL, math::vec2 ( left, y ), ink ( plugin::tone::INK_FAINT ), render::align::LEFT, column );

}