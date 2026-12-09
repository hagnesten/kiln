#ifdef KILN_HARNESS

#include "editor/harness/bake_all/bake_all.h"
#include "editor/shared/harness/harness.h"
#include "render/trace/bake/bake.h"
#include "render/trace/bvh/bvh.h"
#include "assets/model_build/model_build.h"
#include "assets/vmdl/vmdl.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/clock/clock.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_bake_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-bake-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	int32_t checks = 0;
	int32_t passed = 0;

	auto check = [ & ] ( bool good, const wchar_t* what ) {

		checks++;

		if ( good )
			passed++;
		else
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( what ) );

	};

	auto add_part = [ ] ( render::trace_scene& scene, const assets::build_part& part, const float* offset ) {

		uint32_t first = static_cast < uint32_t > ( scene.positions.count ( ) / 3 );

		for ( int32_t i = 0; i < part.positions.count ( ); i++ )
			scene.positions.push ( part.positions [ static_cast < size_t > ( i ) ] + offset [ i % 3 ] );

		for ( float value : part.normals )
			scene.normals.push ( value );

		for ( uint32_t index : part.triangles )
			scene.indices.push ( first + index );

		for ( int32_t t = 0; t + 2 < part.triangles.count ( ); t += 3 )
			scene.triangle_materials.push ( 0 );

	};

	auto low_of = [ ] ( const assets::build_part& part ) {

		render::bake_low low;

		low.positions = part.positions.data ( );
		low.normals = part.normals.data ( );
		low.uvs = part.uvs.data ( );
		low.indices = part.triangles.data ( );
		low.vertex_count = part.positions.count ( ) / 3;
		low.index_count = part.triangles.count ( );

		return low;

	};

	const float zero [ 3 ] = { };
	assets::build_part plane;

	assets::build_plane ( 16.0f, 8, nullptr, plane );

	{

		render::trace_scene high;
		render::bake_settings settings;
		render::bake_result result;

		add_part ( high, plane, zero );
		render::build_trace_bvh ( high );
		settings.size = 64;
		settings.ao_samples = 16;

		bool baked = render::bake_maps ( high, low_of ( plane ), settings, result );
		bool flat = true;
		bool open = true;

		for ( int32_t i = 0; baked && i < result.size * result.size; i++ ) {

			if ( !result.covered [ static_cast < size_t > ( i ) ] )
				continue;

			const uint8_t* n = result.normal_rgba.data ( ) + static_cast < size_t > ( i ) * 4;

			flat = flat && math::abs ( n [ 0 ] - 128 ) <= 1 && math::abs ( n [ 1 ] - 128 ) <= 1 && n [ 2 ] >= 254;
			open = open && result.ao [ static_cast < size_t > ( i ) ] == 1.0f;

		}

		check ( baked && result.texels == 64 * 64 && result.hits == result.texels && flat && open, L"a plane baked onto itself does not give a flat normal map and open occlusion over every texel" );

	}

	{

		render::trace_scene high;
		assets::build_part ball;
		render::bake_settings settings;
		render::bake_result result;

		add_part ( high, plane, zero );
		assets::build_sphere ( 6.0f, 48, 96, nullptr, ball );
		add_part ( high, ball, zero );
		render::build_trace_bvh ( high );
		settings.size = 128;
		settings.ao_samples = 0;
		settings.cage = 7.0f;

		render::bake_low low = low_of ( plane );
		bool baked = render::bake_maps ( high, low, settings, result );
		int32_t tested = 0;
		int32_t agree = 0;
		base::list < render::bake_texel > owners;

		render::bake_rasterize ( low, settings.size, owners );

		for ( int32_t i = 0; baked && i < owners.count ( ); i++ ) {

			const render::bake_texel& owner = owners [ static_cast < size_t > ( i ) ];

			if ( owner.triangle < 0 )
				continue;

			float point [ 3 ];
			float normal [ 3 ];
			float tangent [ 3 ];
			float bitangent [ 3 ];

			render::bake_frame ( low, owner.triangle, owner.b1, owner.b2, point, normal, tangent, bitangent );

			float radial = point [ 0 ] * point [ 0 ] + point [ 1 ] * point [ 1 ];

			if ( radial > 25.0f )
				continue;

			float height = math::sqrt ( 36.0f - radial );
			float expected [ 3 ] = { point [ 0 ] / 6.0f, point [ 1 ] / 6.0f, height / 6.0f };
			const uint8_t* n = result.normal_rgba.data ( ) + static_cast < size_t > ( i ) * 4;
			float local [ 3 ] = { n [ 0 ] / 127.5f - 1.0f, n [ 1 ] / 127.5f - 1.0f, n [ 2 ] / 127.5f - 1.0f };
			float world [ 3 ];

			for ( int32_t k = 0; k < 3; k++ )
				world [ k ] = tangent [ k ] * local [ 0 ] + bitangent [ k ] * local [ 1 ] + normal [ k ] * local [ 2 ];

			float length = math::sqrt ( world [ 0 ] * world [ 0 ] + world [ 1 ] * world [ 1 ] + world [ 2 ] * world [ 2 ] );
			float dot = ( world [ 0 ] * expected [ 0 ] + world [ 1 ] * expected [ 1 ] + world [ 2 ] * expected [ 2 ] ) / base::max ( length, 1e-6f );

			tested++;
			agree += dot > 0.99f ? 1 : 0;

		}

		check ( baked && tested > 100 && agree * 100 >= tested * 98, L"a dome baked onto a plane does not decode back to the dome's normals" );
		append ( report, base::writer ( ).add ( L"dome texels " ).number ( tested ).add ( L" agreeing within 8 degrees " ).number ( agree ) );

	}

	{

		render::trace_scene high;
		assets::build_part box;
		const float half [ 3 ] = { 3.0f, 3.0f, 3.0f };
		const float lift [ 3 ] = { 0.0f, 0.0f, 3.0f };
		render::bake_settings settings;
		render::bake_result result;
		render::bake_result single;

		add_part ( high, plane, zero );
		assets::build_box ( half, nullptr, box );
		add_part ( high, box, lift );
		render::build_trace_bvh ( high );
		settings.size = 64;
		settings.ao_samples = 64;
		settings.cage = 0.5f;
		settings.ao_distance = 8.0f;

		render::bake_low low = low_of ( plane );
		bool baked = render::bake_maps ( high, low, settings, result );
		base::list < render::bake_texel > owners;
		float near_box = 0.0f;
		float far_box = 0.0f;
		int32_t near_count = 0;
		int32_t far_count = 0;

		render::bake_rasterize ( low, settings.size, owners );

		for ( int32_t i = 0; baked && i < owners.count ( ); i++ ) {

			const render::bake_texel& owner = owners [ static_cast < size_t > ( i ) ];

			if ( owner.triangle < 0 )
				continue;

			float point [ 3 ];
			float normal [ 3 ];
			float tangent [ 3 ];
			float bitangent [ 3 ];

			render::bake_frame ( low, owner.triangle, owner.b1, owner.b2, point, normal, tangent, bitangent );

			float reach = base::max ( math::abs ( point [ 0 ] ), math::abs ( point [ 1 ] ) );

			if ( reach > 3.3f && reach < 4.0f ) {

				near_box += result.ao [ static_cast < size_t > ( i ) ];
				near_count++;

			} else if ( reach > 13.0f ) {

				far_box += result.ao [ static_cast < size_t > ( i ) ];
				far_count++;

			}

		}

		near_box /= static_cast < float > ( base::max ( near_count, 1 ) );
		far_box /= static_cast < float > ( base::max ( far_count, 1 ) );
		check ( baked && near_count > 0 && far_count > 0 && near_box < 0.8f && far_box > 0.95f, L"the floor beside a box is not darker than the open floor in the occlusion map" );
		append ( report, base::writer ( ).add ( L"occlusion beside the box " ).fixed ( near_box, 3 ).add ( L" open floor " ).fixed ( far_box, 3 ) );

		settings.threads = 1;

		bool again = render::bake_maps ( high, low, settings, single );
		bool same = again && single.ao_rgba.count ( ) == result.ao_rgba.count ( ) && single.normal_rgba.count ( ) == result.normal_rgba.count ( );

		for ( int32_t i = 0; same && i < result.ao_rgba.count ( ); i++ )
			same = single.ao_rgba [ static_cast < size_t > ( i ) ] == result.ao_rgba [ static_cast < size_t > ( i ) ] && single.normal_rgba [ static_cast < size_t > ( i ) ] == result.normal_rgba [ static_cast < size_t > ( i ) ];

		check ( same, L"baking on one thread and on every core does not give the same bytes" );

	}

	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t tested = 0;
	int32_t self_ok = 0;
	int32_t listed = 0;
	int64_t texels_total = 0;
	double seconds = 0.0;

	if ( !base::same_text ( archive_path, L"none" ) && platform::map_file ( archive_path, false, map ) && assets::open_archive_view ( map.data, map.size, L"bake", archive ) ) {

		map_archive_parts ( archive_path, archive );

		for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

			const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

			if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) || models++ % bake_model_stride )
				continue;

			base::list < uint8_t > bytes;
			assets::model_mesh mesh;
			base::text problem;

			if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), mesh, problem ) || mesh.parts.empty ( ) )
				continue;

			const assets::model_part& part = mesh.parts [ 0 ];

			if ( part.index_count < 3 || part.index_count / 3 > bake_triangle_cap )
				continue;

			base::list < float > positions;
			base::list < float > normals;
			base::list < float > uvs;
			base::list < uint32_t > indices;
			bool inside = true;

			for ( const assets::model_vertex& vertex : mesh.vertices ) {

				for ( int32_t k = 0; k < 3; k++ ) {

					positions.push ( vertex.position [ k ] );
					normals.push ( vertex.normal [ k ] );

				}

				uvs.push ( vertex.uv [ 0 ] );
				uvs.push ( vertex.uv [ 1 ] );

			}

			for ( uint32_t k = 0; k < part.index_count; k++ ) {

				uint32_t index = mesh.indices [ static_cast < size_t > ( part.first_index + k ) ];
				float u = uvs [ static_cast < size_t > ( index ) * 2 ];
				float v = uvs [ static_cast < size_t > ( index ) * 2 + 1 ];

				inside = inside && u >= 0.0f && u <= 1.0f && v >= 0.0f && v <= 1.0f;
				indices.push ( index );

			}

			if ( !inside )
				continue;

			tested++;

			render::trace_scene high;
			render::bake_low low;
			render::bake_settings settings;
			render::bake_result result;

			high.positions = positions;
			high.normals = normals;
			high.indices = indices;
			high.triangle_materials.fill ( static_cast < size_t > ( indices.count ( ) / 3 ), 0 );
			render::build_trace_bvh ( high );
			low.positions = positions.data ( );
			low.normals = normals.data ( );
			low.uvs = uvs.data ( );
			low.indices = indices.data ( );
			low.vertex_count = positions.count ( ) / 3;
			low.index_count = indices.count ( );
			settings.size = bake_gate_size;
			settings.ao_samples = 8;
			settings.nearest = true;

			double started = base::seconds ( );
			bool baked = render::bake_maps ( high, low, settings, result );

			seconds += base::seconds ( ) - started;

			int32_t flat = 0;

			for ( int32_t t = 0; baked && t < result.size * result.size; t++ ) {

				if ( !result.covered [ static_cast < size_t > ( t ) ] )
					continue;

				const uint8_t* n = result.normal_rgba.data ( ) + static_cast < size_t > ( t ) * 4;

				flat += math::abs ( n [ 0 ] - 128 ) <= 6 && math::abs ( n [ 1 ] - 128 ) <= 6 && n [ 2 ] >= 248 ? 1 : 0;

			}

			bool good = baked && result.hits * 100 >= result.texels * 97 && flat * 100 >= result.texels * 95;

			if ( good ) {

				self_ok++;
				texels_total += result.texels;

			} else if ( listed++ < 30 )
				append ( report, base::writer ( ).add ( L"FAIL a self-bake is not flat " ).add ( entry.path.get ( ) ).add ( L" texels " ).number ( result.texels ).add ( L" hits " ).number ( result.hits ).add ( L" flat " ).number ( flat ) );

		}

	}

	append ( report, base::writer ( ).add ( L"primitive checks " ).number ( checks ).add ( L" passed " ).number ( passed ).add ( L" | models " ).number ( models ).add ( L" every " ).number ( bake_model_stride ).add ( L"th whose first draw call has UVs in the unit square " ).number ( tested ).add ( L" baked onto itself at " ).number ( bake_gate_size ).add ( L" with 97% of texels finding the surface and 95% flat " ).number ( self_ok ).add ( L" (" ).number ( texels_total ).add ( L" texels, " ).fixed ( seconds, 1 ).add ( L" s)" ) );
	write_text ( out_path, report );

	return true;

}

#endif