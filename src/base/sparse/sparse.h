#pragma once

#include "base/list/list.h"

namespace base {

	struct sparse_entry {

		int32_t row = 0;
		int32_t column = 0;
		double value = 0.0;

	};

	struct sparse_matrix {

		int32_t rows = 0;
		base::list < int32_t > row_start;
		base::list < int32_t > columns;
		base::list < double > values;

	};

	void sparse_build ( int32_t rows, base::list < sparse_entry >& entries, sparse_matrix& out );

	void sparse_multiply ( const sparse_matrix& matrix, const double* x, double* out );

	int32_t conjugate_gradient ( const sparse_matrix& matrix, const double* b, double* x, int32_t iterations, double tolerance );

}