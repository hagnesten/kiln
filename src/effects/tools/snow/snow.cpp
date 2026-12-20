#include "effects/tools/snow/snow.h"
#include "effects/tools/rain/rain.h"
#include "base/writer/writer.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

bool particles::snow_effect ( const assets::particle_effect& effect ) {

	if ( effect.systems.empty ( ) || effect.systems [ 0 ].linked )
		return false;

	const assets::kv3_tree& tree = effect.systems [ 0 ].tree;

	return rain_module ( tree, L"C_OP_ContinuousEmitter" ) >= 0 && rain_module ( tree, L"C_OP_RenderSprites" ) >= 0 && rain_module ( tree, L"C_OP_PlaneCull" ) >= 0 && rain_module ( tree, L"C_OP_RenderTrails" ) < 0;

}

bool particles::editor::editor_snow ( float size, float drift, float amount, base::writer& note ) {

	if ( !snow_effect ( editor_effect ) ) {

		note.add ( L"This effect is not snow. Start one from the Snow template (New, then Snow), then set its size, drift and amount." );

		return false;

	}

	assets::kv3_tree& tree = editor_effect.systems [ 0 ].tree;
	auto put = [ & ] ( const wchar_t* type, const wchar_t* key, double x ) {

		base::writer value;

		value.fixed ( x, 3 );

		return rain_set ( tree, type ? rain_module ( tree, type ) : tree.root, key, value.text ( ) );

	};
	auto put_vector = [ & ] ( const wchar_t* type, const wchar_t* key, double x, double y, double z ) {

		base::writer value;

		value.fixed ( x, 2 ).add ( L" " ).fixed ( y, 2 ).add ( L" " ).fixed ( z, 2 );

		return rain_set ( tree, rain_module ( tree, type ), key, value.text ( ) );

	};

	if ( size >= 0.0f ) {

		float flake = base::clamp ( size, 0.2f, snow_size_limit );

		put ( L"C_INIT_RandomRadius", L"m_flRadiusMin", flake * 0.7 );
		put ( L"C_INIT_RandomRadius", L"m_flRadiusMax", flake * 1.3 );
		note.add ( L"Flakes " ).fixed ( flake * 0.7f, 1 ).add ( L" to " ).fixed ( flake * 1.3f, 1 ).add ( L" units across. " );

	}

	if ( drift >= 0.0f ) {

		float side = base::clamp ( drift, 0.0f, snow_drift_limit );

		put_vector ( L"C_INIT_VelocityRandom", L"m_LocalCoordinateSystemSpeedMin", side * 0.55, -side * 0.35, -58.0 );
		put_vector ( L"C_INIT_VelocityRandom", L"m_LocalCoordinateSystemSpeedMax", side * 1.45, side * 0.35, -46.0 );
		note.add ( L"Drifting about " ).fixed ( side, 0 ).add ( L" units a second sideways. " );

	}

	if ( amount >= 0.0f ) {

		float rate = base::clamp ( amount, 1.0f, snow_amount_limit );

		put ( L"C_OP_ContinuousEmitter", L"m_flEmitRate", rate );
		put ( nullptr, L"m_nMaxParticles", math::ceil ( rate * 9.5f ) );
		note.add ( L"Falling " ).fixed ( rate, 0 ).add ( L" flakes a second." );

	}

	if ( size < 0.0f && drift < 0.0f && amount < 0.0f ) {

		note.add ( L"Give size, drift or amount." );

		return false;

	}

	editor_changed ( L"Snow", 0 );

	return true;

}