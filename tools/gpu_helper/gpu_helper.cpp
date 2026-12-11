#include "gpu_helper/gpu_helper.h"
#include "vulkan_trace/vulkan_trace.h"
#include "platform/syscalls/syscalls.h"

gpu_helper::session gpu_helper::held;

#if defined ( __x86_64__ )

__asm__ (
	".globl _start\n"
	"_start:\n"
	"	xor %ebp, %ebp\n"
	"	mov %rsp, %rdi\n"
	"	and $-16, %rsp\n"
	"	call helper_main\n"
	"	hlt\n"
);

#elif defined ( __aarch64__ )

__asm__ (
	".globl _start\n"
	"_start:\n"
	"	mov x29, #0\n"
	"	mov x0, sp\n"
	"	bl helper_main\n"
	"	brk #0\n"
);

#endif

void gpu_helper::copy_text ( char* out, int32_t room, const char* from ) {

	int32_t n = 0;

	for ( ; from && from [ n ] && n < room - 1; n++ )
		out [ n ] = from [ n ];

	out [ n ] = 0;

}

bool gpu_helper::holds ( const char* text, const char* part ) {

	for ( ; text && *text; text++ ) {

		int32_t n = 0;

		while ( part [ n ] && text [ n ] == part [ n ] )
			n++;

		if ( !part [ n ] )
			return true;

	}

	return false;

}

int32_t gpu_helper::number_of ( const char* text ) {

	int32_t value = 0;

	for ( ; text && *text >= '0' && *text <= '9'; text++ )
		value = value * 10 + ( *text - '0' );

	return value;

}

void* gpu_helper::map_fresh ( long bytes ) {

	using namespace platform::kernel;

	long made = call ( MMAP, 0, bytes > 0 ? bytes : 4096, PROTECT_READ | PROTECT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0 );

	return failed ( made ) ? nullptr : reinterpret_cast < void* > ( made );

}

