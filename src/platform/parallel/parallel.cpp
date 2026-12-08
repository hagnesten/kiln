#include "platform/parallel/parallel.h"
#include "platform/threads/threads.h"
#include "base/utility/utility.h"

uint32_t platform::parallel_worker ( void* argument ) {

	parallel_job& job = *static_cast < parallel_job* > ( argument );

	for ( ;; ) {

		long begin = __atomic_fetch_add ( &job.next, job.grain, __ATOMIC_RELAXED );

		if ( begin >= job.count )
			break;

		int32_t end = base::min ( static_cast < int32_t > ( begin ) + job.grain, job.count );

		job.body ( job.context, static_cast < int32_t > ( begin ), end );

	}

	return 0;

}

int32_t platform::parallel_threads ( int32_t asked ) {

	int32_t count = asked > 0 ? asked : processors ( );

	return base::clamp ( count, 1, parallel_thread_limit );

}

void platform::run_parallel ( parallel_job& job, int32_t threads ) {

	if ( job.count <= 0 || !job.body )
		return;

	int32_t count = base::min ( parallel_threads ( threads ), ( job.count + job.grain - 1 ) / job.grain );
	void* handles [ parallel_thread_limit ] = { };
	int32_t started = 0;

	for ( int32_t i = 1; i < count; i++ ) {

		void* handle = start_thread ( parallel_worker, &job );

		if ( handle )
			handles [ started++ ] = handle;

	}

	parallel_worker ( &job );
	join_threads ( handles, started );

}