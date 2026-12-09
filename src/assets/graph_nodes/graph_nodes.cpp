#include "assets/graph_nodes/graph_nodes.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool assets::graph_index_key ( const wchar_t* key, bool& many ) {

	many = false;

	if ( !key )
		return false;

	if ( base::ends_with_folded ( key, L"NodeIndices" ) ) {

		many = true;

		return true;

	}

	return base::ends_with_folded ( key, L"NodeIdx" );

}

int32_t assets::graph_nodes_item ( const kv3_tree& tree ) {

	return tree_child ( tree, tree.root, L"m_nodes" );

}

int32_t assets::graph_node_count ( const kv3_tree& tree ) {

	int32_t nodes = graph_nodes_item ( tree );

	return nodes >= 0 ? tree.items [ static_cast < size_t > ( nodes ) ].children.count ( ) : 0;

}

int32_t assets::graph_references ( const kv3_tree& tree, int32_t node ) {

	int32_t total = 0;
	int32_t nodes = graph_nodes_item ( tree );

	for ( int32_t i = 0; i < tree.items.count ( ); i++ ) {

		const kv3_item& item = tree.items [ static_cast < size_t > ( i ) ];
		bool many = false;

		if ( !item.alive || !item.keyed || !graph_index_key ( item.key.get ( ), many ) )
			continue;

		bool own = !many && base::same_text ( item.key.get ( ), L"m_nNodeIdx" ) && item.parent >= 0 && tree.items [ static_cast < size_t > ( item.parent ) ].parent == nodes;

		if ( own )
			continue;

		if ( !many && item.kind == kv3_kind::INTEGER && item.integer == node )
			total++;

		for ( int32_t c = 0; many && c < item.children.count ( ); c++ )
			if ( tree.items [ static_cast < size_t > ( item.children [ static_cast < size_t > ( c ) ] ) ].integer == node )
				total++;

	}

	return total;

}

void assets::graph_renumber_after_removal ( kv3_tree& tree, int32_t removed ) {

	for ( int32_t i = 0; i < tree.items.count ( ); i++ ) {

		kv3_item& item = tree.items [ static_cast < size_t > ( i ) ];
		bool many = false;

		if ( !item.alive || !item.keyed || !graph_index_key ( item.key.get ( ), many ) )
			continue;

		if ( !many && item.kind == kv3_kind::INTEGER && item.integer > removed )
			item.integer--;

		for ( int32_t c = 0; many && c < item.children.count ( ); c++ ) {

			kv3_item& value = tree.items [ static_cast < size_t > ( item.children [ static_cast < size_t > ( c ) ] ) ];

			if ( value.integer > removed )
				value.integer--;

		}

	}

}

int32_t assets::graph_add_node ( kv3_tree& tree, int32_t source, const wchar_t* path, base::text& problem ) {

	int32_t nodes = graph_nodes_item ( tree );
	int32_t paths = tree_child ( tree, tree.root, L"m_nodePaths" );
	int32_t count = graph_node_count ( tree );

	if ( nodes < 0 || source < 0 || source >= count ) {

		problem = base::text ( L"there is no such node to copy" );

		return -1;

	}

	kv3_tree snapshot = tree;
	int32_t made = tree_clone ( snapshot, snapshot.items [ static_cast < size_t > ( nodes ) ].children [ static_cast < size_t > ( source ) ], tree, nodes, -1 );

	if ( made < 0 ) {

		problem = base::text ( L"the node could not be copied" );

		return -1;

	}

	int32_t own = tree_child ( tree, made, L"m_nNodeIdx" );

	if ( own >= 0 )
		tree.items [ static_cast < size_t > ( own ) ].integer = count;

	if ( paths >= 0 && source < tree.items [ static_cast < size_t > ( paths ) ].children.count ( ) ) {

		int32_t made_path = tree_clone ( snapshot, snapshot.items [ static_cast < size_t > ( paths ) ].children [ static_cast < size_t > ( source ) ], tree, paths, -1 );
		base::writer name;

		if ( path && path [ 0 ] )
			name.add ( path );
		else
			name.add ( tree.items [ static_cast < size_t > ( made_path ) ].text.get ( ) ? tree.items [ static_cast < size_t > ( made_path ) ].text.get ( ) : L"node" ).add ( L" copy" );

		tree_set_string ( tree, made_path, name.text ( ) );

	}

	return count;

}

