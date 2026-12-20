#include "editor/tools/render_queue/render_queue.h"
#include "editor/tools/studio/studio.h"
#include "editor/shared/disk/disk.h"
#include "editor/tools/scene_sound/scene_sound.h"
#include "assets/sequencer/sequencer.h"
#include "assets/anim/anim.h"
#include "render/png/png.h"
#include "render/video/video.h"
#include "render/exr/exr.h"
#include "render/jpeg/jpeg.h"
#include "platform/threads/threads.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void models::render_task_trace ( render_task& task ) {

	if ( task.realtime ) {

		int32_t frames = base::clamp ( task.settings.samples, 1, realtime_render_frames );
		render::trace_settings each = task.settings;
		base::list < float > sum;

		task.traced = true;

		for ( int32_t f = 0; task.traced && f < frames; f++ ) {

			render::trace_buffers pass;

			each.seed = task.settings.seed * 977u + static_cast < uint64_t > ( f + 1 ) * 2654435761ull;
			task.traced = render::realtime_image ( task.scene, each, task.camera, task.look, task.probes, 1, f == 0 ? task.buffers : pass );

			const render::trace_buffers& made = f == 0 ? task.buffers : pass;

			if ( !task.traced )
				break;

			if ( f == 0 )
				sum = made.color;
			else
				for ( size_t i = 0; i < sum.size ( ) && i < made.color.size ( ); i++ )
					sum [ i ] += made.color [ i ];

		}

		for ( size_t i = 0; task.traced && i < sum.size ( ) && i < task.buffers.color.size ( ); i++ )
			task.buffers.color [ i ] = sum [ i ] / static_cast < float > ( frames );

		return;

	}

	if ( task.gpu && task.blur_scenes.empty ( ) ) {

		render::gpu_tracer tracer;

		task.gpu_used = render::gpu_trace_image ( tracer, task.scene, 1, task.settings, task.camera, task.buffers, task.gpu_reason );
		render::gpu_trace_release ( tracer );

		if ( task.gpu_used ) {

			task.traced = true;

			return;

		}

		if ( task.settings.stop && *task.settings.stop ) {

			task.traced = false;

			return;

		}

	} else if ( task.gpu )
		task.gpu_reason = L"motion blur";

	if ( task.blur_scenes.empty ( ) ) {

		task.traced = render::trace_image ( task.scene, task.settings, task.camera, task.buffers );

		return;

	}

	int32_t moments = task.blur_scenes.count ( ) + 1;
	render::trace_settings share = task.settings;

	share.samples = base::max ( 1, task.settings.samples / moments );
	task.traced = render::trace_image ( task.scene, share, task.camera, task.buffers );

	for ( int32_t m = 0; task.traced && m < task.blur_scenes.count ( ); m++ ) {

		render::trace_buffers later;

		share.seed = task.settings.seed * 131u + static_cast < uint64_t > ( m + 1 );
		task.traced = render::trace_image ( task.blur_scenes [ static_cast < size_t > ( m ) ], share, task.camera, later );

		for ( size_t i = 0; task.traced && i < task.buffers.color.size ( ) && i < later.color.size ( ); i++ )
			task.buffers.color [ i ] += later.color [ i ];

	}

	for ( float& value : task.buffers.color )
		value /= static_cast < float > ( moments );

}
uint32_t models::render_task_worker ( void* argument ) {

	render_task& task = *static_cast < render_task* > ( argument );

	render_task_trace ( task );
	__atomic_store_n ( &task.done, 1, __ATOMIC_RELEASE );

	return 0;

}

void models::render_target_name ( const render_task& task, base::writer& out ) {

	if ( task.still || task.video ) {

		out.add ( task.path.get ( ) );

		return;

	}

	base::writer number;

	number.number ( task.frame + 1 );
	out.add ( task.path.get ( ) ).add ( L"\\frame_" );

	for ( int32_t pad = number.size ( ); pad < 4; pad++ )
		out.add ( L'0' );

	out.add ( number.text ( ) ).add ( L".png" );

}

