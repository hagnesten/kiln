#include "assets/vertex_compact/vertex_compact.h"
#include "assets/kv3_edit/kv3_edit.h"

bool assets::compact_vertex_buffer ( editable_doc& doc, int32_t mesh, int32_t vertex_buffer, base::list < int32_t >& raw_blocks, compact_report& report, base::text& problem ) {

	report = compact_report ( );
	raw_blocks.clear ( );

	auto fail = [ & ] ( const wchar_t* text ) {

		problem = base::text ( text );

		return false;

	};

	base::list < topology_call > calls;
	base::list < mesh_vertex_data > vertex_list;
	base::list < mesh_index_data > index_list;

	if ( !read_topology_calls ( doc, mesh, calls ) || !read_mesh_vertices ( doc, mesh, vertex_list ) || !read_mesh_indices ( doc, mesh, index_list ) )
		return fail ( L"the mesh buffers could not be read" );

	mesh_vertex_data* vertices = nullptr;

	for ( mesh_vertex_data& data : vertex_list )
		if ( data.buffer == vertex_buffer )
			vertices = &data;

	if ( !vertices || vertices->count <= 0 )
		return fail ( L"no such vertex buffer" );

	base::list < int32_t > users;
	base::list < int32_t > index_buffers;

	for ( int32_t c = 0; c < calls.count ( ); c++ ) {

		const topology_call& call = calls [ static_cast < size_t > ( c ) ];

		if ( call.vertex_buffer != vertex_buffer )
			continue;

		const kv3_tree& tree = doc.blocks [ static_cast < size_t > ( call.data_block ) ].tree;
		int32_t streams = tree_child ( tree, call.node, L"m_vertexBuffers" );

		if ( call.meshlets || call.morphs )
			return fail ( L"draw calls with meshlets or morph targets number their vertices and are left as they are" );

		if ( streams >= 0 && tree.items [ static_cast < size_t > ( streams ) ].children.count ( ) > 1 )
			return fail ( L"a draw call reads more than one vertex stream" );

		users.push ( c );

		bool known = false;

		for ( int32_t buffer : index_buffers )
			known = known || buffer == call.index_buffer;

		if ( !known )
			index_buffers.push ( call.index_buffer );

	}

	if ( users.empty ( ) )
		return fail ( L"no draw call uses that vertex buffer" );

	for ( int32_t buffer : index_buffers ) {

		const mesh_index_data* indices = nullptr;

		for ( const mesh_index_data& data : index_list )
			if ( data.buffer == buffer )
				indices = &data;

		if ( !indices )
			return fail ( L"an index buffer is missing" );

		base::list < uint8_t > covered;

		covered.fill ( static_cast < size_t > ( indices->values.count ( ) ), 0 );

		for ( const topology_call& call : calls ) {

			if ( call.index_buffer != buffer )
				continue;

			if ( call.vertex_buffer != vertex_buffer )
				return fail ( L"an index buffer is shared with another vertex buffer" );

			for ( int64_t i = call.start; i < call.start + call.count && i < indices->values.count ( ); i++ )
				covered [ static_cast < size_t > ( i ) ] = 1;

		}

		for ( uint8_t flag : covered )
			if ( !flag )
				return fail ( L"an index buffer holds indices no draw call names" );

	}

	base::list < uint8_t > used;

	used.fill ( static_cast < size_t > ( vertices->count ), 0 );

	for ( int32_t c : users ) {

		const topology_call& call = calls [ static_cast < size_t > ( c ) ];

		for ( const mesh_index_data& data : index_list ) {

			if ( data.buffer != call.index_buffer )
				continue;

			for ( int64_t i = call.start; i < call.start + call.count && i < data.values.count ( ); i++ ) {

				int64_t vertex = call.base_vertex + data.values [ static_cast < size_t > ( i ) ];

				if ( vertex < 0 || vertex >= vertices->count )
					return fail ( L"a draw call names a vertex outside its buffer" );

				used [ static_cast < size_t > ( vertex ) ] = 1;

			}

		}

	}

	base::list < int32_t > remap;
	base::list < int32_t > before;
	int32_t kept = 0;

	remap.fill ( static_cast < size_t > ( vertices->count ), -1 );
	before.fill ( static_cast < size_t > ( vertices->count ) + 1, 0 );

	for ( int32_t v = 0; v < vertices->count; v++ ) {

		before [ static_cast < size_t > ( v ) ] = kept;

		if ( used [ static_cast < size_t > ( v ) ] )
			remap [ static_cast < size_t > ( v ) ] = kept++;

	}

	before [ static_cast < size_t > ( vertices->count ) ] = kept;
	report.kept = kept;
	report.removed = vertices->count - kept;

	if ( report.removed == 0 || kept == 0 )
		return true;

	base::list < uint8_t > bytes;

	bytes.resize ( static_cast < size_t > ( kept ) * static_cast < size_t > ( vertices->stride ) );

	for ( int32_t v = 0; v < vertices->count; v++ ) {

		int32_t to = remap [ static_cast < size_t > ( v ) ];

		if ( to < 0 )
			continue;

		for ( int32_t b = 0; b < vertices->stride; b++ )
			bytes [ static_cast < size_t > ( to ) * vertices->stride + b ] = vertices->bytes [ static_cast < size_t > ( v ) * vertices->stride + b ];

	}

	int64_t original = vertices->count;

	vertices->bytes = static_cast < base::list < uint8_t >&& > ( bytes );
	vertices->count = kept;

	for ( int32_t c : users ) {

		const topology_call& call = calls [ static_cast < size_t > ( c ) ];
		int32_t new_base = before [ static_cast < size_t > ( base::clamp ( call.base_vertex, static_cast < int64_t > ( 0 ), original ) ) ];
		int32_t highest = -1;

		for ( mesh_index_data& data : index_list ) {

			if ( data.buffer != call.index_buffer )
				continue;

			for ( int64_t i = call.start; i < call.start + call.count && i < data.values.count ( ); i++ ) {

				int32_t value = remap [ static_cast < size_t > ( call.base_vertex + data.values [ static_cast < size_t > ( i ) ] ) ] - new_base;

				data.values [ static_cast < size_t > ( i ) ] = static_cast < uint32_t > ( value );
				highest = base::max ( highest, value );

			}

		}

		kv3_tree& tree = doc.blocks [ static_cast < size_t > ( call.data_block ) ].tree;
		int32_t base_item = tree_child ( tree, call.node, L"m_nBaseVertex" );
		int32_t range_item = tree_child ( tree, call.node, L"m_nVertexCount" );

		if ( base_item >= 0 )
			tree_set_number ( tree, base_item, new_base );
		else if ( new_base != 0 )
			return fail ( L"a draw call has no base vertex to move" );

		if ( range_item >= 0 )
			tree_set_number ( tree, range_item, highest + 1 );

		doc.blocks [ static_cast < size_t > ( call.data_block ) ].changed = true;

	}

	store_mesh_vertices ( doc, *vertices );
	raw_blocks.push ( vertices->block );

	for ( int32_t buffer : index_buffers )
		for ( const mesh_index_data& data : index_list )
			if ( data.buffer == buffer ) {

				store_mesh_indices ( doc, data );

				bool known = false;

				for ( int32_t block : raw_blocks )
					known = known || block == data.block;

				if ( !known )
					raw_blocks.push ( data.block );

			}

	return true;

}