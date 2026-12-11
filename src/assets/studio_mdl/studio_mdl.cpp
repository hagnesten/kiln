#include "assets/studio_mdl/studio_mdl.h"
#include "base/math/math.h"

void assets::studio_put32 ( base::list < uint8_t >& out, int32_t value ) {

	for ( int32_t i = 0; i < 4; i++ )
		out.push ( static_cast < uint8_t > ( static_cast < uint32_t > ( value ) >> ( i * 8 ) ) );

}

void assets::studio_put16 ( base::list < uint8_t >& out, int32_t value ) {

	out.push ( static_cast < uint8_t > ( value ) );
	out.push ( static_cast < uint8_t > ( value >> 8 ) );

}

void assets::studio_put_float ( base::list < uint8_t >& out, float value ) {

	for ( int32_t i = 0; i < 4; i++ )
		out.push ( reinterpret_cast < const uint8_t* > ( &value ) [ i ] );

}

void assets::studio_zeros ( base::list < uint8_t >& out, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ )
		out.push ( 0 );

}

void assets::studio_set32 ( base::list < uint8_t >& out, int32_t at, int32_t value ) {

	for ( int32_t i = 0; i < 4; i++ )
		out [ static_cast < size_t > ( at + i ) ] = static_cast < uint8_t > ( static_cast < uint32_t > ( value ) >> ( i * 8 ) );

}

int32_t assets::studio_get32 ( const base::list < uint8_t >& bytes, int64_t at ) {

	if ( at < 0 || at + 4 > static_cast < int64_t > ( bytes.count ( ) ) )
		return 0;

	uint32_t value = 0;

	for ( int32_t i = 0; i < 4; i++ )
		value |= static_cast < uint32_t > ( bytes [ static_cast < size_t > ( at + i ) ] ) << ( i * 8 );

	return static_cast < int32_t > ( value );

}

float assets::studio_get_float ( const base::list < uint8_t >& bytes, int64_t at ) {

	float value = 0.0f;

	if ( at < 0 || at + 4 > static_cast < int64_t > ( bytes.count ( ) ) )
		return value;

	for ( int32_t i = 0; i < 4; i++ )
		reinterpret_cast < uint8_t* > ( &value ) [ i ] = bytes [ static_cast < size_t > ( at + i ) ];

	return value;

}

void assets::studio_text ( const char* text, base::list < char >& out ) {

	out.clear ( );

	for ( int32_t i = 0; text && text [ i ]; i++ )
		out.push ( text [ i ] );

	out.push ( 0 );

}

void assets::studio_stem ( const wchar_t* path, base::list < char >& out ) {

	const wchar_t* start = path ? path : L"";

	out.clear ( );

	for ( const wchar_t* at = start; *at; at++ )
		if ( *at == L'/' || *at == L'\\' )
			start = at + 1;

	for ( const wchar_t* at = start; *at && *at != L'.' && out.count ( ) < 60; at++ ) {

		wchar_t c = *at;
		bool plain = ( c >= L'a' && c <= L'z' ) || ( c >= L'0' && c <= L'9' ) || c == L'_' || c == L'-';

		if ( c >= L'A' && c <= L'Z' )
			out.push ( static_cast < char > ( c - L'A' + L'a' ) );
		else
			out.push ( plain ? static_cast < char > ( c ) : '_' );

	}

	if ( out.empty ( ) )
		for ( const char* fallback = "default"; *fallback; fallback++ )
			out.push ( *fallback );

	out.push ( 0 );

}

void assets::studio_rotation ( const float* quaternion, float* matrix ) {

	float x = quaternion [ 0 ];
	float y = quaternion [ 1 ];
	float z = quaternion [ 2 ];
	float w = quaternion [ 3 ];

	matrix [ 0 ] = 1.0f - 2.0f * ( y * y + z * z );
	matrix [ 1 ] = 2.0f * ( x * y - w * z );
	matrix [ 2 ] = 2.0f * ( x * z + w * y );
	matrix [ 3 ] = 2.0f * ( x * y + w * z );
	matrix [ 4 ] = 1.0f - 2.0f * ( x * x + z * z );
	matrix [ 5 ] = 2.0f * ( y * z - w * x );
	matrix [ 6 ] = 2.0f * ( x * z - w * y );
	matrix [ 7 ] = 2.0f * ( y * z + w * x );
	matrix [ 8 ] = 1.0f - 2.0f * ( x * x + y * y );

}

