#pragma once

#include "base/types/types.h"
#include "render/gpu_wire/gpu_wire.h"

namespace vulkan_trace {

	constexpr int32_t binding_count = 1 + render::gpu_wire_buffers + render::gpu_wire_outputs;

	constexpr uint32_t wanted_version = ( 1u << 22 ) | ( 1u << 12 );

	struct application_info {

		uint32_t kind = 0;
		const void* next = nullptr;
		const char* name = nullptr;
		uint32_t version = 0;
		const char* engine = nullptr;
		uint32_t engine_version = 0;
		uint32_t api = 0;

	};

	struct instance_info {

		uint32_t kind = 1;
		const void* next = nullptr;
		uint32_t flags = 0;
		const application_info* application = nullptr;
		uint32_t layer_count = 0;
		const char* const* layers = nullptr;
		uint32_t extension_count = 0;
		const char* const* extensions = nullptr;

	};

	struct queue_family {

		uint32_t flags = 0;
		uint32_t count = 0;
		uint32_t stamp_bits = 0;
		uint32_t granularity [ 3 ] = { };

	};

	struct memory_kind {

		uint32_t flags = 0;
		uint32_t heap = 0;

	};

	struct memory_heap {

		uint64_t size = 0;
		uint32_t flags = 0;

	};

	struct memory_properties {

		uint32_t kind_count = 0;
		memory_kind kinds [ 32 ];
		uint32_t heap_count = 0;
		memory_heap heaps [ 16 ];

	};

	struct queue_info {

		uint32_t kind = 2;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t family = 0;
		uint32_t count = 1;
		const float* priorities = nullptr;

	};

	struct device_info {

		uint32_t kind = 3;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t queue_count = 1;
		const queue_info* queues = nullptr;
		uint32_t layer_count = 0;
		const char* const* layers = nullptr;
		uint32_t extension_count = 0;
		const char* const* extensions = nullptr;
		const void* features = nullptr;

	};

	struct buffer_info {

		uint32_t kind = 12;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint64_t size = 0;
		uint32_t usage = 0;
		uint32_t sharing = 0;
		uint32_t family_count = 0;
		const uint32_t* families = nullptr;

	};

	struct memory_needs {

		uint64_t size = 0;
		uint64_t alignment = 0;
		uint32_t kind_bits = 0;

	};

	struct allocate_info {

		uint32_t kind = 5;
		const void* next = nullptr;
		uint64_t size = 0;
		uint32_t memory_kind = 0;

	};

	struct module_info {

		uint32_t kind = 16;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint64_t bytes = 0;
		const uint32_t* code = nullptr;

	};

	struct layout_binding {

		uint32_t binding = 0;
		uint32_t descriptor = 0;
		uint32_t count = 1;
		uint32_t stages = 0x20;
		const void* samplers = nullptr;

	};

	struct set_layout_info {

		uint32_t kind = 32;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t binding_count = 0;
		const layout_binding* bindings = nullptr;

	};

	struct pipeline_layout_info {

		uint32_t kind = 30;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t set_count = 1;
		const uint64_t* sets = nullptr;
		uint32_t range_count = 0;
		const void* ranges = nullptr;

	};

	struct stage_info {

		uint32_t kind = 18;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t stage = 0x20;
		uint64_t module = 0;
		const char* name = nullptr;
		const void* special = nullptr;

	};

	struct pipeline_info {

		uint32_t kind = 29;
		const void* next = nullptr;
		uint32_t flags = 0;
		stage_info stage;
		uint64_t layout = 0;
		uint64_t base = 0;
		int32_t base_index = -1;

	};

	struct pool_size {

		uint32_t descriptor = 0;
		uint32_t count = 0;

	};

	struct pool_info {

		uint32_t kind = 33;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t set_room = 1;
		uint32_t size_count = 0;
		const pool_size* sizes = nullptr;

	};

	struct set_info {

		uint32_t kind = 34;
		const void* next = nullptr;
		uint64_t pool = 0;
		uint32_t count = 1;
		const uint64_t* layouts = nullptr;

	};

	struct buffer_view {

		uint64_t buffer = 0;
		uint64_t offset = 0;
		uint64_t range = ~0ull;

	};

	struct set_write {

		uint32_t kind = 35;
		const void* next = nullptr;
		uint64_t set = 0;
		uint32_t binding = 0;
		uint32_t element = 0;
		uint32_t count = 1;
		uint32_t descriptor = 0;
		const void* images = nullptr;
		const buffer_view* buffers = nullptr;
		const void* texels = nullptr;

	};

	struct command_pool_info {

		uint32_t kind = 39;
		const void* next = nullptr;
		uint32_t flags = 2;
		uint32_t family = 0;

	};

	struct command_info {

		uint32_t kind = 40;
		const void* next = nullptr;
		uint64_t pool = 0;
		uint32_t level = 0;
		uint32_t count = 1;

	};

	struct begin_info {

		uint32_t kind = 42;
		const void* next = nullptr;
		uint32_t flags = 0;
		const void* inherit = nullptr;

	};

	struct submit_info {

