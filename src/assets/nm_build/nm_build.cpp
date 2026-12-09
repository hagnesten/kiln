#include "assets/nm_build/nm_build.h"
#include "assets/nm_layout/nm_layout.h"
#include "assets/kv3_text/kv3_text.h"
#include "assets/model_build/model_build.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "base/utf8/utf8.h"
#include "base/strings/strings.h"

bool assets::parse_kv3_writer ( const base::writer& text, kv3_tree& out, base::text& problem ) {

	int32_t length = base::utf8_from_wide ( text.text ( ), text.size ( ), nullptr, 0 );
	base::list < char > bytes;

	bytes.resize ( static_cast < size_t > ( base::max ( length, 1 ) ) );
	base::utf8_from_wide ( text.text ( ), text.size ( ), bytes.data ( ), length );

	return kv3_read_text ( reinterpret_cast < const uint8_t* > ( bytes.data ( ) ), static_cast < uint64_t > ( length ), out, problem );

}

uint32_t assets::fourcc_of ( const char* name ) {

	uint32_t value = 0;

	for ( int32_t i = 0; i < 4 && name [ i ]; i++ )
		value |= static_cast < uint32_t > ( static_cast < uint8_t > ( name [ i ] ) ) << ( i * 8 );

	return value;

}

void assets::compose_nm_transform ( const nm_transform& parent, const nm_transform& local, nm_transform& out ) {

	float scaled [ 3 ] = { local.translation [ 0 ] * parent.scale, local.translation [ 1 ] * parent.scale, local.translation [ 2 ] * parent.scale };
	float turned [ 3 ];
	nm_transform result;

	quaternion_rotate ( parent.rotation, scaled, turned );
	quaternion_multiply ( parent.rotation, local.rotation, result.rotation );

	for ( int32_t k = 0; k < 3; k++ )
		result.translation [ k ] = parent.translation [ k ] + turned [ k ];

	result.scale = parent.scale * local.scale;
	out = result;

}

bool assets::build_nm_skeleton_doc ( const nm_skeleton& skeleton, editable_doc& out, base::text& problem ) {

	out = editable_doc ( );

	int32_t count = skeleton.bones.count ( );

	if ( count <= 0 || skeleton.parents.count ( ) != count || skeleton.reference.count ( ) != count ) {

		problem = base::text ( L"the skeleton needs a name, parent and reference pose for every bone" );

		return false;

	}

	for ( int32_t b = 0; b < count; b++ )
		if ( skeleton.parents [ static_cast < size_t > ( b ) ] >= b ) {

			problem = base::text ( L"every bone's parent must come before it" );

			return false;

		}

	base::list < nm_transform > model_space;

	for ( int32_t b = 0; b < count; b++ ) {

		int32_t parent = skeleton.parents [ static_cast < size_t > ( b ) ];
		nm_transform& value = model_space.emplace ( );

		if ( parent < 0 )
			value = skeleton.reference [ static_cast < size_t > ( b ) ];
		else
			compose_nm_transform ( model_space [ static_cast < size_t > ( parent ) ], skeleton.reference [ static_cast < size_t > ( b ) ], value );

	}

	editable_block& info = out.blocks.emplace ( );
	base::writer info_text;

	info.fourcc = fourcc_of ( "RED2" );
	info.structured = true;
	info.changed = true;
	info_text.add ( kv3_text_header ).add ( L"\n{\nm_InputDependencies = [ ]\nm_AdditionalInputDependencies = [ ]\nm_ArgumentDependencies = [ ]\nm_SpecialDependencies =\n[\n{\nm_String = \"Animation Skeleton Compiler Version\"\nm_CompilerIdentifier = \"CompileNmSkeleton\"\nm_nFingerprint = 14\nm_nUserData = 0\n},\n]\nm_SpecialInputDependencies = [ ]\nm_AdditionalRelatedFiles = [ ]\nm_ChildResourceList = [ ]\nm_WeakReferenceList = [ ]\nm_SearchableUserData =\n{\nIsChildResource = 0\n}\nm_SubassetReferences = null\nm_SubassetDefinitions = null\n}\n" );

	if ( !parse_kv3_writer ( info_text, info.tree, problem ) )
		return false;

	editable_block& data = out.blocks.emplace ( );
	base::writer data_text;

	data.fourcc = fourcc_of ( "DATA" );
	data.structured = true;
	data.changed = true;
	data_text.add ( kv3_text_header ).add ( L"\n{\nm_ID = \"\"\nm_boneIDs = [ ]\nm_parentIndices = [ ]\nm_parentSpaceReferencePose = [ ]\nm_modelSpaceReferencePose = [ ]\nm_numBonesToSampleAtLowLOD = 0\nm_bIsPropSkeleton = false\nm_maskDefinitions = [ ]\nm_secondarySkeletons = [ ]\nm_floatChannelSets = [ ]\nm_contactConfigs = [ ]\nm_gameplayRelevantBoneIndices = [ ]\nm_nSpecialDependencyHash = 0\n}\n" );

	if ( !parse_kv3_writer ( data_text, data.tree, problem ) )
		return false;

	kv3_tree& tree = data.tree;

	tree_set_string ( tree, tree_child ( tree, tree.root, L"m_ID" ), skeleton.id.get ( ) );
	tree_set_number ( tree, tree_child ( tree, tree.root, L"m_numBonesToSampleAtLowLOD" ), count );

	int32_t names = tree_child ( tree, tree.root, L"m_boneIDs" );
	int32_t parents = tree_child ( tree, tree.root, L"m_parentIndices" );
	int32_t local = tree_child ( tree, tree.root, L"m_parentSpaceReferencePose" );
	int32_t global = tree_child ( tree, tree.root, L"m_modelSpaceReferencePose" );

	auto add_pose = [ & ] ( int32_t list, const nm_transform& value ) {

		int32_t row = tree_add ( tree, list, -1, kv3_kind::ARRAY, nullptr );
		float packed [ 8 ] = { value.translation [ 0 ], value.translation [ 1 ], value.translation [ 2 ], value.scale, value.rotation [ 0 ], value.rotation [ 1 ], value.rotation [ 2 ], value.rotation [ 3 ] };

		for ( float item : packed )
			tree_set_number ( tree, tree_add ( tree, row, -1, kv3_kind::REAL, nullptr ), static_cast < double > ( item ) );

	};

	for ( int32_t b = 0; b < count; b++ ) {

		tree_set_string ( tree, tree_add ( tree, names, -1, kv3_kind::STRING, nullptr ), skeleton.bones [ static_cast < size_t > ( b ) ].get ( ) );
		tree_set_number ( tree, tree_add ( tree, parents, -1, kv3_kind::INTEGER, nullptr ), skeleton.parents [ static_cast < size_t > ( b ) ] );
		add_pose ( local, skeleton.reference [ static_cast < size_t > ( b ) ] );
		add_pose ( global, model_space [ static_cast < size_t > ( b ) ] );

	}

	out.version = 0;
	out.path = base::text ( skeleton.id.get ( ) );

	return true;

}