void assets::studio_from_model ( const model_mesh& mesh, const char* name, const char* material_folder, studio_model& out ) {

	bool skinned = mesh.skinned && !mesh.bones.empty ( );
	base::list < int32_t > remap;
	base::list < int32_t > touched;
	base::list < int32_t > slot_of;
	bool first = true;

	out = studio_model ( );
	studio_text ( name, out.name );
	studio_text ( material_folder, out.material_folder );

	if ( skinned ) {

		for ( const model_bone& bone : mesh.bones ) {

			studio_bone made;
			const wchar_t* wide = bone.name.get ( ) ? bone.name.get ( ) : L"bone";

			for ( int32_t i = 0; wide [ i ] && i < 60; i++ )
				made.name.push ( wide [ i ] < 128 ? static_cast < char > ( wide [ i ] ) : '_' );

			made.name.push ( 0 );
			made.parent = bone.parent >= 0 && bone.parent < out.bones.count ( ) ? bone.parent : -1;

			for ( int32_t k = 0; k < 3; k++ )
				made.position [ k ] = bone.position [ k ];

			for ( int32_t k = 0; k < 4; k++ )
				made.rotation [ k ] = bone.rotation [ k ];

			out.bones.push ( static_cast < studio_bone&& > ( made ) );

		}

	} else {

		studio_bone made;

		studio_text ( "static_prop", made.name );
		out.bones.push ( static_cast < studio_bone&& > ( made ) );

	}

	remap.fill ( static_cast < size_t > ( mesh.vertices.count ( ) ), -1 );
	slot_of.fill ( static_cast < size_t > ( out.bones.count ( ) ), -1 );

	for ( const model_part& part : mesh.parts ) {

		if ( !( part.lod_mask & 1u ) )
			continue;

		base::list < char > stem;
		int32_t material = -1;

		studio_stem ( part.material.get ( ), stem );

		for ( int32_t m = 0; m < out.materials.count ( ) && material < 0; m++ ) {

			const base::list < char >& have = out.materials [ static_cast < size_t > ( m ) ];
			bool same = have.count ( ) == stem.count ( );

			for ( int32_t i = 0; same && i < stem.count ( ); i++ )
				same = have [ static_cast < size_t > ( i ) ] == stem [ static_cast < size_t > ( i ) ];

			if ( same )
				material = m;

		}

		if ( material < 0 ) {

			material = out.materials.count ( );
			out.materials.push ( stem );

		}

		studio_mesh current;

		current.material = material;

		auto flush = [ & ] ( ) {

			for ( int32_t index : touched )
				remap [ static_cast < size_t > ( index ) ] = -1;

			for ( int32_t bone : current.bones )
				slot_of [ static_cast < size_t > ( bone ) ] = -1;

			touched.clear ( );

			if ( !current.indices.empty ( ) )
				out.meshes.push ( current );

			current = studio_mesh ( );
			current.material = material;

		};

		for ( uint32_t t = 0; t + 2 < part.index_count; t += 3 ) {

			studio_vertex corners [ 3 ];
			int32_t source [ 3 ];
			int32_t new_vertices = 0;
			int32_t new_bones = 0;
			bool usable = true;

			for ( int32_t k = 0; k < 3; k++ ) {

				uint64_t at = static_cast < uint64_t > ( part.first_index ) + t + static_cast < uint64_t > ( k );

				source [ k ] = at < static_cast < uint64_t > ( mesh.indices.count ( ) ) ? static_cast < int32_t > ( mesh.indices [ static_cast < size_t > ( at ) ] ) : -1;
				usable = usable && source [ k ] >= 0 && source [ k ] < mesh.vertices.count ( );

			}

			if ( !usable )
				continue;

			for ( int32_t k = 0; k < 3; k++ ) {

				const model_vertex& from = mesh.vertices [ static_cast < size_t > ( source [ k ] ) ];
				studio_vertex& made = corners [ k ];

				made.position [ 0 ] = from.position [ 0 ];
				made.position [ 1 ] = -from.position [ 2 ];
				made.position [ 2 ] = from.position [ 1 ];
				made.normal [ 0 ] = from.normal [ 0 ];
				made.normal [ 1 ] = -from.normal [ 2 ];
				made.normal [ 2 ] = from.normal [ 1 ];
				made.uv [ 0 ] = from.uv [ 0 ];
				made.uv [ 1 ] = from.uv [ 1 ];

				if ( skinned ) {

					bool used [ 4 ] = { };
					float total = 0.0f;

					made.count = 0;

					for ( int32_t pick = 0; pick < 3; pick++ ) {

						int32_t best = -1;

						for ( int32_t w = 0; w < 4; w++ )
							if ( !used [ w ] && from.weights [ w ] > 0.0001f && from.bones [ w ] < out.bones.count ( ) && ( best < 0 || from.weights [ w ] > from.weights [ best ] ) )
								best = w;

						if ( best < 0 )
							break;

						used [ best ] = true;
						made.bones [ made.count ] = from.bones [ best ];
						made.weights [ made.count ] = from.weights [ best ];
						total += from.weights [ best ];
						made.count++;

					}

					if ( made.count == 0 ) {

						made.count = 1;
						made.bones [ 0 ] = 0;
						made.weights [ 0 ] = 1.0f;
						total = 1.0f;

					}

					for ( int32_t w = 0; w < 3; w++ )
						made.weights [ w ] = w < made.count ? made.weights [ w ] / total : 0.0f;

				}

				if ( remap [ static_cast < size_t > ( source [ k ] ) ] < 0 && ( k < 1 || source [ k ] != source [ 0 ] ) && ( k < 2 || source [ k ] != source [ 1 ] ) )
					new_vertices++;

				for ( int32_t w = 0; w < made.count; w++ ) {

					bool counted = slot_of [ static_cast < size_t > ( made.bones [ w ] ) ] >= 0;

					for ( int32_t before = 0; before <= k && !counted; before++ )
						for ( int32_t b = 0; b < ( before < k ? corners [ before ].count : w ) && !counted; b++ )
							counted = corners [ before ].bones [ b ] == made.bones [ w ];

					new_bones += counted ? 0 : 1;

				}

			}

			if ( current.vertices.count ( ) + new_vertices > studio_mesh_vertices || current.bones.count ( ) + new_bones > studio_strip_bones )
				flush ( );

			for ( int32_t k = 0; k < 3; k++ ) {

				int32_t& slot = remap [ static_cast < size_t > ( source [ k ] ) ];

				if ( slot < 0 ) {

					slot = current.vertices.count ( );
					current.vertices.push ( corners [ k ] );
					touched.push ( source [ k ] );

					for ( int32_t w = 0; w < corners [ k ].count; w++ ) {

						int32_t bone = corners [ k ].bones [ w ];

						if ( slot_of [ static_cast < size_t > ( bone ) ] < 0 ) {

							slot_of [ static_cast < size_t > ( bone ) ] = current.bones.count ( );
							current.bones.push ( bone );

						}

					}

					for ( int32_t a = 0; a < 3; a++ ) {

						float value = corners [ k ].position [ a ];

						out.low [ a ] = first ? value : base::min ( out.low [ a ], value );
						out.high [ a ] = first ? value : base::max ( out.high [ a ], value );

					}

					first = false;

				}

				current.indices.push ( static_cast < uint16_t > ( slot ) );

			}

		}

		flush ( );

	}

	uint32_t hash = 0x4B494C4Eu;

	for ( const studio_mesh& each : out.meshes )
		hash = ( hash ^ static_cast < uint32_t > ( each.vertices.count ( ) * 31 + each.indices.count ( ) ) ) * 16777619u;

	out.checksum = static_cast < int32_t > ( hash & 0x7FFFFFFFu );

}