		uint32_t kind = 4;
		const void* next = nullptr;
		uint32_t wait_count = 0;
		const void* waits = nullptr;
		const uint32_t* wait_stages = nullptr;
		uint32_t command_count = 1;
		void* const* commands = nullptr;
		uint32_t signal_count = 0;
		const void* signals = nullptr;

	};

	struct calls {

		int32_t ( *create_instance ) ( const instance_info* info, const void* allocator, void** out ) = nullptr;
		int32_t ( *list_devices ) ( void* instance, uint32_t* count, void** out ) = nullptr;
		void ( *device_properties ) ( void* physical, void* out ) = nullptr;
		void ( *queue_families ) ( void* physical, uint32_t* count, queue_family* out ) = nullptr;
		void ( *memory ) ( void* physical, memory_properties* out ) = nullptr;
		int32_t ( *create_device ) ( void* physical, const device_info* info, const void* allocator, void** out ) = nullptr;
		void ( *get_queue ) ( void* device, uint32_t family, uint32_t index, void** out ) = nullptr;
		int32_t ( *create_buffer ) ( void* device, const buffer_info* info, const void* allocator, uint64_t* out ) = nullptr;
		void ( *buffer_needs ) ( void* device, uint64_t buffer, memory_needs* out ) = nullptr;
		int32_t ( *allocate ) ( void* device, const allocate_info* info, const void* allocator, uint64_t* out ) = nullptr;
		int32_t ( *bind_memory ) ( void* device, uint64_t buffer, uint64_t memory, uint64_t offset ) = nullptr;
		int32_t ( *map ) ( void* device, uint64_t memory, uint64_t offset, uint64_t size, uint32_t flags, void** out ) = nullptr;
		void ( *destroy_buffer ) ( void* device, uint64_t buffer, const void* allocator ) = nullptr;
		void ( *free_memory ) ( void* device, uint64_t memory, const void* allocator ) = nullptr;
		int32_t ( *create_module ) ( void* device, const module_info* info, const void* allocator, uint64_t* out ) = nullptr;
		int32_t ( *create_set_layout ) ( void* device, const set_layout_info* info, const void* allocator, uint64_t* out ) = nullptr;
		int32_t ( *create_pipeline_layout ) ( void* device, const pipeline_layout_info* info, const void* allocator, uint64_t* out ) = nullptr;
		int32_t ( *create_pipelines ) ( void* device, uint64_t cache, uint32_t count, const pipeline_info* infos, const void* allocator, uint64_t* out ) = nullptr;
		int32_t ( *create_pool ) ( void* device, const pool_info* info, const void* allocator, uint64_t* out ) = nullptr;
		int32_t ( *allocate_sets ) ( void* device, const set_info* info, uint64_t* out ) = nullptr;
		void ( *update_sets ) ( void* device, uint32_t write_count, const set_write* writes, uint32_t copy_count, const void* copies ) = nullptr;
		int32_t ( *create_command_pool ) ( void* device, const command_pool_info* info, const void* allocator, uint64_t* out ) = nullptr;
		int32_t ( *allocate_commands ) ( void* device, const command_info* info, void** out ) = nullptr;
		int32_t ( *begin ) ( void* commands, const begin_info* info ) = nullptr;
		void ( *bind_pipeline ) ( void* commands, uint32_t point, uint64_t pipeline ) = nullptr;
		void ( *bind_sets ) ( void* commands, uint32_t point, uint64_t layout, uint32_t first, uint32_t count, const uint64_t* sets, uint32_t dynamic_count, const uint32_t* dynamics ) = nullptr;
		void ( *dispatch ) ( void* commands, uint32_t x, uint32_t y, uint32_t z ) = nullptr;
		int32_t ( *end ) ( void* commands ) = nullptr;
		int32_t ( *submit ) ( void* queue, uint32_t count, const submit_info* submits, uint64_t fence ) = nullptr;
		int32_t ( *wait_idle ) ( void* queue ) = nullptr;

	};

	struct held_buffer {

		uint64_t buffer = 0;
		uint64_t memory = 0;
		uint8_t* mapped = nullptr;
		uint64_t size = 0;

	};

	struct session {

		calls vk;
		bool tried = false;
		bool ready = false;
		bool scene_held = false;
		void* instance = nullptr;
		void* physical = nullptr;
		void* device = nullptr;
		void* queue = nullptr;
		void* commands = nullptr;
		uint32_t family = 0;
		memory_properties memory;
		uint64_t set_layout = 0;
		uint64_t layout = 0;
		uint64_t pipeline = 0;
		uint64_t pool = 0;
		uint64_t set = 0;
		held_buffer constants;
		held_buffer inputs [ render::gpu_wire_buffers ];
		held_buffer outputs [ render::gpu_wire_outputs ];
		char adapter [ 128 ] = { };
		int32_t software = 0;

	};

	extern session held;

	bool make_buffer ( held_buffer& out, uint64_t size, uint32_t usage );

	void point_binding ( uint32_t binding, uint32_t descriptor, const held_buffer& buffer );

	bool start ( const uint32_t* code, long bytes );

	bool scene ( const uint8_t* data, const int32_t* bytes );

	bool trace ( const render::gpu_wire_request& request, uint8_t* result );

}