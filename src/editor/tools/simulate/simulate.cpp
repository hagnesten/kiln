#include "editor/tools/simulate/simulate.h"
#include "editor/tools/modifiers/modifiers.h"
#include "editor/tools/scene_nodes/scene_nodes.h"
#include "assets/simulate/forces/forces.h"
#include "assets/simulate/rigid/rigid.h"
#include "assets/simulate/deform/deform.h"
#include "assets/simulate/mesh_collide/mesh_collide.h"
#include "assets/simulate/particles/particles.h"
#include "assets/simulate/display/display.h"
#include "assets/simulate/fluid/fluid.h"
#include "assets/simulate/smoke/smoke.h"
#include "render/trace/volume/volume.h"
#include "assets/modifiers/basic/basic.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void models::append_mod_mesh ( assets::mod_mesh& into, const assets::mod_mesh& from ) {

	uint32_t offset = static_cast < uint32_t > ( into.positions.count ( ) / 3 );
	int32_t count = from.positions.count ( ) / 3;

	for ( float value : from.positions )
		into.positions.push ( value );

	for ( int32_t v = 0; v < count; v++ )
		for ( int32_t k = 0; k < 3; k++ )
			into.normals.push ( from.normals.count ( ) == from.positions.count ( ) ? from.normals [ static_cast < size_t > ( v * 3 + k ) ] : ( k == 2 ? 1.0f : 0.0f ) );

	if ( !into.uvs.empty ( ) || into.positions.count ( ) == from.positions.count ( ) )
		for ( int32_t v = 0; v < count; v++ )
			for ( int32_t k = 0; k < 2; k++ )
				into.uvs.push ( from.uvs.count ( ) == count * 2 ? from.uvs [ static_cast < size_t > ( v * 2 + k ) ] : 0.0f );

	for ( uint32_t index : from.triangles )
		into.triangles.push ( index + offset );

}

void models::matrix_from_floats ( const float* m, scene_matrix& out ) {

	for ( int32_t k = 0; k < 12; k++ )
		out.m [ k ] = m [ k ];

}

void models::editor::sim_plain_mesh ( int32_t object, assets::mod_mesh& out ) {

	const scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	base::list < assets::modifier_input > inputs;
	uint64_t key = 0;
	base::text problem;

	if ( item.generator.kind != generator_kind::NONE ) {

		out = assets::mod_mesh ( );
		generator_mesh ( object, out, nullptr );

	} else
		geometry_mesh ( *scene_geometry ( item ), out );

	if ( !item.modifiers.empty ( ) ) {

		modifier_inputs ( object, inputs, key );
		assets::evaluate_stack ( out, item.modifiers, inputs, problem );

	} else if ( out.normals.count ( ) != out.positions.count ( ) )
		assets::mesh_normals ( out );

}

void models::editor::sim_world_mesh ( int32_t object, assets::mod_mesh& out, scene_matrix& world ) {

	sim_plain_mesh ( object, out );
	scene_world ( scene_ref { scene_kind::OBJECT, object }, world );
	transform_mod_mesh ( out, world );

}

bool models::editor::sim_trace_volume ( int32_t object, render::trace_scene& scene ) {

	const scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	const assets::sim_cache& cache = item.baked;

	if ( item.sim.kind != assets::sim_kind::SMOKE || cache.frames <= 0 || cache.heat.empty ( ) )
		return false;

	render::trace_volume& volume = scene.volumes.emplace ( );
	int32_t frame = base::clamp ( model_sim_frame, 0, cache.frames - 1 );
	size_t offset = static_cast < size_t > ( frame ) * static_cast < size_t > ( cache.stride );

	for ( int32_t k = 0; k < 3; k++ ) {

		volume.low [ k ] = cache.bounds [ k ];
		volume.high [ k ] = cache.bounds [ 3 + k ];
		volume.size [ k ] = cache.grid [ k ];
		volume.color [ k ] = 0.55f + item.color [ k ] * 0.35f;

	}

	volume.density.resize ( static_cast < size_t > ( cache.stride ) );
	volume.heat.resize ( static_cast < size_t > ( cache.stride ) );

	for ( int32_t c = 0; c < cache.stride; c++ ) {

		volume.density [ static_cast < size_t > ( c ) ] = cache.data [ offset + static_cast < size_t > ( c ) ];
		volume.heat [ static_cast < size_t > ( c ) ] = cache.heat [ offset + static_cast < size_t > ( c ) ];

	}

	volume.scale = 0.35f;
	volume.fire = base::max ( item.sim.values [ 6 ], 0.0f );
	render::volume_prepare ( volume );

	return true;

}