void assets::studio_tangents ( const studio_model& model, base::list < float >& out ) {

	out.clear ( );

	for ( const studio_mesh& mesh : model.meshes ) {

		base::list < float > sums;
		int32_t count = mesh.vertices.count ( );

		sums.fill ( static_cast < size_t > ( count ) * 3, 0.0f );

		for ( int32_t t = 0; t + 2 < mesh.indices.count ( ); t += 3 ) {

			const studio_vertex& a = mesh.vertices [ mesh.indices [ static_cast < size_t > ( t ) ] ];
			const studio_vertex& b = mesh.vertices [ mesh.indices [ static_cast < size_t > ( t + 1 ) ] ];
			const studio_vertex& c = mesh.vertices [ mesh.indices [ static_cast < size_t > ( t + 2 ) ] ];
			float du1 = b.uv [ 0 ] - a.uv [ 0 ];
			float dv1 = b.uv [ 1 ] - a.uv [ 1 ];
			float du2 = c.uv [ 0 ] - a.uv [ 0 ];
			float dv2 = c.uv [ 1 ] - a.uv [ 1 ];
			float scale = du1 * dv2 - du2 * dv1;

			if ( scale > -1e-12f && scale < 1e-12f )
				continue;

			for ( int32_t k = 0; k < 3; k++ ) {

				float tangent = ( ( b.position [ k ] - a.position [ k ] ) * dv2 - ( c.position [ k ] - a.position [ k ] ) * dv1 ) / scale;

				for ( int32_t corner = 0; corner < 3; corner++ )
					sums [ static_cast < size_t > ( mesh.indices [ static_cast < size_t > ( t + corner ) ] ) * 3 + static_cast < size_t > ( k ) ] += tangent;

			}

		}

		for ( int32_t v = 0; v < count; v++ ) {

			const float* n = mesh.vertices [ static_cast < size_t > ( v ) ].normal;
			float* s = sums.data ( ) + static_cast < size_t > ( v ) * 3;
			float along = s [ 0 ] * n [ 0 ] + s [ 1 ] * n [ 1 ] + s [ 2 ] * n [ 2 ];
			float made [ 3 ] = { s [ 0 ] - n [ 0 ] * along, s [ 1 ] - n [ 1 ] * along, s [ 2 ] - n [ 2 ] * along };
			float length = math::sqrt ( made [ 0 ] * made [ 0 ] + made [ 1 ] * made [ 1 ] + made [ 2 ] * made [ 2 ] );

			if ( length < 1e-6f ) {

				made [ 0 ] = n [ 0 ] > 0.9f || n [ 0 ] < -0.9f ? 0.0f : 1.0f;
				made [ 1 ] = n [ 0 ] > 0.9f || n [ 0 ] < -0.9f ? 1.0f : 0.0f;
				made [ 2 ] = 0.0f;
				length = 1.0f;

			}

			for ( float each : made )
				out.push ( each / length );

			out.push ( 1.0f );

		}

	}

}

