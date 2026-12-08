#include "editor/tools/boolean/boolean.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

bool models::parse_boolean_shape ( const wchar_t* text, assets::boolean_shape& out ) {

	out = assets::boolean_shape ( );

	if ( !text || !text [ 0 ] )
		return false;

	plugin::words line = { text };
	wchar_t kind [ 32 ] = { };

	line.next ( kind, 32 );

	if ( base::same_text ( kind, L"sphere" ) )
		out.kind = assets::shape_kind::SPHERE;
	else if ( base::same_text ( kind, L"box" ) )
		out.kind = assets::shape_kind::BOX;
	else
		return false;

	for ( int32_t k = 0; k < 3; k++ )
		out.center [ k ] = static_cast < float > ( line.number ( ) );

	int32_t sizes = out.kind == assets::shape_kind::SPHERE ? 1 : 3;

	for ( int32_t k = 0; k < sizes; k++ )
		out.size [ k ] = static_cast < float > ( line.number ( ) );

	for ( int32_t k = 0; k < sizes; k++ )
		if ( !( out.size [ k ] > 0.0f ) )
			return false;

	return true;

}

bool models::editor::model_boolean ( int32_t mesh, int32_t call, const wchar_t* op_name, int32_t other_call, const wchar_t* shape_text, int32_t resolution, base::writer& note ) {

	if ( !model_open ) {

		note.add ( L"Open a model first." );

		return false;

	}

	assets::boolean_op op = assets::boolean_op::NONE;
	assets::boolean_shape shape;

	if ( !assets::parse_boolean_op ( op_name, op ) ) {

		note.add ( L"Cannot combine: the operation must be union, subtract or intersect." );

		return false;

	}

	if ( other_call < 0 && !parse_boolean_shape ( shape_text, shape ) ) {

		note.add ( L"Cannot combine: give another draw call, or a shape as sphere x y z r or box x y z hx hy hz." );

		return false;

	}

	assets::remesh_settings settings;
	doc_history::doc_step step;
	remesh_totals totals;
	base::text problem;

	settings.resolution = resolution;

	if ( !remesh_doc ( model, mesh, call, other_call, shape, op, settings, &step, totals, problem ) ) {

		note.add ( L"Cannot combine: " ).add ( problem.get ( ) );

		return false;

	}

	note.add ( op_name ).add ( L" on mesh " ).number ( mesh ).add ( L" call " ).number ( call ).add ( L": " ).number ( totals.triangles_before ).add ( L" to " ).number ( totals.triangles_after ).add ( L" triangles on a " ).number ( totals.grid [ 0 ] ).add ( L"x" ).number ( totals.grid [ 1 ] ).add ( L"x" ).number ( totals.grid [ 2 ] ).add ( L" grid, " ).number ( totals.on_shape ).add ( L" vertices on the shape, worst gap " ).fixed ( totals.worst_gap, 4 ).add ( L" units" );
	step.label = base::text ( base::writer ( ).add ( L"Boolean " ).add ( op_name ).add ( L" on mesh " ).number ( mesh ).add ( L" call " ).number ( call ).text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}