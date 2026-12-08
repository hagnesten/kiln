#include "shell/window/window.h"
#include "shell/chrome/chrome.h"
#include "base/clock/clock.h"
#include "base/utility/utility.h"
#include "base/strings/strings.h"
#include <windows.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <shobjidl.h>

shell::app* shell::program = nullptr;

render::gpu* shell::device = nullptr;

render::output shell::main_output;

HWND shell::main_window = nullptr;

bool shell::tracking = false;

int32_t shell::windowed_rect [ 4 ] = { };

bool shell::windowed_zoomed = false;

bool shell::is_fullscreen = false;

bool shell::system_light ( ) {

	DWORD value = 0;
	DWORD size = sizeof ( value );

	if ( RegGetValueW ( HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &value, &size ) != ERROR_SUCCESS )
		return false;

	return value != 0;

}

void shell::apply_dark_frame ( ) {

	BOOL dark = program && !program->light ? TRUE : FALSE;

	DwmSetWindowAttribute ( main_window, 20, &dark, sizeof ( dark ) );

}

void shell::sync_size ( ) {

	RECT client = { };

	GetClientRect ( main_window, &client );

	int32_t client_w = client.right - client.left;
	int32_t client_h = client.bottom - client.top;

	if ( client_w <= 0 || client_h <= 0 )
		return;

	device->resize ( main_output, client_w, client_h );
	program->resize ( client_w, client_h, static_cast < float > ( GetDpiForWindow ( main_window ) ) / 96.0f );

}

bool shell::start_window ( const wchar_t* open_path ) {

	device = new render::gpu ( );

	if ( !device->setup ( false ) ) {

		MessageBoxW ( nullptr, L"Kiln could not start its renderer.", product_name, MB_ICONERROR );

		return false;

	}

	HINSTANCE instance = GetModuleHandleW ( nullptr );
	WNDCLASSEXW type = { };

	type.cbSize = sizeof ( type );
	type.lpfnWndProc = reinterpret_cast < WNDPROC > ( &procedure );
	type.hInstance = instance;
	type.hCursor = LoadCursorW ( nullptr, IDC_ARROW );
	type.hIcon = LoadIconW ( instance, MAKEINTRESOURCEW ( 1 ) );
	type.lpszClassName = L"kiln";
	type.style = CS_DBLCLKS;
	RegisterClassExW ( &type );

	program = new app ( );
	program->light = system_light ( );

	float scale = static_cast < float > ( GetDpiForSystem ( ) ) / 96.0f;
	RECT work = { };

	SystemParametersInfoW ( SPI_GETWORKAREA, 0, &work, 0 );

	int32_t client_w = base::min ( static_cast < int32_t > ( 1600.0f * scale ), static_cast < int32_t > ( work.right - work.left ) - 40 );
	int32_t client_h = base::min ( static_cast < int32_t > ( 960.0f * scale ), static_cast < int32_t > ( work.bottom - work.top ) - 40 );
	RECT outer = { 0, 0, client_w, client_h };

	AdjustWindowRectExForDpi ( &outer, WS_OVERLAPPEDWINDOW, FALSE, WS_EX_APPWINDOW, GetDpiForSystem ( ) );

	int32_t outer_w = outer.right - outer.left;
	int32_t outer_h = outer.bottom - outer.top;

	main_window = CreateWindowExW ( WS_EX_NOREDIRECTIONBITMAP | WS_EX_APPWINDOW | WS_EX_ACCEPTFILES, L"kiln", product_name, WS_OVERLAPPEDWINDOW, work.left + ( work.right - work.left - outer_w ) / 2, work.top + ( work.bottom - work.top - outer_h ) / 2, outer_w, outer_h, nullptr, nullptr, instance, nullptr );

	if ( !main_window )
		return false;

	program->window = main_window;

	if ( !program->setup ( device ) ) {

		MessageBoxW ( nullptr, L"Kiln could not set up its editor.", product_name, MB_ICONERROR );

		return false;

	}

	apply_dark_frame ( );

	RECT client = { };

	GetClientRect ( main_window, &client );

	if ( !device->attach ( main_output, main_window, client.right, client.bottom ) ) {

		MessageBoxW ( nullptr, L"Kiln could not create its window surface.", product_name, MB_ICONERROR );

		return false;

	}

	DragAcceptFiles ( main_window, TRUE );
	sync_size ( );

	if ( open_path )
		program->open_path ( open_path );

	ShowWindow ( main_window, SW_SHOW );
	sync_size ( );
	render_main ( );

	return true;

}

