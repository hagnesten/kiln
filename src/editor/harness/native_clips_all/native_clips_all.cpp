#ifdef KILN_HARNESS

#include "editor/harness/native_clips_all/native_clips_all.h"
#include "editor/shared/harness/harness.h"
#include "assets/nm_build/nm_build.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/model/model.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::native_clips_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--native-clips-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"native clips", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	int32_t skeleton_total = 0;
	int32_t skeleton_passed = 0;
	int32_t listed = 0;
	double worst_model_space = 0.0;

	auto rotation_gap = [ ] ( const float* a, const float* b ) {

		return 1.0 - static_cast < double > ( math::abs ( a [ 0 ] * b [ 0 ] + a [ 1 ] * b [ 1 ] + a [ 2 ] * b [ 2 ] + a [ 3 ] * b [ 3 ] ) );

	};

	auto fail_line = [ & ] ( const wchar_t* what, const wchar_t* path ) {

		if ( listed++ < 20 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( what ).add ( L" " ).add ( path ) );

	};

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];
		base::list < uint8_t > bytes;
		assets::nm_skeleton skeleton;

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vnmskel_c" ) || assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_nm_skeleton ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), skeleton ) )
			continue;

		skeleton_total++;

		assets::editable_doc original;
		assets::editable_doc made;
		base::list < uint8_t > written;
		assets::nm_skeleton reloaded;
		base::text problem;

		assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), original );

		bool ok = assets::build_nm_skeleton_doc ( skeleton, made, problem ) && assets::save_editable_doc ( made, written ) && assets::load_nm_skeleton ( written.data ( ), static_cast < uint64_t > ( written.count ( ) ), reloaded );

		ok = ok && reloaded.bones.count ( ) == skeleton.bones.count ( ) && base::same_text ( reloaded.id.get ( ), skeleton.id.get ( ) );

		for ( int32_t b = 0; ok && b < skeleton.bones.count ( ); b++ ) {

			const assets::nm_transform& a = skeleton.reference [ static_cast < size_t > ( b ) ];
			const assets::nm_transform& c = reloaded.reference [ static_cast < size_t > ( b ) ];

			ok = base::same_text ( skeleton.bones [ static_cast < size_t > ( b ) ].get ( ), reloaded.bones [ static_cast < size_t > ( b ) ].get ( ) ) && skeleton.parents [ static_cast < size_t > ( b ) ] == reloaded.parents [ static_cast < size_t > ( b ) ] && a.scale == c.scale;

			for ( int32_t k = 0; ok && k < 3; k++ )
				ok = a.translation [ k ] == c.translation [ k ];

			for ( int32_t k = 0; ok && k < 4; k++ )
				ok = a.rotation [ k ] == c.rotation [ k ];

		}

		int32_t data = assets::editable_doc_block ( original, "DATA" );
		int32_t made_data = assets::editable_doc_block ( made, "DATA" );

		if ( ok && data >= 0 && made_data >= 0 ) {

			const assets::kv3_tree& game = original.blocks [ static_cast < size_t > ( data ) ].tree;
			const assets::kv3_tree& ours = made.blocks [ static_cast < size_t > ( made_data ) ].tree;
			int32_t game_poses = assets::tree_child ( game, game.root, L"m_modelSpaceReferencePose" );
			int32_t our_poses = assets::tree_child ( ours, ours.root, L"m_modelSpaceReferencePose" );

			for ( int32_t b = 0; ok && game_poses >= 0 && our_poses >= 0 && b < game.items [ static_cast < size_t > ( game_poses ) ].children.count ( ); b++ ) {

				assets::nm_transform g;
				assets::nm_transform o;

				ok = assets::read_nm_transform ( game, game.items [ static_cast < size_t > ( game_poses ) ].children [ static_cast < size_t > ( b ) ], g ) && assets::read_nm_transform ( ours, ours.items [ static_cast < size_t > ( our_poses ) ].children [ static_cast < size_t > ( b ) ], o );

				double gap = rotation_gap ( g.rotation, o.rotation );
				double reach = 1.0 + math::abs ( g.translation [ 0 ] ) + math::abs ( g.translation [ 1 ] ) + math::abs ( g.translation [ 2 ] );

				for ( int32_t k = 0; ok && k < 3; k++ )
					gap = base::max ( gap, static_cast < double > ( math::abs ( g.translation [ k ] - o.translation [ k ] ) ) / reach );

				worst_model_space = base::max ( worst_model_space, gap );
				ok = ok && gap < 1e-4;

			}

		}

		if ( ok )
			skeleton_passed++;
		else
			fail_line ( L"skeleton", entry.path.get ( ) );

	}

	int32_t clip_total = 0;
	int32_t clip_tested = 0;
	int32_t clip_passed = 0;
	int64_t samples = 0;
	double worst_rotation = 0.0;
	double worst_translation = 0.0;

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vnmclip_c" ) )
			continue;

		clip_total++;

		base::list < uint8_t > bytes;
		assets::nm_clip clip;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_nm_clip ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), clip ) || clip.parts.empty ( ) || clip.parts [ 0 ].frames < 1 || clip.parts [ 0 ].tracks.empty ( ) )
			continue;

		const assets::nm_clip_data& part = clip.parts [ 0 ];
		base::list < assets::nm_transform > poses;
		base::list < assets::nm_transform > pose;
		bool sampled = true;

		for ( int32_t f = 0; sampled && f < part.frames; f++ ) {

			sampled = assets::sample_nm_part ( part, f, pose ) && pose.count ( ) == part.tracks.count ( );

			for ( int32_t t = 0; sampled && t < pose.count ( ); t++ )
				poses.push ( pose [ static_cast < size_t > ( t ) ] );

		}

		if ( !sampled )
			continue;

		clip_tested++;

		float fps = part.frames > 1 && part.duration > 0.0f ? static_cast < float > ( part.frames - 1 ) / part.duration : assets::nm_default_fps;
		assets::editable_doc made;
		base::list < uint8_t > written;
		assets::nm_clip reloaded;
		base::text problem;
		bool ok = assets::build_nm_clip_doc ( part.skeleton.get ( ), part.tracks.count ( ), poses, part.frames, fps, made, problem ) && assets::save_editable_doc ( made, written ) && assets::load_nm_clip ( written.data ( ), static_cast < uint64_t > ( written.count ( ) ), reloaded ) && !reloaded.parts.empty ( );

		ok = ok && reloaded.parts [ 0 ].frames == part.frames && reloaded.parts [ 0 ].tracks.count ( ) == part.tracks.count ( ) && base::same_text ( reloaded.parts [ 0 ].skeleton.get ( ), part.skeleton.get ( ) ) && math::abs ( reloaded.parts [ 0 ].duration - part.duration ) < 1e-4f;

		for ( int32_t f = 0; ok && f < part.frames; f++ ) {

			ok = assets::sample_nm_part ( reloaded.parts [ 0 ], f, pose );

			for ( int32_t t = 0; ok && t < part.tracks.count ( ); t++ ) {

				const assets::nm_transform& a = poses [ static_cast < size_t > ( f * part.tracks.count ( ) + t ) ];
				const assets::nm_transform& b = pose [ static_cast < size_t > ( t ) ];
				const assets::nm_track& track = reloaded.parts [ 0 ].tracks [ static_cast < size_t > ( t ) ];
				double gap = rotation_gap ( a.rotation, b.rotation );
				double move = 0.0;

				for ( int32_t k = 0; k < 3; k++ ) {

					double allowed = static_cast < double > ( track.length [ k ] ) / 65535.0 + 1e-5 * ( 1.0 + math::abs ( a.translation [ k ] ) );

					move = base::max ( move, static_cast < double > ( math::abs ( a.translation [ k ] - b.translation [ k ] ) ) / allowed );

				}

				samples++;
				worst_rotation = base::max ( worst_rotation, gap );
				worst_translation = base::max ( worst_translation, move );
				ok = gap < 2e-6 && move <= 1.0;

			}

		}

		if ( ok )
			clip_passed++;
		else
			fail_line ( L"clip", entry.path.get ( ) );

	}

	append ( report, base::writer ( ).add ( L"skeletons " ).number ( skeleton_total ).add ( L" rebuilt by Kiln's own writer and reloaded identically, model-space poses matching the game's " ).number ( skeleton_passed ).add ( L" worst model-space gap " ).fixed ( worst_model_space, 9 ) );
	append ( report, base::writer ( ).add ( L"clips " ).number ( clip_total ).add ( L" tested " ).number ( clip_tested ).add ( L" rebuilt from their sampled poses by Kiln's own writer and reloaded within quantization " ).number ( clip_passed ).add ( L" samples " ).number ( samples ).add ( L" worst rotation gap " ).fixed ( worst_rotation, 9 ).add ( L" worst translation step fraction " ).fixed ( worst_translation, 4 ) );
	append ( report, base::writer ( ).add ( skeleton_passed == skeleton_total && clip_passed == clip_tested && clip_tested > 0 ? L"PASS" : L"FAIL" ) );
	write_text ( out_path, report );

	return true;

}

#endif