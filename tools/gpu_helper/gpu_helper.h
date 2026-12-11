#pragma once

#include "base/types/types.h"
#include "render/gpu_wire/gpu_wire.h"

extern "C" void* dlopen ( const char* name, int mode );

extern "C" void* dlsym ( void* library, const char* name );

extern "C" void helper_main ( long* stack );

namespace gpu_helper {

	constexpr uint32_t storage_target = 0x90D2;

	constexpr uint32_t uniform_target = 0x8A11;

	constexpr uint32_t compute_kind = 0x91B9;

	constexpr uint32_t static_use = 0x88E4;

	constexpr uint32_t dynamic_use = 0x88E8;

	constexpr uint32_t copy_use = 0x88EA;

	constexpr int32_t group_edge = 8;

	struct calls {

		void* ( *get_address ) ( const char* name ) = nullptr;
		void* ( *get_display ) ( void* native ) = nullptr;
		void* ( *get_platform_display ) ( uint32_t platform, void* native, const long* attributes ) = nullptr;
		uint32_t ( *query_devices ) ( int32_t room, void** devices, int32_t* count ) = nullptr;
		uint32_t ( *initialize ) ( void* display, int32_t* major, int32_t* minor ) = nullptr;
		uint32_t ( *bind_api ) ( uint32_t api ) = nullptr;
		uint32_t ( *choose_config ) ( void* display, const int32_t* wanted, void** configs, int32_t room, int32_t* count ) = nullptr;
		void* ( *create_context ) ( void* display, void* config, void* share, const int32_t* attributes ) = nullptr;
		void* ( *create_pbuffer ) ( void* display, void* config, const int32_t* attributes ) = nullptr;
		uint32_t ( *make_current ) ( void* display, void* draw, void* read, void* context ) = nullptr;
		uint32_t ( *create_shader ) ( uint32_t kind ) = nullptr;
		void ( *shader_source ) ( uint32_t shader, int32_t count, const char* const* texts, const int32_t* lengths ) = nullptr;
		void ( *compile_shader ) ( uint32_t shader ) = nullptr;
		void ( *get_shader ) ( uint32_t shader, uint32_t what, int32_t* out ) = nullptr;
		void ( *shader_log ) ( uint32_t shader, int32_t room, int32_t* length, char* out ) = nullptr;
		uint32_t ( *create_program ) ( ) = nullptr;
		void ( *attach_shader ) ( uint32_t program, uint32_t shader ) = nullptr;
		void ( *link_program ) ( uint32_t program ) = nullptr;
		void ( *get_program ) ( uint32_t program, uint32_t what, int32_t* out ) = nullptr;
		void ( *program_log ) ( uint32_t program, int32_t room, int32_t* length, char* out ) = nullptr;
		void ( *use_program ) ( uint32_t program ) = nullptr;
		void ( *gen_buffers ) ( int32_t count, uint32_t* out ) = nullptr;
		void ( *bind_buffer ) ( uint32_t target, uint32_t buffer ) = nullptr;
		void ( *buffer_data ) ( uint32_t target, long size, const void* data, uint32_t usage ) = nullptr;
		void ( *bind_buffer_base ) ( uint32_t target, uint32_t index, uint32_t buffer ) = nullptr;
		void ( *dispatch ) ( uint32_t x, uint32_t y, uint32_t z ) = nullptr;
		void ( *memory_barrier ) ( uint32_t bits ) = nullptr;
		void ( *read_buffer ) ( uint32_t target, long offset, long size, void* out ) = nullptr;
		void ( *finish ) ( ) = nullptr;
		const char* ( *get_string ) ( uint32_t name ) = nullptr;
		uint32_t ( *get_error ) ( ) = nullptr;

	};

	struct session {

		calls gl;
		bool ready = false;
		uint32_t program = 0;
		uint32_t inputs [ render::gpu_wire_buffers ] = { };
		uint32_t outputs [ render::gpu_wire_outputs ] = { };
		uint32_t constants = 0;
		bool scene_held = false;
		char adapter [ 128 ] = { };
		int32_t software = 0;

	};

	extern session held;

	void copy_text ( char* out, int32_t room, const char* from );

	bool holds ( const char* text, const char* part );

	int32_t number_of ( const char* text );

	void* map_fresh ( long bytes );

	bool load ( const char*& problem );

	bool build ( const char* text, int32_t size, char* log, int32_t room );

	void answer ( const char* path, const render::gpu_wire_reply& head, const void* pixels, long bytes );

	bool run ( const char* request_path, const char* reply_path );

}