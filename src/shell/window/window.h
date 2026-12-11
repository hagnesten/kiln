#pragma once

#include "shell/app/app.h"

struct HWND__;

namespace shell {

	extern app* program;

	extern render::gpu* device;

	extern render::output main_output;

	extern HWND__* main_window;

	extern bool tracking;

	extern int32_t windowed_rect [ 4 ];

	extern bool windowed_zoomed;

	extern bool is_fullscreen;

	bool start_window ( const wchar_t* open_path );

	void run_loop ( );

	void render_main ( );

	void sync_size ( );

	void apply_dark_frame ( );

	void apply_custom_frame ( );

	int32_t frame_thickness ( );

	long long hit_test ( long long extra );

	void set_fullscreen ( bool wanted );

	void pick_file ( bool archive_only );

	void pick_path ( );

	bool system_light ( );

	long long __stdcall procedure ( HWND__* window, unsigned int message, unsigned long long wide, long long extra );

}