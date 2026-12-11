#include "vulkan_trace/vulkan_trace.h"
#include "gpu_helper/gpu_helper.h"

vulkan_trace::session vulkan_trace::held;

bool vulkan_trace::make_buffer ( held_buffer& out, uint64_t size, uint32_t usage ) {

	calls& vk = held.vk;

	if ( out.buffer && out.size == size )
		return true;

	if ( out.buffer ) {

		vk.destroy_buffer ( held.device, out.buffer, nullptr );
		vk.free_memory ( held.device, out.memory, nullptr );
		out = held_buffer ( );

	}

	buffer_info about;
	memory_needs needs;
	allocate_info wanted;
	void* mapped = nullptr;

	about.size = size ? size : 16;
	about.usage = usage;

	if ( vk.create_buffer ( held.device, &about, nullptr, &out.buffer ) != 0 )
		return false;

	vk.buffer_needs ( held.device, out.buffer, &needs );
	wanted.size = needs.size;
	wanted.memory_kind = ~0u;

	for ( uint32_t i = 0; i < held.memory.kind_count && i < 32; i++ )
		if ( ( needs.kind_bits & ( 1u << i ) ) && ( held.memory.kinds [ i ].flags & 6u ) == 6u && wanted.memory_kind == ~0u )
			wanted.memory_kind = i;

	if ( wanted.memory_kind == ~0u || vk.allocate ( held.device, &wanted, nullptr, &out.memory ) != 0 || vk.bind_memory ( held.device, out.buffer, out.memory, 0 ) != 0 || vk.map ( held.device, out.memory, 0, ~0ull, 0, &mapped ) != 0 )
		return false;

	out.mapped = static_cast < uint8_t* > ( mapped );
	out.size = size;

	return true;

}

void vulkan_trace::point_binding ( uint32_t binding, uint32_t descriptor, const held_buffer& buffer ) {

	buffer_view view;
	set_write write;

	view.buffer = buffer.buffer;
	write.set = held.set;
	write.binding = binding;
	write.descriptor = descriptor;
	write.buffers = &view;
	held.vk.update_sets ( held.device, 1, &write, 0, nullptr );

}

