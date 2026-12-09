#include "editor/views/object_edit_bar/object_edit_bar.h"
#include "editor/tools/object_edit/object_edit.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void models::editor::draw_object_edit_bar ( math::rect view ) {

	if ( model_editing_object.empty ( ) )
		return;

	plugin::painter& c = paint ( );
	float width = base::min ( view.w - 240.0f, 640.0f );
	float button_w = width < 440.0f ? 80.0f : object_edit_button;
	math::rect bar ( math::round ( view.x + 60.0f + ( view.w - 240.0f - width ) * 0.5f ), view.y + 46.0f, width, object_edit_bar_height );
	base::writer label;
	base::writer note;

	label.add ( width < 440.0f ? L"Editing " : L"Editing the mesh of " ).add ( model_editing_object.get ( ) );
	c.outline ( bar, metric::radius, ink ( tone::PANEL ).fade ( 0.95f ), 1.0f, ink ( tone::ACCENT ) );
	c.icon ( icons::PENCIL, math::vec2 ( bar.x + 16.0f, bar.center ( ).y ), 14.0f, ink ( tone::ACCENT ) );
	c.text ( label.text ( ), render::font::UI_STRONG, math::vec2 ( bar.x + 32.0f, bar.center ( ).y ), ink ( tone::INK ), render::align::LEFT, bar.w - button_w * 2.0f - 50.0f );

	math::rect done_box ( bar.right ( ) - button_w * 2.0f - 10.0f, bar.y + 4.0f, button_w, bar.h - 8.0f );
	math::rect cancel_box ( bar.right ( ) - button_w - 4.0f, bar.y + 4.0f, button_w, bar.h - 8.0f );

	if ( button ( make_id ( "model_object_edit_done" ), done_box, L"Done", icons::CHECK, true ) )
		model_edit_object ( L"done", nullptr, note );

	if ( button ( make_id ( "model_object_edit_cancel" ), cancel_box, L"Cancel", icons::CLOSE, false ) )
		model_edit_object ( L"cancel", nullptr, note );

	tip ( make_id ( "model_object_edit_done" ), L"Put the edited mesh back into the scene object", done_box );
	tip ( make_id ( "model_object_edit_cancel" ), L"Drop the edits and go back to the model", cancel_box );

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

}