#pragma once

#include "shell/api/api.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace shell {

	constexpr int32_t console_line_limit = 4000;

	constexpr int32_t console_history_limit = 100;

	constexpr int32_t console_variable_limit = 64;

	constexpr int32_t console_depth_limit = 8;

	constexpr int32_t console_repeat_limit = 1000;

	constexpr int32_t console_wrap = 110;

	constexpr int32_t console_word_count = 130;

	constexpr float console_row = 18.0f;

	enum class console_kind : int32_t {

		INPUT,
		OUTPUT,
		FAILURE,
		GUIDE

	};

	struct console_line {

		base::text text;
		console_kind kind = console_kind::OUTPUT;

	};

	struct console_variable {

		base::text name;
		base::text value;

	};

	struct console_state {

		bool open = false;
		bool focus_input = false;
		plugin::field input;
		base::list < console_line > lines;
		base::list < base::text > history;
		int32_t history_at = -1;
		base::list < console_variable > variables;
		plugin::scroller scroll;
		bool stick = true;
		bool greeted = false;

	};

	extern const wchar_t* const console_words [ console_word_count ];

	void console_wrap_text ( const wchar_t* text, int32_t width, base::list < base::text >& out );

	bool console_split_args ( const wchar_t* text, base::list < base::text >& keys, base::list < base::text >& values );

}