bool assets::build_nm_clip_doc ( const wchar_t* skeleton_id, int32_t bones, const base::list < nm_transform >& poses, int32_t frames, float fps, editable_doc& out, base::text& problem ) {

	out = editable_doc ( );

	if ( !skeleton_id || !skeleton_id [ 0 ] || bones <= 0 || frames <= 0 || poses.count ( ) != bones * frames || !( fps > 0.0f ) ) {

		problem = base::text ( L"a clip needs a skeleton, at least one frame and a pose for every bone on every frame" );

		return false;

	}

	nm_clip_data part;

	for ( int32_t b = 0; b < bones; b++ )
		part.tracks.emplace ( );

	part.duration = static_cast < float > ( frames - 1 ) / fps;

	if ( !build_nm_part ( part, poses, frames ) ) {

		problem = base::text ( L"the poses could not be compressed" );

		return false;

	}

	base::list < base::text > refs;

	refs.push ( base::text ( skeleton_id ) );

	editable_block& rerl = out.blocks.emplace ( );

	rerl.fourcc = fourcc_of ( "RERL" );
	rerl.changed = true;
	build_resource_refs ( refs, rerl.raw );

	editable_block& info = out.blocks.emplace ( );
	base::writer info_text;

	info.fourcc = fourcc_of ( "RED2" );
	info.structured = true;
	info.changed = true;
	info_text.add ( kv3_text_header ).add ( L"\n{\nm_InputDependencies = [ ]\nm_AdditionalInputDependencies = [ ]\nm_ArgumentDependencies = [ ]\nm_SpecialDependencies =\n[\n{\nm_String = \"Animation Clip Compiler Version\"\nm_CompilerIdentifier = \"CompileNmClip\"\nm_nFingerprint = 21\nm_nUserData = 0\n},\n]\nm_SpecialInputDependencies = [ ]\nm_AdditionalRelatedFiles = [ ]\nm_ChildResourceList = [ ]\nm_WeakReferenceList = [ ]\nm_SearchableUserData =\n{\nIsChildResource = 0\n}\nm_SubassetReferences = null\nm_SubassetDefinitions = null\n}\n" );

	if ( !parse_kv3_writer ( info_text, info.tree, problem ) )
		return false;

	editable_block& data = out.blocks.emplace ( );
	base::writer data_text;

	data.fourcc = fourcc_of ( "DATA" );
	data.structured = true;
	data.changed = true;
	data_text.add ( kv3_text_header ).add ( L"\n{\nm_skeleton = resource:\"\"\nm_nNumFrames = 0\nm_flDuration = 0.0\nm_compressedPoseData = #[ ]\nm_trackCompressionSettings = [ ]\nm_compressedPoseOffsets = [ ]\nm_secondaryAnimations = [ ]\nm_floatChannelData = [ ]\n" );
	data_text.add ( L"m_syncTrack =\n{\nm_syncEvents =\n[\n{\nm_ID = \"\"\nm_startTime =\n{\nm_flValue = 0.0\n}\nm_duration =\n{\nm_flValue = 1.0\n}\n},\n]\nm_nStartEventOffset = 0\n}\n" );
	data_text.add ( L"m_rootMotion =\n{\nm_transforms =\n[\n[ 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0 ],\n]\nm_nNumFrames = 0\nm_flAverageLinearVelocity = 0.0\nm_flAverageAngularVelocityRadians = 0.0\nm_totalDelta = [ 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0 ]\n}\nm_bIsAdditive = false\nm_modelSpaceSamplingChain = [ ]\nm_modelSpaceBoneSamplingIndices = [ ]\nm_events = [ ]\n}\n" );

	if ( !parse_kv3_writer ( data_text, data.tree, problem ) )
		return false;

	kv3_tree& tree = data.tree;
	int32_t root_motion = tree_child ( tree, tree.root, L"m_rootMotion" );

	tree_set_string ( tree, tree_child ( tree, tree.root, L"m_skeleton" ), skeleton_id );
	tree_set_number ( tree, tree_child ( tree, tree.root, L"m_nNumFrames" ), frames );
	tree_set_number ( tree, tree_child ( tree, tree.root, L"m_flDuration" ), static_cast < double > ( part.duration ) );
	tree_set_number ( tree, tree_child ( tree, root_motion, L"m_nNumFrames" ), frames );

	int32_t settings = tree_child ( tree, tree.root, L"m_trackCompressionSettings" );
	int32_t offsets = tree_child ( tree, tree.root, L"m_compressedPoseOffsets" );
	const wchar_t* range_keys [ 4 ] = { L"m_translationRangeX", L"m_translationRangeY", L"m_translationRangeZ", L"m_scaleRange" };

	for ( const nm_track& track : part.tracks ) {

		int32_t setting = tree_add ( tree, settings, -1, kv3_kind::OBJECT, nullptr );

		for ( int32_t r = 0; r < 4; r++ ) {

			int32_t range = tree_add ( tree, setting, -1, kv3_kind::OBJECT, range_keys [ r ] );

			tree_set_number ( tree, tree_add ( tree, range, -1, kv3_kind::REAL, L"m_flRangeStart" ), static_cast < double > ( track.start [ r ] ) );
			tree_set_number ( tree, tree_add ( tree, range, -1, kv3_kind::REAL, L"m_flRangeLength" ), static_cast < double > ( track.length [ r ] ) );

		}

		tree_set_number ( tree, tree_add ( tree, setting, -1, kv3_kind::INTEGER, L"m_nTrackReadOffset" ), track.offset );

		int32_t constant = tree_add ( tree, setting, -1, kv3_kind::ARRAY, L"m_constantRotation" );

		for ( float value : track.constant_rotation )
			tree_set_number ( tree, tree_add ( tree, constant, -1, kv3_kind::REAL, nullptr ), static_cast < double > ( value ) );

		tree_set_bool ( tree, tree_add ( tree, setting, -1, kv3_kind::BOOLEAN, L"m_bIsRotationStatic" ), track.rotation_static );
		tree_set_bool ( tree, tree_add ( tree, setting, -1, kv3_kind::BOOLEAN, L"m_bIsTranslationStatic" ), track.translation_static );
		tree_set_bool ( tree, tree_add ( tree, setting, -1, kv3_kind::BOOLEAN, L"m_bIsScaleStatic" ), track.scale_static );

	}

	for ( int32_t offset : part.frame_offsets )
		tree_set_number ( tree, tree_add ( tree, offsets, -1, kv3_kind::INTEGER, nullptr ), offset );

	part.node = tree.root;
	store_nm_part ( tree, part );

	out.version = 0;

	return true;

}