bool models::editor::render_task_begin ( render_task& task, const wchar_t* path, const studio_request& request, base::writer& note ) {

	model_refresh_display ( );
	task = render_task ( );

	if ( model_display.vertices.empty ( ) || !path || !*path ) {

		note.add ( L"Open a model and give a .png, .jpg, .exr, .mp4 or folder path." );

		return false;

	}

	if ( request.width < 16 || request.height < 16 || request.width > studio_size_limit || request.height > studio_size_limit || request.samples < 1 || request.samples > studio_sample_limit || request.frames < 1 || request.frames > studio_frame_limit ) {

		note.add ( L"Size must be 16 to 4096 pixels, samples 1 to 4096 and frames 1 to 1800." );

		return false;

	}

	task.path = base::text ( path );
	task.request = request;
	task.video = base::ends_with_folded ( path, L".mp4" );
	task.exr = base::ends_with_folded ( path, L".exr" );
	task.jpeg = base::ends_with_folded ( path, L".jpg" ) || base::ends_with_folded ( path, L".jpeg" );
	task.still = request.frames == 1 && ( base::ends_with_folded ( path, L".png" ) || task.exr || task.jpeg );

	if ( task.video && ( ( request.width & 1 ) || ( request.height & 1 ) ) ) {

		note.add ( L"Video sizes must be even." );

		return false;

	}

	base::text name;
	float fps = 30.0f;

	task.clip = request.animate && model_current_clip ( name, task.clip_frames, fps, task.loops ) && task.clip_frames > 0;

	if ( task.video && !render::video_begin ( task.writer, request.width, request.height, studio_fps ) ) {

		note.add ( L"The video could not be started." );

		return false;

	}

	task.sim_start = model_sim_frame;
	task.scene_time = model_scene_time;
	task.active = true;

	return true;

}

void models::blend_poses ( const base::list < float >& from, const base::list < float >& to, float along, base::list < float >& out ) {

	out = from;

	if ( to.count ( ) != from.count ( ) )
		return;

	for ( size_t i = 0; i < out.size ( ); i++ ) {

		size_t field = i % static_cast < size_t > ( stage::mesh_vertex_floats );

		if ( field < 6 )
			out [ i ] = from [ i ] + ( to [ i ] - from [ i ] ) * along;

	}

}

