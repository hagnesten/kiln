#include "editor/views/grid/grid.h"
#include "editor/views/viewport/viewport.h"
#include "base/math/math.h"

float models::grid_step ( float extent ) {

	float wanted = base::max ( extent, 0.01f ) / 8.0f;
	float power = 1.0f;

	while ( power * 10.0f <= wanted )
		power *= 10.0f;

	while ( power > wanted )
		power *= 0.1f;

	float scaled = wanted / power;

	return power * ( scaled < 1.5f ? 1.0f : scaled < 3.5f ? 2.0f : scaled < 7.5f ? 5.0f : 10.0f );

}

render::color models::grid_mix ( render::color a, render::color b, float t ) {

	render::color made = a;

	made.r = a.r + ( b.r - a.r ) * t;
	made.g = a.g + ( b.g - a.g ) * t;
	made.b = a.b + ( b.b - a.b ) * t;

	return made;

}

void models::editor::build_grid_overlay ( ) {

	float extent = 0.0f;

	for ( int32_t k = 0; k < 3; k++ )
		extent = base::max ( extent, model_mesh.high [ k ] - model_mesh.low [ k ] );

	if ( !( extent > 0.0f ) )
		extent = 32.0f;

	float step = grid_step ( extent );
	int32_t count = base::clamp ( static_cast < int32_t > ( math::ceil ( extent * 1.5f / step ) ), grid_min_lines, grid_max_lines );
	float reach = step * static_cast < float > ( count );
	float floor = model_mesh.low [ 1 ] < model_mesh.high [ 1 ] ? model_mesh.low [ 1 ] : 0.0f;
	render::color background = ink ( tone::SUNKEN );
	render::color minor = grid_mix ( background, ink ( tone::INK_FAINT ), 0.22f );
	render::color major = grid_mix ( background, ink ( tone::INK_FAINT ), 0.45f );
	render::color x_axis = grid_mix ( background, render::color ( 0.86f, 0.3f, 0.28f, 1.0f ), 0.75f );
	render::color y_axis = grid_mix ( background, render::color ( 0.45f, 0.74f, 0.3f, 1.0f ), 0.75f );
	int32_t first = model_lines.count ( );

	model_grid_revision = model_mesh_revision;
	model_grid_tone = background.r + background.g * 2.0f + background.b * 4.0f;

	for ( int32_t i = -count; i <= count; i++ ) {

		float at = step * static_cast < float > ( i );
		bool heavy = i % grid_major_every == 0;
		float along_a [ 3 ] = { at, floor, -reach };
		float along_b [ 3 ] = { at, floor, reach };
		float across_a [ 3 ] = { -reach, floor, at };
		float across_b [ 3 ] = { reach, floor, at };

		push_overlay_line ( model_lines, along_a, along_b, i == 0 ? y_axis : heavy ? major : minor );
		push_overlay_line ( model_lines, across_a, across_b, i == 0 ? x_axis : heavy ? major : minor );

	}

	for ( int32_t v = first; v + 7 < model_lines.count ( ); v += 8 )
		model_lines [ static_cast < size_t > ( v + 6 ) ] = 1.0f;

}