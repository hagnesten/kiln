#pragma once

#include "base/list/list.h"

namespace base {

	class long_writer {

	public:

		long_writer& add ( const wchar_t* value );

		long_writer& add ( const char* value );

		long_writer& add ( wchar_t value );

		long_writer& number ( int64_t value );

		long_writer& fixed ( double value, int32_t decimals );

		const wchar_t* text ( ) const;

		int32_t size ( ) const;

	private:

		list < wchar_t > chars;

	};

}