void assets::studio_write ( const studio_model& model, studio_files& out ) {

	base::list < uint8_t >& b = out.mdl;
	base::list < base::list < char > > texts;
	base::list < studio_patch > patches;
	int32_t bones = model.bones.count ( );
	int32_t meshes = model.meshes.count ( );
	int32_t materials = base::max ( model.materials.count ( ), 1 );
	int32_t vertices = 0;
	float center [ 3 ];
	float reach = 0.0f;

	out = studio_files ( );

	for ( const studio_mesh& mesh : model.meshes )
		vertices += mesh.vertices.count ( );

	for ( int32_t k = 0; k < 3; k++ ) {

		center [ k ] = ( model.low [ k ] + model.high [ k ] ) * 0.5f;
		reach = base::max ( reach, base::max ( model.high [ k ] < 0.0f ? -model.high [ k ] : model.high [ k ], model.low [ k ] < 0.0f ? -model.low [ k ] : model.low [ k ] ) );

	}

	auto text = [ & ] ( const char* value, int32_t field, int32_t base_at ) {

		studio_patch made;
		base::list < char > copy;

		studio_text ( value, copy );
		made.field = field;
		made.base = base_at;
		made.text = texts.count ( );
		texts.push ( copy );
		patches.push ( made );

	};

	auto align = [ & ] ( ) {

		while ( b.count ( ) % 4 )
			b.push ( 0 );

	};

	studio_zeros ( b, studio_header_size + studio_header2_size );

	int32_t bone_at = b.count ( );
	base::list < float > worlds;

	worlds.fill ( static_cast < size_t > ( bones ) * 12, 0.0f );

	for ( int32_t i = 0; i < bones; i++ ) {

		const studio_bone& bone = model.bones [ static_cast < size_t > ( i ) ];
		int32_t start = b.count ( );
		float local [ 9 ];
		float* world = worlds.data ( ) + static_cast < size_t > ( i ) * 12;

		studio_rotation ( bone.rotation, local );

		if ( bone.parent >= 0 && bone.parent < i ) {

			const float* above = worlds.data ( ) + static_cast < size_t > ( bone.parent ) * 12;

			for ( int32_t r = 0; r < 3; r++ ) {

				for ( int32_t c = 0; c < 3; c++ )
					world [ r * 4 + c ] = above [ r * 4 ] * local [ c ] + above [ r * 4 + 1 ] * local [ 3 + c ] + above [ r * 4 + 2 ] * local [ 6 + c ];

				world [ r * 4 + 3 ] = above [ r * 4 ] * bone.position [ 0 ] + above [ r * 4 + 1 ] * bone.position [ 1 ] + above [ r * 4 + 2 ] * bone.position [ 2 ] + above [ r * 4 + 3 ];

			}

		} else {

			for ( int32_t r = 0; r < 3; r++ ) {

				for ( int32_t c = 0; c < 3; c++ )
					world [ r * 4 + c ] = local [ r * 3 + c ];

				world [ r * 4 + 3 ] = bone.position [ r ];

			}

		}

		text ( bone.name.data ( ), start, start );
		studio_put32 ( b, 0 );
		studio_put32 ( b, bone.parent );

		for ( int32_t k = 0; k < 6; k++ )
			studio_put32 ( b, -1 );

		for ( float each : bone.position )
			studio_put_float ( b, each );

		for ( float each : bone.rotation )
			studio_put_float ( b, each );

		studio_put_float ( b, math::atan2 ( local [ 7 ], local [ 8 ] ) );
		studio_put_float ( b, math::atan2 ( -local [ 6 ], math::sqrt ( local [ 0 ] * local [ 0 ] + local [ 3 ] * local [ 3 ] ) ) );
		studio_put_float ( b, math::atan2 ( local [ 3 ], local [ 0 ] ) );
		studio_zeros ( b, 24 );

		for ( int32_t r = 0; r < 3; r++ ) {

			for ( int32_t c = 0; c < 3; c++ )
				studio_put_float ( b, world [ c * 4 + r ] );

			studio_put_float ( b, -( world [ r ] * world [ 3 ] + world [ 4 + r ] * world [ 7 ] + world [ 8 + r ] * world [ 11 ] ) );

		}

		studio_zeros ( b, 12 );
		studio_put_float ( b, 1.0f );
		studio_put32 ( b, studio_bone_used );
		studio_put32 ( b, 0 );
		studio_put32 ( b, 0 );
		studio_put32 ( b, 0 );
		text ( "default", b.count ( ), start );
		studio_put32 ( b, 0 );
		studio_put32 ( b, 1 );
		studio_zeros ( b, 32 );

	}

	int32_t hitbox_at = b.count ( );

	text ( "default", hitbox_at, hitbox_at );
	studio_put32 ( b, 0 );
	studio_put32 ( b, 1 );
	studio_put32 ( b, studio_hitbox_set_size );
	studio_put32 ( b, 0 );
	studio_put32 ( b, 0 );

	for ( int32_t k = 0; k < 3; k++ )
		studio_put_float ( b, model.low [ k ] - worlds [ static_cast < size_t > ( k * 4 + 3 ) ] );

	for ( int32_t k = 0; k < 3; k++ )
		studio_put_float ( b, model.high [ k ] - worlds [ static_cast < size_t > ( k * 4 + 3 ) ] );

	studio_zeros ( b, 36 );

	int32_t anim_at = b.count ( );

	studio_put32 ( b, -anim_at );
	text ( "@idle", b.count ( ), anim_at );
	studio_put32 ( b, 0 );
	studio_put_float ( b, 30.0f );
	studio_put32 ( b, studio_anim_all_zeros );
	studio_put32 ( b, 1 );
	studio_zeros ( b, 36 );
	studio_put32 ( b, studio_anim_size );
	studio_zeros ( b, 40 );
	b.push ( 255 );
	studio_zeros ( b, 3 );

	int32_t sequence_at = b.count ( );

	studio_put32 ( b, -sequence_at );
	text ( "idle", b.count ( ), sequence_at );
	studio_put32 ( b, 0 );
	text ( "", b.count ( ), sequence_at );
	studio_put32 ( b, 0 );
	studio_put32 ( b, 1 );
	studio_put32 ( b, -1 );
	studio_zeros ( b, 12 );

	for ( float each : model.low )
		studio_put_float ( b, each );

	for ( float each : model.high )
		studio_put_float ( b, each );

	studio_put32 ( b, 1 );
	studio_put32 ( b, studio_sequence_size + bones * 4 );
	studio_put32 ( b, 0 );
	studio_put32 ( b, 1 );
	studio_put32 ( b, 1 );
	studio_put32 ( b, -1 );
	studio_put32 ( b, -1 );
	studio_zeros ( b, 20 );
	studio_put_float ( b, 0.2f );
	studio_put_float ( b, 0.2f );
	studio_zeros ( b, 44 );
	studio_put32 ( b, studio_sequence_size );
	studio_zeros ( b, 52 );

	for ( int32_t i = 0; i < bones; i++ )
		studio_put_float ( b, 1.0f );

	studio_put16 ( b, 0 );
	studio_put16 ( b, 0 );

	int32_t texture_at = b.count ( );

	for ( int32_t m = 0; m < materials; m++ ) {

		int32_t start = b.count ( );

		text ( m < model.materials.count ( ) ? model.materials [ static_cast < size_t > ( m ) ].data ( ) : "default", start, start );
		studio_zeros ( b, studio_texture_size );

	}

	int32_t folder_at = b.count ( );

	text ( model.material_folder.empty ( ) ? "" : model.material_folder.data ( ), folder_at, 0 );
	studio_put32 ( b, 0 );

	int32_t skin_at = b.count ( );

	for ( int32_t m = 0; m < materials; m++ )
		studio_put16 ( b, m );

	align ( );

	int32_t bodypart_at = b.count ( );

	text ( "body", bodypart_at, bodypart_at );
	studio_put32 ( b, 0 );
	studio_put32 ( b, 1 );
	studio_put32 ( b, 1 );
	studio_put32 ( b, studio_bodypart_size );

	int32_t model_at = b.count ( );

	for ( int32_t i = 0; i < 64; i++ )
		b.push ( i < model.name.count ( ) - 1 && i < 63 ? static_cast < uint8_t > ( model.name [ static_cast < size_t > ( i ) ] ) : 0 );

	studio_put32 ( b, 0 );
	studio_put_float ( b, reach );
	studio_put32 ( b, meshes );
	studio_put32 ( b, studio_model_size );
	studio_put32 ( b, vertices );
	studio_zeros ( b, 64 );

	int32_t first_vertex = 0;

	for ( int32_t i = 0; i < meshes; i++ ) {

		const studio_mesh& mesh = model.meshes [ static_cast < size_t > ( i ) ];
		int32_t start = b.count ( );

		studio_put32 ( b, mesh.material );
		studio_put32 ( b, model_at - start );
		studio_put32 ( b, mesh.vertices.count ( ) );
		studio_put32 ( b, first_vertex );
		studio_zeros ( b, 16 );
		studio_put32 ( b, i );

		for ( float each : center )
			studio_put_float ( b, each );

		studio_put32 ( b, 0 );

		for ( int32_t k = 0; k < 8; k++ )
			studio_put32 ( b, mesh.vertices.count ( ) );

		studio_zeros ( b, 32 );
		first_vertex += mesh.vertices.count ( );

	}

	int32_t table_at = b.count ( );
	base::list < int32_t > sorted;

	for ( int32_t i = 0; i < bones; i++ ) {

		int32_t at = 0;

		while ( at < sorted.count ( ) ) {

			const char* have = model.bones [ static_cast < size_t > ( sorted [ static_cast < size_t > ( at ) ] ) ].name.data ( );
			const char* mine = model.bones [ static_cast < size_t > ( i ) ].name.data ( );
			int32_t k = 0;

			while ( have [ k ] && have [ k ] == mine [ k ] )
				k++;

			if ( static_cast < uint8_t > ( mine [ k ] ) < static_cast < uint8_t > ( have [ k ] ) )
				break;

			at++;

		}

		sorted.insert ( static_cast < size_t > ( at ), i );

	}

	for ( int32_t each : sorted )
		b.push ( static_cast < uint8_t > ( each ) );

	align ( );

	int32_t surface_at = b.count ( );
	base::list < int32_t > text_at;

	for ( const char* word = "default"; ; word++ ) {

		b.push ( static_cast < uint8_t > ( *word ) );

		if ( !*word )
			break;

	}

	for ( const base::list < char >& each : texts ) {

		text_at.push ( b.count ( ) );

		for ( char letter : each )
			b.push ( static_cast < uint8_t > ( letter ) );

	}

	align ( );

	for ( const studio_patch& patch : patches )
		studio_set32 ( b, patch.field, text_at [ static_cast < size_t > ( patch.text ) ] - patch.base );

	const uint8_t magic [ 4 ] = { 'I', 'D', 'S', 'T' };

	for ( int32_t i = 0; i < 4; i++ )
		b [ static_cast < size_t > ( i ) ] = magic [ i ];

	studio_set32 ( b, 4, studio_version );
	studio_set32 ( b, 8, model.checksum );

	for ( int32_t i = 0; i < 63 && i < model.name.count ( ) - 1; i++ )
		b [ static_cast < size_t > ( 12 + i ) ] = static_cast < uint8_t > ( model.name [ static_cast < size_t > ( i ) ] );

	studio_set32 ( b, 76, b.count ( ) );

	base::list < uint8_t > floats;

	for ( float each : center )
		studio_put_float ( floats, each );

	for ( float each : model.low )
		studio_put_float ( floats, each );

	for ( float each : model.high )
		studio_put_float ( floats, each );

	for ( int32_t i = 0; i < floats.count ( ); i++ )
		b [ static_cast < size_t > ( 92 + i ) ] = floats [ static_cast < size_t > ( i ) ];

	studio_set32 ( b, 152, bones == 1 ? studio_flag_static_prop : 0 );
	studio_set32 ( b, 156, bones );
	studio_set32 ( b, 160, bone_at );
	studio_set32 ( b, 168, hitbox_at );
	studio_set32 ( b, 172, 1 );
	studio_set32 ( b, 176, hitbox_at );
	studio_set32 ( b, 180, 1 );
	studio_set32 ( b, 184, anim_at );
	studio_set32 ( b, 188, 1 );
	studio_set32 ( b, 192, sequence_at );
	studio_set32 ( b, 204, materials );
	studio_set32 ( b, 208, texture_at );
	studio_set32 ( b, 212, 1 );
	studio_set32 ( b, 216, folder_at );
	studio_set32 ( b, 220, materials );
	studio_set32 ( b, 224, 1 );
	studio_set32 ( b, 228, skin_at );
	studio_set32 ( b, 232, 1 );
	studio_set32 ( b, 236, bodypart_at );
	studio_set32 ( b, 308, surface_at );
	studio_set32 ( b, 332, 1 );
	studio_set32 ( b, 364, table_at );

	float fixed = 1.0f / 4096.0f;

	for ( int32_t i = 0; i < 4; i++ )
		b [ static_cast < size_t > ( 392 + i ) ] = reinterpret_cast < const uint8_t* > ( &fixed ) [ i ];

	studio_set32 ( b, 400, studio_header_size );

	base::list < uint8_t >& v = out.vvd;
	base::list < float > tangents;
	const uint8_t vertex_magic [ 4 ] = { 'I', 'D', 'S', 'V' };

	for ( uint8_t each : vertex_magic )
		v.push ( each );

	studio_put32 ( v, studio_vvd_version );
	studio_put32 ( v, model.checksum );
	studio_put32 ( v, 1 );

	for ( int32_t k = 0; k < 8; k++ )
		studio_put32 ( v, vertices );

	studio_put32 ( v, 0 );
	studio_put32 ( v, studio_vvd_header_size );
	studio_put32 ( v, studio_vvd_header_size );
	studio_put32 ( v, studio_vvd_header_size + vertices * studio_vertex_size );

	for ( const studio_mesh& mesh : model.meshes )
		for ( const studio_vertex& vertex : mesh.vertices ) {

			for ( float each : vertex.weights )
				studio_put_float ( v, each );

			for ( int32_t k = 0; k < 3; k++ )
				v.push ( static_cast < uint8_t > ( k < vertex.count ? vertex.bones [ k ] : 0 ) );

			v.push ( static_cast < uint8_t > ( vertex.count ) );

			for ( float each : vertex.position )
				studio_put_float ( v, each );

			for ( float each : vertex.normal )
				studio_put_float ( v, each );

			for ( float each : vertex.uv )
				studio_put_float ( v, each );

		}

	studio_tangents ( model, tangents );

	for ( float each : tangents )
		studio_put_float ( v, each );

	base::list < uint8_t >& x = out.vtx;
	int32_t mesh_table = studio_vtx_header_size + 8 + 8 + 8 + 12;
	int32_t group_table = mesh_table + meshes * 9;
	int32_t strip_table = group_table + meshes * 25;
	int32_t data_at = strip_table + meshes * 27;

	studio_put32 ( x, studio_vtx_version );
	studio_put32 ( x, 24 );
	studio_put16 ( x, studio_strip_bones );
	studio_put16 ( x, 9 );
	studio_put32 ( x, 3 );
	studio_put32 ( x, model.checksum );
	studio_put32 ( x, 1 );
	studio_put32 ( x, studio_vtx_header_size );
	studio_put32 ( x, 1 );
	studio_put32 ( x, studio_vtx_header_size + 8 );
	studio_put32 ( x, 0 );
	studio_put32 ( x, 0 );
	studio_put32 ( x, 1 );
	studio_put32 ( x, 8 );
	studio_put32 ( x, 1 );
	studio_put32 ( x, 8 );
	studio_put32 ( x, meshes );
	studio_put32 ( x, 12 );
	studio_put_float ( x, 0.0f );

	for ( int32_t i = 0; i < meshes; i++ ) {

		studio_put32 ( x, 1 );
		studio_put32 ( x, group_table + i * 25 - ( mesh_table + i * 9 ) );
		x.push ( 0 );

	}

	base::list < int32_t > starts;
	int32_t cursor = data_at;

	for ( int32_t i = 0; i < meshes; i++ ) {

		const studio_mesh& mesh = model.meshes [ static_cast < size_t > ( i ) ];
		int32_t self = group_table + i * 25;

		starts.push ( cursor );
		studio_put32 ( x, mesh.vertices.count ( ) );
		studio_put32 ( x, cursor - self );
		studio_put32 ( x, mesh.indices.count ( ) );
		studio_put32 ( x, cursor + mesh.vertices.count ( ) * 9 - self );
		studio_put32 ( x, 1 );
		studio_put32 ( x, strip_table + i * 27 - self );
		x.push ( 0x02 );
		cursor += mesh.vertices.count ( ) * 9 + mesh.indices.count ( ) * 2 + mesh.bones.count ( ) * 8;

	}

	for ( int32_t i = 0; i < meshes; i++ ) {

		const studio_mesh& mesh = model.meshes [ static_cast < size_t > ( i ) ];
		int32_t self = strip_table + i * 27;
		int32_t most = 1;

		for ( const studio_vertex& vertex : mesh.vertices )
			most = base::max ( most, vertex.count );

		studio_put32 ( x, mesh.indices.count ( ) );
		studio_put32 ( x, 0 );
		studio_put32 ( x, mesh.vertices.count ( ) );
		studio_put32 ( x, 0 );
		studio_put16 ( x, most );
		x.push ( 0x01 );
		studio_put32 ( x, mesh.bones.count ( ) );
		studio_put32 ( x, starts [ static_cast < size_t > ( i ) ] + mesh.vertices.count ( ) * 9 + mesh.indices.count ( ) * 2 - self );

	}

	for ( const studio_mesh& mesh : model.meshes ) {

		for ( int32_t n = 0; n < mesh.vertices.count ( ); n++ ) {

			const studio_vertex& vertex = mesh.vertices [ static_cast < size_t > ( n ) ];

			x.push ( 0 );
			x.push ( 1 );
			x.push ( 2 );
			x.push ( static_cast < uint8_t > ( vertex.count ) );
			studio_put16 ( x, n );

			for ( int32_t k = 0; k < 3; k++ ) {

				int32_t slot = 0;

				for ( int32_t s = 0; k < vertex.count && s < mesh.bones.count ( ); s++ )
					if ( mesh.bones [ static_cast < size_t > ( s ) ] == vertex.bones [ k ] )
						slot = s;

				x.push ( static_cast < uint8_t > ( slot ) );

			}

		}

		for ( uint16_t each : mesh.indices )
			studio_put16 ( x, each );

		for ( int32_t s = 0; s < mesh.bones.count ( ); s++ ) {

			studio_put32 ( x, s );
			studio_put32 ( x, mesh.bones [ static_cast < size_t > ( s ) ] );

		}

	}

}

