#include "editor/tools/live_trace/live_trace.h"
#include "editor/tools/hitbox/hitbox.h"
#include "editor/shared/scene_state/scene_state.h"
#include "render/camera/camera.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool models::editor::model_live_trace ( const wchar_t* op, double value, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";

	if ( base::same_text ( verb, L"on" ) || base::same_text ( verb, L"off" ) || base::same_text ( verb, L"toggle" ) ) {

		model_live_on = base::same_text ( verb, L"toggle" ) ? !model_live_on : base::same_text ( verb, L"on" );
		model_live_scene_key = 0;
		model_live_view_key = 0;
		model_live_samples = 0;
		redraw ( 2 );

	} else if ( base::same_text ( verb, L"samples" ) ) {

		if ( value < 1.0 || value > static_cast < double > ( live_trace_limit ) ) {

			note.add ( L"Give a sample limit from 1 to " ).number ( live_trace_limit ).add ( L"." );

			return false;

		}

		model_live_goal = static_cast < int32_t > ( value );
		redraw ( 2 );

	} else if ( base::same_text ( verb, L"scale" ) ) {

		if ( value < 0.1 || value > 1.0 ) {

			note.add ( L"Give a resolution scale from 0.1 to 1." );

			return false;

		}

		model_live_scale = static_cast < float > ( value );
		model_live_view_key = 0;
		redraw ( 2 );

	} else if ( !base::same_text ( verb, L"state" ) ) {

		note.add ( L"Unknown op " ).add ( verb ).add ( L"; use state, on, off, toggle, samples or scale." );

		return false;

	}

	note.add ( L"Live path tracing " ).add ( model_live_on ? L"on" : L"off" );

	if ( model_live_on )
		note.add ( L": " ).number ( model_live_samples ).add ( L" of " ).number ( model_live_goal ).add ( L" samples at " ).number ( model_live_width ).add ( L"\x00D7" ).number ( model_live_height );

	note.add ( L", resolution " ).fixed ( model_live_scale * 100.0f, 0 ).add ( L"% of the viewport." );

	return true;

}

void models::editor::live_trace_camera ( render::trace_camera& camera, float aspect ) {

	float matrix [ 16 ];
	float eye_view [ 3 ];
	float center_view [ 3 ] = { model_camera.center [ 0 ], model_camera.center [ 1 ], model_camera.center [ 2 ] };

	render::orbit_matrix ( model_camera, base::max ( aspect, 0.01f ), 1.0f, 100000.0f, matrix, eye_view );
	camera = render::trace_camera ( );
	view_to_source ( eye_view, camera.eye );
	view_to_source ( center_view, camera.target );
	camera.field = model_camera.field;

}

