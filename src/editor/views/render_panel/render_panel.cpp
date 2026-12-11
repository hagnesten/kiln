#include "editor/views/render_panel/render_panel.h"
#include "editor/views/scene_inspector/scene_inspector.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

const wchar_t* const models::render_field_names [ render_field_count ] = { L"width", L"height", L"samples", L"bounces", L"frames", L"turn", L"exposure", L"field of view", L"aperture", L"focus distance", L"shutter", L"fog", L"adaptive", L"jpeg quality" };

const wchar_t* const models::render_field_tips [ render_field_count ] = {
	L"Image width in pixels, 16 to 4096",
	L"Image height in pixels, 16 to 4096",
	L"Rays per pixel; more is smoother and slower",
	L"How many times light bounces; 4 is plenty for most scenes",
	L"1 for a still; more for a turntable, a clip or a camera path",
	L"Degrees the camera turns around the model over all frames, like 360",
	L"Brightness; 1 is neutral",
	L"Vertical field of view in degrees",
	L"Lens opening for depth of field; 0 keeps everything sharp",
	L"Distance that stays sharp; 0 uses the camera target",
	L"Camera motion blur, as a share of a frame from 0 to 1",
	L"Fog density per unit; 0 for none",
	L"Stop sampling a pixel once its noise falls below this share, like 0.02; 0 is off",
	L"JPEG quality from 1 to 100"
};

void models::render_field_value ( const studio_request& request, int32_t field, base::writer& out ) {

	switch ( field ) {

		case 0: out.number ( request.width ); break;
		case 1: out.number ( request.height ); break;
		case 2: out.number ( request.samples ); break;
		case 3: out.number ( request.bounces ); break;
		case 4: out.number ( request.frames ); break;
		case 5: out.fixed ( request.turn, 1 ); break;
		case 6: out.fixed ( request.exposure, 2 ); break;
		case 7: out.fixed ( request.field, 1 ); break;
		case 8: out.fixed ( request.aperture, 2 ); break;
		case 9: out.fixed ( request.focus_distance, 1 ); break;
		case 10: out.fixed ( request.shutter, 2 ); break;
		case 11: out.fixed ( request.fog_density, 4 ); break;
		case 12: out.fixed ( request.adaptive, 3 ); break;
		default: out.number ( request.quality ); break;

	}

}

void models::render_field_store ( studio_request& request, int32_t field, double value ) {

	int32_t whole = static_cast < int32_t > ( value + ( value < 0.0 ? -0.5 : 0.5 ) );
	float real = static_cast < float > ( value );

	switch ( field ) {

		case 0: request.width = base::clamp ( whole, 16, 4096 ); break;
		case 1: request.height = base::clamp ( whole, 16, 4096 ); break;
		case 2: request.samples = base::clamp ( whole, 1, 4096 ); break;
		case 3: request.bounces = base::clamp ( whole, 0, 32 ); break;
		case 4: request.frames = base::clamp ( whole, 1, 1800 ); break;
		case 5: request.turn = real; break;
		case 6: request.exposure = base::max ( real, 0.01f ); break;
		case 7: request.field = base::clamp ( real, 5.0f, 150.0f ); break;
		case 8: request.aperture = base::max ( real, 0.0f ); break;
		case 9: request.focus_distance = base::max ( real, 0.0f ); break;
		case 10: request.shutter = base::clamp ( real, 0.0f, 1.0f ); break;
		case 11: request.fog_density = base::max ( real, 0.0f ); break;
		case 12: request.adaptive = base::max ( real, 0.0f ); break;
		default: request.quality = base::clamp ( whole, 1, 100 ); break;

	}

}

void models::editor::render_fields_fill ( ) {

	for ( int32_t k = 0; k < render_field_count; k++ ) {

		base::writer text;

		render_field_value ( model_render_settings, k, text );
		set_field_text ( model_render_fields [ k ], text.text ( ) );

	}

	model_render_fields_ready = true;

}

bool models::editor::render_settings_apply ( base::writer& note ) {

	for ( int32_t k = 0; k < render_field_count; k++ ) {

		double value = 0.0;

		if ( model_render_fields [ k ].length && base::parse_real ( model_render_fields [ k ].text, value ) )
			render_field_store ( model_render_settings, k, value );

	}

	render_fields_fill ( );

	if ( !model_render_output.length ) {

		note.add ( L"Give an output file first: a .png, .jpg or .exr for a still, .mp4 for video, or a folder for numbered frames." );

		return false;

	}

	return true;

}

