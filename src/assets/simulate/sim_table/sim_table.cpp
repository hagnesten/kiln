#include "assets/simulate/sim_table/sim_table.h"
#include "base/strings/strings.h"

const assets::sim_info assets::sim_infos [ sim_kind_count ] = {
	{ L"none", L"No simulation.", { }, { } },
	{ L"rigid", L"Falls, tumbles and bounces as a solid box; collides with the ground, other bodies and passive objects.", { L"mass", L"bounce", L"friction", L"spin" }, { 1.0f, 0.3f, 0.5f, 0.0f } },
	{ L"passive", L"Stays put but other bodies, cloth, particles and fluids bump into it; cloth, particles, hair and fluid touch its true faces.", { L"bounce", L"friction" }, { 0.3f, 0.5f } },
	{ L"cloth", L"Hangs, drapes and folds like fabric, and keeps its own folds from passing through each other. Pin holds the top fraction still, and pin spheres hold every vertex inside them. Sewing pulls open borders that lie within that distance of another border together until they meet, like stitching garment panels.", { L"stiffness", L"bending", L"pin", L"damping", L"iterations", L"thickness", L"friction", L"sewing" }, { 1.0f, 0.3f, 0.0f, 0.01f, 10.0f, 0.2f, 0.3f, 0.0f } },
	{ L"soft", L"Squashes and wobbles but springs back to its shape.", { L"stiffness", L"shape", L"pin", L"damping", L"iterations", L"thickness", L"friction" }, { 0.6f, 0.4f, 0.0f, 0.02f, 6.0f, 0.2f, 0.4f } },
	{ L"particles", L"Emits points from the surface that fly, fall and bounce.", { L"count", L"start", L"end", L"lifetime", L"speed", L"spread", L"size", L"bounce" }, { 400.0f, 1.0f, 24.0f, 60.0f, 40.0f, 0.3f, 0.4f, 0.3f } },
	{ L"hair", L"Grows strands from the surface that sway under gravity and forces.", { L"strands", L"length", L"segments", L"stiffness", L"thickness", L"damping", L"jitter" }, { 300.0f, 6.0f, 6.0f, 0.5f, 0.08f, 0.05f, 0.2f } },
	{ L"fluid", L"Fills the object's volume with liquid that pours and splashes, shown and rendered as one smooth surface around its drops.", { L"spacing", L"stiffness", L"viscosity", L"size", L"container" }, { 1.0f, 0.4f, 0.05f, 0.9f, 3.0f } },
	{ L"smoke", L"Emits smoke and fire from the surface into a box of air.", { L"resolution", L"density", L"heat", L"buoyancy", L"dissipation", L"height", L"fire" }, { 32.0f, 1.0f, 1.0f, 60.0f, 0.02f, 40.0f, 0.5f } }
};

const wchar_t* const assets::field_names [ 5 ] = { L"none", L"wind", L"vortex", L"attract", L"turbulence" };

int32_t assets::find_sim_kind ( const wchar_t* name ) {

	for ( int32_t k = 0; name && k < sim_kind_count; k++ )
		if ( base::same_text ( name, sim_infos [ k ].name ) )
			return k;

	return -1;

}

int32_t assets::find_field_kind ( const wchar_t* name ) {

	for ( int32_t k = 0; name && k < 5; k++ )
		if ( base::same_text ( name, field_names [ k ] ) )
			return k;

	return -1;

}