void models::editor::render_task_prepare ( render_task& task ) {

	const studio_request& request = task.request;
	int32_t f = task.frame;
	const base::list < float >* source = nullptr;

	if ( model_sim_frames > 0 && request.frames > 1 )
		model_sim_frame = ( task.sim_start + f ) % model_sim_frames;

	if ( scene_animated ( ) && request.frames > 1 )
		scene_evaluate ( static_cast < float > ( model_scene_start + f ) );

	if ( task.clip ) {

		int32_t frame = request.first_frame + f * base::max ( request.frame_step, 1 );

		frame = task.loops ? frame % task.clip_frames : base::min ( frame, task.clip_frames - 1 );
		model_frame_pose ( frame, task.world );
		model_refresh_display ( );
		assets::skin_vertices ( model_display, task.world, task.posed );
		source = &task.posed;

	} else if ( ( model_animating ( ) || model_ik_active || model_constrained ) && model_skinned.count ( ) == model_display.vertices.count ( ) * stage::mesh_vertex_floats )
		source = &model_skinned;

	if ( f == 0 )
		model_trace_materials ( request, task.scene, task.slots );

	model_trace_geometry ( source, task.slots, task.scene );
	task.triangles = render::trace_triangle_count ( task.scene );
	task.settings = render::trace_settings ( );
	task.camera = render::trace_camera ( );

	float turn = request.frames > 1 ? request.turn * static_cast < float > ( f ) / static_cast < float > ( request.frames ) : 0.0f;

	model_trace_frame ( request, turn, task.scene, task.bounds, f > 0, task.settings, task.camera );
	model_camera_at ( request, f, request.frames, task.camera );

	if ( request.shutter > 0.0f && request.frames > 1 ) {

		render::trace_settings later_settings;
		render::trace_camera later;
		float later_turn = request.turn * ( static_cast < float > ( f ) + request.shutter ) / static_cast < float > ( request.frames );
		int32_t steps = 16;

		model_trace_frame ( request, later_turn, task.scene, task.bounds, true, later_settings, later );
		model_camera_at ( request, f * steps + static_cast < int32_t > ( request.shutter * steps + 0.5f ), ( request.frames - 1 ) * steps + 1, later );
		task.camera.moving = true;

		for ( int32_t k = 0; k < 3; k++ ) {

			task.camera.eye_end [ k ] = later.eye [ k ];
			task.camera.target_end [ k ] = later.target [ k ];

		}

	}

	task.camera.aperture = request.aperture;
	task.camera.focus = request.focus_distance;
	task.settings.region.low [ 0 ] = request.region [ 0 ];
	task.settings.region.low [ 1 ] = request.region [ 1 ];
	task.settings.region.high [ 0 ] = request.region [ 2 ];
	task.settings.region.high [ 1 ] = request.region [ 3 ];
	task.settings.adaptive = request.adaptive;
	task.settings.caustics = request.caustics;
	task.settings.transparent = request.transparent;
	task.realtime = request.realtime;
	task.look = model_realtime_look;
	task.gpu = request.gpu && !request.realtime;
	task.settings.fog_density = request.fog_density;
	task.settings.fog_height = request.fog_height;

	for ( int32_t k = 0; k < 3; k++ )
		task.settings.fog_color [ k ] = request.fog_color [ k ];

	if ( task.settings.sky_image ) {

		task.sky = *task.settings.sky_image;
		task.settings.sky_image = &task.sky;

		if ( task.settings.sky_sun ) {

			task.sky_sun = *task.settings.sky_sun;
			task.sky_sun.source = task.sky.rgb.data ( );
			task.settings.sky_sun = &task.sky_sun;

		}

	}

	model_scene_lights ( request, task.scene );
	task.blur_scenes.clear ( );

	bool skeleton_moves = task.clip && source == &task.posed;

	if ( request.shutter > 0.0f && request.frames > 1 && ( scene_animated ( ) || skeleton_moves ) ) {

		float base_time = static_cast < float > ( model_scene_start + f );
		base::list < float > next_posed;
		base::list < float > blended;

		if ( skeleton_moves ) {

			base::list < float > next_world;
			int32_t next = request.first_frame + ( f + 1 ) * base::max ( request.frame_step, 1 );

			next = task.loops ? next % task.clip_frames : base::min ( next, task.clip_frames - 1 );
			model_frame_pose ( next, next_world );
			assets::skin_vertices ( model_display, next_world, next_posed );

		}

		for ( int32_t s = 1; s < render_blur_steps; s++ ) {

			render::trace_scene& later = task.blur_scenes.emplace ( );
			float along = request.shutter * static_cast < float > ( s ) / static_cast < float > ( render_blur_steps - 1 );
			const base::list < float >* moment = source;

			later = task.scene;

			if ( scene_animated ( ) ) {

				scene_evaluate ( base_time + along );
				model_display_scene = -1;
				model_refresh_display ( );

			}

			if ( skeleton_moves && next_posed.count ( ) == task.posed.count ( ) ) {

				blend_poses ( task.posed, next_posed, along, blended );
				moment = &blended;

			}

			model_trace_geometry ( moment, task.slots, later );

		}

		if ( scene_animated ( ) ) {

			scene_evaluate ( base_time );
			model_display_scene = -1;
			model_refresh_display ( );

		}

	}

	model_last_blur = task.blur_scenes.count ( );
	task.settings.seed = static_cast < uint64_t > ( f + 1 );
	task.settings.stop = &task.stop;
	task.settings.rows_done = &task.rows;
	task.rows = 0;
	task.done = 0;
	task.traced = false;

}