float models::editor::draw_render_settings ( math::rect area, float y ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	base::writer note;
	studio_request& request = model_render_settings;

	if ( !model_render_fields_ready )
		render_fields_fill ( );

	y = section ( left, right, y, L"RENDER", model_render_settings.realtime ? L"real-time, F12 renders" : L"path traced, F12 renders" );

	c.text ( L"output", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_SOFT ) );
	model_render_output.browse = plugin::browse_save;
	model_render_output.browse_types = L"*.png;*.jpg;*.exr;*.mp4";
	text_field ( make_id ( "model_render_output" ), model_render_output, math::rect ( left, y + 12.0f, right - left, scene_field_height ), sample_render_path, 0, render::font::SMALL );
	y += scene_field_height + 18.0f;

	const wchar_t* formats [ 4 ] = { L".png", L".jpg", L".exr", L".mp4" };
	const wchar_t* format_tips [ 4 ] = { L"A lossless still", L"A small still; set the JPEG quality below", L"A 32-bit still that keeps every light level", L"An H.264 video; set frames above 1" };
	float x = left;

	for ( int32_t k = 0; k < 4; k++ ) {

		float chip_w = math::ceil ( chip_width ( formats [ k ] ) );
		uint64_t id = make_id ( "model_render_format", k );
		bool picked = model_render_output.length && base::ends_with_folded ( model_render_output.text, formats [ k ] );

		c.outline ( math::rect ( x, y, chip_w, render_chip ), metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, math::rect ( x, y, chip_w, render_chip ), formats [ k ], picked, true ) ) {

			base::writer path;
			const wchar_t* text = model_render_output.length ? model_render_output.text : L"render";
			int32_t dot = -1;
			int32_t length = base::text_length ( text );

			for ( int32_t i = 0; i < length; i++ )
				if ( text [ i ] == L'.' )
					dot = i;
				else if ( text [ i ] == L'\\' || text [ i ] == L'/' )
					dot = -1;

			for ( int32_t i = 0; i < ( dot >= 0 ? dot : length ); i++ )
				path.add ( text [ i ] );

			path.add ( formats [ k ] );
			set_field_text ( model_render_output, path.text ( ) );

			if ( k == 3 && request.frames < 2 ) {

				request.frames = 48;
				request.turn = 360.0f;
				render_fields_fill ( );

			}

		}

		tip ( id, format_tips [ k ], math::rect ( x, y, chip_w, render_chip ) );
		x += chip_w + 4.0f;

	}

	y += render_chip + 10.0f;

	float column = math::floor ( ( right - left - 8.0f ) * 0.5f );

	for ( int32_t k = 0; k < render_field_count; k++ ) {

		float fx = left + ( k % 2 ) * ( column + 8.0f );
		uint64_t id = make_id ( "model_render_field", k );
		math::rect box ( fx, y + 12.0f, column, scene_field_height );

		c.text ( render_field_names [ k ], render::font::TINY, math::vec2 ( fx, y + 6.0f ), ink ( tone::INK_SOFT ) );

		if ( text_field ( id, model_render_fields [ k ], box, L"a number", 0, render::font::SMALL ) ) {

			double value = 0.0;

			if ( base::parse_real ( model_render_fields [ k ].text, value ) )
				render_field_store ( request, k, value );

			render_fields_fill ( );

		}

		tip ( id, render_field_tips [ k ], box );

		if ( k % 2 == 1 )
			y += scene_field_height + 16.0f;

	}

	c.text ( L"lights", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_SOFT ) );
	y += 14.0f;
	x = left;

	const wchar_t* light_names [ 3 ] = { L"studio", L"scene", L"both" };
	const wchar_t* light_tips [ 3 ] = { L"Kiln's three-light studio rig", L"Only the lights you placed in the scene", L"The studio rig and your scene lights" };

	for ( int32_t k = 0; k < 3; k++ ) {

		float chip_w = math::ceil ( chip_width ( light_names [ k ] ) );
		uint64_t id = make_id ( "model_render_lights", k );

		c.outline ( math::rect ( x, y, chip_w, render_chip ), metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, math::rect ( x, y, chip_w, render_chip ), light_names [ k ], request.lights == k, true ) )
			request.lights = k;

		tip ( id, light_tips [ k ], math::rect ( x, y, chip_w, render_chip ) );
		x += chip_w + 4.0f;

	}

	y += render_chip + 8.0f;
	c.text ( L"camera", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_SOFT ) );
	y += 14.0f;
	x = left;

	for ( int32_t k = -1; k < model_cameras.count ( ); k++ ) {

		const wchar_t* label = k < 0 ? L"orbit" : model_cameras [ static_cast < size_t > ( k ) ].name.get ( );
		float chip_w = math::ceil ( chip_width ( label ) );
		uint64_t id = make_id ( "model_render_camera", k + 1 );
		bool picked = k < 0 ? request.camera.empty ( ) : base::same_text ( request.camera.get ( ) ? request.camera.get ( ) : L"", label );

		if ( x + chip_w > right && x > left ) {

			x = left;
			y += render_chip + 4.0f;

		}

		c.outline ( math::rect ( x, y, chip_w, render_chip ), metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, math::rect ( x, y, chip_w, render_chip ), label, picked, true ) )
			request.camera = base::text ( k < 0 ? L"" : label );

		tip ( id, k < 0 ? L"The studio camera, circling the model by the turn above" : L"Render through this scene camera", math::rect ( x, y, chip_w, render_chip ) );
		x += chip_w + 4.0f;

	}

	y += render_chip + 8.0f;
	x = left;

	const wchar_t* toggle_names [ 6 ] = { L"denoise", L"passes", L"animate", L"caustics", L"transparent", L"graphics card" };
	const wchar_t* toggle_tips [ 6 ] = { L"Smooth the remaining noise after tracing", L"Also write depth, normal and albedo images", L"Play the open clip across the frames", L"Let light focus through glass and off mirrors onto other surfaces", L"Leave the background see-through in PNG renders; the floor keeps only its shadows", L"Path trace on the graphics card when the scene allows it; otherwise the processor is used and the note says why" };
	bool* toggles [ 6 ] = { &request.denoise, &request.passes, &request.animate, &request.caustics, &request.transparent, &request.gpu };

	for ( int32_t k = 0; k < 6; k++ ) {

		float chip_w = math::ceil ( chip_width ( toggle_names [ k ] ) );
		uint64_t id = make_id ( "model_render_toggle", k );

		if ( x + chip_w > right && x > left ) {

			x = left;
			y += render_chip + 4.0f;

		}

		c.outline ( math::rect ( x, y, chip_w, render_chip ), metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, math::rect ( x, y, chip_w, render_chip ), toggle_names [ k ], *toggles [ k ], true ) )
			*toggles [ k ] = !*toggles [ k ];

		tip ( id, toggle_tips [ k ], math::rect ( x, y, chip_w, render_chip ) );
		x += chip_w + 4.0f;

	}

	y += render_chip + 12.0f;
	c.text ( L"environment", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_SOFT ) );
	c.text ( model_sky.width > 0 ? L"lights the render" : L"studio sky", render::font::TINY, math::vec2 ( right, y + 6.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT );
	y += 14.0f;

	float env_w = right - left - 128.0f;
	uint64_t env_load = make_id ( "model_env_load" );
	uint64_t env_clear = make_id ( "model_env_clear" );

	const wchar_t* sky_leaf = model_sky_path.get ( );

	for ( const wchar_t* at = sky_leaf; *at; at++ )
		if ( *at == L'/' || *at == L'\\' )
			sky_leaf = at + 1;

	model_sky_field.browse = plugin::browse_file;
	model_sky_field.browse_types = L"*.hdr";
	text_field ( make_id ( "model_env_path" ), model_sky_field, math::rect ( left, y, env_w, 26.0f ), model_sky.width > 0 ? sky_leaf : L"An .hdr sky image", icons::FOLDER, render::font::SMALL );

	if ( button ( env_load, math::rect ( left + env_w + 4.0f, y, 60.0f, 26.0f ), L"Load", 0, false ) && model_sky_field.length )
		model_environment ( L"load", model_sky_field.text, 0.0, -1e30, nullptr, nullptr, note );

	if ( button ( env_clear, math::rect ( right - 60.0f, y, 60.0f, 26.0f ), L"Clear", 0, false ) )
		model_environment ( L"clear", nullptr, 0.0, -1e30, nullptr, nullptr, note );

	tip ( env_load, L"Light renders with this image of a real place: its sky and surroundings shine on the model and show behind it", math::rect ( left + env_w + 4.0f, y, 60.0f, 26.0f ) );
	tip ( env_clear, L"Go back to the studio sky and lights", math::rect ( right - 60.0f, y, 60.0f, 26.0f ) );
	y += 34.0f;

	float bw = math::floor ( ( right - left - 4.0f ) * 0.5f );
	uint64_t now_id = make_id ( "model_render_now" );
	uint64_t queue_id = make_id ( "model_render_later" );

	if ( button ( now_id, math::rect ( left, y, bw, 30.0f ), L"Render", icons::PICTURE, true ) && render_settings_apply ( note ) ) {

		studio_request queued = request;

		queued.queue = true;
		model_render ( model_render_output.text, queued, note );

	}

	if ( button ( queue_id, math::rect ( left + bw + 4.0f, y, right - left - bw - 4.0f, 30.0f ), L"Render and wait", icons::STOPWATCH, false ) && render_settings_apply ( note ) )
		model_render ( model_render_output.text, request, note );

	tip ( now_id, L"Renders in the background so you can keep working; progress and Cancel show at the top of this panel", math::rect ( left, y, bw, 30.0f ) );
	tip ( queue_id, L"Renders now and waits for it to finish", math::rect ( left + bw + 4.0f, y, right - left - bw - 4.0f, 30.0f ) );
	y += 40.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}