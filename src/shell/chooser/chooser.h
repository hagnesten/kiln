#pragma once

#include "shell/api/api.h"
#include "platform/files/files.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace shell {

	constexpr float chooser_width = 720.0f;

	constexpr float chooser_height = 540.0f;

	constexpr float chooser_row = 26.0f;

	constexpr int32_t chooser_for_field = 0;

	constexpr int32_t chooser_for_model = 1;

	constexpr int32_t chooser_for_archive = 2;

	constexpr int32_t chooser_path_room = 1024;

#if defined ( _WIN32 )

	constexpr wchar_t chooser_slash = L'\\';

#else

	constexpr wchar_t chooser_slash = L'/';

#endif

	struct chooser_state {

		bool open = false;
		int32_t purpose = chooser_for_field;
		int32_t kind = plugin::browse_file;
		bool every = false;
		bool focus_name = false;
		plugin::field folder;
		plugin::field name;
		base::text types;
		base::list < platform::folder_entry > items;
		base::list < int32_t > shown;
		plugin::scroller scroll;
		float page = 0.0f;
		int32_t pick = -1;
		base::text note;

	};

	bool chooser_before ( const platform::folder_entry& a, const platform::folder_entry& b );

	bool chooser_matches ( const wchar_t* name, const wchar_t* types );

	void chooser_parent ( const wchar_t* path, wchar_t out [ chooser_path_room ] );

	void chooser_join ( const wchar_t* folder, const wchar_t* name, wchar_t out [ chooser_path_room ] );

	bool chooser_rooted ( const wchar_t* path );

}