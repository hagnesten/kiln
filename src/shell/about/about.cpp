#include "shell/about/about.h"
#include "shell/app/app.h"
#include "shell/chrome/chrome.h"
#include "shell/style/icons/icons.h"
#include "editor/tools/mcp/mcp.h"
#include "base/writer/writer.h"

const wchar_t* const shell::about_captions [ about_row_count ] = { L"MODELING", L"SCULPTING", L"SURFACES", L"CHARACTERS", L"RENDERING", L"FORMATS" };

const wchar_t* const shell::about_values [ about_row_count ] = {
	L"Primitives, extrude, inset, bevel, bridge, loop cut, grid fill, booleans, remesh, quad remesh, decimate, mirror and subdivision.",
	L"Brushes on a live surface with symmetry, masks and multiresolution levels.",
	L"Seams and unwrapping (LSCM and angle based), packing, normal and occlusion baking, shrinkwrap retopology.",
	L"Bones, weight painting, hitboxes, physics hulls and joints, clips and animation graphs.",
	L"Viewport shading and an own path tracer for stills and MP4 turntables.",
	L"glTF, OBJ, SMD, DMX and FBX, plus Counter-Strike 2 .vmdl_c, .vmdl, .vnmclip_c and .vnmgraph_c read straight from VPK archives."
};

base::writer& shell::build_date ( base::writer& out ) {

	const char* date = __DATE__;

	for ( int32_t i = 0; date [ i ]; i++ )
		if ( date [ i ] != ' ' || ( i > 0 && date [ i - 1 ] != ' ' ) )
			out.add ( static_cast < wchar_t > ( date [ i ] ) );

	return out;

}

void shell::app::draw_about ( math::rect area ) {

	canvas.fill ( area, 0.0f, ink ( plugin::tone::SUNKEN ) );

	math::rect inner ( area.x + 2.0f, area.y + 2.0f, area.w - 4.0f, area.h - 4.0f );

	canvas.fill ( inner, 6.0f, ink ( plugin::tone::BASE ) );

	float column = base::min ( about_column, inner.w - 64.0f );
	float left = math::round ( inner.center ( ).x - column * 0.5f );
	float top = math::round ( base::max ( inner.y + 40.0f, inner.center ( ).y - 270.0f ) );
	base::writer build;

	build.add ( L"Version " ).add ( product_version ).add ( L"  \x00B7  built " );
	build_date ( build );

	push_clip ( inner );
	draw_logo ( math::rect ( left, top, 56.0f, 56.0f ) );
	canvas.text ( product_name, render::font::DISPLAY, math::vec2 ( left + 72.0f, top + 18.0f ), ink ( plugin::tone::TITLE ) );
	canvas.text ( build.text ( ), render::font::UI, math::vec2 ( left + 72.0f, top + 44.0f ), ink ( plugin::tone::INK_SOFT ), render::align::LEFT, column - 72.0f );

	float y = top + 84.0f;

	y += canvas.paragraph ( L"A modeler for meshes of any kind: stills, video and every game engine. It models, sculpts, unwraps, bakes, rigs, weights, animates and renders in one window, and reads and writes Counter-Strike 2 models directly.", render::font::UI, math::vec2 ( left, y ), column, ink ( plugin::tone::INK ) ) + 22.0f;

	float value_w = column - about_caption;

	for ( int32_t i = 0; i < about_row_count; i++ ) {

		canvas.fill ( math::rect ( left, y, column, 1.0f ), 0.0f, ink ( plugin::tone::LINE ) );
		canvas.text ( about_captions [ i ], render::font::TINY, math::vec2 ( left, y + 17.0f ), ink ( plugin::tone::INK_FAINT ) );
		y += base::max ( canvas.paragraph ( about_values [ i ], render::font::SMALL, math::vec2 ( left + about_caption, y + 9.0f ), value_w, ink ( plugin::tone::INK_SOFT ) ), 16.0f ) + 18.0f;

	}

	base::writer automation;

	automation.add ( L"Kiln.exe --mcp serves " ).grouped ( static_cast < uint64_t > ( models::model_mcp_count ) ).add ( L" model_ tools to any MCP client. Every tool also has a script command for --script-file runs." );
	canvas.fill ( math::rect ( left, y, column, 1.0f ), 0.0f, ink ( plugin::tone::LINE ) );
	canvas.text ( L"AUTOMATION", render::font::TINY, math::vec2 ( left, y + 17.0f ), ink ( plugin::tone::INK_FAINT ) );
	y += base::max ( canvas.paragraph ( automation.text ( ), render::font::SMALL, math::vec2 ( left + about_caption, y + 9.0f ), value_w, ink ( plugin::tone::INK_SOFT ) ), 16.0f ) + 18.0f;
	canvas.fill ( math::rect ( left, y, column, 1.0f ), 0.0f, ink ( plugin::tone::LINE ) );
	y += 22.0f;

	base::writer credit;

	credit.add ( L"Made by " ).add ( product_author ).add ( L". Written from scratch in C++, without the C runtime or any third-party library." );
	y += canvas.paragraph ( credit.text ( ), render::font::SMALL, math::vec2 ( left, y ), column, ink ( plugin::tone::INK_FAINT ) ) + 20.0f;

	float back_w = math::ceil ( canvas.measure ( L"Back", render::font::UI ) ) + 48.0f;

	if ( button ( make_id ( "about_back" ), math::rect ( left, y, back_w, 32.0f ), L"Back", icons::BACK, false ) ) {

		about_open = false;
		pending = base::max ( pending, 2 );

	}

	pop_clip ( );

}