bool assets::studio_read ( const studio_files& files, studio_back& out ) {

	const base::list < uint8_t >& b = files.mdl;
	const base::list < uint8_t >& v = files.vvd;
	const base::list < uint8_t >& x = files.vtx;
	int64_t mdl_size = b.count ( );
	int64_t vvd_size = v.count ( );
	int64_t vtx_size = x.count ( );

	out = studio_back ( );

	if ( mdl_size < studio_header_size || vvd_size < studio_vvd_header_size || vtx_size < studio_vtx_header_size )
		return false;

	if ( b [ 0 ] != 'I' || b [ 1 ] != 'D' || b [ 2 ] != 'S' || b [ 3 ] != 'T' || v [ 0 ] != 'I' || v [ 1 ] != 'D' || v [ 2 ] != 'S' || v [ 3 ] != 'V' )
		return false;

	int32_t checksum = studio_get32 ( b, 8 );

	if ( studio_get32 ( b, 4 ) < 44 || studio_get32 ( b, 4 ) > 49 || studio_get32 ( v, 4 ) != studio_vvd_version || studio_get32 ( x, 0 ) != studio_vtx_version || studio_get32 ( v, 8 ) != checksum || studio_get32 ( x, 16 ) != checksum || studio_get32 ( b, 76 ) != static_cast < int32_t > ( mdl_size ) )
		return false;

	auto word = [ & ] ( int64_t at, base::list < char >& into ) {

		into.clear ( );

		for ( ; at >= 0 && at < mdl_size && b [ static_cast < size_t > ( at ) ] && into.count ( ) < 255; at++ )
			into.push ( static_cast < char > ( b [ static_cast < size_t > ( at ) ] ) );

		into.push ( 0 );

	};

	int32_t bones = studio_get32 ( b, 156 );
	int64_t bone_at = studio_get32 ( b, 160 );

	if ( bones < 1 || bones > 256 || bone_at < 0 || bone_at + static_cast < int64_t > ( bones ) * studio_bone_size > mdl_size )
		return false;

	for ( int32_t i = 0; i < bones; i++ ) {

		int64_t start = bone_at + static_cast < int64_t > ( i ) * studio_bone_size;
		base::list < char > name;

		word ( start + studio_get32 ( b, start ), name );
		out.bones.push ( name );

	}

	int32_t textures = studio_get32 ( b, 204 );
	int64_t texture_at = studio_get32 ( b, 208 );

	if ( textures < 0 || textures > 1024 || texture_at < 0 || texture_at + static_cast < int64_t > ( textures ) * studio_texture_size > mdl_size )
		return false;

	for ( int32_t i = 0; i < textures; i++ ) {

		int64_t start = texture_at + static_cast < int64_t > ( i ) * studio_texture_size;
		base::list < char > name;

		word ( start + studio_get32 ( b, start ), name );
		out.materials.push ( name );

	}

	int32_t vertices = studio_get32 ( v, 16 );
	int64_t vertex_at = studio_get32 ( v, 56 );

	if ( vertices < 0 || vertex_at < studio_vvd_header_size || vertex_at + static_cast < int64_t > ( vertices ) * studio_vertex_size > vvd_size || studio_get32 ( v, 48 ) != 0 )
		return false;

	for ( int32_t i = 0; i < vertices; i++ ) {

		int64_t start = vertex_at + static_cast < int64_t > ( i ) * studio_vertex_size;

		for ( int32_t k = 0; k < 3; k++ )
			out.positions.push ( studio_get_float ( v, start + 16 + k * 4 ) );

		out.uvs.push ( studio_get_float ( v, start + 40 ) );
		out.uvs.push ( studio_get_float ( v, start + 44 ) );

	}

	int64_t bodypart_at = studio_get32 ( b, 236 );

	if ( studio_get32 ( b, 232 ) < 1 || bodypart_at < 0 || bodypart_at + studio_bodypart_size > mdl_size )
		return false;

	int64_t model_at = bodypart_at + studio_get32 ( b, bodypart_at + 12 );

	if ( model_at < 0 || model_at + studio_model_size > mdl_size )
		return false;

	int32_t meshes = studio_get32 ( b, model_at + 72 );
	int64_t mesh_at = model_at + studio_get32 ( b, model_at + 76 );

	if ( meshes < 0 || meshes > 4096 || mesh_at < 0 || mesh_at + static_cast < int64_t > ( meshes ) * studio_mesh_size > mdl_size )
		return false;

	int64_t part_at = studio_get32 ( x, 32 );
	int64_t strip_model = part_at + studio_get32 ( x, part_at + 4 );
	int64_t lod_at = strip_model + studio_get32 ( x, strip_model + 4 );
	int64_t strip_meshes = lod_at + studio_get32 ( x, lod_at + 4 );

	if ( part_at < 0 || strip_model < 0 || lod_at < 0 || strip_meshes < 0 || studio_get32 ( x, lod_at ) != meshes || strip_meshes + static_cast < int64_t > ( meshes ) * 9 > vtx_size )
		return false;

	for ( int32_t i = 0; i < meshes; i++ ) {

		int64_t mesh = mesh_at + static_cast < int64_t > ( i ) * studio_mesh_size;
		int32_t first = studio_get32 ( b, mesh + 12 );
		int32_t count = studio_get32 ( b, mesh + 8 );
		int64_t strip_mesh = strip_meshes + static_cast < int64_t > ( i ) * 9;
		int32_t groups = studio_get32 ( x, strip_mesh );
		int64_t group_at = strip_mesh + studio_get32 ( x, strip_mesh + 4 );

		if ( first < 0 || count < 0 || first + count > vertices || groups < 0 || groups > 4096 || group_at < 0 || group_at + static_cast < int64_t > ( groups ) * 25 > vtx_size )
			return false;

		for ( int32_t g = 0; g < groups; g++ ) {

			int64_t group = group_at + static_cast < int64_t > ( g ) * 25;
			int32_t group_vertices = studio_get32 ( x, group );
			int64_t group_vertex_at = group + studio_get32 ( x, group + 4 );
			int32_t indices = studio_get32 ( x, group + 8 );
			int64_t index_at = group + studio_get32 ( x, group + 12 );

			if ( group_vertices < 0 || indices < 0 || group_vertex_at < 0 || index_at < 0 || group_vertex_at + static_cast < int64_t > ( group_vertices ) * 9 > vtx_size || index_at + static_cast < int64_t > ( indices ) * 2 > vtx_size )
				return false;

			for ( int32_t n = 0; n < indices; n++ ) {

				int32_t slot = x [ static_cast < size_t > ( index_at + n * 2 ) ] | ( x [ static_cast < size_t > ( index_at + n * 2 + 1 ) ] << 8 );

				if ( slot >= group_vertices )
					return false;

				int64_t entry = group_vertex_at + static_cast < int64_t > ( slot ) * 9;
				int32_t original = x [ static_cast < size_t > ( entry + 4 ) ] | ( x [ static_cast < size_t > ( entry + 5 ) ] << 8 );

				if ( original >= count )
					return false;

				out.triangles.push ( static_cast < uint32_t > ( first + original ) );

			}

		}

		out.meshes++;

	}

	return true;

}