bool gpu_helper::load ( const char*& problem ) {

	if ( held.ready )
		return true;

	calls& gl = held.gl;
	void* library = dlopen ( "libEGL.so.1", 0x102 );

	if ( !library ) {

		problem = "libEGL.so.1 is not installed, so there is no graphics driver to ask";

		return false;

	}

	gl.get_address = reinterpret_cast < void* ( * ) ( const char* ) > ( dlsym ( library, "eglGetProcAddress" ) );
	gl.get_display = reinterpret_cast < void* ( * ) ( void* ) > ( dlsym ( library, "eglGetDisplay" ) );
	gl.get_platform_display = reinterpret_cast < void* ( * ) ( uint32_t, void*, const long* ) > ( dlsym ( library, "eglGetPlatformDisplay" ) );
	gl.initialize = reinterpret_cast < uint32_t ( * ) ( void*, int32_t*, int32_t* ) > ( dlsym ( library, "eglInitialize" ) );
	gl.bind_api = reinterpret_cast < uint32_t ( * ) ( uint32_t ) > ( dlsym ( library, "eglBindAPI" ) );
	gl.choose_config = reinterpret_cast < uint32_t ( * ) ( void*, const int32_t*, void**, int32_t, int32_t* ) > ( dlsym ( library, "eglChooseConfig" ) );
	gl.create_context = reinterpret_cast < void* ( * ) ( void*, void*, void*, const int32_t* ) > ( dlsym ( library, "eglCreateContext" ) );
	gl.create_pbuffer = reinterpret_cast < void* ( * ) ( void*, void*, const int32_t* ) > ( dlsym ( library, "eglCreatePbufferSurface" ) );
	gl.make_current = reinterpret_cast < uint32_t ( * ) ( void*, void*, void*, void* ) > ( dlsym ( library, "eglMakeCurrent" ) );

	if ( !gl.get_address || !gl.get_display || !gl.initialize || !gl.bind_api || !gl.choose_config || !gl.create_context || !gl.create_pbuffer || !gl.make_current ) {

		problem = "the EGL library is missing calls the helper needs";

		return false;

	}

	gl.query_devices = reinterpret_cast < uint32_t ( * ) ( int32_t, void**, int32_t* ) > ( gl.get_address ( "eglQueryDevicesEXT" ) );

	void* displays [ 12 ] = { };
	int32_t display_count = 0;

	if ( gl.get_platform_display )
		displays [ display_count++ ] = gl.get_platform_display ( 0x31DD, nullptr, nullptr );

	if ( gl.get_platform_display && gl.query_devices ) {

		void* devices [ 8 ] = { };
		int32_t found = 0;

		if ( gl.query_devices ( 8, devices, &found ) )
			for ( int32_t i = 0; i < found && i < 8; i++ )
				displays [ display_count++ ] = gl.get_platform_display ( 0x313F, devices [ i ], nullptr );

	}

	displays [ display_count++ ] = gl.get_display ( nullptr );

	const int32_t wanted [ 5 ] = { 0x3040, 8, 0x3033, 1, 0x3038 };
	const int32_t loose [ 3 ] = { 0x3040, 8, 0x3038 };
	const int32_t version [ 7 ] = { 0x3098, 4, 0x30FB, 3, 0x30FD, 1, 0x3038 };
	const int32_t tiny [ 5 ] = { 0x3057, 1, 0x3056, 1, 0x3038 };
	bool current = false;

	problem = "no graphics driver here offers OpenGL 4.3 compute";

	for ( int32_t i = 0; i < display_count && !current; i++ ) {

		void* display = displays [ i ];
		void* config = nullptr;
		int32_t count = 0;
		int32_t major = 0;
		int32_t minor = 0;

		if ( !display || !gl.initialize ( display, &major, &minor ) || !gl.bind_api ( 0x30A2 ) )
			continue;

		if ( !gl.choose_config ( display, wanted, &config, 1, &count ) || count < 1 ) {

			count = 0;
			gl.choose_config ( display, loose, &config, 1, &count );

		}

		void* context = gl.create_context ( display, count > 0 ? config : nullptr, nullptr, version );

		if ( !context )
			continue;

		current = gl.make_current ( display, nullptr, nullptr, context ) != 0;

		if ( !current && count > 0 ) {

			void* surface = gl.create_pbuffer ( display, config, tiny );

			current = surface && gl.make_current ( display, surface, surface, context ) != 0;

		}

	}

	if ( !current )
		return false;

	gl.create_shader = reinterpret_cast < uint32_t ( * ) ( uint32_t ) > ( gl.get_address ( "glCreateShader" ) );
	gl.shader_source = reinterpret_cast < void ( * ) ( uint32_t, int32_t, const char* const*, const int32_t* ) > ( gl.get_address ( "glShaderSource" ) );
	gl.compile_shader = reinterpret_cast < void ( * ) ( uint32_t ) > ( gl.get_address ( "glCompileShader" ) );
	gl.get_shader = reinterpret_cast < void ( * ) ( uint32_t, uint32_t, int32_t* ) > ( gl.get_address ( "glGetShaderiv" ) );
	gl.shader_log = reinterpret_cast < void ( * ) ( uint32_t, int32_t, int32_t*, char* ) > ( gl.get_address ( "glGetShaderInfoLog" ) );
	gl.create_program = reinterpret_cast < uint32_t ( * ) ( ) > ( gl.get_address ( "glCreateProgram" ) );
	gl.attach_shader = reinterpret_cast < void ( * ) ( uint32_t, uint32_t ) > ( gl.get_address ( "glAttachShader" ) );
	gl.link_program = reinterpret_cast < void ( * ) ( uint32_t ) > ( gl.get_address ( "glLinkProgram" ) );
	gl.get_program = reinterpret_cast < void ( * ) ( uint32_t, uint32_t, int32_t* ) > ( gl.get_address ( "glGetProgramiv" ) );
	gl.program_log = reinterpret_cast < void ( * ) ( uint32_t, int32_t, int32_t*, char* ) > ( gl.get_address ( "glGetProgramInfoLog" ) );
	gl.use_program = reinterpret_cast < void ( * ) ( uint32_t ) > ( gl.get_address ( "glUseProgram" ) );
	gl.gen_buffers = reinterpret_cast < void ( * ) ( int32_t, uint32_t* ) > ( gl.get_address ( "glGenBuffers" ) );
	gl.bind_buffer = reinterpret_cast < void ( * ) ( uint32_t, uint32_t ) > ( gl.get_address ( "glBindBuffer" ) );
	gl.buffer_data = reinterpret_cast < void ( * ) ( uint32_t, long, const void*, uint32_t ) > ( gl.get_address ( "glBufferData" ) );
	gl.bind_buffer_base = reinterpret_cast < void ( * ) ( uint32_t, uint32_t, uint32_t ) > ( gl.get_address ( "glBindBufferBase" ) );
	gl.dispatch = reinterpret_cast < void ( * ) ( uint32_t, uint32_t, uint32_t ) > ( gl.get_address ( "glDispatchCompute" ) );
	gl.memory_barrier = reinterpret_cast < void ( * ) ( uint32_t ) > ( gl.get_address ( "glMemoryBarrier" ) );
	gl.read_buffer = reinterpret_cast < void ( * ) ( uint32_t, long, long, void* ) > ( gl.get_address ( "glGetBufferSubData" ) );
	gl.finish = reinterpret_cast < void ( * ) ( ) > ( gl.get_address ( "glFinish" ) );
	gl.get_string = reinterpret_cast < const char* ( * ) ( uint32_t ) > ( gl.get_address ( "glGetString" ) );
	gl.get_error = reinterpret_cast < uint32_t ( * ) ( ) > ( gl.get_address ( "glGetError" ) );

	if ( !gl.create_shader || !gl.shader_source || !gl.compile_shader || !gl.get_shader || !gl.shader_log || !gl.create_program || !gl.attach_shader || !gl.link_program || !gl.get_program || !gl.program_log || !gl.use_program || !gl.gen_buffers || !gl.bind_buffer || !gl.buffer_data || !gl.bind_buffer_base || !gl.dispatch || !gl.memory_barrier || !gl.read_buffer || !gl.finish || !gl.get_string || !gl.get_error )
		return false;

	const char* renderer = gl.get_string ( 0x1F01 );

	copy_text ( held.adapter, 128, renderer ? renderer : "OpenGL" );
	held.software = holds ( held.adapter, "llvmpipe" ) || holds ( held.adapter, "softpipe" ) || holds ( held.adapter, "SwiftShader" ) ? 1 : 0;
	gl.gen_buffers ( render::gpu_wire_buffers, held.inputs );
	gl.gen_buffers ( render::gpu_wire_outputs, held.outputs );
	gl.gen_buffers ( 1, &held.constants );
	held.ready = true;
	problem = nullptr;

	return true;

}