bool models::editor::render_task_frame ( render_task& task, base::writer& note ) {

	const studio_request& request = task.request;
	const wchar_t* path = task.path.get ( );

	if ( !task.traced ) {

		note.add ( task.stop ? L"Render canceled." : L"The render failed." );

		return false;

	}

	composite_buffers ( task.buffers );

	size_t film_pixels = static_cast < size_t > ( task.buffers.width ) * static_cast < size_t > ( task.buffers.height );
	bool cut = false;
	bool keeps_alpha = task.still && !task.exr && !task.jpeg && !task.video;

	for ( size_t i = 0; i < film_pixels && i < static_cast < size_t > ( task.buffers.alpha.count ( ) ) && !cut; i++ )
		cut = task.buffers.alpha [ i ] < 0.999f;

	if ( cut && !keeps_alpha )
		for ( size_t i = 0; i < film_pixels; i++ )
			for ( int32_t k = 0; k < 3; k++ )
				task.buffers.color [ i * 3 + static_cast < size_t > ( k ) ] += task.settings.background [ k ] * ( 1.0f - task.buffers.alpha [ i ] );

	if ( cut && keeps_alpha )
		for ( size_t i = 0; i < film_pixels; i++ ) {

			float alpha = base::clamp ( task.buffers.alpha [ i ], 0.0f, 1.0f );

			for ( int32_t k = 0; k < 3; k++ ) {

				float& value = task.buffers.color [ i * 3 + static_cast < size_t > ( k ) ];

				value = alpha > 0.02f ? value / alpha : 0.0f;

			}

		}

	render::tonemap_trace ( task.buffers, task.settings.exposure, task.pixels );

	if ( cut && keeps_alpha && task.pixels.count ( ) == static_cast < int32_t > ( film_pixels * 4 ) )
		for ( size_t i = 0; i < film_pixels; i++ )
			task.pixels [ i * 4 + 3 ] = static_cast < uint8_t > ( base::clamp ( task.buffers.alpha [ i ], 0.0f, 1.0f ) * 255.0f + 0.5f );

	model_last_alpha_cut = cut;

	if ( model_line_art_on ) {

		render::line_art_pixels ( task.buffers, model_line_art, task.pixels, model_line_art_last );

		if ( task.still && task.exr )
			render::line_art_linear ( task.buffers, model_line_art, model_line_art_last );

	}

	if ( request.passes && !task.video ) {

		base::writer stem;
		const wchar_t* dot = nullptr;

		for ( const wchar_t* at = path; *at; at++ )
			if ( *at == L'.' )
				dot = at;

		for ( const wchar_t* at = path; *at && ( task.still ? at != dot : true ); at++ )
			stem.add ( *at );

		if ( !task.still )
			stem.add ( L"\\frame_" ).number ( task.frame + 1 );

		if ( !model_write_passes ( stem.text ( ), task.buffers, note ) )
			return false;

	}

	if ( task.video ) {

		render::video_frame ( task.writer, task.pixels.data ( ) );

		return true;

	}

	base::writer target;
	base::writer native;
	base::list < uint8_t > file;

	render_target_name ( task, target );
	disk::native_path ( target.text ( ), native );
	disk::make_folders ( native.text ( ) );

	if ( task.still && ( task.exr || task.jpeg ) ) {

		if ( task.exr )
			render::exr_bytes ( task.buffers.width, task.buffers.height, task.buffers.color.data ( ), task.settings.exposure, file );
		else
			render::jpeg_bytes ( task.pixels.data ( ), request.width, request.height, request.quality, file );

		if ( !disk::write_bytes ( native.text ( ), file ) ) {

			note.add ( L"Could not write " ).add ( native.text ( ) );

			return false;

		}

		return true;

	}

	if ( !render::write_png ( native.text ( ), task.pixels.data ( ), request.width, request.height ) ) {

		note.add ( L"Could not write " ).add ( native.text ( ) );

		return false;

	}

	return true;

}

