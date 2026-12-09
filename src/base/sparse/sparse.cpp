#include "base/sparse/sparse.h"
#include "base/sort/sort.h"
#include "base/math/math.h"

void base::sparse_build ( int32_t rows, base::list < sparse_entry >& entries, sparse_matrix& out ) {

	out = sparse_matrix ( );
	out.rows = rows;

	base::sort ( entries.data ( ), entries.count ( ), [ ] ( const sparse_entry& a, const sparse_entry& b ) {

		return a.row != b.row ? a.row < b.row : a.column < b.column;

	} );

	out.row_start.fill ( static_cast < size_t > ( rows ) + 1, 0 );

	for ( int32_t i = 0; i < entries.count ( ); ) {

		const sparse_entry& head = entries [ static_cast < size_t > ( i ) ];
		double sum = 0.0;
		int32_t j = i;

		while ( j < entries.count ( ) && entries [ static_cast < size_t > ( j ) ].row == head.row && entries [ static_cast < size_t > ( j ) ].column == head.column )
			sum += entries [ static_cast < size_t > ( j++ ) ].value;

		out.columns.push ( head.column );
		out.values.push ( sum );
		out.row_start [ static_cast < size_t > ( head.row ) + 1 ]++;
		i = j;

	}

	for ( int32_t r = 0; r < rows; r++ )
		out.row_start [ static_cast < size_t > ( r ) + 1 ] += out.row_start [ static_cast < size_t > ( r ) ];

}

void base::sparse_multiply ( const sparse_matrix& matrix, const double* x, double* out ) {

	for ( int32_t r = 0; r < matrix.rows; r++ ) {

		double sum = 0.0;

		for ( int32_t i = matrix.row_start [ static_cast < size_t > ( r ) ]; i < matrix.row_start [ static_cast < size_t > ( r ) + 1 ]; i++ )
			sum += matrix.values [ static_cast < size_t > ( i ) ] * x [ matrix.columns [ static_cast < size_t > ( i ) ] ];

		out [ r ] = sum;

	}

}

int32_t base::conjugate_gradient ( const sparse_matrix& matrix, const double* b, double* x, int32_t iterations, double tolerance ) {

	int32_t n = matrix.rows;
	base::list < double > r;
	base::list < double > p;
	base::list < double > q;
	base::list < double > diagonal;

	r.fill ( static_cast < size_t > ( n ), 0.0 );
	p.fill ( static_cast < size_t > ( n ), 0.0 );
	q.fill ( static_cast < size_t > ( n ), 0.0 );
	diagonal.fill ( static_cast < size_t > ( n ), 1.0 );

	for ( int32_t row = 0; row < n; row++ )
		for ( int32_t i = matrix.row_start [ static_cast < size_t > ( row ) ]; i < matrix.row_start [ static_cast < size_t > ( row ) + 1 ]; i++ )
			if ( matrix.columns [ static_cast < size_t > ( i ) ] == row && matrix.values [ static_cast < size_t > ( i ) ] > 0.0 )
				diagonal [ static_cast < size_t > ( row ) ] = matrix.values [ static_cast < size_t > ( i ) ];

	sparse_multiply ( matrix, x, q.data ( ) );

	double norm_b = 0.0;

	for ( int32_t i = 0; i < n; i++ ) {

		r [ static_cast < size_t > ( i ) ] = b [ i ] - q [ static_cast < size_t > ( i ) ];
		norm_b += b [ i ] * b [ i ];

	}

	base::list < double > z;

	z.fill ( static_cast < size_t > ( n ), 0.0 );

	double rz = 0.0;

	for ( int32_t i = 0; i < n; i++ ) {

		z [ static_cast < size_t > ( i ) ] = r [ static_cast < size_t > ( i ) ] / diagonal [ static_cast < size_t > ( i ) ];
		p [ static_cast < size_t > ( i ) ] = z [ static_cast < size_t > ( i ) ];
		rz += r [ static_cast < size_t > ( i ) ] * z [ static_cast < size_t > ( i ) ];

	}

	double limit = tolerance * tolerance * ( norm_b > 0.0 ? norm_b : 1.0 );
	int32_t step = 0;

	for ( ; step < iterations; step++ ) {

		double rr = 0.0;

		for ( int32_t i = 0; i < n; i++ )
			rr += r [ static_cast < size_t > ( i ) ] * r [ static_cast < size_t > ( i ) ];

		if ( rr <= limit )
			break;

		sparse_multiply ( matrix, p.data ( ), q.data ( ) );

		double pq = 0.0;

		for ( int32_t i = 0; i < n; i++ )
			pq += p [ static_cast < size_t > ( i ) ] * q [ static_cast < size_t > ( i ) ];

		if ( !( pq > 0.0 ) )
			break;

		double alpha = rz / pq;
		double next_rz = 0.0;

		for ( int32_t i = 0; i < n; i++ ) {

			x [ i ] += alpha * p [ static_cast < size_t > ( i ) ];
			r [ static_cast < size_t > ( i ) ] -= alpha * q [ static_cast < size_t > ( i ) ];
			z [ static_cast < size_t > ( i ) ] = r [ static_cast < size_t > ( i ) ] / diagonal [ static_cast < size_t > ( i ) ];
			next_rz += r [ static_cast < size_t > ( i ) ] * z [ static_cast < size_t > ( i ) ];

		}

		double beta = next_rz / rz;

		rz = next_rz;

		for ( int32_t i = 0; i < n; i++ )
			p [ static_cast < size_t > ( i ) ] = z [ static_cast < size_t > ( i ) ] + beta * p [ static_cast < size_t > ( i ) ];

	}

	return step;

}