void shell::run_loop ( ) {

	while ( true ) {

		MSG message;
		bool quit = false;

		while ( PeekMessageW ( &message, nullptr, 0, 0, PM_REMOVE ) ) {

			if ( message.message == WM_QUIT ) {

				quit = true;

				break;

			}

			TranslateMessage ( &message );
			DispatchMessageW ( &message );

		}

		if ( quit )
			break;

		bool visible = !IsIconic ( main_window );

		if ( visible && program->busy ( ) ) {

			render_main ( );

			continue;

		}

		double wake = program->wake_after ( );
		DWORD timeout = wake > 0.0 && visible ? static_cast < DWORD > ( wake * 1000.0 ) : INFINITE;

		if ( MsgWaitForMultipleObjectsEx ( 0, nullptr, timeout, QS_ALLINPUT, MWMO_INPUTAVAILABLE ) == WAIT_TIMEOUT && visible )
			program->pending = base::max ( program->pending, 1 );

	}

	program->shutdown ( );

}

void shell::render_main ( ) {

	program->frame ( base::seconds ( ) );
	device->present ( main_output, device->chrome );

	request asked = program->take_request ( );

	switch ( asked ) {

		case request::FULLSCREEN:
		case request::WINDOWED:
			set_fullscreen ( asked == request::FULLSCREEN );
			break;

		case request::OPEN_FILE:
		case request::OPEN_ARCHIVE:
			pick_file ( asked == request::OPEN_ARCHIVE );
			break;

		case request::CLOSE:
			PostMessageW ( main_window, WM_CLOSE, 0, 0 );
			break;

		default:
			break;

	}

	apply_dark_frame ( );

}

void shell::pick_file ( bool archive_only ) {

	IFileOpenDialog* dialog = nullptr;

	if ( FAILED ( CoCreateInstance ( CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS ( &dialog ) ) ) )
		return;

	COMDLG_FILTERSPEC archives [ 2 ] = { { L"Game archives", L"*_dir.vpk;*.vpk" }, { L"All files", L"*.*" } };
	COMDLG_FILTERSPEC models [ 3 ] = { { L"Models and meshes", L"*.vmdl_c;*.vmdl;*.glb;*.gltf;*.obj;*.smd;*.dmx" }, { L"Game archives", L"*_dir.vpk;*.vpk" }, { L"All files", L"*.*" } };
	IShellItem* picked = nullptr;

	if ( archive_only )
		dialog->SetFileTypes ( 2, archives );
	else
		dialog->SetFileTypes ( 3, models );

	dialog->SetTitle ( archive_only ? L"Open a game archive" : L"Open a model" );

	if ( SUCCEEDED ( dialog->Show ( main_window ) ) && SUCCEEDED ( dialog->GetResult ( &picked ) ) ) {

		wchar_t* path = nullptr;

		if ( SUCCEEDED ( picked->GetDisplayName ( SIGDN_FILESYSPATH, &path ) ) ) {

			if ( archive_only )
				program->open_archive ( path );
			else
				program->file_picked ( path );

			CoTaskMemFree ( path );

		}

		picked->Release ( );

	}

	dialog->Release ( );
	program->pending = base::max ( program->pending, 2 );

}

void shell::set_fullscreen ( bool wanted ) {

	if ( wanted == is_fullscreen )
		return;

	if ( wanted ) {

		RECT window = { };
		MONITORINFO monitor = { };

		monitor.cbSize = sizeof ( monitor );
		windowed_zoomed = IsZoomed ( main_window ) != FALSE;

		if ( windowed_zoomed )
			ShowWindow ( main_window, SW_RESTORE );

		GetWindowRect ( main_window, &window );
		windowed_rect [ 0 ] = window.left;
		windowed_rect [ 1 ] = window.top;
		windowed_rect [ 2 ] = window.right - window.left;
		windowed_rect [ 3 ] = window.bottom - window.top;

		if ( !GetMonitorInfoW ( MonitorFromWindow ( main_window, MONITOR_DEFAULTTONEAREST ), &monitor ) )
			return;

		is_fullscreen = true;
		SetWindowLongPtrW ( main_window, GWL_STYLE, WS_POPUP | WS_VISIBLE );
		SetWindowPos ( main_window, HWND_TOP, monitor.rcMonitor.left, monitor.rcMonitor.top, monitor.rcMonitor.right - monitor.rcMonitor.left, monitor.rcMonitor.bottom - monitor.rcMonitor.top, SWP_FRAMECHANGED | SWP_NOOWNERZORDER );

	} else {

		is_fullscreen = false;
		SetWindowLongPtrW ( main_window, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE );
		SetWindowPos ( main_window, nullptr, windowed_rect [ 0 ], windowed_rect [ 1 ], windowed_rect [ 2 ], windowed_rect [ 3 ], SWP_FRAMECHANGED | SWP_NOOWNERZORDER | SWP_NOZORDER );

		if ( windowed_zoomed )
			ShowWindow ( main_window, SW_MAXIMIZE );

	}

	sync_size ( );

}