bool models::editor::render_task_end ( render_task& task, base::writer& note ) {

	const studio_request& request = task.request;

	model_sim_frame = task.sim_start;
	task.active = false;

	if ( scene_animated ( ) && request.frames > 1 )
		scene_evaluate ( task.scene_time );

	if ( task.clip ) {

		model_anim_frame = -1;
		model_skin_pending = true;

	}

	if ( task.video ) {

		base::list < uint8_t > file;
		base::writer native;

		if ( model_sound.loaded && !model_sound.muted && request.frames > 1 ) {

			base::list < int16_t > mixed;

			mix_scene_sound ( model_sound, static_cast < float > ( model_scene_start ), static_cast < float > ( studio_fps ), model_scene_fps, request.frames, static_cast < float > ( studio_fps ), assets::seq_audio_rate, mixed );

			if ( !mixed.empty ( ) )
				render::video_audio ( task.writer, mixed, assets::seq_audio_rate, 2 );

		}

		render::video_finish ( task.writer, file );
		disk::native_path ( task.path.get ( ), native );
		disk::make_folders ( native.text ( ) );

		if ( !disk::write_bytes ( native.text ( ), file ) ) {

			note.add ( L"Could not write " ).add ( native.text ( ) );

			return false;

		}

	}

	note.add ( L"Rendered " ).number ( request.frames ).add ( request.frames == 1 ? L" frame" : L" frames" ).add ( L" at " ).number ( request.width ).add ( L"\x00D7" ).number ( request.height ).add ( L", " ).number ( request.samples ).add ( L" samples, " ).number ( task.triangles ).add ( L" triangles, " ).number ( task.scene.materials.count ( ) ).add ( L" materials to " ).add ( task.path.get ( ) );

	if ( task.gpu_used )
		note.add ( L", traced on the graphics card" );
	else if ( task.gpu )
		note.add ( L", traced on the processor because the graphics card tracer does not do " ).add ( task.gpu_reason ? task.gpu_reason : L"this scene" ).add ( L" yet" );

	model_gpu_reason = task.gpu && !task.gpu_used ? task.gpu_reason : nullptr;
	redraw ( 2 );

	return true;

}

bool models::editor::model_render ( const wchar_t* path, const studio_request& request, base::writer& note ) {

	if ( request.queue ) {

		studio_request queued = request;

		queued.queue = false;

		return model_render_queue ( L"add", path, queued, -1, note );

	}

	render_task& task = model_render_sync;
	bool ok = render_task_begin ( task, path, request, note );

	for ( ; ok && task.frame < request.frames; task.frame++ ) {

		render_task_prepare ( task );
		render_task_trace ( task );
		ok = render_task_frame ( task, note );

	}

	if ( ok )
		ok = render_task_end ( task, note );
	else
		model_sim_frame = task.sim_start;

	task = render_task ( );

	return ok;

}