bool assets::graph_remove_node ( kv3_tree& tree, int32_t node, base::text& problem ) {

	int32_t nodes = graph_nodes_item ( tree );
	int32_t paths = tree_child ( tree, tree.root, L"m_nodePaths" );
	int32_t parameters = tree_child ( tree, tree.root, L"m_controlParameterIDs" );
	int32_t parameter_count = parameters >= 0 ? tree.items [ static_cast < size_t > ( parameters ) ].children.count ( ) : 0;
	int32_t count = graph_node_count ( tree );

	if ( nodes < 0 || node < 0 || node >= count ) {

		problem = base::text ( L"there is no such node" );

		return false;

	}

	if ( node < parameter_count ) {

		problem = base::text ( L"control parameter nodes are part of the graph's interface and cannot be removed" );

		return false;

	}

	if ( graph_references ( tree, node ) > 0 ) {

		problem = base::text ( L"other nodes still use this node; rewire them first" );

		return false;

	}

	tree_remove ( tree, tree.items [ static_cast < size_t > ( nodes ) ].children [ static_cast < size_t > ( node ) ] );

	if ( paths >= 0 && node < tree.items [ static_cast < size_t > ( paths ) ].children.count ( ) )
		tree_remove ( tree, tree.items [ static_cast < size_t > ( paths ) ].children [ static_cast < size_t > ( node ) ] );

	graph_renumber_after_removal ( tree, node );

	return true;

}

int32_t assets::graph_add_transition ( kv3_tree& tree, int32_t machine, int32_t state, int32_t target, int32_t condition, int32_t blend, base::text& problem ) {

	int32_t nodes = graph_nodes_item ( tree );
	int32_t count = graph_node_count ( tree );

	if ( nodes < 0 || machine < 0 || machine >= count ) {

		problem = base::text ( L"there is no such state machine node" );

		return -1;

	}

	int32_t machine_item = tree.items [ static_cast < size_t > ( nodes ) ].children [ static_cast < size_t > ( machine ) ];
	int32_t states = tree_child ( tree, machine_item, L"m_stateDefinitions" );

	if ( states < 0 || state < 0 || state >= tree.items [ static_cast < size_t > ( states ) ].children.count ( ) || target < 0 || target >= tree.items [ static_cast < size_t > ( states ) ].children.count ( ) ) {

		problem = base::text ( L"the node is not a state machine with those states" );

		return -1;

	}

	if ( condition < 0 || condition >= count || blend < -1 || blend >= count ) {

		problem = base::text ( L"the condition or transition node does not exist" );

		return -1;

	}

	int32_t sample = -1;

	for ( int32_t s = 0; s < tree.items [ static_cast < size_t > ( states ) ].children.count ( ) && sample < 0; s++ ) {

		int32_t list = tree_child ( tree, tree.items [ static_cast < size_t > ( states ) ].children [ static_cast < size_t > ( s ) ], L"m_transitionDefinitions" );

		if ( list >= 0 && !tree.items [ static_cast < size_t > ( list ) ].children.empty ( ) )
			sample = tree.items [ static_cast < size_t > ( list ) ].children [ 0 ];

	}

	int32_t own_list = tree_child ( tree, tree.items [ static_cast < size_t > ( states ) ].children [ static_cast < size_t > ( state ) ], L"m_transitionDefinitions" );

	if ( sample < 0 || own_list < 0 ) {

		problem = base::text ( L"the state machine has no transition to take the layout from" );

		return -1;

	}

	kv3_tree snapshot = tree;
	int32_t made = tree_clone ( snapshot, sample, tree, own_list, -1 );

	if ( made < 0 ) {

		problem = base::text ( L"the transition could not be made" );

		return -1;

	}

	int32_t fields [ 3 ] = { tree_child ( tree, made, L"m_nTargetStateIdx" ), tree_child ( tree, made, L"m_nConditionNodeIdx" ), tree_child ( tree, made, L"m_nTransitionNodeIdx" ) };
	const int32_t values [ 3 ] = { target, condition, blend };

	for ( int32_t k = 0; k < 3; k++ )
		if ( fields [ k ] >= 0 )
			tree.items [ static_cast < size_t > ( fields [ k ] ) ].integer = values [ k ];

	return tree.items [ static_cast < size_t > ( own_list ) ].children.count ( ) - 1;

}

bool assets::graph_remove_transition ( kv3_tree& tree, int32_t machine, int32_t state, int32_t transition, base::text& problem ) {

	int32_t nodes = graph_nodes_item ( tree );
	int32_t count = graph_node_count ( tree );

	if ( nodes < 0 || machine < 0 || machine >= count ) {

		problem = base::text ( L"there is no such state machine node" );

		return false;

	}

	int32_t states = tree_child ( tree, tree.items [ static_cast < size_t > ( nodes ) ].children [ static_cast < size_t > ( machine ) ], L"m_stateDefinitions" );

	if ( states < 0 || state < 0 || state >= tree.items [ static_cast < size_t > ( states ) ].children.count ( ) ) {

		problem = base::text ( L"the node is not a state machine with that state" );

		return false;

	}

	int32_t list = tree_child ( tree, tree.items [ static_cast < size_t > ( states ) ].children [ static_cast < size_t > ( state ) ], L"m_transitionDefinitions" );

	if ( list < 0 || transition < 0 || transition >= tree.items [ static_cast < size_t > ( list ) ].children.count ( ) ) {

		problem = base::text ( L"the state has no such transition" );

		return false;

	}

	tree_remove ( tree, tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( transition ) ] );

	return true;

}