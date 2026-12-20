#include "editor/tools/script_runner/script_runner.h"
#include "editor/tools/script_engine/script_engine.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool models::editor::model_script ( const wchar_t* text, base::list < wchar_t >& out ) {

	out.clear ( );

	base::list < base::text > lines;
	const wchar_t* at = text ? text : L"";

	while ( *at && lines.count ( ) < script_line_limit ) {

		base::writer line;
		int32_t n = 0;

		while ( *at && *at != L'\n' ) {

			if ( n < script_line_room - 1 && *at != L'\r' ) {

				line.add ( *at );
				n++;

			}

			at++;

		}

		if ( *at == L'\n' )
			at++;

		lines.push ( base::text ( line.text ( ) ) );

	}

	script_program program;
	script_run run;
	base::text problem;

	auto put = [ & ] ( const wchar_t* value ) {

		for ( const wchar_t* p = value ? value : L""; *p; p++ )
			out.push ( *p );

	};

	if ( !prepare_script ( lines, program, problem ) ) {

		put ( L"script: " );
		put ( problem.get ( ) );
		out.push ( 0 );

		return false;

	}

	run.program = &program;
	run.owner = this;
	run.log = &out;
	run.strict = false;
	run.stop_on_fail = false;

	bool finished = script_execute ( run, 0, program.lines.count ( ) );

	if ( !finished || !run.problem.empty ( ) ) {

		put ( out.empty ( ) ? L"" : L"\n" );
		put ( L"script stopped at " );
		put ( run.stopped_at.get ( ) );
		put ( L": " );
		put ( run.problem.empty ( ) ? L"a command failed" : run.problem.get ( ) );

	}

	out.push ( 0 );

	return finished && run.problem.empty ( ) && run.ran > 0 && run.failed == 0;

}