bool models::editor::model_render_queue ( const wchar_t* op, const wchar_t* path, const studio_request& request, int32_t index, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";

	if ( base::same_text ( verb, L"add" ) ) {

		if ( !path || !*path ) {

			note.add ( L"Give the file or folder to render into." );

			return false;

		}

		if ( model_render_entries.count ( ) >= render_queue_limit ) {

			note.add ( L"The queue is full." );

			return false;

		}

		render_entry& entry = model_render_entries.emplace ( );

		entry.path = base::text ( path );
		entry.request = request;
		note.add ( L"Queued " ).add ( path ).add ( L" as job " ).number ( model_render_entries.count ( ) ).add ( model_render_now.active ? L"; it starts when the current render ends." : L"; it starts now and runs while you keep working." );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"cancel" ) ) {

		if ( !model_render_now.active ) {

			note.add ( L"Nothing is rendering." );

			return false;

		}

		model_render_now.stop = 1;
		note.add ( L"Canceling " ).add ( model_render_now.path.get ( ) );

		return true;

	}

	if ( base::same_text ( verb, L"clear" ) ) {

		int32_t dropped = model_render_entries.count ( );

		model_render_entries.clear ( );

		if ( model_render_now.active )
			model_render_now.stop = 1;

		note.add ( L"Cleared " ).number ( dropped ).add ( dropped == 1 ? L" waiting job" : L" waiting jobs" ).add ( model_render_now.active ? L" and canceled the running one." : L"." );

		return true;

	}

	if ( base::same_text ( verb, L"remove" ) ) {

		if ( index < 0 || index >= model_render_entries.count ( ) ) {

			note.add ( L"Give the waiting job's index, from 0." );

			return false;

		}

		model_render_entries.remove_at ( static_cast < size_t > ( index ) );
		note.add ( L"Removed waiting job " ).number ( index );

		return true;

	}

	if ( base::same_text ( verb, L"wait" ) ) {

		while ( model_render_now.active || !model_render_entries.empty ( ) )
			advance_render_queue ( );

		note.add ( L"The queue is empty." );

		for ( const base::text& line : model_render_log )
			note.add ( L"\n" ).add ( line.get ( ) );

		return true;

	}

	if ( model_render_now.active ) {

		int32_t rows = base::min ( static_cast < int32_t > ( model_render_now.rows ), model_render_now.request.height );

		note.add ( L"Rendering " ).add ( model_render_now.path.get ( ) ).add ( L": frame " ).number ( model_render_now.frame + 1 ).add ( L" of " ).number ( model_render_now.request.frames ).add ( L", " ).number ( rows * 100 / base::max ( model_render_now.request.height, 1 ) ).add ( L"%" );

	} else
		note.add ( L"Nothing is rendering." );

	for ( int32_t i = 0; i < model_render_entries.count ( ); i++ )
		note.add ( L"\nWaiting " ).number ( i ).add ( L": " ).add ( model_render_entries [ static_cast < size_t > ( i ) ].path.get ( ) );

	for ( const base::text& line : model_render_log )
		note.add ( L"\nDone: " ).add ( line.get ( ) );

	return true;

}

void models::editor::detach ( ) {

	render_task* tasks [ 3 ] = { &model_render_now, &model_live_task, &model_render_sync };

	for ( render_task* task : tasks ) {

		__atomic_store_n ( &task->stop, 1, __ATOMIC_RELEASE );

		if ( task->thread )
			platform::join_threads ( &task->thread, 1 );

		task->thread = nullptr;

	}

	model_render_entries.clear ( );
	render::gpu_trace_release ( model_gpu_tracer );

	for ( seq_video_cached& held : model_seq_videos ) {

		assets::video_close ( held.video );
		held = seq_video_cached ( );

	}

}

void models::editor::advance_render_queue ( ) {

	render_task& task = model_render_now;

	if ( task.active && ( task.thread || task.done ) ) {

		if ( !__atomic_load_n ( &task.done, __ATOMIC_ACQUIRE ) ) {

			redraw ( 2 );

			return;

		}

		if ( task.thread )
			platform::join_threads ( &task.thread, 1 );

		task.thread = nullptr;
		task.done = 0;

		base::writer note;
		bool ok = render_task_frame ( task, note );

		task.frame++;

		if ( !ok || task.frame >= task.request.frames ) {

			if ( ok )
				render_task_end ( task, note );
			else
				model_sim_frame = task.sim_start;

			if ( model_render_log.count ( ) >= render_log_limit )
				model_render_log.remove_at ( 0 );

			model_render_log.push ( base::text ( note.text ( ) ) );
			model_save_note = base::text ( note.text ( ) );
			task = render_task ( );

		}

		redraw ( 2 );

		return;

	}

	if ( !task.active ) {

		if ( model_render_entries.empty ( ) )
			return;

		render_entry entry = model_render_entries [ 0 ];
		base::writer note;

		model_render_entries.remove_at ( 0 );

		if ( !render_task_begin ( task, entry.path.get ( ), entry.request, note ) ) {

			model_render_log.push ( base::text ( note.text ( ) ) );
			model_save_note = base::text ( note.text ( ) );
			task = render_task ( );

			return;

		}

	}

	render_task_prepare ( task );
	task.thread = platform::start_thread ( render_task_worker, &task );

	if ( !task.thread )
		render_task_worker ( &task );

	redraw ( 2 );

}