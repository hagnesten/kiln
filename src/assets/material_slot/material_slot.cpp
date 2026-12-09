#include "assets/material_slot/material_slot.h"
#include "assets/model_build/model_build.h"
#include "assets/kv3_edit/kv3_edit.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "base/strings/strings.h"

bool assets::read_resource_refs ( const base::list < uint8_t >& raw, base::list < base::text >& out ) {

	out.clear ( );

	if ( raw.count ( ) < 8 )
		return false;

	auto get32 = [ & ] ( int32_t at ) {

		return static_cast < uint32_t > ( raw [ static_cast < size_t > ( at ) ] ) | static_cast < uint32_t > ( raw [ static_cast < size_t > ( at + 1 ) ] ) << 8 | static_cast < uint32_t > ( raw [ static_cast < size_t > ( at + 2 ) ] ) << 16 | static_cast < uint32_t > ( raw [ static_cast < size_t > ( at + 3 ) ] ) << 24;

	};

	int32_t table = 0 + static_cast < int32_t > ( get32 ( 0 ) );
	int32_t count = static_cast < int32_t > ( get32 ( 4 ) );

	if ( count < 0 || table < 0 || table + count * 16 > raw.count ( ) )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t field = table + i * 16 + 8;
		int32_t at = field + static_cast < int32_t > ( get32 ( field ) );
		base::list < wchar_t > name;

		if ( at < 0 || at >= raw.count ( ) )
			return false;

		while ( at < raw.count ( ) && raw [ static_cast < size_t > ( at ) ] )
			name.push ( static_cast < wchar_t > ( raw [ static_cast < size_t > ( at++ ) ] ) );

		name.push ( 0 );
		out.push ( base::text ( name.data ( ) ) );

	}

	return true;

}

int32_t assets::refs_block ( const editable_doc& doc ) {

	return editable_doc_block ( doc, "RERL" );

}

bool assets::set_call_material ( editable_doc& doc, const topology_call& call, const wchar_t* material, base::text& problem ) {

	if ( !material || !material [ 0 ] || !base::ends_with_folded ( material, L".vmat" ) ) {

		problem = base::text ( L"the material must be a path ending in .vmat" );

		return false;

	}

	if ( call.data_block < 0 || call.node < 0 || call.data_block >= doc.blocks.count ( ) ) {

		problem = base::text ( L"the draw call is not in the model" );

		return false;

	}

	kv3_tree& tree = doc.blocks [ static_cast < size_t > ( call.data_block ) ].tree;
	int32_t slot = tree_child ( tree, call.node, L"m_material" );

	if ( slot < 0 ) {

		problem = base::text ( L"the draw call has no material slot" );

		return false;

	}

	base::text old ( tree.items [ static_cast < size_t > ( slot ) ].text.get ( ) ? tree.items [ static_cast < size_t > ( slot ) ].text.get ( ) : L"" );

	tree_set_string ( tree, slot, material );

	bool old_used = false;
	int32_t meshes = embedded_mesh_count ( doc );

	for ( int32_t m = 0; m < meshes && !old_used; m++ ) {

		base::list < topology_call > calls;

		if ( !read_topology_calls ( doc, m, calls ) )
			continue;

		for ( const topology_call& other : calls ) {

			int32_t other_slot = tree_child ( doc.blocks [ static_cast < size_t > ( other.data_block ) ].tree, other.node, L"m_material" );
			const wchar_t* name = other_slot >= 0 ? doc.blocks [ static_cast < size_t > ( other.data_block ) ].tree.items [ static_cast < size_t > ( other_slot ) ].text.get ( ) : nullptr;

			if ( name && !base::compare_folded ( name, old.get ( ) ) )
				old_used = true;

		}

	}

	int32_t data = editable_doc_block ( doc, "DATA" );

	if ( data >= 0 && doc.blocks [ static_cast < size_t > ( data ) ].structured ) {

		kv3_tree& model_data = doc.blocks [ static_cast < size_t > ( data ) ].tree;
		int32_t groups = tree_child ( model_data, model_data.root, L"m_materialGroups" );

		for ( int32_t g = 0; groups >= 0 && g < model_data.items [ static_cast < size_t > ( groups ) ].children.count ( ); g++ ) {

			int32_t group = model_data.items [ static_cast < size_t > ( groups ) ].children [ static_cast < size_t > ( g ) ];
			int32_t list = tree_child ( model_data, group, L"m_materials" );
			bool present = false;

			for ( int32_t i = 0; list >= 0 && i < model_data.items [ static_cast < size_t > ( list ) ].children.count ( ); i++ ) {

				int32_t item = model_data.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( i ) ];
				const wchar_t* name = model_data.items [ static_cast < size_t > ( item ) ].text.get ( );

				if ( name && !base::compare_folded ( name, material ) )
					present = true;
				else if ( name && !old_used && !base::compare_folded ( name, old.get ( ) ) ) {

					tree_set_string ( model_data, item, material );
					present = true;

				}

			}

			if ( list >= 0 && !present ) {

				int32_t first = model_data.items [ static_cast < size_t > ( list ) ].children.empty ( ) ? -1 : model_data.items [ static_cast < size_t > ( list ) ].children [ 0 ];
				int32_t made = tree_add ( model_data, list, model_data.items [ static_cast < size_t > ( list ) ].children.count ( ), kv3_kind::STRING, nullptr );

				tree_set_string ( model_data, made, material );

				if ( first >= 0 ) {

					model_data.items [ static_cast < size_t > ( made ) ].type = model_data.items [ static_cast < size_t > ( first ) ].type;
					model_data.items [ static_cast < size_t > ( made ) ].flag = model_data.items [ static_cast < size_t > ( first ) ].flag;

				}

			}

		}

	}

	int32_t refs = refs_block ( doc );

	if ( refs >= 0 ) {

		base::list < base::text > paths;
		base::list < base::text > kept;

		read_resource_refs ( doc.blocks [ static_cast < size_t > ( refs ) ].raw, paths );

		bool have = false;

		for ( const base::text& path : paths ) {

			if ( !old_used && !base::compare_folded ( path.get ( ), old.get ( ) ) )
				continue;

			have = have || !base::compare_folded ( path.get ( ), material );
			kept.push ( base::text ( path.get ( ) ) );

		}

		if ( !have )
			kept.push ( base::text ( material ) );

		build_resource_refs ( kept, doc.blocks [ static_cast < size_t > ( refs ) ].raw );

	}

	return true;

}