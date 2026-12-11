#include "editor/tools/tracking_ops/tracking_ops.h"
#include "editor/tools/send_game/send_game.h"
#include "loader/images/images.h"
#include "assets/jpeg_read/jpeg_read.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool models::tracking_frame_path ( const wchar_t* pattern, int32_t index, base::writer& out ) {

	int32_t length = pattern ? base::text_length ( pattern ) : 0;
	int32_t end = -1;
	int32_t start = -1;

	out.clear ( );

	for ( int32_t i = length - 1; i >= 0 && pattern [ i ] != L'/' && pattern [ i ] != L'\\'; i-- )
		if ( pattern [ i ] >= L'0' && pattern [ i ] <= L'9' ) {

			end = i;

			break;

		}

	if ( end < 0 )
		return false;

	start = end;

	while ( start > 0 && pattern [ start - 1 ] >= L'0' && pattern [ start - 1 ] <= L'9' )
		start--;

	int64_t first = 0;

	for ( int32_t i = start; i <= end; i++ )
		first = first * 10 + ( pattern [ i ] - L'0' );

	int64_t number = first + index;
	wchar_t digits [ 24 ];
	int32_t count = 0;

	do {

		digits [ count++ ] = static_cast < wchar_t > ( L'0' + number % 10 );
		number /= 10;

	} while ( number > 0 && count < 20 );

	while ( count < end - start + 1 && count < 20 )
		digits [ count++ ] = L'0';

	for ( int32_t i = 0; i < start; i++ ) {

		const wchar_t one [ 2 ] = { pattern [ i ], 0 };

		out.add ( one );

	}

	for ( int32_t i = count - 1; i >= 0; i-- ) {

		const wchar_t one [ 2 ] = { digits [ i ], 0 };

		out.add ( one );

	}

	out.add ( pattern + end + 1 );

	return true;

}

bool models::editor::tracking_picture ( int32_t index, loader::picture& out ) {

	base::writer path;
	base::list < char > bytes;

	if ( index < 0 || index >= model_track.frames )
		return false;

	if ( model_track.video.kind != assets::video_kind::NONE ) {

		const wchar_t* problem = nullptr;

		return assets::video_frame ( model_track.video, index, out, problem ) && out.width == model_track.width && out.height == model_track.height;

	}

	if ( !tracking_frame_path ( model_track.pattern.get ( ), index, path ) || !files::read ( path.text ( ), bytes ) )
		return false;

	const uint8_t* data = reinterpret_cast < const uint8_t* > ( bytes.data ( ) );
	uint64_t size = static_cast < uint64_t > ( bytes.count ( ) );
	bool read = assets::is_jpeg ( data, size ) ? assets::decode_jpeg ( data, size, out ) : loader::decode_png ( data, size, out );

	return read && out.width == model_track.width && out.height == model_track.height;

}

bool models::editor::tracking_pyramid ( int32_t index, assets::track_pyramid& out ) {

	loader::picture picture;
	assets::track_image image;

	if ( !tracking_picture ( index, picture ) )
		return false;

	assets::track_from_bgra ( picture.bgra.data ( ), picture.width, picture.height, image );
	assets::track_build ( image, out );

	return true;

}

void models::editor::tracking_detect ( const assets::track_image& image, int32_t frame, int32_t wanted ) {

	base::list < assets::track_corner > corners;
	float spacing = base::max ( static_cast < float > ( image.width ) / 40.0f, 8.0f );

	assets::track_corners ( image, model_track.masks, wanted * 2, spacing, corners );

	for ( const assets::track_corner& corner : corners ) {

		bool taken = false;

		if ( wanted <= 0 )
			break;

		for ( const assets::track_path& path : model_track.paths )
			if ( frame < path.marks.count ( ) && path.marks [ static_cast < size_t > ( frame ) ].seen ) {

				const assets::track_mark& mark = path.marks [ static_cast < size_t > ( frame ) ];

				taken = taken || ( mark.x - corner.x ) * ( mark.x - corner.x ) + ( mark.y - corner.y ) * ( mark.y - corner.y ) < spacing * spacing;

			}

		if ( taken )
			continue;

		assets::track_path made;

		made.marks.resize ( static_cast < size_t > ( model_track.frames ) );
		made.marks [ static_cast < size_t > ( frame ) ].x = corner.x;
		made.marks [ static_cast < size_t > ( frame ) ].y = corner.y;
		made.marks [ static_cast < size_t > ( frame ) ].seen = true;
		model_track.paths.push ( static_cast < assets::track_path&& > ( made ) );
		wanted--;

	}

}

