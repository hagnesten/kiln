#include "shell/window/window.h"
#include "shell/capture/capture.h"
#include "shell/mcp/mcp.h"
#include "shell/icon/icon.h"
#include "shell/bridge/bridge.h"
#include "runtime/startup/startup.h"
#include "platform/process/process.h"
#include <windows.h>
#include <objbase.h>

int program_main ( ) {

	CoInitializeEx ( nullptr, COINIT_APARTMENTTHREADED );

	int32_t code = 0;

	if ( shell::command_argument ( L"--crash" ) )
		platform::report_crashes ( shell::command_argument ( L"--crash" ) );

	if ( shell::icon_mode ( ) || shell::mcp_mode ( ) || shell::harness_mode ( ) || shell::capture_mode ( ) ) {

		CoUninitialize ( );

		return 0;

	}

	wchar_t** values = nullptr;
	int32_t count = platform::arguments ( values );
	const wchar_t* open_path = nullptr;

	for ( int32_t i = 1; values && i < count; i++ ) {

		if ( values [ i ] [ 0 ] == L'-' ) {

			i++;

			continue;

		}

		open_path = values [ i ];

	}

	if ( shell::start_window ( open_path ) )
		shell::run_loop ( );
	else
		code = 1;

	CoUninitialize ( );

	return code;

}