void models::editor::scene_sim_world ( assets::sim_world& out ) {

	out = assets::sim_world ( );

	for ( int32_t e = 0; e < model_empties.count ( ); e++ ) {

		const scene_empty& empty = model_empties [ static_cast < size_t > ( e ) ];

		if ( empty.field.kind == assets::field_kind::NONE )
			continue;

		scene_matrix world;
		assets::sim_field field = empty.field;
		float origin [ 3 ] = { };
		float up [ 3 ] = { 0.0f, 0.0f, 1.0f };

		scene_world ( scene_ref { scene_kind::EMPTY, e }, world );
		matrix_point ( world, origin, field.position );
		matrix_vector ( world, up, field.axis );

		float length = math::sqrt ( field.axis [ 0 ] * field.axis [ 0 ] + field.axis [ 1 ] * field.axis [ 1 ] + field.axis [ 2 ] * field.axis [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			field.axis [ k ] = length > 1e-6f ? field.axis [ k ] / length : ( k == 2 ? 1.0f : 0.0f );

		out.fields.push ( field );

	}

	for ( int32_t o = 0; o < model_objects.count ( ); o++ ) {

		const scene_object& item = model_objects [ static_cast < size_t > ( o ) ];

		if ( item.sim.kind != assets::sim_kind::PASSIVE || !scene_shown ( item.links ) )
			continue;

		assets::mod_mesh mesh;
		scene_matrix world;
		float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
		float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

		sim_world_mesh ( o, mesh, world );

		for ( int32_t v = 0; v + 2 < mesh.positions.count ( ); v += 3 )
			for ( int32_t k = 0; k < 3; k++ ) {

				low [ k ] = base::min ( low [ k ], mesh.positions [ static_cast < size_t > ( v + k ) ] );
				high [ k ] = base::max ( high [ k ], mesh.positions [ static_cast < size_t > ( v + k ) ] );

			}

		if ( low [ 0 ] > high [ 0 ] )
			continue;

		float half [ 3 ] = { ( high [ 0 ] - low [ 0 ] ) * 0.5f, ( high [ 1 ] - low [ 1 ] ) * 0.5f, ( high [ 2 ] - low [ 2 ] ) * 0.5f };

		if ( half [ 2 ] < 0.15f * base::max ( half [ 0 ], half [ 1 ] ) ) {

			out.ground = base::max ( out.ground, high [ 2 ] );

			continue;

		}

		assets::sim_collider& collider = out.colliders.emplace ( );

		for ( int32_t k = 0; k < 3; k++ )
			collider.center [ k ] = ( low [ k ] + high [ k ] ) * 0.5f;

		collider.radius = ( half [ 0 ] + half [ 1 ] + half [ 2 ] ) / 3.0f;

		int32_t corners = 0;
		bool flat_sided = true;

		for ( int32_t v = 0; v + 2 < mesh.positions.count ( ); v += 3 ) {

			int32_t planes = 0;

			for ( int32_t k = 0; k < 3; k++ ) {

				float value = mesh.positions [ static_cast < size_t > ( v + k ) ];
				float slack = base::max ( half [ k ] * 0.02f, 1e-4f );

				planes += value - low [ k ] < slack || high [ k ] - value < slack ? 1 : 0;

			}

			flat_sided = flat_sided && planes > 0;
			corners += planes == 3 ? 1 : 0;

		}

		collider.box = flat_sided && corners >= 8;

		for ( int32_t k = 0; k < 3; k++ )
			collider.half [ k ] = half [ k ];

		if ( !collider.box )
			assets::build_mesh_collider ( mesh.positions, mesh.triangles, collider );

	}

}

bool models::editor::sim_rigid_matrix ( int32_t object, scene_matrix& out ) {

	const scene_object& item = model_objects [ static_cast < size_t > ( object ) ];

	if ( item.sim.kind != assets::sim_kind::RIGID || item.baked.frames <= 0 || item.baked.stride != 7 )
		return false;

	int32_t frame = base::clamp ( model_sim_frame, 0, item.baked.frames - 1 );
	const float* at = item.baked.data.data ( ) + frame * 7;
	float rotation [ 9 ];
	scene_matrix delta;
	scene_matrix start;

	assets::quat_matrix ( at + 3, rotation );

	for ( int32_t r = 0; r < 3; r++ ) {

		float moved = at [ r ];

		for ( int32_t c = 0; c < 3; c++ ) {

			delta.m [ r * 4 + c ] = rotation [ r * 3 + c ];
			moved -= rotation [ r * 3 + c ] * item.baked.origin [ c ];

		}

		delta.m [ r * 4 + 3 ] = moved;

	}

	matrix_from_floats ( item.baked.start, start );
	matrix_multiply ( delta, start, out );

	return true;

}

void models::editor::sim_apply_mesh ( int32_t object, assets::mod_mesh& mesh ) {

	const scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	const assets::sim_cache& cache = item.baked;

	if ( cache.frames <= 0 )
		return;

	scene_matrix start;
	scene_matrix inverse;
	int32_t frame = base::clamp ( model_sim_frame, 0, cache.frames - 1 );

	matrix_from_floats ( cache.start, start );

	if ( !matrix_invert ( start, inverse ) )
		return;

	if ( item.sim.kind == assets::sim_kind::CLOTH || item.sim.kind == assets::sim_kind::SOFT || item.sim.kind == assets::sim_kind::NONE ) {

		if ( cache.stride != mesh.positions.count ( ) )
			return;

		const float* read = cache.data.data ( ) + static_cast < size_t > ( frame ) * static_cast < size_t > ( cache.stride );

		for ( int32_t v = 0; v + 2 < cache.stride; v += 3 )
			matrix_point ( inverse, read + v, mesh.positions.data ( ) + v );

		assets::mesh_normals ( mesh );

		return;

	}

	assets::mod_mesh extra;

	if ( item.sim.kind == assets::sim_kind::FLUID && assets::fluid_surface ( cache, frame, extra ) )
		model_fluid_meshed = true;
	else if ( item.sim.kind == assets::sim_kind::PARTICLES || item.sim.kind == assets::sim_kind::FLUID )
		assets::particle_shapes ( cache, frame, extra );
	else if ( item.sim.kind == assets::sim_kind::SMOKE )
		assets::smoke_shapes ( cache, frame, extra );
	else if ( item.sim.kind == assets::sim_kind::HAIR )
		assets::hair_shapes ( cache, frame, item.sim.values [ 4 ], extra );
	else
		return;

	for ( int32_t v = 0; v + 2 < extra.positions.count ( ); v += 3 ) {

		matrix_point ( inverse, extra.positions.data ( ) + v, extra.positions.data ( ) + v );
		matrix_vector ( inverse, extra.normals.data ( ) + v, extra.normals.data ( ) + v );

		float* n = extra.normals.data ( ) + v;
		float length = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );

		for ( int32_t k = 0; length > 1e-9f && k < 3; k++ )
			n [ k ] /= length;

	}

	if ( item.sim.kind == assets::sim_kind::FLUID )
		mesh = assets::mod_mesh ( );

	append_mod_mesh ( mesh, extra );

}

void models::editor::advance_simulation ( ) {

	if ( !model_sim_playing || model_sim_frames <= 0 ) {

		model_sim_clock = 0.0;

		return;

	}

	double elapsed = model_sim_clock > 0.0 ? base::min ( clock - model_sim_clock, 0.25 ) : 0.0;

	model_sim_clock = clock;
	model_sim_time += elapsed;

	int32_t frame = static_cast < int32_t > ( model_sim_time * 24.0 ) % model_sim_frames;

	if ( frame != model_sim_frame ) {

		model_sim_frame = frame;
		model_scene_revision++;

	}

	redraw ( 2 );

}

bool models::editor::model_sim_bake_volume ( int32_t object, const assets::mod_mesh& mesh, const assets::sim_world& world, int32_t frames, assets::sim_cache& out ) {

	const scene_object& item = model_objects [ static_cast < size_t > ( object ) ];

	if ( item.sim.kind == assets::sim_kind::FLUID )
		return assets::fluid_bake ( item.sim, mesh, world, frames, out );

	if ( item.sim.kind == assets::sim_kind::SMOKE )
		return assets::smoke_bake ( item.sim, mesh, world, frames, out );

	return false;

}

bool models::editor::model_sim_bake ( int32_t frames, base::writer& note ) {

	frames = base::clamp ( frames > 0 ? frames : sim_default_frames, 2, assets::sim_frame_limit );

	int32_t kept_frames = 0;

	for ( scene_object& item : model_objects ) {

		if ( item.sim.kind == assets::sim_kind::NONE )
			kept_frames = base::max ( kept_frames, item.baked.frames );
		else
			item.baked = assets::sim_cache ( );

	}

	model_sim_frames = 0;

	assets::sim_world world;
	base::list < assets::sim_body > bodies;
	base::list < int32_t > owners;
	base::list < float > starts;
	int32_t baked = 0;
	int32_t skipped = 0;

	scene_sim_world ( world );

	for ( int32_t o = 0; o < model_objects.count ( ); o++ ) {

		scene_object& item = model_objects [ static_cast < size_t > ( o ) ];

		if ( item.sim.kind == assets::sim_kind::NONE || item.sim.kind == assets::sim_kind::PASSIVE || !scene_shown ( item.links ) )
			continue;

		assets::mod_mesh mesh;
		scene_matrix start;
		assets::sim_cache cache;
		bool made = false;

		sim_world_mesh ( o, mesh, start );

		if ( item.sim.kind == assets::sim_kind::RIGID ) {

			float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
			float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

			for ( int32_t v = 0; v + 2 < mesh.positions.count ( ); v += 3 )
				for ( int32_t k = 0; k < 3; k++ ) {

					low [ k ] = base::min ( low [ k ], mesh.positions [ static_cast < size_t > ( v + k ) ] );
					high [ k ] = base::max ( high [ k ], mesh.positions [ static_cast < size_t > ( v + k ) ] );

				}

			if ( low [ 0 ] > high [ 0 ] ) {

				skipped++;

				continue;

			}

			assets::sim_body& body = bodies.emplace ( );

			for ( int32_t k = 0; k < 3; k++ ) {

				body.center [ k ] = ( low [ k ] + high [ k ] ) * 0.5f;
				body.half [ k ] = base::max ( ( high [ k ] - low [ k ] ) * 0.5f, 0.01f );

			}

			body.mass = base::max ( item.sim.values [ 0 ], 0.001f );
			body.bounce = base::clamp ( item.sim.values [ 1 ], 0.0f, 1.0f );
			body.friction = base::clamp ( item.sim.values [ 2 ], 0.0f, 2.0f );
			body.spin [ 0 ] = item.sim.values [ 3 ];
			body.spin [ 1 ] = item.sim.values [ 3 ] * 0.6f;
			body.radius = ( body.half [ 0 ] + body.half [ 1 ] + body.half [ 2 ] ) / 3.0f;
			owners.push ( o );

			for ( int32_t k = 0; k < 12; k++ )
				starts.push ( start.m [ k ] );

			continue;

		}

		if ( item.sim.kind == assets::sim_kind::CLOTH || item.sim.kind == assets::sim_kind::SOFT )
			made = assets::deform_bake ( item.sim, mesh, world, frames, cache );
		else if ( item.sim.kind == assets::sim_kind::PARTICLES )
			made = assets::particles_bake ( item.sim, mesh, world, frames, cache );
		else if ( item.sim.kind == assets::sim_kind::HAIR )
			made = assets::hair_bake ( item.sim, mesh, world, frames, cache );
		else
			made = model_sim_bake_volume ( o, mesh, world, frames, cache );

		if ( !made ) {

			skipped++;

			continue;

		}

		for ( int32_t k = 0; k < 12; k++ )
			cache.start [ k ] = start.m [ k ];

		cache.serial = ++model_sim_serial;
		item.baked = static_cast < assets::sim_cache&& > ( cache );
		baked++;

	}

	if ( !bodies.empty ( ) ) {

		assets::sim_cache all;

		for ( const assets::sim_collider& collider : world.colliders ) {

			assets::sim_body& wall = bodies.emplace ( );

			for ( int32_t k = 0; k < 3; k++ )
				wall.center [ k ] = collider.center [ k ];

			wall.radius = collider.radius;
			wall.half [ 0 ] = wall.half [ 1 ] = wall.half [ 2 ] = collider.radius;			wall.moving = false;

		}

		assets::sim_world rigid_world = world;

		rigid_world.colliders.clear ( );
		assets::rigid_bake ( bodies, rigid_world, frames, all );

		for ( int32_t b = 0; b < owners.count ( ); b++ ) {

			scene_object& item = model_objects [ static_cast < size_t > ( owners [ static_cast < size_t > ( b ) ] ) ];
			assets::sim_cache& cache = item.baked;

			cache.frames = all.frames;
			cache.stride = 7;
			cache.serial = ++model_sim_serial;
			cache.data.resize ( static_cast < size_t > ( all.frames * 7 ) );

			for ( int32_t f = 0; f < all.frames; f++ )
				for ( int32_t k = 0; k < 7; k++ )
					cache.data [ static_cast < size_t > ( f * 7 + k ) ] = all.data [ static_cast < size_t > ( f * all.stride + b * 7 + k ) ];

			for ( int32_t k = 0; k < 12; k++ )
				cache.start [ k ] = starts [ static_cast < size_t > ( b * 12 + k ) ];

			for ( int32_t k = 0; k < 3; k++ )
				cache.origin [ k ] = all.data [ static_cast < size_t > ( b * 7 + k ) ];

			baked++;

		}

	}

	model_sim_frames = base::max ( baked ? frames : 0, kept_frames );
	model_sim_frame = base::clamp ( model_sim_frame, 0, base::max ( model_sim_frames - 1, 0 ) );
	model_scene_revision++;

	if ( !baked ) {

		note.add ( L"Nothing to bake. Give an object a simulation first with op set, like set Cube rigid." );

		return false;

	}

	note.add ( L"Baked " ).number ( baked ).add ( baked == 1 ? L" simulation over " : L" simulations over " ).number ( frames ).add ( L" frames" );

	if ( skipped )
		note.add ( L", skipped " ).number ( skipped );

	if ( !world.fields.empty ( ) )
		note.add ( L", with " ).number ( world.fields.count ( ) ).add ( world.fields.count ( ) == 1 ? L" force field" : L" force fields" );

	note.add ( L". Use op frame or play to see it." );

	return true;

}

bool models::editor::model_simulate ( const wchar_t* op, const wchar_t* name, const wchar_t* kind, const wchar_t* values, int32_t number, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";

	if ( base::same_text ( verb, L"kinds" ) ) {

		note.add ( L"Simulations:" );

		for ( const assets::sim_info& info : assets::sim_infos ) {

			note.add ( L"\n" ).add ( info.name ).add ( L": " ).add ( info.about );

			for ( int32_t k = 0; k < assets::sim_value_count && info.fields [ k ]; k++ )
				note.add ( k ? L", " : L" Values: " ).add ( info.fields [ k ] ).add ( L" " ).fixed ( info.defaults [ k ], 2 );

		}

		note.add ( L"\nForce fields on empties: wind (blows along the empty's z axis), vortex (spins around it), attract (pulls toward it, negative pushes), turbulence (noisy gusts). Values: strength, falloff." );

		return true;

	}

	if ( base::same_text ( verb, L"list" ) ) {

		int32_t shown = 0;

		note.add ( L"Simulation: " ).number ( model_sim_frames ).add ( L" baked frames, at frame " ).number ( model_sim_frame ).add ( model_sim_playing ? L", playing" : L"" );

		for ( const scene_object& item : model_objects )
			if ( item.sim.kind != assets::sim_kind::NONE ) {

				const assets::sim_info& info = assets::sim_infos [ static_cast < int32_t > ( item.sim.kind ) ];

				note.add ( L"\n" ).add ( item.name.get ( ) ).add ( L": " ).add ( info.name );

				for ( int32_t k = 0; k < assets::sim_value_count && info.fields [ k ]; k++ )
					note.add ( L", " ).add ( info.fields [ k ] ).add ( L" " ).fixed ( item.sim.values [ k ], 2 );

				note.add ( item.baked.frames > 0 ? L" (baked)" : L" (not baked)" );
				shown++;

			}

		for ( const scene_empty& empty : model_empties )
			if ( empty.field.kind != assets::field_kind::NONE ) {

				note.add ( L"\n" ).add ( empty.name.get ( ) ).add ( L": " ).add ( assets::field_names [ static_cast < int32_t > ( empty.field.kind ) ] ).add ( L" field, strength " ).fixed ( empty.field.strength, 2 ).add ( L", falloff " ).fixed ( empty.field.falloff, 2 );
				shown++;

			}

		if ( !shown )
			note.add ( L"\nNo simulations yet. Try set <object> rigid, cloth, soft, particles, hair, fluid or smoke, then bake." );

		return true;

	}

	if ( base::same_text ( verb, L"bake" ) )
		return model_sim_bake ( number, note );

	if ( base::same_text ( verb, L"frame" ) ) {

		if ( model_sim_frames <= 0 ) {

			note.add ( L"Bake first." );

			return false;

		}

		model_sim_frame = base::clamp ( number, 0, model_sim_frames - 1 );
		model_sim_time = static_cast < double > ( model_sim_frame ) / 24.0;
		model_scene_revision++;
		note.add ( L"Simulation frame " ).number ( model_sim_frame ).add ( L" of " ).number ( model_sim_frames );

		return true;

	}

	if ( base::same_text ( verb, L"play" ) || base::same_text ( verb, L"stop" ) ) {

		model_sim_playing = base::same_text ( verb, L"play" ) && model_sim_frames > 0;
		model_sim_clock = 0.0;
		note.add ( model_sim_playing ? L"Playing the simulation" : ( model_sim_frames > 0 ? L"Stopped" : L"Bake first." ) );

		return model_sim_frames > 0;

	}

	if ( base::same_text ( verb, L"clear" ) ) {

		for ( scene_object& item : model_objects )
			item.baked = assets::sim_cache ( );

		model_sim_frames = 0;
		model_sim_frame = 0;
		model_sim_playing = false;
		model_scene_revision++;
		note.add ( L"Cleared every baked simulation; objects are back where they started." );

		return true;

	}

	auto read_values = [ & ] ( float* out, int32_t room ) {

		int32_t read = 0;

		for ( const wchar_t* at = values ? values : L""; *at && read < room; ) {

			wchar_t piece [ 48 ] = { };
			int32_t n = 0;
			double parsed = 0.0;

			while ( *at == L' ' || *at == L',' )
				at++;

			while ( *at && *at != L' ' && *at != L',' && n < 47 )
				piece [ n++ ] = *at++;

			if ( n && base::parse_real ( piece, parsed ) )
				out [ read++ ] = static_cast < float > ( parsed );

		}

		return read;

	};

	scene_ref ref = scene_find ( name );

	if ( base::same_text ( verb, L"field" ) ) {

		if ( ref.kind != scene_kind::EMPTY ) {

			note.add ( L"Force fields live on empties. Add one with scenenode empty <name>, then field <name> wind." );

			return false;

		}

		scene_empty& empty = model_empties [ static_cast < size_t > ( ref.index ) ];
		int32_t found = assets::find_field_kind ( kind && *kind ? kind : L"wind" );

		if ( found < 0 ) {

			note.add ( L"Field kinds: none, wind, vortex, attract, turbulence." );

			return false;

		}

		float given [ 2 ] = { empty.field.strength, empty.field.falloff };

		if ( empty.field.kind == assets::field_kind::NONE )
			given [ 0 ] = found == 4 ? 200.0f : 300.0f;

		read_values ( given, 2 );
		empty.field.kind = static_cast < assets::field_kind > ( found );
		empty.field.strength = given [ 0 ];
		empty.field.falloff = base::max ( given [ 1 ], 0.0f );
		model_scene_revision++;
		note.add ( empty.name.get ( ) ).add ( L" is now a " ).add ( assets::field_names [ found ] ).add ( L" field, strength " ).fixed ( empty.field.strength, 1 ).add ( L". Bake again to use it." );

		return true;

	}

	if ( base::same_text ( verb, L"set" ) ) {

		if ( ref.kind != scene_kind::OBJECT ) {

			note.add ( L"Simulations go on mesh objects. Give an object name." );

			return false;

		}

		scene_object& item = model_objects [ static_cast < size_t > ( ref.index ) ];
		int32_t found = kind && *kind ? assets::find_sim_kind ( kind ) : static_cast < int32_t > ( item.sim.kind );

		if ( found < 0 ) {

			note.add ( L"Unknown simulation. Kinds: none, rigid, passive, cloth, soft, particles, hair, fluid, smoke." );

			return false;

		}

		if ( found != static_cast < int32_t > ( item.sim.kind ) )
			for ( int32_t k = 0; k < assets::sim_value_count; k++ )
				item.sim.values [ k ] = assets::sim_infos [ found ].defaults [ k ];

		item.sim.kind = static_cast < assets::sim_kind > ( found );
		read_values ( item.sim.values, assets::sim_value_count );
		item.baked = assets::sim_cache ( );
		model_scene_revision++;
		note.add ( item.name.get ( ) ).add ( L" is now " ).add ( assets::sim_infos [ found ].name ).add ( found ? L". Bake to run it." : L"." );

		return true;

	}

	note.add ( L"Simulate ops: kinds, list, set, field, bake, frame, play, stop, clear." );

	return false;

}