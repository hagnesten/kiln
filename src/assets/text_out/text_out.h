#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace assets {

	void put_ascii ( base::list < uint8_t >& out, const char* text );

	void put_whole ( base::list < uint8_t >& out, int64_t value );

	void put_real ( base::list < uint8_t >& out, double value, int32_t decimals );

	bool scan_real ( const char*& at, const char* end, double& out );

	const char* find_text ( const char* from, const char* end, const char* wanted );

	bool attribute_text ( const char* tag, const char* end, const char* name, char* out, int32_t room );

}