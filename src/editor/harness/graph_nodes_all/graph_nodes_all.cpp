#ifdef KILN_HARNESS

#include "editor/harness/graph_nodes_all/graph_nodes_all.h"
#include "editor/shared/harness/harness.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/graph_nodes/graph_nodes.h"
#include "assets/nm_graph/nm_graph.h"
#include "assets/model/model.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_graph_nodes_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--graph-nodes-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t graphs = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	int32_t machines = 0;
	int32_t refused = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"graph nodes", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	auto same_bytes = [ ] ( const base::list < uint8_t >& a, const base::list < uint8_t >& b ) {

		if ( a.count ( ) != b.count ( ) )
			return false;

		for ( int32_t i = 0; i < a.count ( ); i++ )
			if ( a [ static_cast < size_t > ( i ) ] != b [ static_cast < size_t > ( i ) ] )
				return false;

		return true;

	};

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vnmgraph_c" ) )
			continue;

		base::list < uint8_t > bytes;
		assets::editable_doc doc;
		assets::nm_graph before;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) || !assets::load_nm_graph ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), before ) )
			continue;

		graphs++;

		base::list < uint8_t > original;
		const wchar_t* failure = nullptr;
		int32_t block = assets::editable_doc_block ( doc, "DATA" );
		base::text problem;

		assets::save_editable_doc ( doc, original );

		base::list < int32_t > active_before;
		assets::nm_graph_values values;

		assets::default_graph_values ( before, values );

		int32_t clip_before = assets::evaluate_nm_graph ( before, values, active_before );
		int32_t count = assets::graph_node_count ( doc.blocks [ static_cast < size_t > ( block ) ].tree );
		int32_t made = assets::graph_add_node ( doc.blocks [ static_cast < size_t > ( block ) ].tree, before.root, nullptr, problem );
		base::list < uint8_t > added;
		assets::nm_graph grown;

		if ( made != count )
			failure = L"a copy of the root node did not land at the end";
		else if ( !assets::save_editable_doc ( doc, added ) || !assets::load_nm_graph ( added.data ( ), static_cast < uint64_t > ( added.count ( ) ), grown ) || grown.nodes.count ( ) != count + 1 )
			failure = L"the graph with an added node does not reload with one more node";
		else {

			base::list < int32_t > active_after;
			assets::nm_graph_values grown_values;

			assets::default_graph_values ( grown, grown_values );

			if ( assets::evaluate_nm_graph ( grown, grown_values, active_after ) != clip_before )
				failure = L"an unused added node changed the clip the graph plays";

		}

		if ( !failure && ( !assets::graph_remove_node ( doc.blocks [ static_cast < size_t > ( block ) ].tree, made, problem ) ) )
			failure = L"the added node cannot be removed again";

		base::list < uint8_t > restored;

		if ( !failure && ( !assets::save_editable_doc ( doc, restored ) || !same_bytes ( restored, original ) ) )
			failure = L"adding and removing a node does not give back the original bytes";

		if ( !failure && before.root >= 0 ) {

			base::text why;

			if ( assets::graph_remove_node ( doc.blocks [ static_cast < size_t > ( block ) ].tree, before.root < before.parameters.count ( ) ? 0 : before.nodes [ static_cast < size_t > ( before.root ) ].links.empty ( ) ? before.root : before.nodes [ static_cast < size_t > ( before.root ) ].links [ 0 ], why ) )
				failure = L"a node still in use was removed";
			else
				refused++;

		}

		int32_t machine = -1;

		for ( int32_t n = 0; n < before.nodes.count ( ) && machine < 0 && !failure; n++ ) {

			if ( !base::same_text ( before.nodes [ static_cast < size_t > ( n ) ].kind.get ( ), L"CNmStateMachineNode" ) )
				continue;

			int32_t states = assets::tree_child ( before.tree, before.nodes [ static_cast < size_t > ( n ) ].item, L"m_stateDefinitions" );

			if ( states >= 0 && before.tree.items [ static_cast < size_t > ( states ) ].children.count ( ) >= 2 )
				machine = n;

		}

		if ( !failure && machine >= 0 ) {

			int32_t states = assets::tree_child ( before.tree, before.nodes [ static_cast < size_t > ( machine ) ].item, L"m_stateDefinitions" );
			int32_t first_state = before.tree.items [ static_cast < size_t > ( states ) ].children [ 0 ];
			int32_t condition = static_cast < int32_t > ( assets::tree_number ( before.tree, first_state, L"m_nEntryConditionNodeIdx", -1.0 ) );

			if ( condition < 0 )
				condition = before.root;

			int32_t link = assets::graph_add_transition ( doc.blocks [ static_cast < size_t > ( block ) ].tree, machine, 0, 1, condition, -1, problem );
			base::list < uint8_t > linked;
			assets::nm_graph relinked;

			if ( link < 0 ) {

				if ( !base::same_text ( problem.get ( ), L"the state machine has no transition to take the layout from" ) )
					failure = L"a transition could not be added";

			} else {

				machines++;

				if ( !assets::save_editable_doc ( doc, linked ) || !assets::load_nm_graph ( linked.data ( ), static_cast < uint64_t > ( linked.count ( ) ), relinked ) )
					failure = L"the graph with an added transition does not reload";
				else {

					int32_t again = assets::tree_child ( relinked.tree, relinked.nodes [ static_cast < size_t > ( machine ) ].item, L"m_stateDefinitions" );
					int32_t list = assets::tree_child ( relinked.tree, relinked.tree.items [ static_cast < size_t > ( again ) ].children [ 0 ], L"m_transitionDefinitions" );
					int32_t last = list >= 0 && relinked.tree.items [ static_cast < size_t > ( list ) ].children.count ( ) > link ? relinked.tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( link ) ] : -1;

					if ( last < 0 || assets::tree_number ( relinked.tree, last, L"m_nTargetStateIdx", -9.0 ) != 1.0 || assets::tree_number ( relinked.tree, last, L"m_nConditionNodeIdx", -9.0 ) != static_cast < double > ( condition ) )
						failure = L"the added transition does not reload with its target and condition";

				}

				base::list < uint8_t > unlinked;

				if ( !failure && ( !assets::graph_remove_transition ( doc.blocks [ static_cast < size_t > ( block ) ].tree, machine, 0, link, problem ) || !assets::save_editable_doc ( doc, unlinked ) || !same_bytes ( unlinked, original ) ) )
					failure = L"adding and removing a transition does not give back the original bytes";

			}

		}

		if ( failure ) {

			if ( listed++ < 30 )
				append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

		} else
			passed++;

	}

	append ( report, base::writer ( ).add ( L"graphs " ).number ( graphs ).add ( L" took an added copy of their root node without changing the clip they play, gave it back up to the original bytes, and refused to remove a node in use " ).number ( passed ).add ( L" (" ).number ( refused ).add ( L" removals refused) | state machines that took an added transition with its target and condition and gave it back up to the original bytes " ).number ( machines ) );
	write_text ( out_path, report );

	return true;

}

#endif