bool gpu_helper::build ( const char* text, int32_t size, char* log, int32_t room ) {

	calls& gl = held.gl;
	uint32_t shader = gl.create_shader ( compute_kind );
	int32_t fine = 0;
	int32_t written = 0;

	gl.shader_source ( shader, 1, &text, &size );
	gl.compile_shader ( shader );
	gl.get_shader ( shader, 0x8B81, &fine );

	if ( !fine ) {

		gl.shader_log ( shader, room - 1, &written, log );

		return false;

	}

	uint32_t program = gl.create_program ( );

	gl.attach_shader ( program, shader );
	gl.link_program ( program );
	gl.get_program ( program, 0x8B82, &fine );

	if ( !fine ) {

		gl.program_log ( program, room - 1, &written, log );

		return false;

	}

	held.program = program;

	return true;

}

void gpu_helper::answer ( const char* path, const render::gpu_wire_reply& head, const void* pixels, long bytes ) {

	using namespace platform::kernel;

	long file = call ( OPENAT, HERE, reinterpret_cast < long > ( path ), WRITE_ONLY | CREATE | TRUNCATE, 0600 );

	if ( failed ( file ) )
		return;

	call ( WRITE, file, reinterpret_cast < long > ( &head ), sizeof ( head ) );

	const uint8_t* from = static_cast < const uint8_t* > ( pixels );

	while ( from && bytes > 0 ) {

		long wrote = call ( WRITE, file, reinterpret_cast < long > ( from ), bytes );

		if ( failed ( wrote ) || wrote == 0 )
			break;

		from += wrote;
		bytes -= wrote;

	}

	call ( CLOSE, file );

}