bool models::editor::model_track_camera ( const wchar_t* op, const wchar_t* text, double value, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";
	assets::track_session& session = model_track;

	if ( base::same_text ( verb, L"clear" ) ) {

		assets::video_close ( session.video );
		session = assets::track_session ( );
		note.add ( L"Tracking cleared: footage, features, masks and the solve are gone. The tracked camera in the scene stays." );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"load" ) ) {

		base::writer path;
		base::list < char > bytes;
		loader::picture first;
		bool movie = text && ( base::ends_with_folded ( text, L".avi" ) || base::ends_with_folded ( text, L".mp4" ) || base::ends_with_folded ( text, L".mov" ) || base::ends_with_folded ( text, L".m4v" ) );

		if ( movie ) {

			assets::video_file video;
			const wchar_t* problem = nullptr;

			if ( !files::read ( text, video.bytes ) ) {

				note.add ( L"Could not read " ).add ( text ).add ( L"." );

				return false;

			}

			if ( !assets::video_open ( video, problem ) || !assets::video_frame ( video, 0, first, problem ) ) {

				note.add ( L"Could not use " ).add ( text ).add ( L": " ).add ( problem ? problem : L"the first frame did not decode" ).add ( L"." );
				assets::video_close ( video );

				return false;

			}

			assets::video_close ( session.video );
			session = assets::track_session ( );
			session.pattern = base::text ( text );
			session.width = first.width;
			session.height = first.height;
			session.frames = base::min ( video.offsets.count ( ), tracking_frame_limit );
			session.video.bytes.swap ( video.bytes );
			session.video.offsets.swap ( video.offsets );
			session.video.sizes.swap ( video.sizes );
			session.video.sequence_set.swap ( video.sequence_set );
			session.video.picture_set.swap ( video.picture_set );
			session.video.kind = video.kind;
			session.video.width = video.width;
			session.video.height = video.height;
			session.video.bits = video.bits;
			session.video.top_down = video.top_down;
			session.video.length_bytes = video.length_bytes;
			assets::video_close ( video );
			session.view = true;
			note.add ( L"Loaded " ).number ( session.frames ).add ( L" frames of " ).add ( session.video.kind == assets::video_kind::MP4_H264 ? L"H.264 video" : session.video.kind == assets::video_kind::AVI_JPEG ? L"Motion-JPEG video" : L"uncompressed video" ).add ( L" at " ).number ( session.width ).add ( L"\x00D7" ).number ( session.height ).add ( L". Next: detect, track, solve." );
			redraw ( 2 );

			return session.frames >= 2;

		}

		if ( !text || !*text || !tracking_frame_path ( text, 0, path ) ) {

			note.add ( L"Give a video file (.avi, .mp4, .mov) or the first frame of a numbered PNG or JPEG sequence, like C:/shots/plate.0001.png." );

			return false;

		}

		bool read = files::read ( path.text ( ), bytes );
		const uint8_t* first_data = reinterpret_cast < const uint8_t* > ( bytes.data ( ) );
		uint64_t first_size = static_cast < uint64_t > ( bytes.count ( ) );

		if ( !read || !( assets::is_jpeg ( first_data, first_size ) ? assets::decode_jpeg ( first_data, first_size, first ) : loader::decode_png ( first_data, first_size, first ) ) ) {

			note.add ( L"Could not read " ).add ( path.text ( ) ).add ( L" as a PNG or JPEG picture." );

			return false;

		}

		assets::video_close ( session.video );
		session = assets::track_session ( );
		session.pattern = base::text ( text );
		session.width = first.width;
		session.height = first.height;
		session.frames = 1;

		while ( session.frames < tracking_frame_limit && tracking_frame_path ( text, session.frames, path ) && path_exists ( path.text ( ) ) )
			session.frames++;

		session.view = true;
		note.add ( L"Loaded " ).number ( session.frames ).add ( session.frames == 1 ? L" frame" : L" frames" ).add ( L" of footage at " ).number ( session.width ).add ( L"\x00D7" ).number ( session.height ).add ( L". Next: detect, track, solve." );
		redraw ( 2 );

		return session.frames >= 2;

	}

	if ( base::same_text ( verb, L"state" ) ) {

		int32_t placed = 0;

		for ( uint8_t each : session.solution.placed )
			placed += each ? 1 : 0;

		if ( session.frames == 0 ) {

			note.add ( L"No footage loaded. Load the first frame of a numbered PNG sequence to start camera tracking." );

			return true;

		}

		note.add ( L"Footage: " ).number ( session.frames ).add ( L" frames at " ).number ( session.width ).add ( L"\x00D7" ).number ( session.height ).add ( L"; " ).number ( session.paths.count ( ) ).add ( L" features" ).add ( session.tracked ? L", tracked; " : L", not tracked yet; " ).number ( session.masks.count ( ) ).add ( session.masks.count ( ) == 1 ? L" mask; " : L" masks; " );

		if ( session.solved )
			note.add ( L"solved " ).number ( session.solution.solved ).add ( L" frames and " ).number ( placed ).add ( L" points with " ).fixed ( static_cast < float > ( session.solution.error ), 2 ).add ( L" px average error." );
		else
			note.add ( L"not solved." );

		return true;

	}

	if ( session.frames < 2 ) {

		note.add ( L"Load footage first (op load with the first frame of a PNG sequence)." );

		return false;

	}

	if ( base::same_text ( verb, L"view" ) ) {

		session.view = value < 0.0 ? !session.view : value != 0.0;
		session.shown = -1;
		note.add ( session.view ? L"The viewport shows the footage with its tracked features." : L"The viewport shows the scene again." );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"frame" ) ) {

		session.frame = base::clamp ( static_cast < int32_t > ( value ), 0, session.frames - 1 );
		note.add ( L"Footage frame " ).number ( session.frame + 1 ).add ( L" of " ).number ( session.frames ).add ( L"." );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"mask" ) ) {

		double box [ 4 ] = { };
		plugin::words line = { text ? text : L"" };
		wchar_t word [ 32 ];
		int32_t given = 0;

		if ( text && base::same_text ( text, L"clear" ) ) {

			session.masks.clear ( );
			note.add ( L"Masks cleared." );
			redraw ( 2 );

			return true;

		}

		while ( given < 4 && line.next ( word, 32 ) && base::parse_real ( word, box [ given ] ) )
			given++;

		if ( given < 4 || box [ 2 ] <= box [ 0 ] || box [ 3 ] <= box [ 1 ] ) {

			note.add ( L"Give a mask as left top right bottom from 0 to 1, like 0.4 0.5 0.6 1, or clear." );

			return false;

		}

		assets::track_mask made;

		made.low [ 0 ] = static_cast < float > ( box [ 0 ] );
		made.low [ 1 ] = static_cast < float > ( box [ 1 ] );
		made.high [ 0 ] = static_cast < float > ( box [ 2 ] );
		made.high [ 1 ] = static_cast < float > ( box [ 3 ] );
		session.masks.push ( made );

		int32_t dropped = 0;

		for ( int32_t p = session.paths.count ( ) - 1; p >= 0; p-- ) {

			bool inside = false;

			for ( const assets::track_mark& mark : session.paths [ static_cast < size_t > ( p ) ].marks )
				inside = inside || ( mark.seen && assets::track_masked ( session.masks, session.width, session.height, mark.x, mark.y ) );

			if ( inside ) {

				session.paths.remove_at ( static_cast < size_t > ( p ) );
				dropped++;

			}

		}

		session.solved = false;
		note.add ( L"Mask added; " ).number ( dropped ).add ( L" features inside masks were dropped. Features are never detected or kept there." );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"detect" ) ) {

		assets::track_pyramid pyramid;
		int32_t wanted = value > 0.0 ? base::clamp ( static_cast < int32_t > ( value ), 12, 2000 ) : tracking_feature_count;

		if ( !tracking_pyramid ( 0, pyramid ) ) {

			note.add ( L"The first frame could not be read." );

			return false;

		}

		session.paths.clear ( );
		session.tracked = false;
		session.solved = false;
		tracking_detect ( pyramid.levels [ 0 ], 0, wanted );
		note.add ( L"Detected " ).number ( session.paths.count ( ) ).add ( L" features on the first frame, away from the masks." );
		redraw ( 2 );

		return !session.paths.empty ( );

	}

	if ( base::same_text ( verb, L"track" ) ) {

		assets::track_pyramid before;
		assets::track_pyramid after;
		int32_t wanted = value > 0.0 ? base::clamp ( static_cast < int32_t > ( value ), 12, 2000 ) : tracking_feature_count;
		int32_t reached = 0;

		if ( !tracking_pyramid ( 0, before ) ) {

			note.add ( L"The first frame could not be read." );

			return false;

		}

		if ( session.paths.empty ( ) )
			tracking_detect ( before.levels [ 0 ], 0, wanted );

		for ( assets::track_path& path : session.paths )
			for ( int32_t f = 1; f < path.marks.count ( ); f++ )
				path.marks [ static_cast < size_t > ( f ) ].seen = false;

		for ( int32_t f = 0; f + 1 < session.frames; f++ ) {

			int32_t alive = 0;

			if ( !tracking_pyramid ( f + 1, after ) )
				break;

			for ( assets::track_path& path : session.paths ) {

				const assets::track_mark& from = path.marks [ static_cast < size_t > ( f ) ];
				assets::track_mark& to = path.marks [ static_cast < size_t > ( f + 1 ) ];

				if ( !from.seen )
					continue;

				to.seen = assets::track_step ( before, after, from.x, from.y, to.x, to.y ) && !assets::track_masked ( session.masks, session.width, session.height, to.x, to.y );
				alive += to.seen ? 1 : 0;

			}

			if ( alive < wanted * 6 / 10 )
				tracking_detect ( after.levels [ 0 ], f + 1, wanted - alive );

			before = after;
			reached = f + 1;

		}

		int32_t long_lived = 0;

		for ( const assets::track_path& path : session.paths ) {

			int32_t seen = 0;

			for ( const assets::track_mark& mark : path.marks )
				seen += mark.seen ? 1 : 0;

			long_lived += seen >= session.frames / 2 ? 1 : 0;

		}

		session.tracked = reached == session.frames - 1;
		session.solved = false;
		note.add ( L"Tracked " ).number ( session.paths.count ( ) ).add ( L" features through " ).number ( reached + 1 ).add ( L" of " ).number ( session.frames ).add ( L" frames; " ).number ( long_lived ).add ( L" last for at least half the shot." );
		redraw ( 2 );

		return session.tracked;

	}

	if ( base::same_text ( verb, L"solve" ) ) {

		const wchar_t* problem = nullptr;

		if ( value > 0.0 )
			session.focal_mm = value;

		double focal = session.focal_mm / session.sensor_mm * static_cast < double > ( session.width );

		session.solved = session.tracked && assets::track_solve ( session.paths, session.frames, session.width, session.height, focal, session.solution, problem );

		if ( !session.solved ) {

			note.add ( L"The camera could not be solved: " ).add ( !session.tracked ? L"track the features first" : ( problem ? problem : L"unknown reason" ) ).add ( L"." );

			return false;

		}

		int32_t placed = 0;

		for ( uint8_t each : session.solution.placed )
			placed += each ? 1 : 0;

		note.add ( L"Solved the camera for " ).number ( session.solution.solved ).add ( L" of " ).number ( session.frames ).add ( L" frames with a " ).fixed ( static_cast < float > ( session.focal_mm ), 1 ).add ( L" mm lens: " ).number ( placed ).add ( L" points in 3D, " ).fixed ( static_cast < float > ( session.solution.error ), 2 ).add ( L" px average error. Apply puts the camera in the scene." );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"apply" ) ) {

		if ( !session.solved ) {

			note.add ( L"Solve the camera first." );

			return false;

		}

		const assets::track_solution& solution = session.solution;
		double spread = 0.0;
		int32_t counted = 0;
		double origin [ 3 ];

		assets::track_center ( solution.cameras [ static_cast < size_t > ( solution.first_key ) ], origin );

		for ( int32_t p = 0; p < session.paths.count ( ); p++ )
			if ( solution.placed [ static_cast < size_t > ( p ) ] ) {

				const double* point = solution.points.data ( ) + static_cast < size_t > ( p ) * 3;

				spread += math::sqrt ( ( point [ 0 ] - origin [ 0 ] ) * ( point [ 0 ] - origin [ 0 ] ) + ( point [ 1 ] - origin [ 1 ] ) * ( point [ 1 ] - origin [ 1 ] ) + ( point [ 2 ] - origin [ 2 ] ) * ( point [ 2 ] - origin [ 2 ] ) );
				counted++;

			}

		double scale = counted > 0 && spread > 1e-9 ? static_cast < double > ( tracking_scene_size ) * static_cast < double > ( counted ) / spread : 1.0;

		auto to_scene = [ & ] ( const double* vision, float* out ) {

			out [ 0 ] = static_cast < float > ( ( vision [ 2 ] - origin [ 2 ] ) * scale );
			out [ 1 ] = static_cast < float > ( -( vision [ 0 ] - origin [ 0 ] ) * scale );
			out [ 2 ] = static_cast < float > ( -( vision [ 1 ] - origin [ 1 ] ) * scale );

		};

		base::writer quiet;
		scene_ref found = scene_find ( tracking_camera_name );
		float half = static_cast < float > ( session.sensor_mm * 0.5 / session.focal_mm ) * static_cast < float > ( session.height ) / static_cast < float > ( session.width );

		if ( found.kind != scene_kind::CAMERA ) {

			if ( found.kind != scene_kind::NONE || model_cameras.count ( ) >= scene_item_limit ) {

				note.add ( L"The scene has no room for a camera named " ).add ( tracking_camera_name ).add ( L"." );

				return false;

			}

			scene_camera made;

			made.name = base::text ( tracking_camera_name );
			model_cameras.push ( static_cast < scene_camera&& > ( made ) );
			found = scene_find ( tracking_camera_name );

		}

		model_scene_animate ( L"clear_item", tracking_camera_name, nullptr, nullptr, -1.0, quiet );
		model_cameras [ static_cast < size_t > ( found.index ) ].field = base::clamp ( 2.0f * math::atan ( half ) * 57.29577951f, 1.0f, 170.0f );

		int32_t keyed = 0;
		const wchar_t* properties [ 6 ] = { L"x", L"y", L"z", L"target_x", L"target_y", L"target_z" };

		for ( int32_t f = 0; f < session.frames; f++ ) {

			const assets::track_pose& pose = solution.cameras [ static_cast < size_t > ( f ) ];
			double center [ 3 ];
			double ahead [ 3 ];
			float values [ 6 ];

			if ( !pose.solved )
				continue;

			assets::track_center ( pose, center );

			for ( int32_t k = 0; k < 3; k++ )
				ahead [ k ] = center [ k ] + pose.turn [ 6 + k ] * static_cast < double > ( tracking_scene_size ) / scale;

			to_scene ( center, values );
			to_scene ( ahead, values + 3 );

			for ( int32_t k = 0; k < 6; k++ ) {

				base::writer key;

				key.number ( model_scene_start + f ).add ( L" " ).fixed ( values [ k ], 4 );
				model_scene_animate ( L"key", tracking_camera_name, properties [ k ], key.text ( ), -1.0, quiet );

			}

			if ( keyed == 0 )
				for ( int32_t k = 0; k < 3; k++ ) {

					model_cameras [ static_cast < size_t > ( found.index ) ].eye [ k ] = values [ k ];
					model_cameras [ static_cast < size_t > ( found.index ) ].target [ k ] = values [ 3 + k ];

				}

			keyed++;

		}

		int32_t markers = 0;

		for ( int32_t p = 0; p < session.paths.count ( ) && markers < tracking_marker_limit; p++ ) {

			if ( !solution.placed [ static_cast < size_t > ( p ) ] )
				continue;

			float at [ 3 ];
			base::writer name;
			base::writer place;

			to_scene ( solution.points.data ( ) + static_cast < size_t > ( p ) * 3, at );
			name.add ( L"track_" ).number ( markers + 1 );
			place.fixed ( at [ 0 ], 3 ).add ( L" " ).fixed ( at [ 1 ], 3 ).add ( L" " ).fixed ( at [ 2 ], 3 );

			if ( scene_find ( name.text ( ) ).kind == scene_kind::NONE ) {

				if ( !model_scene_node ( L"empty", name.text ( ), place.text ( ), quiet ) )
					break;

				model_scene_node ( L"collection", name.text ( ), tracking_collection, quiet );

			} else
				model_scene_node ( L"place", name.text ( ), place.text ( ), quiet );

			markers++;

		}

		model_scene_end = base::max ( model_scene_end, model_scene_start + session.frames - 1 );
		model_scene_revision++;
		redraw ( 2 );
		note.add ( L"Put " ).add ( tracking_camera_name ).add ( L" in the scene with " ).number ( keyed ).add ( L" keyed frames, and " ).number ( markers ).add ( L" empties in the " ).add ( tracking_collection ).add ( L" collection at tracked points. The scene is scaled so the points sit about " ).number ( static_cast < int32_t > ( tracking_scene_size ) ).add ( L" units from the first camera." );

		return keyed > 0;

	}

	note.add ( L"Unknown op " ).add ( verb ).add ( L"; use state, load, mask, detect, track, solve, apply, view, frame or clear." );

	return false;

}