long long __stdcall shell::procedure ( HWND window, unsigned int message, unsigned long long wide, long long extra ) {

	if ( !program || window != main_window )
		return DefWindowProcW ( window, message, wide, extra );

	switch ( message ) {

		case WM_MOUSEMOVE:

			if ( !tracking ) {

				TRACKMOUSEEVENT track = { };

				track.cbSize = sizeof ( track );
				track.dwFlags = TME_LEAVE;
				track.hwndTrack = window;
				TrackMouseEvent ( &track );
				tracking = true;

			}

			program->mouse_move ( static_cast < float > ( static_cast < int16_t > ( LOWORD ( extra ) ) ), static_cast < float > ( static_cast < int16_t > ( HIWORD ( extra ) ) ) );

			return 0;

		case WM_MOUSELEAVE:
			tracking = false;
			program->mouse_leave ( );
			return 0;

		case WM_LBUTTONDOWN:
		case WM_LBUTTONDBLCLK:
			SetCapture ( window );
			program->mouse_button ( 0, true );
			return 0;

		case WM_LBUTTONUP:
			ReleaseCapture ( );
			program->mouse_button ( 0, false );
			return 0;

		case WM_RBUTTONDOWN:
			program->mouse_button ( 1, true );
			return 0;

		case WM_MBUTTONDOWN:
			program->mouse_button ( 2, true );
			return 0;

		case WM_MOUSEWHEEL:
			program->mouse_wheel ( static_cast < float > ( static_cast < int16_t > ( HIWORD ( wide ) ) ) / 120.0f );
			return 0;

		case WM_CHAR:
			program->character ( static_cast < wchar_t > ( wide ) );
			return 0;

		case WM_KEYDOWN:
		case WM_SYSKEYDOWN:

			if ( wide == VK_F4 && ( GetKeyState ( VK_MENU ) & 0x8000 ) )
				break;

			program->key ( static_cast < uint32_t > ( wide ), ( GetKeyState ( VK_CONTROL ) & 0x8000 ) != 0, ( GetKeyState ( VK_SHIFT ) & 0x8000 ) != 0, ( GetKeyState ( VK_MENU ) & 0x8000 ) != 0 );

			return 0;

		case WM_KEYUP:
		case WM_SYSKEYUP:
			program->key_release ( static_cast < uint32_t > ( wide ) );
			break;

		case WM_KILLFOCUS:
			program->release_keys ( );
			break;

		case WM_SYSCHAR:
			return 0;

		case WM_DROPFILES: {

			HDROP drop = reinterpret_cast < HDROP > ( wide );
			wchar_t path [ 1024 ];

			if ( DragQueryFileW ( drop, 0, path, 1024 ) )
				program->open_path ( path );

			DragFinish ( drop );
			SetForegroundWindow ( window );
			render_main ( );

			return 0;

		}

		case WM_SIZE:

			if ( wide == SIZE_MINIMIZED )
				return 0;

			sync_size ( );
			render_main ( );

			return 0;

		case WM_DPICHANGED: {

			RECT* suggested = reinterpret_cast < RECT* > ( extra );

			SetWindowPos ( window, nullptr, suggested->left, suggested->top, suggested->right - suggested->left, suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE );

			return 0;

		}

		case WM_GETMINMAXINFO: {

			MINMAXINFO* info = reinterpret_cast < MINMAXINFO* > ( extra );
			float scale = static_cast < float > ( GetDpiForWindow ( window ) ) / 96.0f;

			info->ptMinTrackSize.x = static_cast < LONG > ( 960.0f * scale );
			info->ptMinTrackSize.y = static_cast < LONG > ( 600.0f * scale );

			return 0;

		}

		case WM_CLOSE:
			DestroyWindow ( window );
			return 0;

		case WM_DESTROY:
			PostQuitMessage ( 0 );
			return 0;

		case WM_ERASEBKGND:
			return 1;

		case WM_PAINT:
			ValidateRect ( window, nullptr );
			render_main ( );
			return 0;

		case WM_SETCURSOR:

			if ( LOWORD ( extra ) == HTCLIENT ) {

				LPCWSTR shape = IDC_ARROW;

				switch ( program->wanted_cursor ) {

					case plugin::pointer::TEXT:
						shape = IDC_IBEAM;
						break;

					case plugin::pointer::HAND:
						shape = IDC_HAND;
						break;

					case plugin::pointer::SIZE_WE:
						shape = IDC_SIZEWE;
						break;

					case plugin::pointer::SIZE_NS:
						shape = IDC_SIZENS;
						break;

					default:
						break;

				}

				SetCursor ( LoadCursorW ( nullptr, shape ) );

				return TRUE;

			}

			break;

		default:
			break;

	}

	return DefWindowProcW ( window, message, wide, extra );

}