bool gpu_helper::run ( const char* request_path, const char* reply_path ) {

	using namespace platform::kernel;

	render::gpu_wire_reply reply;
	const char* problem = nullptr;
	file_status status;
	long file = call ( OPENAT, HERE, reinterpret_cast < long > ( request_path ), READ_ONLY, 0 );

	if ( failed ( file ) || failed ( call ( FSTAT, file, reinterpret_cast < long > ( &status ) ) ) || status.size ( ) < static_cast < int64_t > ( sizeof ( render::gpu_wire_request ) ) ) {

		copy_text ( reply.problem, 2048, "the request could not be read" );
		answer ( reply_path, reply, nullptr, 0 );

		return false;

	}

	long size = status.size ( );
	long mapped = call ( MMAP, 0, size, PROTECT_READ, MAP_PRIVATE, file, 0 );

	call ( CLOSE, file );

	if ( failed ( mapped ) ) {

		copy_text ( reply.problem, 2048, "the request could not be mapped" );
		answer ( reply_path, reply, nullptr, 0 );

		return false;

	}

	const uint8_t* bytes = reinterpret_cast < const uint8_t* > ( mapped );
	const render::gpu_wire_request& request = *reinterpret_cast < const render::gpu_wire_request* > ( bytes );
	const uint8_t* cursor = bytes + sizeof ( render::gpu_wire_request );
	long needed = static_cast < long > ( sizeof ( render::gpu_wire_request ) ) + request.shader_bytes + request.words_bytes;
	bool fine = request.magic == render::gpu_wire_magic && request.width > 0 && request.height > 0 && request.tile >= group_edge && request.shader_bytes >= 0 && request.words_bytes >= 0;

	for ( int32_t i = 0; i < render::gpu_wire_buffers; i++ )
		needed += request.scene_sent ? request.buffer_bytes [ i ] : 0;

	if ( !fine || needed > size ) {

		copy_text ( reply.problem, 2048, "the request is not one this helper understands" );
		answer ( reply_path, reply, nullptr, 0 );
		call ( MUNMAP, mapped, size );

		return false;

	}

	if ( request.words_bytes > 0 && !vulkan_trace::held.tried ) {

		uint32_t* words = static_cast < uint32_t* > ( map_fresh ( request.words_bytes ) );
		const uint8_t* from = cursor + request.shader_bytes;

		for ( int32_t i = 0; words && i < request.words_bytes; i++ )
			reinterpret_cast < uint8_t* > ( words ) [ i ] = from [ i ];

		if ( words )
			vulkan_trace::start ( words, request.words_bytes );

	}

	if ( vulkan_trace::held.ready ) {

		long pixels = static_cast < long > ( request.width ) * request.height;
		long plane = pixels * 16;
		uint8_t* result = static_cast < uint8_t* > ( map_fresh ( plane * render::gpu_wire_outputs ) );
		bool traced = result != nullptr;

		copy_text ( reply.adapter, 128, vulkan_trace::held.adapter );
		reply.software = vulkan_trace::held.software;

		if ( traced && request.scene_sent )
			traced = vulkan_trace::scene ( cursor + request.shader_bytes + request.words_bytes, request.buffer_bytes );

		traced = traced && vulkan_trace::held.scene_held && vulkan_trace::trace ( request, result );
		reply.ok = traced ? 1 : 0;
		reply.pixels = static_cast < int32_t > ( pixels );

		if ( !traced )
			copy_text ( reply.problem, 2048, "the Vulkan driver could not trace the picture" );

		answer ( reply_path, reply, traced ? result : nullptr, traced ? plane * render::gpu_wire_outputs : 0 );

		if ( result )
			call ( MUNMAP, reinterpret_cast < long > ( result ), plane * render::gpu_wire_outputs );

		call ( MUNMAP, mapped, size );

		return traced;

	}

	if ( !load ( problem ) ) {

		copy_text ( reply.problem, 2048, problem ? problem : "the graphics driver could not be started" );
		answer ( reply_path, reply, nullptr, 0 );
		call ( MUNMAP, mapped, size );

		return false;

	}

	calls& gl = held.gl;

	copy_text ( reply.adapter, 128, "OpenGL, " );
	copy_text ( reply.adapter + 8, 120, held.adapter );
	reply.software = held.software;

	if ( request.shader_bytes > 0 && !build ( reinterpret_cast < const char* > ( cursor ), request.shader_bytes, reply.problem, 2048 ) ) {

		if ( !reply.problem [ 0 ] )
			copy_text ( reply.problem, 2048, "the tracing shader did not compile" );

		answer ( reply_path, reply, nullptr, 0 );
		call ( MUNMAP, mapped, size );

		return false;

	}

	cursor += request.shader_bytes + request.words_bytes;

	if ( request.scene_sent ) {

		for ( int32_t i = 0; i < render::gpu_wire_buffers; i++ ) {

			gl.bind_buffer ( storage_target, held.inputs [ i ] );
			gl.buffer_data ( storage_target, request.buffer_bytes [ i ], cursor, static_use );
			cursor += request.buffer_bytes [ i ];

		}

		held.scene_held = true;

	}

	if ( !held.program || !held.scene_held ) {

		copy_text ( reply.problem, 2048, "the helper was asked to trace before it had a shader and a scene" );
		answer ( reply_path, reply, nullptr, 0 );
		call ( MUNMAP, mapped, size );

		return false;

	}

	long pixels = static_cast < long > ( request.width ) * request.height;
	long plane = pixels * 16;
	void* zero = map_fresh ( plane );
	uint8_t* result = static_cast < uint8_t* > ( map_fresh ( plane * render::gpu_wire_outputs ) );
	uint8_t frame [ render::gpu_wire_frame ];

	if ( !zero || !result ) {

		copy_text ( reply.problem, 2048, "there was not enough memory for the picture" );
		answer ( reply_path, reply, nullptr, 0 );
		call ( MUNMAP, mapped, size );

		return false;

	}

	for ( int32_t i = 0; i < render::gpu_wire_frame; i++ )
		frame [ i ] = request.frame [ i ];

	for ( int32_t i = 0; i < render::gpu_wire_buffers; i++ )
		gl.bind_buffer_base ( storage_target, static_cast < uint32_t > ( i ), held.inputs [ i ] );

	for ( int32_t i = 0; i < render::gpu_wire_outputs; i++ ) {

		gl.bind_buffer ( storage_target, held.outputs [ i ] );
		gl.buffer_data ( storage_target, plane, zero, copy_use );
		gl.bind_buffer_base ( storage_target, static_cast < uint32_t > ( render::gpu_wire_buffers + i ), held.outputs [ i ] );

	}

	gl.use_program ( held.program );

	uint32_t groups = static_cast < uint32_t > ( request.tile / group_edge );
	int32_t samples = request.samples > 0 ? request.samples : 1;

	for ( int32_t s = 0; s < samples; s++ ) {

		for ( int32_t ty = 0; ty < request.height; ty += request.tile )
			for ( int32_t tx = 0; tx < request.width; tx += request.tile ) {

				*reinterpret_cast < int32_t* > ( frame + render::gpu_wire_sample_at ) = s;
				*reinterpret_cast < int32_t* > ( frame + render::gpu_wire_tile_x_at ) = tx;
				*reinterpret_cast < int32_t* > ( frame + render::gpu_wire_tile_y_at ) = ty;
				gl.bind_buffer ( uniform_target, held.constants );
				gl.buffer_data ( uniform_target, render::gpu_wire_frame, frame, dynamic_use );
				gl.bind_buffer_base ( uniform_target, 0, held.constants );
				gl.dispatch ( groups, groups, 1 );
				gl.memory_barrier ( 0xFFFFFFFFu );

			}

		gl.finish ( );

	}

	for ( int32_t i = 0; i < render::gpu_wire_outputs; i++ ) {

		gl.bind_buffer ( storage_target, held.outputs [ i ] );
		gl.read_buffer ( storage_target, 0, plane, result + plane * i );

	}

	uint32_t error = gl.get_error ( );

	reply.ok = error == 0 ? 1 : 0;
	reply.pixels = static_cast < int32_t > ( pixels );

	if ( error )
		copy_text ( reply.problem, 2048, "the graphics driver reported an error while tracing" );

	answer ( reply_path, reply, reply.ok ? result : nullptr, reply.ok ? plane * render::gpu_wire_outputs : 0 );
	call ( MUNMAP, reinterpret_cast < long > ( zero ), plane );
	call ( MUNMAP, reinterpret_cast < long > ( result ), plane * render::gpu_wire_outputs );
	call ( MUNMAP, mapped, size );

	return reply.ok != 0;

}

extern "C" void helper_main ( long* stack ) {

	using namespace platform::kernel;

	long count = stack [ 0 ];
	char** values = reinterpret_cast < char** > ( stack + 1 );

	if ( count < 5 )
		call ( EXIT_GROUP, 2 );

	long in = gpu_helper::number_of ( values [ 3 ] );
	long out = gpu_helper::number_of ( values [ 4 ] );

	for ( ; ; ) {

		char command = 0;
		long got = call ( READ, in, reinterpret_cast < long > ( &command ), 1 );

		if ( got == -4 )
			continue;

		if ( got != 1 || command != render::gpu_wire_go )
			break;

		char result = gpu_helper::run ( values [ 1 ], values [ 2 ] ) ? render::gpu_wire_done : render::gpu_wire_failed;

		call ( WRITE, out, reinterpret_cast < long > ( &result ), 1 );

	}

	call ( EXIT_GROUP, 0 );

}