void models::editor::draw_track_view ( math::rect view ) {

	assets::track_session& session = model_track;

	if ( !session.view || session.frames < 1 || session.width < 1 || session.height < 1 )
		return;

	plugin::painter& c = paint ( );
	int32_t frame = base::clamp ( session.frame, 0, session.frames - 1 );

	if ( ( session.shown != frame || model_picture_owner != 3 ) && gpu ) {

		loader::picture picture;

		if ( tracking_picture ( frame, picture ) ) {

			gpu->picture_upload ( picture.bgra.data ( ), picture.width, picture.height );
			model_picture_owner = 3;
			session.shown = frame;

		}

	}

	float fit = base::min ( view.w / static_cast < float > ( session.width ), view.h / static_cast < float > ( session.height ) );
	math::rect shot ( math::round ( view.x + ( view.w - static_cast < float > ( session.width ) * fit ) * 0.5f ), math::round ( view.y + ( view.h - static_cast < float > ( session.height ) * fit ) * 0.5f ), static_cast < float > ( session.width ) * fit, static_cast < float > ( session.height ) * fit );

	c.fill ( view, 0.0f, ink ( tone::SUNKEN ) );

	if ( model_picture_owner == 3 )
		c.picture ( shot, math::rect ( 0.0f, 0.0f, 1.0f, 1.0f ), false, 1.0f, 1.0f );

	c.push_clip ( shot );

	for ( const assets::track_mask& mask : session.masks ) {

		math::rect box ( shot.x + mask.low [ 0 ] * shot.w, shot.y + mask.low [ 1 ] * shot.h, ( mask.high [ 0 ] - mask.low [ 0 ] ) * shot.w, ( mask.high [ 1 ] - mask.low [ 1 ] ) * shot.h );

		c.outline ( box, 0.0f, ink ( tone::DANGER ).fade ( 0.18f ), 1.0f, ink ( tone::DANGER ) );

	}

	for ( int32_t p = 0; p < session.paths.count ( ); p++ ) {

		const assets::track_path& path = session.paths [ static_cast < size_t > ( p ) ];

		if ( frame >= path.marks.count ( ) || !path.marks [ static_cast < size_t > ( frame ) ].seen )
			continue;

		const assets::track_mark& mark = path.marks [ static_cast < size_t > ( frame ) ];
		bool placed = session.solved && p < session.solution.placed.count ( ) && session.solution.placed [ static_cast < size_t > ( p ) ];
		math::vec2 at ( shot.x + mark.x * fit, shot.y + mark.y * fit );

		c.ring ( at, 5.0f, 1.5f, 0.0f, 6.2831853f, placed ? ink ( tone::SUCCESS ) : ink ( tone::ACCENT ) );
		c.circle ( at, 1.5f, placed ? ink ( tone::SUCCESS ) : ink ( tone::ACCENT ) );

	}

	c.pop_clip ( );

	base::writer badge;

	badge.add ( L"Footage  " ).number ( frame + 1 ).add ( L" / " ).number ( session.frames ).add ( L"   " ).number ( session.paths.count ( ) ).add ( L" features" );

	if ( session.solved )
		badge.add ( L"   solved " ).fixed ( static_cast < float > ( session.solution.error ), 2 ).add ( L" px" );

	float badge_w = c.measure ( badge.text ( ), render::font::SMALL ) + 20.0f;
	math::rect box ( view.x + 60.0f, view.bottom ( ) - 84.0f, badge_w, 24.0f );

	c.outline ( box, metric::radius, ink ( tone::PANEL ).fade ( 0.92f ), 1.0f, ink ( tone::LINE ) );
	c.text ( badge.text ( ), render::font::SMALL, math::vec2 ( box.x + 10.0f, box.center ( ).y ), ink ( tone::INK_SOFT ) );

}