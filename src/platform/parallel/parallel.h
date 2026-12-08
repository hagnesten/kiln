#pragma once

#include "base/types/types.h"

namespace platform {

	constexpr int32_t parallel_thread_limit = 64;

	typedef void ( *parallel_range ) ( void* context, int32_t begin, int32_t end );

	struct parallel_job {

		volatile long next = 0;
		int32_t count = 0;
		int32_t grain = 1;
		void* context = nullptr;
		parallel_range body = nullptr;

	};

	uint32_t parallel_worker ( void* argument );

	void run_parallel ( parallel_job& job, int32_t threads );

	int32_t parallel_threads ( int32_t asked );

	template < typename body_type >
	void parallel_call ( void* context, int32_t begin, int32_t end ) {

		( *static_cast < body_type* > ( context ) ) ( begin, end );

	}

	template < typename body_type >
	void parallel_for ( int32_t count, int32_t grain, body_type& body, int32_t threads = 0 ) {

		parallel_job job;

		job.count = count;
		job.grain = grain > 0 ? grain : 1;
		job.context = &body;
		job.body = parallel_call < body_type >;
		run_parallel ( job, threads );

	}

}