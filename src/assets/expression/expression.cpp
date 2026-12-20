#include "assets/expression/expression.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool assets::evaluate_expression ( const wchar_t* text, expression_lookup lookup, void* context, double& out, base::text& problem, expression_function call ) {

	expression_state state;

	state.at = text ? text : L"";
	state.lookup = lookup;
	state.call = call;
	state.context = context;
	out = expression_or ( state );

	while ( *state.at == L' ' || *state.at == L'\t' )
		state.at++;

	if ( state.problem.empty ( ) && *state.at ) {

		state.problem = base::text ( base::writer ( ).add ( L"unexpected text at \"" ).add ( state.at ).add ( L"\"" ).text ( ) );

	}

	problem = state.problem;

	if ( out != out )
		out = 0.0;

	return state.problem.empty ( );

}

bool assets::expression_word ( expression_state& state, const wchar_t* word ) {

	while ( *state.at == L' ' || *state.at == L'\t' )
		state.at++;

	int32_t n = 0;

	while ( word [ n ] && state.at [ n ] == word [ n ] )
		n++;

	if ( word [ n ] )
		return false;

	wchar_t after = state.at [ n ];
	bool letter = ( after >= L'a' && after <= L'z' ) || ( after >= L'A' && after <= L'Z' ) || ( after >= L'0' && after <= L'9' ) || after == L'_';

	if ( letter && ( ( word [ 0 ] >= L'a' && word [ 0 ] <= L'z' ) ) )
		return false;

	state.at += n;

	return true;

}

double assets::expression_or ( expression_state& state ) {

	double value = expression_and ( state );

	while ( state.problem.empty ( ) && ( expression_word ( state, L"||" ) || expression_word ( state, L"or" ) ) ) {

		double right = expression_and ( state );

		value = value != 0.0 || right != 0.0 ? 1.0 : 0.0;

	}

	return value;

}

double assets::expression_and ( expression_state& state ) {

	double value = expression_not ( state );

	while ( state.problem.empty ( ) && ( expression_word ( state, L"&&" ) || expression_word ( state, L"and" ) ) ) {

		double right = expression_not ( state );

		value = value != 0.0 && right != 0.0 ? 1.0 : 0.0;

	}

	return value;

}

double assets::expression_not ( expression_state& state ) {

	while ( *state.at == L' ' || *state.at == L'\t' )
		state.at++;

	if ( ( state.at [ 0 ] == L'!' && state.at [ 1 ] != L'=' ) ) {

		state.at++;

		return expression_not ( state ) != 0.0 ? 0.0 : 1.0;

	}

	if ( expression_word ( state, L"not" ) )
		return expression_not ( state ) != 0.0 ? 0.0 : 1.0;

	return expression_compare ( state );

}

double assets::expression_compare ( expression_state& state ) {

	double value = expression_sum ( state );

	for ( ; ; ) {

		while ( *state.at == L' ' || *state.at == L'\t' )
			state.at++;

		const wchar_t* ops [ 6 ] = { L"==", L"!=", L"<=", L">=", L"<", L">" };
		int32_t found = -1;

		for ( int32_t k = 0; k < 6 && found < 0; k++ )
			if ( expression_word ( state, ops [ k ] ) )
				found = k;

		if ( found < 0 || !state.problem.empty ( ) )
			return value;

		double right = expression_sum ( state );
		double near = 1e-9 * ( 1.0 + ( value < 0.0 ? -value : value ) );
		double apart = value - right;
		bool equal = apart <= near && apart >= -near;
		bool result = found == 0 ? equal : found == 1 ? !equal : found == 2 ? value <= right || equal : found == 3 ? value >= right || equal : found == 4 ? value < right && !equal : value > right && !equal;

		value = result ? 1.0 : 0.0;

	}

}

double assets::expression_sum ( expression_state& state ) {

	double value = expression_product ( state );

	for ( ; ; ) {

		while ( *state.at == L' ' || *state.at == L'\t' )
			state.at++;

		if ( *state.at != L'+' && *state.at != L'-' )
			return value;

		wchar_t op = *state.at++;
		double right = expression_product ( state );

		value = op == L'+' ? value + right : value - right;

	}

}

double assets::expression_product ( expression_state& state ) {

	double value = expression_unary ( state );

	for ( ; ; ) {

		while ( *state.at == L' ' || *state.at == L'\t' )
			state.at++;

		if ( *state.at != L'*' && *state.at != L'/' && *state.at != L'%' )
			return value;

		wchar_t op = *state.at++;
		double right = expression_unary ( state );

		if ( op == L'*' )
			value *= right;
		else if ( right == 0.0 )
			value = 0.0;
		else if ( op == L'/' )
			value /= right;
		else
			value -= right * static_cast < double > ( math::floor ( static_cast < float > ( value / right ) ) );

	}

}

double assets::expression_unary ( expression_state& state ) {

	while ( *state.at == L' ' || *state.at == L'\t' )
		state.at++;

	if ( *state.at == L'-' ) {

		state.at++;

		return -expression_unary ( state );

	}

	if ( *state.at == L'+' ) {

		state.at++;

		return expression_unary ( state );

	}

	double value = expression_primary ( state );

	while ( *state.at == L' ' )
		state.at++;

	if ( *state.at == L'^' ) {

		state.at++;

		double power = expression_unary ( state );

		return static_cast < double > ( math::pow ( static_cast < float > ( value ), static_cast < float > ( power ) ) );

	}

	return value;

}

