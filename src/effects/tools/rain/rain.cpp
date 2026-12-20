#include "effects/tools/rain/rain.h"
#include "effects/tools/mcp/mcp.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

int32_t particles::rain_module ( const assets::kv3_tree& tree, const wchar_t* type ) {

	for ( int32_t i = 0; i < tree.items.count ( ); i++ ) {

		const assets::kv3_item& item = tree.items [ static_cast < size_t > ( i ) ];

		if ( !item.alive || item.kind != assets::kv3_kind::OBJECT )
			continue;

		int32_t name = assets::tree_child ( tree, i, L"_class" );

		if ( name >= 0 && base::same_text ( tree.items [ static_cast < size_t > ( name ) ].text.get ( ), type ) )
			return i;

	}

	return -1;

}

bool particles::rain_set ( assets::kv3_tree& tree, int32_t item, const wchar_t* key, const wchar_t* value ) {

	int32_t field = item >= 0 ? field_path ( tree, item, key, value, true ) : -1;

	if ( field < 0 )
		return false;

	if ( tree.items [ static_cast < size_t > ( field ) ].kind == assets::kv3_kind::ARRAY ) {

		plugin::words parts = { value };
		base::list < int32_t > held = tree.items [ static_cast < size_t > ( field ) ].children;

		for ( int32_t child : held ) {

			wchar_t piece [ 64 ] = { };
			double number = 0.0;

			if ( parts.next ( piece, 64 ) && base::parse_real ( piece, number ) && tree.items [ static_cast < size_t > ( child ) ].alive )
				assets::tree_set_number ( tree, child, number );

		}

		return true;

	}

	double number = 0.0;

	if ( !base::parse_real ( value, number ) )
		return false;

	assets::tree_set_number ( tree, field, number );

	return true;

}

int32_t particles::rain_system ( const assets::particle_effect& effect, const wchar_t* ending ) {

	for ( int32_t s = 0; s < effect.systems.count ( ); s++ ) {

		const assets::effect_system& system = effect.systems [ static_cast < size_t > ( s ) ];

		if ( !system.linked && base::ends_with_folded ( system.path.get ( ), ending ) )
			return s;

	}

	return -1;

}

bool particles::editor::editor_rain_heaviness ( float heaviness, float size, base::writer& note ) {

	int32_t root = editor_effect.systems.empty ( ) ? -1 : 0;
	int32_t splash = rain_system ( editor_effect, L"_splash.vpcf" );
	int32_t ripple = rain_system ( editor_effect, L"_ripple.vpcf" );

	if ( root < 0 || editor_effect.systems [ 0 ].linked || rain_module ( editor_effect.systems [ 0 ].tree, L"C_OP_RenderTrails" ) < 0 || rain_module ( editor_effect.systems [ 0 ].tree, L"C_OP_ContinuousEmitter" ) < 0 ) {

		note.add ( L"This effect is not rain. Start one from the Rain template (New, then Rain), then set its heaviness." );

		return false;

	}

	float h = base::clamp ( heaviness, 0.0f, 1.0f );
	auto put = [ & ] ( int32_t system, const wchar_t* type, const wchar_t* key, double x ) {

		assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( system ) ].tree;
		base::writer value;

		value.fixed ( x, 3 );

		return rain_set ( tree, type ? rain_module ( tree, type ) : tree.root, key, value.text ( ) );

	};
	auto put_vector = [ & ] ( int32_t system, const wchar_t* type, const wchar_t* key, double x, double y, double z ) {

		assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( system ) ].tree;
		base::writer value;

		value.fixed ( x, 2 ).add ( L" " ).fixed ( y, 2 ).add ( L" " ).fixed ( z, 2 );

		return rain_set ( tree, rain_module ( tree, type ), key, value.text ( ) );

	};

	double rate = 120.0 + 2680.0 * h;

	put ( root, L"C_OP_ContinuousEmitter", L"m_flEmitRate", rate );
	put ( root, nullptr, L"m_nMaxParticles", math::ceil ( static_cast < float > ( rate * 1.7 ) ) );
	put_vector ( root, L"C_INIT_VelocityRandom", L"m_LocalCoordinateSystemSpeedMin", -( 30.0 + 110.0 * h ), -20.0, -( 760.0 + 520.0 * h ) );
	put_vector ( root, L"C_INIT_VelocityRandom", L"m_LocalCoordinateSystemSpeedMax", -( 12.0 + 80.0 * h ), 20.0, -( 660.0 + 460.0 * h ) );
	put ( root, L"C_INIT_RandomRadius", L"m_flRadiusMin", 0.8 + 1.0 * h );
	put ( root, L"C_INIT_RandomRadius", L"m_flRadiusMax", 1.2 + 1.5 * h );
	put ( root, L"C_INIT_RandomAlpha", L"m_nAlphaMin", math::round ( static_cast < float > ( 80.0 + 100.0 * h ) ) );
	put ( root, L"C_INIT_RandomAlpha", L"m_nAlphaMax", math::round ( static_cast < float > ( 140.0 + 100.0 * h ) ) );
	put ( root, L"C_OP_RenderTrails", L"m_flMaxLength", 28.0 + 72.0 * h );

	if ( size > 0.0f ) {

		put ( root, L"C_INIT_RandomRadius", L"m_flRadiusMin", base::min ( size, 40.0f ) * 0.75 );
		put ( root, L"C_INIT_RandomRadius", L"m_flRadiusMax", base::min ( size, 40.0f ) * 1.25 );

	}

	if ( splash >= 0 ) {

		put ( splash, L"C_OP_InstantaneousEmitter", L"m_flInitFromKilledParentParticles", 0.25 + 0.65 * h );
		put ( splash, L"C_OP_InstantaneousEmitter", L"m_nParticlesToEmit", math::round ( 3.0f + 5.0f * h ) );
		put ( splash, nullptr, L"m_nMaxParticles", math::ceil ( static_cast < float > ( rate * 3.0 ) ) );

	}

	if ( ripple >= 0 ) {

		put ( ripple, L"C_OP_InstantaneousEmitter", L"m_flInitFromKilledParentParticles", 0.2 + 0.5 * h );
		put ( ripple, nullptr, L"m_nMaxParticles", math::ceil ( static_cast < float > ( rate * 1.2 ) ) );

	}

	editor_changed ( L"Rain heaviness", 0 );

	const wchar_t* names [ 5 ] = { L"drizzle", L"light rain", L"rain", L"heavy rain", L"storm" };

	note.add ( L"Rain heaviness " ).fixed ( h, 2 ).add ( L" (" ).add ( names [ base::clamp ( static_cast < int32_t > ( h * 4.0f + 0.5f ), 0, 4 ) ] ).add ( L"): " ).number ( static_cast < int64_t > ( rate ) ).add ( L" drops a second, streaks up to " ).fixed ( 28.0 + 72.0 * h, 0 ).add ( L" units long." );

	return true;

}