bool vulkan_trace::start ( const uint32_t* code, long bytes ) {

	if ( held.ready )
		return true;

	if ( held.tried )
		return false;

	held.tried = true;

	calls& vk = held.vk;
	void* library = dlopen ( "libvulkan.so.1", 0x102 );

	if ( !library )
		return false;

	vk.create_instance = reinterpret_cast < int32_t ( * ) ( const instance_info*, const void*, void** ) > ( dlsym ( library, "vkCreateInstance" ) );
	vk.list_devices = reinterpret_cast < int32_t ( * ) ( void*, uint32_t*, void** ) > ( dlsym ( library, "vkEnumeratePhysicalDevices" ) );
	vk.device_properties = reinterpret_cast < void ( * ) ( void*, void* ) > ( dlsym ( library, "vkGetPhysicalDeviceProperties" ) );
	vk.queue_families = reinterpret_cast < void ( * ) ( void*, uint32_t*, queue_family* ) > ( dlsym ( library, "vkGetPhysicalDeviceQueueFamilyProperties" ) );
	vk.memory = reinterpret_cast < void ( * ) ( void*, memory_properties* ) > ( dlsym ( library, "vkGetPhysicalDeviceMemoryProperties" ) );
	vk.create_device = reinterpret_cast < int32_t ( * ) ( void*, const device_info*, const void*, void** ) > ( dlsym ( library, "vkCreateDevice" ) );
	vk.get_queue = reinterpret_cast < void ( * ) ( void*, uint32_t, uint32_t, void** ) > ( dlsym ( library, "vkGetDeviceQueue" ) );
	vk.create_buffer = reinterpret_cast < int32_t ( * ) ( void*, const buffer_info*, const void*, uint64_t* ) > ( dlsym ( library, "vkCreateBuffer" ) );
	vk.buffer_needs = reinterpret_cast < void ( * ) ( void*, uint64_t, memory_needs* ) > ( dlsym ( library, "vkGetBufferMemoryRequirements" ) );
	vk.allocate = reinterpret_cast < int32_t ( * ) ( void*, const allocate_info*, const void*, uint64_t* ) > ( dlsym ( library, "vkAllocateMemory" ) );
	vk.bind_memory = reinterpret_cast < int32_t ( * ) ( void*, uint64_t, uint64_t, uint64_t ) > ( dlsym ( library, "vkBindBufferMemory" ) );
	vk.map = reinterpret_cast < int32_t ( * ) ( void*, uint64_t, uint64_t, uint64_t, uint32_t, void** ) > ( dlsym ( library, "vkMapMemory" ) );
	vk.destroy_buffer = reinterpret_cast < void ( * ) ( void*, uint64_t, const void* ) > ( dlsym ( library, "vkDestroyBuffer" ) );
	vk.free_memory = reinterpret_cast < void ( * ) ( void*, uint64_t, const void* ) > ( dlsym ( library, "vkFreeMemory" ) );
	vk.create_module = reinterpret_cast < int32_t ( * ) ( void*, const module_info*, const void*, uint64_t* ) > ( dlsym ( library, "vkCreateShaderModule" ) );
	vk.create_set_layout = reinterpret_cast < int32_t ( * ) ( void*, const set_layout_info*, const void*, uint64_t* ) > ( dlsym ( library, "vkCreateDescriptorSetLayout" ) );
	vk.create_pipeline_layout = reinterpret_cast < int32_t ( * ) ( void*, const pipeline_layout_info*, const void*, uint64_t* ) > ( dlsym ( library, "vkCreatePipelineLayout" ) );
	vk.create_pipelines = reinterpret_cast < int32_t ( * ) ( void*, uint64_t, uint32_t, const pipeline_info*, const void*, uint64_t* ) > ( dlsym ( library, "vkCreateComputePipelines" ) );
	vk.create_pool = reinterpret_cast < int32_t ( * ) ( void*, const pool_info*, const void*, uint64_t* ) > ( dlsym ( library, "vkCreateDescriptorPool" ) );
	vk.allocate_sets = reinterpret_cast < int32_t ( * ) ( void*, const set_info*, uint64_t* ) > ( dlsym ( library, "vkAllocateDescriptorSets" ) );
	vk.update_sets = reinterpret_cast < void ( * ) ( void*, uint32_t, const set_write*, uint32_t, const void* ) > ( dlsym ( library, "vkUpdateDescriptorSets" ) );
	vk.create_command_pool = reinterpret_cast < int32_t ( * ) ( void*, const command_pool_info*, const void*, uint64_t* ) > ( dlsym ( library, "vkCreateCommandPool" ) );
	vk.allocate_commands = reinterpret_cast < int32_t ( * ) ( void*, const command_info*, void** ) > ( dlsym ( library, "vkAllocateCommandBuffers" ) );
	vk.begin = reinterpret_cast < int32_t ( * ) ( void*, const begin_info* ) > ( dlsym ( library, "vkBeginCommandBuffer" ) );
	vk.bind_pipeline = reinterpret_cast < void ( * ) ( void*, uint32_t, uint64_t ) > ( dlsym ( library, "vkCmdBindPipeline" ) );
	vk.bind_sets = reinterpret_cast < void ( * ) ( void*, uint32_t, uint64_t, uint32_t, uint32_t, const uint64_t*, uint32_t, const uint32_t* ) > ( dlsym ( library, "vkCmdBindDescriptorSets" ) );
	vk.dispatch = reinterpret_cast < void ( * ) ( void*, uint32_t, uint32_t, uint32_t ) > ( dlsym ( library, "vkCmdDispatch" ) );
	vk.end = reinterpret_cast < int32_t ( * ) ( void* ) > ( dlsym ( library, "vkEndCommandBuffer" ) );
	vk.submit = reinterpret_cast < int32_t ( * ) ( void*, uint32_t, const submit_info*, uint64_t ) > ( dlsym ( library, "vkQueueSubmit" ) );
	vk.wait_idle = reinterpret_cast < int32_t ( * ) ( void* ) > ( dlsym ( library, "vkQueueWaitIdle" ) );

	if ( !vk.create_instance || !vk.list_devices || !vk.device_properties || !vk.queue_families || !vk.memory || !vk.create_device || !vk.get_queue || !vk.create_buffer || !vk.buffer_needs || !vk.allocate || !vk.bind_memory || !vk.map || !vk.destroy_buffer || !vk.free_memory || !vk.create_module || !vk.create_set_layout || !vk.create_pipeline_layout || !vk.create_pipelines || !vk.create_pool || !vk.allocate_sets || !vk.update_sets || !vk.create_command_pool || !vk.allocate_commands || !vk.begin || !vk.bind_pipeline || !vk.bind_sets || !vk.dispatch || !vk.end || !vk.submit || !vk.wait_idle )
		return false;

	application_info application;
	instance_info instance;

	application.name = "Kiln";
	application.api = wanted_version;
	instance.application = &application;

	if ( vk.create_instance ( &instance, nullptr, &held.instance ) != 0 )
		return false;

	void* devices [ 16 ] = { };
	uint32_t device_count = 16;
	int32_t best = -1;
	int32_t best_rank = 99;

	vk.list_devices ( held.instance, &device_count, devices );

	for ( uint32_t i = 0; i < device_count && i < 16; i++ ) {

		alignas ( 8 ) uint8_t about [ 1024 ] = { };
		queue_family families [ 16 ];
		uint32_t family_count = 16;
		int32_t family = -1;

		vk.device_properties ( devices [ i ], about );
		vk.queue_families ( devices [ i ], &family_count, families );

		for ( uint32_t f = 0; f < family_count && f < 16; f++ )
			if ( ( families [ f ].flags & 2u ) && family < 0 )
				family = static_cast < int32_t > ( f );

		uint32_t api = *reinterpret_cast < const uint32_t* > ( about );
		uint32_t kind = *reinterpret_cast < const uint32_t* > ( about + 16 );
		int32_t rank = kind == 2 ? 0 : kind == 1 ? 1 : kind == 3 ? 2 : kind == 4 ? 3 : 4;

		if ( family < 0 || api < wanted_version || rank >= best_rank )
			continue;

		best = static_cast < int32_t > ( i );
		best_rank = rank;
		held.family = static_cast < uint32_t > ( family );
		held.software = kind == 4 ? 1 : 0;
		gpu_helper::copy_text ( held.adapter, 128, "Vulkan, " );
		gpu_helper::copy_text ( held.adapter + 8, 120, reinterpret_cast < const char* > ( about + 20 ) );

	}

	if ( best < 0 )
		return false;

	held.physical = devices [ best ];
	vk.memory ( held.physical, &held.memory );

	const float priority = 1.0f;
	queue_info queue;
	device_info device;

	queue.family = held.family;
	queue.priorities = &priority;
	device.queues = &queue;

	if ( vk.create_device ( held.physical, &device, nullptr, &held.device ) != 0 )
		return false;

	vk.get_queue ( held.device, held.family, 0, &held.queue );

	layout_binding bindings [ binding_count ];
	set_layout_info set_layout;
	pipeline_layout_info layout;
	module_info module;
	pipeline_info pipeline;
	pool_size sizes [ 2 ];
	pool_info pool;
	set_info set;
	command_pool_info command_pool;
	command_info commands;
	uint64_t module_handle = 0;
	uint64_t command_pool_handle = 0;

	for ( int32_t i = 0; i < binding_count; i++ ) {

		bindings [ i ].binding = static_cast < uint32_t > ( i );
		bindings [ i ].descriptor = i == 0 ? 6u : 7u;

	}

	set_layout.binding_count = binding_count;
	set_layout.bindings = bindings;

	if ( vk.create_set_layout ( held.device, &set_layout, nullptr, &held.set_layout ) != 0 )
		return false;

	layout.sets = &held.set_layout;
	module.bytes = static_cast < uint64_t > ( bytes );
	module.code = code;

	if ( vk.create_pipeline_layout ( held.device, &layout, nullptr, &held.layout ) != 0 || vk.create_module ( held.device, &module, nullptr, &module_handle ) != 0 )
		return false;

	pipeline.stage.module = module_handle;
	pipeline.stage.name = "main";
	pipeline.layout = held.layout;

	if ( vk.create_pipelines ( held.device, 0, 1, &pipeline, nullptr, &held.pipeline ) != 0 )
		return false;

	sizes [ 0 ].descriptor = 6;
	sizes [ 0 ].count = 1;
	sizes [ 1 ].descriptor = 7;
	sizes [ 1 ].count = binding_count - 1;
	pool.size_count = 2;
	pool.sizes = sizes;

	if ( vk.create_pool ( held.device, &pool, nullptr, &held.pool ) != 0 )
		return false;

	set.pool = held.pool;
	set.layouts = &held.set_layout;
	command_pool.family = held.family;

	if ( vk.allocate_sets ( held.device, &set, &held.set ) != 0 || vk.create_command_pool ( held.device, &command_pool, nullptr, &command_pool_handle ) != 0 )
		return false;

	commands.pool = command_pool_handle;

	if ( vk.allocate_commands ( held.device, &commands, &held.commands ) != 0 || !make_buffer ( held.constants, render::gpu_wire_frame, 0x10 ) )
		return false;

	point_binding ( 0, 6, held.constants );
	held.ready = true;

	return true;

}

