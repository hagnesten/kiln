#include "editor/tools/script_runner/script_runner.h"
#include "base/strings/strings.h"

bool models::editor::model_script ( const wchar_t* text, base::list < wchar_t >& out ) {

	out.clear ( );

	auto put = [ & ] ( const wchar_t* value ) {

		for ( const wchar_t* p = value ? value : L""; *p; p++ )
			out.push ( *p );

	};

	const wchar_t* at = text ? text : L"";
	int32_t ran = 0;
	int32_t failed = 0;

	base::list < wchar_t > holder;

	holder.resize ( script_line_room );

	while ( *at && ran < script_line_limit ) {

		wchar_t* line = holder.data ( );
		int32_t n = 0;

		for ( int32_t k = 0; k < script_line_room; k++ )
			line [ k ] = 0;

		while ( *at && *at != L'\n' && n < script_line_room - 1 )
			line [ n++ ] = *at++;

		while ( *at && *at != L'\n' )
			at++;

		if ( *at == L'\n' )
			at++;

		while ( n > 0 && ( line [ n - 1 ] == L'\r' || line [ n - 1 ] == L' ' ) )
			line [ --n ] = 0;

		wchar_t* start = line;

		while ( *start == L' ' || *start == L'\t' )
			start++;

		if ( !*start || *start == L'#' )
			continue;

		wchar_t* rest = start;

		while ( *rest && *rest != L' ' && *rest != L'\t' )
			rest++;

		if ( *rest )
			*rest++ = 0;

		while ( *rest == L' ' || *rest == L'\t' )
			rest++;

		model_save_note = base::text ( L"" );

		bool known = script ( start, rest );

		ran++;
		put ( out.empty ( ) ? L"" : L"\n" );
		put ( start );
		put ( L": " );

		if ( !known ) {

			failed++;
			put ( L"unknown command" );

			continue;

		}

		put ( model_save_note.empty ( ) ? L"done" : model_save_note.get ( ) );

	}

	out.push ( 0 );

	return ran > 0 && failed == 0;

}