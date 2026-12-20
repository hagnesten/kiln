#pragma once

#include "shell/api/api.h"
#include "shell/form/form.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace shell {

	constexpr int32_t finder_input_room = 48;

	constexpr int32_t finder_recent_room = 8;

	constexpr int32_t finder_favorite_room = 32;

	constexpr int32_t finder_summary_room = 160;

	constexpr int32_t finder_marks_room = 1 << 14;

	constexpr int32_t finder_acronym_count = 16;

	constexpr int32_t effects_index_base = 200000;

	constexpr float finder_width = 780.0f;

	constexpr float finder_height = 580.0f;

	constexpr float finder_row = 42.0f;

	constexpr float finder_field = 28.0f;

	struct finder_input {

		base::text name;
		base::text about;
		bool needed = false;
		bool number = false;
		bool flag = false;
		input_shape shape;

	};

	struct finder_entry {

		int32_t index = -1;
		base::text title;
		base::text name;
		base::text about;
		base::text summary;
		base::list < finder_input > inputs;

	};

	struct finder_state {

		bool open = false;
		bool built = false;
		int32_t addons_seen = 0;
		bool focus_query = false;
		plugin::field query;
		uint32_t query_seen = ~0u;
		int32_t workspace_seen = -1;
		uint32_t marks_seen = 0;
		uint32_t marks = 0;
		base::list < finder_entry > entries;
		base::list < int32_t > shown;
		base::list < int32_t > tags;
		int32_t pick = 0;
		int32_t form = -1;
		int32_t focus_value = -1;
		plugin::field values [ finder_input_room ];
		base::text reply;
		bool reply_ok = true;
		plugin::scroller list_scroll;
		plugin::scroller form_scroll;
		float list_height = 0.0f;
		int32_t want_entry = -1;
		base::text prefill;
		int32_t recent [ finder_recent_room ] = { -1, -1, -1, -1, -1, -1, -1, -1 };
		base::list < int32_t > favorites;

	};

	extern const char* const finder_suggestions [ 9 ];

	extern const wchar_t* const finder_tag_names [ 4 ];

	extern const wchar_t* const finder_acronyms [ finder_acronym_count ] [ 2 ];

	void finder_wide ( const char* in, base::text& out );

	void finder_parse_inputs ( const char* params, base::list < finder_input >& out );

	void finder_title ( const char* name, base::text& out );

	void finder_summary ( const wchar_t* about, base::text& out );

	int32_t finder_score ( const finder_entry& entry, const wchar_t* query );

	bool finder_listed ( const char* list, const wchar_t* name );

}