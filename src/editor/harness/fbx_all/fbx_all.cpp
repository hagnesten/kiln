#ifdef KILN_HARNESS

#include "editor/harness/fbx_all/fbx_all.h"
#include "editor/shared/harness/harness.h"
#include "assets/fbx_io/fbx_io.h"
#include "assets/model_build/model_build.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_fbx_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-fbx-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	int32_t listed = 0;

	auto roundtrip = [ & ] ( const assets::model_mesh& mesh, const wchar_t* name, int64_t& corners, int64_t& bytes_total, const wchar_t*& failure ) {

		assets::fbx_document document;
		assets::fbx_document reread;
		base::list < uint8_t > bytes;
		assets::import_mesh imported;
		base::text problem;
		base::list < uint32_t > expected;

		assets::model_to_fbx ( mesh, name, document );
		assets::write_fbx ( document, bytes );
		bytes_total += bytes.count ( );

		for ( const assets::model_part& part : mesh.parts )
			if ( ( part.lod_mask & 1u ) && ( part.group_mask & mesh.default_groups ) )
				for ( uint32_t i = 0; i + 2 < part.index_count; i += 3 )
					for ( uint32_t k = 0; k < 3; k++ )
						expected.push ( mesh.indices [ static_cast < size_t > ( part.first_index + i + k ) ] );

		if ( !assets::read_fbx ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), reread, problem ) ) {

			failure = L"the written FBX does not read back";

			return false;

		}

		if ( reread.nodes.count ( ) != document.nodes.count ( ) || reread.version != assets::fbx_write_version ) {

			failure = L"the FBX reads back with a different node tree";

			return false;

		}

		if ( expected.empty ( ) )
			return true;

		if ( !assets::import_from_fbx ( reread, imported ) || imported.triangles.count ( ) != expected.count ( ) ) {

			failure = L"the FBX imports with a different triangle count";

			return false;

		}

		for ( int32_t i = 0; i < expected.count ( ); i++ ) {

			const assets::model_vertex& vertex = mesh.vertices [ static_cast < size_t > ( expected [ static_cast < size_t > ( i ) ] ) ];
			uint32_t got = imported.triangles [ static_cast < size_t > ( i ) ];

			for ( int32_t k = 0; k < 3; k++ )
				if ( imported.positions [ static_cast < size_t > ( got ) * 3 + static_cast < size_t > ( k ) ] != vertex.position [ k ] || math::abs ( imported.normals [ static_cast < size_t > ( got ) * 3 + static_cast < size_t > ( k ) ] - vertex.normal [ k ] ) > 1e-6f ) {

					failure = L"a corner comes back with a different position or normal";

					return false;

				}

			for ( int32_t k = 0; k < 2; k++ )
				if ( math::abs ( imported.uvs [ static_cast < size_t > ( got ) * 2 + static_cast < size_t > ( k ) ] - vertex.uv [ k ] ) > 1e-6f ) {

					failure = L"a corner comes back with a different UV";

					return false;

				}

		}

		corners += expected.count ( );

		return true;

	};

	int32_t primitives = 0;
	int32_t primitives_ok = 0;
	int64_t corners = 0;
	int64_t bytes_total = 0;

	for ( int32_t s = 0; s < assets::build_shape_count; s++ ) {

		assets::build_model built;
		assets::editable_doc doc;
		base::list < uint8_t > saved;
		assets::model_mesh mesh;
		base::text problem;
		const wchar_t* failure = nullptr;

		built.path = base::text ( L"models/kiln/fbx.vmdl" );
		assets::build_shape ( assets::build_shape_names [ s ], 32.0f, nullptr, built.parts.emplace ( ) );
		primitives++;

		if ( !assets::build_model_doc ( built, doc, problem ) || !assets::save_editable_doc ( doc, saved ) || !assets::load_vmdl ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), mesh, problem ) )
			failure = L"the primitive cannot be built";
		else
			roundtrip ( mesh, assets::build_shape_names [ s ], corners, bytes_total, failure );

		if ( !failure )
			primitives_ok++;
		else
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( assets::build_shape_names [ s ] ).add ( L": " ).add ( failure ) );

	}

	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t tested = 0;
	int32_t passed = 0;

	if ( !base::same_text ( archive_path, L"none" ) && platform::map_file ( archive_path, false, map ) && assets::open_archive_view ( map.data, map.size, L"fbx", archive ) ) {

		map_archive_parts ( archive_path, archive );

		for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

			const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

			if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) )
				continue;

			models++;

			base::list < uint8_t > bytes;
			assets::model_mesh mesh;
			base::text problem;

			if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), mesh, problem ) || mesh.vertices.empty ( ) )
				continue;

			tested++;

			const wchar_t* failure = nullptr;

			if ( roundtrip ( mesh, entry.path.get ( ), corners, bytes_total, failure ) )
				passed++;
			else if ( listed++ < 30 )
				append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

		}

	}

	append ( report, base::writer ( ).add ( L"primitives " ).number ( primitives ).add ( L" written as binary FBX 7.4, read back with the same node tree and imported with every corner's position, normal and UV " ).number ( primitives_ok ).add ( L" | models " ).number ( models ).add ( L" with a mesh " ).number ( tested ).add ( L" the same " ).number ( passed ).add ( L" (" ).number ( corners / 3 ).add ( L" triangles, " ).bytes ( static_cast < uint64_t > ( bytes_total ) ).add ( L" of FBX)" ) );
	write_text ( out_path, report );

	return true;

}

#endif