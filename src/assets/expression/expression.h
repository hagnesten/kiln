#pragma once

#include "base/types/types.h"
#include "base/text/text.h"

namespace assets {

	constexpr int32_t expression_depth_limit = 64;

	constexpr int32_t expression_argument_limit = 8;

	typedef bool ( *expression_lookup ) ( void* context, const wchar_t* name, double& value );

	typedef bool ( *expression_function ) ( void* context, const wchar_t* name, const double* values, int32_t count, double& value );

	struct expression_state {

		const wchar_t* at = nullptr;
		expression_lookup lookup = nullptr;
		expression_function call = nullptr;
		void* context = nullptr;
		base::text problem;
		int32_t depth = 0;

	};

	bool evaluate_expression ( const wchar_t* text, expression_lookup lookup, void* context, double& out, base::text& problem, expression_function call = nullptr );

	bool expression_word ( expression_state& state, const wchar_t* word );

	double expression_or ( expression_state& state );

	double expression_and ( expression_state& state );

	double expression_not ( expression_state& state );

	double expression_compare ( expression_state& state );

	double expression_sum ( expression_state& state );

	double expression_product ( expression_state& state );

	double expression_unary ( expression_state& state );

	double expression_primary ( expression_state& state );

	double expression_call ( expression_state& state, const wchar_t* name, const double* values, int32_t count );

}