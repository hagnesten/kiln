#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t script_step_limit = 200000;

	constexpr int32_t script_loop_limit = 10000;

	constexpr int32_t script_call_depth = 64;

	enum class script_word : int32_t {

		COMMAND,
		IF,
		ELIF,
		ELSE,
		END,
		REPEAT,
		REPEAT_LINE,
		WHILE,
		FUNCTION,
		RETURN,
		BREAK,
		SET,
		CALL

	};

	struct script_line {

		base::text text;
		script_word word = script_word::COMMAND;
		int32_t rest_at = 0;
		int32_t end = -1;
		base::list < int32_t > branches;

	};

	struct script_function {

		base::text name;
		base::list < base::text > params;
		int32_t first = 0;
		int32_t last = 0;

	};

	struct script_program {

		base::list < script_line > lines;
		base::list < script_function > functions;

	};

	struct script_run {

		const script_program* program = nullptr;
		void* owner = nullptr;
		base::list < base::text > names;
		base::list < base::text > values;
		base::list < wchar_t >* log = nullptr;
		bool strict = false;
		bool stop_on_fail = true;
		int32_t ran = 0;
		int32_t failed = 0;
		int32_t steps = 0;
		int32_t depth = 0;
		bool returning = false;
		bool breaking = false;
		double returned = 0.0;
		base::text problem;
		base::text last;
		base::text stopped_at;

	};

	bool prepare_script ( const base::list < base::text >& lines, script_program& out, base::text& problem );

	int32_t find_script_function ( const script_program& program, const wchar_t* name );

	void script_value_text ( double value, base::writer& out );

	void script_bind ( script_run& run, const wchar_t* name, const wchar_t* value );

	const wchar_t* script_value ( const script_run& run, const wchar_t* name );

	bool script_lookup ( void* context, const wchar_t* name, double& value );

	bool script_call ( void* context, const wchar_t* name, const double* values, int32_t count, double& value );

	bool expand_script_line ( const wchar_t* line, script_run& run, base::writer& out, base::text& problem );

	bool script_condition ( const wchar_t* text, script_run& run, bool& out );

	void split_script_words ( const wchar_t* text, base::list < base::text >& out );

}