bool vulkan_trace::scene ( const uint8_t* data, const int32_t* bytes ) {

	for ( int32_t i = 0; i < render::gpu_wire_buffers; i++ ) {

		if ( !make_buffer ( held.inputs [ i ], static_cast < uint64_t > ( bytes [ i ] ), 0x20 ) )
			return false;

		for ( int32_t k = 0; k < bytes [ i ]; k++ )
			held.inputs [ i ].mapped [ k ] = data [ k ];

		data += bytes [ i ];
		point_binding ( static_cast < uint32_t > ( 1 + i ), 7, held.inputs [ i ] );

	}

	held.scene_held = true;

	return true;

}

bool vulkan_trace::trace ( const render::gpu_wire_request& request, uint8_t* result ) {

	calls& vk = held.vk;
	uint64_t plane = static_cast < uint64_t > ( request.width ) * static_cast < uint64_t > ( request.height ) * 16;
	uint32_t groups = static_cast < uint32_t > ( request.tile / gpu_helper::group_edge );
	int32_t samples = request.samples > 0 ? request.samples : 1;
	begin_info begin;
	submit_info submit;

	for ( int32_t i = 0; i < render::gpu_wire_outputs; i++ ) {

		if ( !make_buffer ( held.outputs [ i ], plane, 0x20 ) )
			return false;

		uint64_t* clear = reinterpret_cast < uint64_t* > ( held.outputs [ i ].mapped );

		for ( uint64_t k = 0; k < plane / 8; k++ )
			clear [ k ] = 0;

		point_binding ( static_cast < uint32_t > ( 1 + render::gpu_wire_buffers + i ), 7, held.outputs [ i ] );

	}

	if ( vk.begin ( held.commands, &begin ) != 0 )
		return false;

	vk.bind_pipeline ( held.commands, 1, held.pipeline );
	vk.bind_sets ( held.commands, 1, held.layout, 0, 1, &held.set, 0, nullptr );
	vk.dispatch ( held.commands, groups, groups, 1 );

	if ( vk.end ( held.commands ) != 0 )
		return false;

	submit.commands = &held.commands;

	for ( int32_t i = 0; i < render::gpu_wire_frame; i++ )
		held.constants.mapped [ i ] = request.frame [ i ];

	for ( int32_t s = 0; s < samples; s++ )
		for ( int32_t ty = 0; ty < request.height; ty += request.tile )
			for ( int32_t tx = 0; tx < request.width; tx += request.tile ) {

				*reinterpret_cast < int32_t* > ( held.constants.mapped + render::gpu_wire_sample_at ) = s;
				*reinterpret_cast < int32_t* > ( held.constants.mapped + render::gpu_wire_tile_x_at ) = tx;
				*reinterpret_cast < int32_t* > ( held.constants.mapped + render::gpu_wire_tile_y_at ) = ty;

				if ( vk.submit ( held.queue, 1, &submit, 0 ) != 0 || vk.wait_idle ( held.queue ) != 0 )
					return false;

			}

	for ( int32_t i = 0; i < render::gpu_wire_outputs; i++ ) {

		const uint64_t* from = reinterpret_cast < const uint64_t* > ( held.outputs [ i ].mapped );
		uint64_t* into = reinterpret_cast < uint64_t* > ( result + plane * static_cast < uint64_t > ( i ) );

		for ( uint64_t k = 0; k < plane / 8; k++ )
			into [ k ] = from [ k ];

	}

	return true;

}