bool models::editor::live_trace_step ( math::rect view ) {

	if ( !model_live_on || view.w < 16.0f || view.h < 16.0f )
		return false;

	float longest = base::max ( view.w, view.h ) * model_live_scale;
	float shrink = longest > static_cast < float > ( live_trace_longest ) ? static_cast < float > ( live_trace_longest ) / longest : 1.0f;
	int32_t width = base::max ( 16, static_cast < int32_t > ( view.w * model_live_scale * shrink ) );
	int32_t height = base::max ( 16, static_cast < int32_t > ( view.h * model_live_scale * shrink ) );
	scene_view live;

	model_refresh_display ( );
	model_scene_live ( live );

	uint64_t scene_key = hash_scene_view ( live ) ^ ( static_cast < uint64_t > ( model_mesh_revision ) * 0x9E3779B97F4A7C15ull ) ^ ( static_cast < uint64_t > ( model_display_modifiers ) << 32 ) ^ static_cast < uint64_t > ( model_render_settings.lights + ( model_render_settings.caustics ? 8 : 0 ) + model_render_settings.bounces * 16 );
	float view_values [ 9 ] = { model_camera.center [ 0 ], model_camera.center [ 1 ], model_camera.center [ 2 ], model_camera.yaw, model_camera.pitch, model_camera.distance, model_camera.field, static_cast < float > ( width ), static_cast < float > ( height ) };
	uint64_t view_key = 1469598103934665603ull;

	for ( float item : view_values ) {

		int64_t bits = static_cast < int64_t > ( item * 10000.0f );

		view_key = ( view_key ^ static_cast < uint64_t > ( bits ) ) * 1099511628211ull;

	}

	if ( scene_key != model_live_scene_key || model_live_task.scene.nodes.empty ( ) ) {

		studio_request request = model_render_settings;
		base::writer quiet;

		request.width = width;
		request.height = height;
		request.samples = 1;
		request.frames = 1;
		request.passes = false;
		request.queue = false;
		request.animate = false;
		request.shutter = 0.0f;

		if ( !render_task_begin ( model_live_task, L"live.png", request, quiet ) )
			return false;

		render_task_prepare ( model_live_task );
		model_live_task.active = false;
		model_live_scene_key = scene_key;
		model_live_view_key = 0;

	}

	if ( view_key != model_live_view_key ) {

		model_live_task.settings.width = width;
		model_live_task.settings.height = height;
		live_trace_camera ( model_live_task.camera, static_cast < float > ( width ) / static_cast < float > ( height ) );
		model_live_sum.clear ( );
		model_live_sum.fill ( static_cast < size_t > ( width ) * static_cast < size_t > ( height ) * 3, 0.0f );
		model_live_width = width;
		model_live_height = height;
		model_live_samples = 0;
		model_live_view_key = view_key;

	}

	if ( model_live_samples >= model_live_goal )
		return false;

	render::trace_settings settings = model_live_task.settings;
	render::trace_buffers pass;

	settings.samples = 1;
	settings.denoise = false;
	settings.adaptive = 0.0f;
	settings.seed = static_cast < uint64_t > ( model_live_samples + 1 ) * 2654435761ull;

	if ( !render::trace_image ( model_live_task.scene, settings, model_live_task.camera, pass ) || pass.color.count ( ) != model_live_sum.count ( ) )
		return false;

	for ( size_t i = 0; i + 2 < model_live_sum.size ( ); i += 3 ) {

		float peak = base::max ( pass.color [ i ], base::max ( pass.color [ i + 1 ], pass.color [ i + 2 ] ) );
		float keep = peak > live_trace_clamp ? live_trace_clamp / peak : 1.0f;

		for ( size_t k = 0; k < 3; k++ )
			model_live_sum [ i + k ] += pass.color [ i + k ] * keep;

	}

	model_live_samples++;

	float share = 1.0f / static_cast < float > ( model_live_samples );

	for ( size_t i = 0; i < pass.color.size ( ); i++ )
		pass.color [ i ] = model_live_sum [ i ] * share;

	render::tonemap_trace ( pass, settings.exposure, model_live_pixels );
	model_live_fresh = true;

	return true;

}

void models::editor::draw_live_trace ( math::rect view ) {

	if ( !model_live_on )
		return;

	live_trace_step ( view );

	if ( model_live_pixels.empty ( ) || model_live_samples <= 0 )
		return;

	if ( ( model_live_fresh || model_picture_owner != 1 ) && gpu ) {

		gpu->picture_upload ( model_live_pixels.data ( ), model_live_width, model_live_height );
		model_picture_owner = 1;
		model_live_fresh = false;

	}

	plugin::painter& c = paint ( );
	base::writer badge;

	c.picture ( view, math::rect ( 0.0f, 0.0f, 1.0f, 1.0f ), false, 1.0f, 1.0f );
	badge.add ( L"Path traced  " ).number ( model_live_samples ).add ( L" / " ).number ( model_live_goal ).add ( model_live_samples < model_live_goal ? L"  refining" : L"  done" );

	float badge_w = c.measure ( badge.text ( ), render::font::SMALL ) + 20.0f;
	math::rect box ( view.x + 60.0f, view.bottom ( ) - 84.0f, badge_w, 24.0f );

	c.outline ( box, metric::radius, ink ( tone::PANEL ).fade ( 0.92f ), 1.0f, ink ( tone::LINE ) );
	c.text ( badge.text ( ), render::font::SMALL, math::vec2 ( box.x + 10.0f, box.center ( ).y ), ink ( tone::INK_SOFT ) );

	if ( model_live_samples < model_live_goal )
		redraw ( 2 );

}