double assets::expression_primary ( expression_state& state ) {

	if ( ++state.depth > expression_depth_limit ) {

		state.problem = base::text ( L"the expression nests too deeply" );

		return 0.0;

	}

	while ( *state.at == L' ' || *state.at == L'\t' )
		state.at++;

	double value = 0.0;

	if ( *state.at == L'(' ) {

		state.at++;
		value = expression_or ( state );

		while ( *state.at == L' ' )
			state.at++;

		if ( *state.at == L')' )
			state.at++;
		else if ( state.problem.empty ( ) )
			state.problem = base::text ( L"a ( is not closed" );

		state.depth--;

		return value;

	}

	if ( ( *state.at >= L'0' && *state.at <= L'9' ) || *state.at == L'.' ) {

		wchar_t number [ 64 ] = { };
		int32_t n = 0;

		while ( n < 63 && ( ( *state.at >= L'0' && *state.at <= L'9' ) || *state.at == L'.' || ( ( *state.at == L'e' || *state.at == L'E' ) && n > 0 ) ) )
			number [ n++ ] = *state.at++;

		if ( !base::parse_real ( number, value ) && state.problem.empty ( ) )
			state.problem = base::text ( L"a number could not be read" );

		state.depth--;

		return value;

	}

	wchar_t name [ 128 ] = { };
	int32_t n = 0;

	while ( n < 127 && ( ( *state.at >= L'a' && *state.at <= L'z' ) || ( *state.at >= L'A' && *state.at <= L'Z' ) || ( *state.at >= L'0' && *state.at <= L'9' ) || *state.at == L'_' || *state.at == L'.' || *state.at == L':' ) )
		name [ n++ ] = *state.at++;

	if ( !n ) {

		if ( state.problem.empty ( ) )
			state.problem = base::text ( *state.at ? L"unexpected character" : L"the expression ends too early" );

		state.depth--;

		return 0.0;

	}

	while ( *state.at == L' ' )
		state.at++;

	if ( *state.at == L'(' ) {

		double values [ expression_argument_limit ] = { };
		int32_t count = 0;

		state.at++;

		while ( *state.at == L' ' )
			state.at++;

		while ( *state.at && *state.at != L')' && state.problem.empty ( ) ) {

			double argument = expression_or ( state );

			if ( count < expression_argument_limit )
				values [ count++ ] = argument;

			while ( *state.at == L' ' )
				state.at++;

			if ( *state.at == L',' )
				state.at++;
			else
				break;

		}

		if ( *state.at == L')' )
			state.at++;
		else if ( state.problem.empty ( ) )
			state.problem = base::text ( L"a function call is not closed" );

		value = expression_call ( state, name, values, count );
		state.depth--;

		return value;

	}

	if ( base::same_text ( name, L"pi" ) )
		value = 3.14159265358979;
	else if ( !state.lookup || !state.lookup ( state.context, name, value ) ) {

		if ( state.problem.empty ( ) )
			state.problem = base::text ( base::writer ( ).add ( L"unknown name " ).add ( name ).text ( ) );

	}

	state.depth--;

	return value;

}

double assets::expression_call ( expression_state& state, const wchar_t* name, const double* values, int32_t count ) {

	float a = static_cast < float > ( count > 0 ? values [ 0 ] : 0.0 );
	float b = static_cast < float > ( count > 1 ? values [ 1 ] : 0.0 );
	float c = static_cast < float > ( count > 2 ? values [ 2 ] : 0.0 );

	if ( base::same_text ( name, L"sin" ) ) return math::sin ( a );
	if ( base::same_text ( name, L"cos" ) ) return math::cos ( a );
	if ( base::same_text ( name, L"tan" ) ) return math::sin ( a ) / base::max ( math::abs ( math::cos ( a ) ), 1e-6f ) * ( math::cos ( a ) < 0.0f ? -1.0f : 1.0f );
	if ( base::same_text ( name, L"abs" ) ) return math::abs ( a );
	if ( base::same_text ( name, L"sqrt" ) ) return math::sqrt ( base::max ( a, 0.0f ) );
	if ( base::same_text ( name, L"floor" ) ) return math::floor ( a );
	if ( base::same_text ( name, L"ceil" ) ) return math::ceil ( a );
	if ( base::same_text ( name, L"round" ) ) return math::floor ( a + 0.5f );
	if ( base::same_text ( name, L"min" ) ) return base::min ( a, b );
	if ( base::same_text ( name, L"max" ) ) return base::max ( a, b );
	if ( base::same_text ( name, L"pow" ) ) return math::pow ( a, b );
	if ( base::same_text ( name, L"clamp" ) ) return base::clamp ( a, b, c );
	if ( base::same_text ( name, L"lerp" ) ) return a + ( b - a ) * c;
	if ( base::same_text ( name, L"radians" ) ) return a * 0.0174532925f;
	if ( base::same_text ( name, L"degrees" ) ) return a * 57.2957795f;
	if ( base::same_text ( name, L"noise" ) ) {

		int32_t i = static_cast < int32_t > ( math::floor ( a ) );
		float f = a - static_cast < float > ( i );
		uint32_t h0 = static_cast < uint32_t > ( i ) * 2654435761u;
		uint32_t h1 = static_cast < uint32_t > ( i + 1 ) * 2654435761u;
		float v0 = static_cast < float > ( ( h0 ^ ( h0 >> 15 ) ) & 0xFFFFu ) / 32767.5f - 1.0f;
		float v1 = static_cast < float > ( ( h1 ^ ( h1 >> 15 ) ) & 0xFFFFu ) / 32767.5f - 1.0f;

		return v0 + ( v1 - v0 ) * f * f * ( 3.0f - 2.0f * f );

	}

	double made = 0.0;

	if ( state.call && state.call ( state.context, name, values, count, made ) )
		return made;

	if ( state.problem.empty ( ) )
		state.problem = base::text ( base::writer ( ).add ( L"unknown function " ).add ( name ).text ( ) );

	return 0.0;

}