struct node_t {

	float3 low;
	int start;
	float3 high;
	int count;

};

struct triangle_t {

	float3 corner;
	float3 edge_a;
	float3 edge_b;

};

struct extra_t {

	float3 normal_a;
	int material;
	float3 normal_b;
	int original;
	float3 normal_c;
	float spare;
	float2 uv_a;
	float2 uv_b;
	float2 uv_c;
	float2 uv_spare;

};

struct texel_t {

	uint word;

};

struct volume_t {

	float3 low;
	float scale;
	float3 high;
	float fire;
	float3 color;
	float most;
	int size_x;
	int size_y;
	int size_z;
	int at;
	float density_top;
	float heat_top;
	float spare_a;
	float spare_b;

};

struct material_t {

	float3 color;
	float roughness;
	float3 emission;
	float metallic;
	float sheen;
	float transmission;
	float ior;
	float clearcoat;
	float clearcoat_roughness;
	float anisotropy;
	float subsurface;
	float spare_a;
	float3 subsurface_color;
	float spare_b;
	int texture_at;
	int texture_width;
	int texture_height;
	int texture_flags;
	int normal_at;
	int normal_width;
	int normal_height;
	int normal_mode;
	float3 volume_color;
	float volume_density;
	float subsurface_radius;
	float shader_at;
	float shader_count;
	float shader_out;
	float3 subsurface_scale;
	float priority;

};

struct light_t {

	int kind;
	float3 corner;
	float3 edge_u;
	float radius;
	float3 edge_v;
	float cone;
	float3 radiance;
	float blend;
	float3 position;
	float reach_at;
	float3 direction;
	float reach_count;

};

struct surface_t {

	float3 position;
	float3 normal;
	float3 geometric;
	float3 albedo;
	float3 emission;
	float roughness;
	float metallic;
	float sheen;
	float fade;
	bool floor_hit;
	bool inside;
	float transmission;
	float ior;
	float clearcoat;
	float clearcoat_roughness;
	float anisotropy;
	float subsurface;
	float3 subsurface_color;
	int material;
	float3 volume_color;
	float volume_density;
	bool holdout;
	bool catcher;
	float subsurface_radius;
	float3 subsurface_scale;
	float priority;
	float ior_other;

};

cbuffer frame : register ( b0 ) {

	float3 eye;
	float half_field;
	float3 forward;
	float aspect;
	float3 right;
	float aperture;
	float3 up;
	float focus;
	int width;
	int height;
	int bounces;
	uint seed;
	int light_count;
	int node_count;
	int ground;
	float ground_height;
	float2 ground_center;
	float ground_radius;
	float ground_roughness;
	float3 ground_color;
	int sample_index;
	float3 sky_top;
	int tile_x;
	float3 sky_horizon;
	int tile_y;
	float3 background;
	float fog_density;
	float3 fog_color;
	float fog_height;
	float3 eye_end;
	int moving;
	float3 aim_start;
	int focus_fixed;
	float3 aim_end;
	float see_through;
	float3 world_up;
	float caustics_on;
	int sky_at;
	int sky_width;
	int sky_height;
	float sky_turn;
	float sky_strength;
	int sky_shown;
	float volume_total;
	float spare_i;

};

StructuredBuffer < node_t > nodes : register ( t0 );
StructuredBuffer < triangle_t > triangles : register ( t1 );
StructuredBuffer < extra_t > extras : register ( t2 );
StructuredBuffer < material_t > materials : register ( t3 );
StructuredBuffer < light_t > lights : register ( t4 );
StructuredBuffer < texel_t > texels : register ( t5 );
StructuredBuffer < volume_t > volumes : register ( t6 );
RWStructuredBuffer < float4 > out_color : register ( u0 );
RWStructuredBuffer < float4 > out_albedo : register ( u1 );
RWStructuredBuffer < float4 > out_normal : register ( u2 );
RWStructuredBuffer < float4 > out_facet : register ( u3 );

static const float trace_far = 1e30f;
static const float trace_offset = 0.01f;
static const float trace_firefly = 24.0f;
static const float pi = 3.14159265f;

float random_unit ( inout uint state ) {

	state = state * 747796405u + 2891336453u;

	uint word = ( ( state >> ( ( state >> 28u ) + 4u ) ) ^ state ) * 277803737u;

	word = ( word >> 22u ) ^ word;

	return float ( word >> 8u ) * ( 1.0f / 16777216.0f );

}

float3 safe_inverse ( float3 direction ) {

	float3 made;

	made.x = abs ( direction.x ) > 1e-12f ? 1.0f / direction.x : ( direction.x < 0.0f ? -1e12f : 1e12f );
	made.y = abs ( direction.y ) > 1e-12f ? 1.0f / direction.y : ( direction.y < 0.0f ? -1e12f : 1e12f );
	made.z = abs ( direction.z ) > 1e-12f ? 1.0f / direction.z : ( direction.z < 0.0f ? -1e12f : 1e12f );

	return made;

}

bool enter_node ( node_t node, float3 origin, float3 inverse, float closest, out float near_distance ) {

	float3 a = ( node.low - origin ) * inverse;
	float3 b = ( node.high - origin ) * inverse;
	float3 low = min ( a, b );
	float3 high = max ( a, b );
	float t0 = max ( 0.0f, max ( low.x, max ( low.y, low.z ) ) );
	float t1 = min ( closest, min ( high.x, min ( high.y, high.z ) ) );

	near_distance = t0;

	return t0 <= t1;

}

bool trace_scene ( float3 origin, float3 direction, float limit, bool any_hit, out float distance, out float2 where, out int found_at ) {

	int stack [ 48 ];
	int depth = 0;
	float closest = limit;
	bool found = false;
	float3 inverse = safe_inverse ( direction );

	distance = limit;
	where = float2 ( 0.0f, 0.0f );
	found_at = -1;

	stack [ 0 ] = 0;
	depth = node_count > 0 ? 1 : 0;

	int steps = 0;

	[loop]
	while ( depth > 0 && steps < 8192 ) {

		steps++;
		depth--;

		node_t node = nodes [ stack [ depth ] ];
		float near_distance = 0.0f;
		bool entered = enter_node ( node, origin, inverse, closest, near_distance );

		if ( entered && node.count > 0 ) {

			int last = node.start + node.count;

			[loop]
			for ( int i = node.start; i < last; i++ ) {

				triangle_t item = triangles [ i ];
				float3 p = cross ( direction, item.edge_b );
				float det = dot ( item.edge_a, p );
				float inv = abs ( det ) < 1e-14f ? 0.0f : 1.0f / det;
				float3 s = origin - item.corner;
				float u = dot ( s, p ) * inv;
				float3 q = cross ( s, item.edge_a );
				float v = dot ( direction, q ) * inv;
				float t = dot ( item.edge_b, q ) * inv;

				if ( inv != 0.0f && u >= 0.0f && u <= 1.0f && v >= 0.0f && u + v <= 1.0f && t > 1e-5f && t < closest ) {

					closest = t;
					distance = t;
					where = float2 ( u, v );
					found_at = i;
					found = true;

				}

			}

			if ( found && any_hit )
				depth = 0;

		} else if ( entered && depth + 2 <= 48 ) {

			float near_left = 0.0f;
			float near_right = 0.0f;
			bool hit_left = enter_node ( nodes [ node.start ], origin, inverse, closest, near_left );
			bool hit_right = enter_node ( nodes [ node.start + 1 ], origin, inverse, closest, near_right );
			bool left_first = near_left <= near_right;

			if ( hit_left && hit_right ) {

				stack [ depth ] = left_first ? node.start + 1 : node.start;
				stack [ depth + 1 ] = left_first ? node.start : node.start + 1;
				depth += 2;

			} else if ( hit_left || hit_right ) {

				stack [ depth ] = hit_left ? node.start : node.start + 1;
				depth += 1;

			}

		}

	}

	return found;

}

float3 texel_color ( int at, int straight ) {

	uint word = texels [ at ].word;
	float3 made = float3 ( float ( word & 255u ), float ( ( word >> 8u ) & 255u ), float ( ( word >> 16u ) & 255u ) ) * ( 1.0f / 255.0f );

	if ( straight != 0 )
		return made;

	return made * made;

}

int whole_below ( float value ) {

	int made = int ( value );

	if ( float ( made ) > value )
		made = made - 1;

	return made;

}

float3 texture_color ( int start, int wide, int tall, int straight, float u, float v ) {

	float x = ( u - float ( whole_below ( u ) ) ) * float ( wide ) - 0.5f;
	float y = ( v - float ( whole_below ( v ) ) ) * float ( tall ) - 0.5f;
	int x0 = whole_below ( x );
	int y0 = whole_below ( y );
	float fx = x - float ( x0 );
	float fy = y - float ( y0 );
	int xa = ( x0 + wide ) % wide;
	int xb = ( x0 + 1 + wide ) % wide;
	int ya = ( y0 + tall ) % tall;
	int yb = ( y0 + 1 + tall ) % tall;
	float3 top = texel_color ( start + ya * wide + xa, straight ) * ( 1.0f - fx ) + texel_color ( start + ya * wide + xb, straight ) * fx;
	float3 bottom = texel_color ( start + yb * wide + xa, straight ) * ( 1.0f - fx ) + texel_color ( start + yb * wide + xb, straight ) * fx;

	return top * ( 1.0f - fy ) + bottom * fy;

}

float texture_alpha ( int start, int wide, int tall, float u, float v ) {

	float x = ( u - float ( whole_below ( u ) ) ) * float ( wide ) - 0.5f;
	float y = ( v - float ( whole_below ( v ) ) ) * float ( tall ) - 0.5f;
	int x0 = whole_below ( x );
	int y0 = whole_below ( y );
	float fx = x - float ( x0 );
	float fy = y - float ( y0 );
	int xa = ( x0 + wide ) % wide;
	int xb = ( x0 + 1 + wide ) % wide;
	int ya = ( y0 + tall ) % tall;
	int yb = ( y0 + 1 + tall ) % tall;
	float top = float ( texels [ start + ya * wide + xa ].word >> 24u ) * ( 1.0f - fx ) + float ( texels [ start + ya * wide + xb ].word >> 24u ) * fx;
	float bottom = float ( texels [ start + yb * wide + xa ].word >> 24u ) * ( 1.0f - fx ) + float ( texels [ start + yb * wide + xb ].word >> 24u ) * fx;

	return ( top * ( 1.0f - fy ) + bottom * fy ) * ( 1.0f / 255.0f );

}

float program_value ( int at ) {

	return asfloat ( texels [ at ].word );

}

uint node_hash ( int x, int y, int z, uint seed ) {

	uint h = ( uint ( x ) * 2376512323u ) ^ ( uint ( y ) * 3625334849u ) ^ ( uint ( z ) * 3407524639u ) ^ ( seed * 668265261u );

	h = h ^ ( h >> 15u );
	h = h * 739982445u;
	h = h ^ ( h >> 12u );
	h = h * 695872825u;
	h = h ^ ( h >> 15u );

	return h;

}

float node_unit ( uint h ) {

	return float ( h & 16777215u ) / 16777215.0f;

}

float node_noise ( float x, float y, float z ) {

	int ix = whole_below ( x );
	int iy = whole_below ( y );
	int iz = whole_below ( z );
	float tx = x - float ( ix );
	float ty = y - float ( iy );
	float tz = z - float ( iz );

	tx = tx * tx * tx * ( tx * ( tx * 6.0f - 15.0f ) + 10.0f );
	ty = ty * ty * ty * ( ty * ( ty * 6.0f - 15.0f ) + 10.0f );
	tz = tz * tz * tz * ( tz * ( tz * 6.0f - 15.0f ) + 10.0f );

	float c0 = node_unit ( node_hash ( ix, iy, iz, 7u ) );
	float c1 = node_unit ( node_hash ( ix + 1, iy, iz, 7u ) );
	float c2 = node_unit ( node_hash ( ix, iy + 1, iz, 7u ) );
	float c3 = node_unit ( node_hash ( ix + 1, iy + 1, iz, 7u ) );
	float c4 = node_unit ( node_hash ( ix, iy, iz + 1, 7u ) );
	float c5 = node_unit ( node_hash ( ix + 1, iy, iz + 1, 7u ) );
	float c6 = node_unit ( node_hash ( ix, iy + 1, iz + 1, 7u ) );
	float c7 = node_unit ( node_hash ( ix + 1, iy + 1, iz + 1, 7u ) );
	float low_a = c0 + ( c1 - c0 ) * tx;
	float low_b = c2 + ( c3 - c2 ) * tx;
	float high_a = c4 + ( c5 - c4 ) * tx;
	float high_b = c6 + ( c7 - c6 ) * tx;
	float low = low_a + ( low_b - low_a ) * ty;
	float high = high_a + ( high_b - high_a ) * ty;

	return low + ( high - low ) * tz;

}

float node_fractal ( float3 p, float scale, float detail, float roughness ) {

	int octaves = max ( 1, min ( 8, int ( detail ) ) );
	float sum = 0.0f;
	float weight = 1.0f;
	float total = 0.0f;
	float frequency = scale;

	[loop]
	for ( int o = 0; o < octaves; o++ ) {

		sum += node_noise ( p.x * frequency + float ( o ) * 17.3f, p.y * frequency, p.z * frequency ) * weight;
		total += weight;
		weight = weight * saturate ( roughness );
		frequency = frequency * 2.0f;

	}

	if ( total > 0.0f )
		return sum / total;

	return 0.0f;

}

float node_gray ( float3 value ) {

	return ( value.x + value.y + value.z ) / 3.0f;

}

float node_math ( int mode, float x, float y ) {

	float made = 0.0f;

	if ( mode == 0 )
		made = x + y;
	else if ( mode == 1 )
		made = x - y;
	else if ( mode == 2 )
		made = x * y;
	else if ( mode == 3 ) {

		if ( y != 0.0f )
			made = x / y;

	} else if ( mode == 4 ) {

		if ( x > 0.0f )
			made = pow ( x, y );

	} else if ( mode == 5 )
		made = min ( x, y );
	else if ( mode == 6 )
		made = max ( x, y );
	else if ( x > y )
		made = 1.0f;

	return made;

}

float3 node_picture ( int at, float slot, float u, float v ) {

	int table = int ( texels [ at ].word );
	int count = int ( texels [ at + 1 ].word );

	if ( count < 1 )
		return float3 ( 1.0f, 0.0f, 1.0f );

	int chosen = clamp ( int ( slot + 0.5f ), 0, count - 1 );
	int start = int ( texels [ table + chosen * 3 ].word );
	int wide = int ( texels [ table + chosen * 3 + 1 ].word );
	int tall = int ( texels [ table + chosen * 3 + 2 ].word );

	if ( wide < 1 || tall < 1 )
		return float3 ( 1.0f, 0.0f, 1.0f );

	float x = ( u - float ( whole_below ( u ) ) ) * float ( wide ) - 0.5f;
	float y = ( 1.0f - ( v - float ( whole_below ( v ) ) ) ) * float ( tall ) - 0.5f;
	int fx = whole_below ( x );
	int fy = whole_below ( y );
	int x0 = ( fx % wide + wide ) % wide;
	int y0 = ( fy % tall + tall ) % tall;
	int x1 = ( x0 + 1 ) % wide;
	int y1 = ( y0 + 1 ) % tall;
	float tx = x - float ( fx );
	float ty = y - float ( fy );
	float3 top = texel_color ( start + y0 * wide + x0, 0 ) * ( 1.0f - tx ) + texel_color ( start + y0 * wide + x1, 0 ) * tx;
	float3 low = texel_color ( start + y1 * wide + x0, 0 ) * ( 1.0f - tx ) + texel_color ( start + y1 * wide + x1, 0 ) * tx;

	return top * ( 1.0f - ty ) + low * ty;

}

float3 node_cells ( float3 p, float scale, int mode ) {

	float3 q = p * scale;
	int cx = whole_below ( q.x );
	int cy = whole_below ( q.y );
	int cz = whole_below ( q.z );
	float best = 1e30f;
	uint owner = 0u;

	[loop]
	for ( int n = 0; n < 27; n++ ) {

		int x = cx + n % 3 - 1;
		int y = cy + ( n / 3 ) % 3 - 1;
		int z = cz + n / 9 - 1;
		uint h = node_hash ( x, y, z, 31u );
		float dx = float ( x ) + node_unit ( h ) - q.x;
		float dy = float ( y ) + node_unit ( h * 747796405u + 1u ) - q.y;
		float dz = float ( z ) + node_unit ( h * 2891336453u + 3u ) - q.z;
		float apart = dx * dx + dy * dy + dz * dz;

		if ( apart < best ) {

			best = apart;
			owner = h;

		}

	}

	if ( mode == 1 )
		return float3 ( node_unit ( owner ), node_unit ( owner * 1103515245u + 12345u ), node_unit ( owner * 2654435761u + 7u ) );

	float near_cell = min ( 1.0f, sqrt ( best ) );

	return float3 ( near_cell, near_cell, near_cell );

}

void node_pass ( int at, int count, float3 position, float3 normal, float3 view, float2 uv, int want_a, int want_b, int want_c, int want_d, int want_e, out float3 got_a, out float3 got_b, out float3 got_c, out float3 got_d, out float3 got_e ) {

	float3 held [ 64 ];
	float3 scaled = position * 0.1f;

	[loop]
	for ( int i = 0; i < count; i++ ) {

		int step_at = at + 3 + i * 12;
		int kind = int ( texels [ step_at ].word );
		int in0 = int ( texels [ step_at + 1 ].word );
		int in1 = int ( texels [ step_at + 2 ].word );
		int in2 = int ( texels [ step_at + 3 ].word );
		float v0 = program_value ( step_at + 6 );
		float v1 = program_value ( step_at + 7 );
		float v2 = program_value ( step_at + 8 );
		float v3 = program_value ( step_at + 9 );
		float v4 = program_value ( step_at + 10 );
		float v5 = program_value ( step_at + 11 );
		bool has0 = in0 >= 0 && in0 < i;
		bool has1 = in1 >= 0 && in1 < i;
		bool has2 = in2 >= 0 && in2 < i;
		float3 first = float3 ( 0.0f, 0.0f, 0.0f );
		float3 second = float3 ( 0.0f, 0.0f, 0.0f );
		float3 third = float3 ( 0.0f, 0.0f, 0.0f );
		float3 around = scaled;
		float3 result = float3 ( 0.0f, 0.0f, 0.0f );

		if ( has0 ) {

			first = held [ in0 ];
			around = first;

		}

		if ( has1 )
			second = held [ in1 ];

		if ( has2 )
			third = held [ in2 ];

		if ( kind == 0 ) {

			int mode = int ( v0 );

			if ( mode == 1 )
				result = float3 ( uv.x, uv.y, 0.0f ) * ( v1 * 10.0f );
			else if ( mode == 2 )
				result = normal * ( v1 * 10.0f );
			else if ( mode == 0 )
				result = position * v1;
			else
				result = position * ( v1 * 10.0f );

		} else if ( kind == 1 ) {

			result = float3 ( v0, v0, v0 );

		} else if ( kind == 2 ) {

			result = float3 ( v0, v1, v2 );

		} else if ( kind == 3 ) {

			int cells = whole_below ( around.x * v0 ) + whole_below ( around.y * v0 ) + whole_below ( around.z * v0 );

			if ( cells % 2 != 0 ) {

				result = float3 ( v2, v2, v2 );

				if ( has2 )
					result = third;

			} else {

				result = float3 ( v1, v1, v1 );

				if ( has1 )
					result = second;

			}

		} else if ( kind == 4 ) {

			float cloud = node_fractal ( around, v0, v1, v2 );

			result = float3 ( cloud, cloud, cloud );

		} else if ( kind == 5 ) {

			int axis = max ( 0, min ( 3, int ( v2 ) ) );
			float along = around.x;

			if ( axis == 1 )
				along = around.y;
			else if ( axis == 2 )
				along = around.z;
			else if ( axis == 3 )
				along = length ( around );

			if ( v1 != 0.0f )
				along += v1 * ( node_fractal ( around, v0, 3.0f, 0.5f ) - 0.5f );

			float band = 0.5f + 0.5f * sin ( along * v0 * 6.2831853f );

			result = float3 ( band, band, band );

		} else if ( kind == 6 ) {

			int axis = max ( 0, min ( 2, int ( v0 ) ) );
			float along = around.x;

			if ( axis == 1 )
				along = around.y;
			else if ( axis == 2 )
				along = around.z;

			float span = v2 - v1;
			float slope = 0.0f;

			if ( span != 0.0f )
				slope = saturate ( ( along - v1 ) / span );

			result = float3 ( slope, slope, slope );

		} else if ( kind == 7 ) {

			result = node_cells ( around, v0, int ( v1 ) );

		} else if ( kind == 8 ) {

			float t = 0.5f;

			if ( has0 )
				t = node_gray ( first );

			t = saturate ( t );
			result = float3 ( v0, v1, v2 ) + ( float3 ( v3, v4, v5 ) - float3 ( v0, v1, v2 ) ) * t;

		} else if ( kind == 9 ) {

			float t = v0;

			if ( has0 )
				t = node_gray ( first );

			t = saturate ( t );

			int mode = int ( v1 );
			float3 x = float3 ( 0.0f, 0.0f, 0.0f );
			float3 y = float3 ( 1.0f, 1.0f, 1.0f );

			if ( has1 )
				x = second;

			if ( has2 )
				y = third;

			float3 joined = y;

			if ( mode == 1 )
				joined = x + y;
			else if ( mode == 2 )
				joined = x * y;
			else if ( mode == 3 )
				joined = float3 ( 1.0f, 1.0f, 1.0f ) - ( float3 ( 1.0f, 1.0f, 1.0f ) - x ) * ( float3 ( 1.0f, 1.0f, 1.0f ) - y );

			result = x + ( joined - x ) * t;

		} else if ( kind == 10 ) {

			int mode = int ( v0 );
			float3 x = float3 ( v1, v1, v1 );
			float3 y = float3 ( v2, v2, v2 );

			if ( has0 )
				x = first;

			if ( has1 )
				y = second;

			result = float3 ( node_math ( mode, x.x, y.x ), node_math ( mode, x.y, y.y ), node_math ( mode, x.z, y.z ) );

		} else if ( kind == 11 ) {

			float edge = max ( 0.0f, 1.0f - abs ( dot ( normal, view ) ) );
			float rim = 0.0f;

			if ( edge > 0.0f )
				rim = pow ( edge, max ( 0.05f, v0 ) );

			result = float3 ( rim, rim, rim );

		} else if ( kind == 12 ) {

			result = ( around + float3 ( v0, v1, v2 ) ) * float3 ( v3, v4, v5 );

		} else if ( kind == 13 ) {

			float tall = 0.0f;

			if ( has0 )
				tall = node_gray ( first );

			result = float3 ( tall, tall, tall );

		} else if ( kind == 15 ) {

			float scale = 1.0f;

			if ( v0 != 0.0f )
				scale = v0;

			float pu = uv.x;
			float pv = uv.y;

			if ( has0 ) {

				pu = first.x;
				pv = first.y;

			}

			result = node_picture ( at, v1, pu * scale, pv * scale );

		}

		held [ i ] = result;

	}

	got_a = float3 ( 0.0f, 0.0f, 0.0f );
	got_b = float3 ( 0.0f, 0.0f, 0.0f );
	got_c = float3 ( 0.0f, 0.0f, 0.0f );
	got_d = float3 ( 0.0f, 0.0f, 0.0f );
	got_e = float3 ( 0.0f, 0.0f, 0.0f );

	if ( want_a >= 0 && want_a < count )
		got_a = held [ want_a ];

	if ( want_b >= 0 && want_b < count )
		got_b = held [ want_b ];

	if ( want_c >= 0 && want_c < count )
		got_c = held [ want_c ];

	if ( want_d >= 0 && want_d < count )
		got_d = held [ want_d ];

	if ( want_e >= 0 && want_e < count )
		got_e = held [ want_e ];

}

bool surface_at ( float3 ray_start, float3 direction, bool floors, out surface_t made ) {

	float3 origin = ray_start;
	float distance = trace_far;
	float2 where = float2 ( 0.0f, 0.0f );
	int found_at = -1;
	bool found = false;
	bool searching = true;
	int passes = 0;

	[loop]
	while ( searching && passes < 8 ) {

		passes++;
		searching = false;
		found = trace_scene ( origin, direction, trace_far, false, distance, where, found_at );

		float floor_before = trace_far;

		if ( floors && ground != 0 && direction.z < -1e-6f ) {

			float floor_t = ( ground_height - origin.z ) / direction.z;

			if ( floor_t > 1e-4f )
				floor_before = floor_t;

		}

		if ( found && distance <= floor_before ) {

			extra_t probe = extras [ found_at ];

			if ( probe.material >= 0 ) {

				material_t skin = materials [ probe.material ];

				if ( ( skin.texture_flags / 2 ) % 2 == 1 && skin.texture_width > 0 && skin.texture_height > 0 ) {

					float probe_share = 1.0f - where.x - where.y;
					float probe_u = probe.uv_a.x * probe_share + probe.uv_b.x * where.x + probe.uv_c.x * where.y;
					float probe_v = probe.uv_a.y * probe_share + probe.uv_b.y * where.x + probe.uv_c.y * where.y;

					if ( texture_alpha ( skin.texture_at, skin.texture_width, skin.texture_height, probe_u, probe_v ) < 0.35f ) {

						origin = origin + direction * ( distance + 1e-3f );
						searching = true;

					}

				}

			}

		}

	}

	float floor_distance = trace_far;

	made.position = float3 ( 0.0f, 0.0f, 0.0f );
	made.normal = float3 ( 0.0f, 0.0f, 1.0f );
	made.geometric = float3 ( 0.0f, 0.0f, 1.0f );
	made.albedo = float3 ( 0.8f, 0.8f, 0.8f );
	made.emission = float3 ( 0.0f, 0.0f, 0.0f );
	made.roughness = 0.5f;
	made.metallic = 0.0f;
	made.sheen = 0.0f;
	made.fade = 0.0f;
	made.floor_hit = false;
	made.inside = false;
	made.transmission = 0.0f;
	made.ior = 1.45f;
	made.clearcoat = 0.0f;
	made.clearcoat_roughness = 0.05f;
	made.anisotropy = 0.0f;
	made.subsurface = 0.0f;
	made.subsurface_color = float3 ( 1.0f, 0.4f, 0.3f );
	made.material = -1;
	made.volume_color = float3 ( 1.0f, 1.0f, 1.0f );
	made.volume_density = 0.0f;
	made.holdout = false;
	made.catcher = false;
	made.subsurface_radius = 0.0f;
	made.subsurface_scale = float3 ( 1.0f, 1.0f, 1.0f );
	made.priority = 0.0f;
	made.ior_other = 1.0f;

	if ( floors && ground != 0 && direction.z < -1e-6f ) {

		float t = ( ground_height - origin.z ) / direction.z;

		if ( t > 1e-4f )
			floor_distance = t;

	}

	if ( searching || ( !found && floor_distance == trace_far ) )
		return false;

	if ( !found || floor_distance < distance ) {

		made.position = origin + direction * floor_distance;
		made.albedo = ground_color;

		float2 away = made.position.xy - ground_center;

		made.position.z = ground_height;
		made.roughness = ground_roughness;
		made.floor_hit = true;
		made.material = -2;
		made.fade = smoothstep ( ground_radius * 0.2f, ground_radius, length ( away ) );

		return made.fade < 0.999f;

	}

	triangle_t item = triangles [ found_at ];
	extra_t extra = extras [ found_at ];
	float3 geometric = normalize ( cross ( item.edge_a, item.edge_b ) );
	float3 shading = extra.normal_a * ( 1.0f - where.x - where.y ) + extra.normal_b * where.x + extra.normal_c * where.y;
	bool inside = dot ( geometric, direction ) > 0.0f;

	if ( dot ( shading, shading ) > 1e-12f )
		shading = normalize ( shading );

	if ( inside )
		geometric = -geometric;

	if ( dot ( shading, shading ) < 0.5f )
		shading = geometric;
	else if ( dot ( shading, geometric ) < 0.0f )
		shading = -shading;

	made.material = extra.material;
	made.position = origin + direction * distance;
	made.normal = shading;
	made.geometric = geometric;
	made.inside = inside;

	if ( extra.material >= 0 ) {

		material_t material = materials [ extra.material ];

		made.albedo = material.color;

		float3 paint = float3 ( 1.0f, 1.0f, 1.0f );
		float share = 1.0f - where.x - where.y;
		float u = extra.uv_a.x * share + extra.uv_b.x * where.x + extra.uv_c.x * where.y;
		float v = extra.uv_a.y * share + extra.uv_b.y * where.x + extra.uv_c.y * where.y;

		int straight = 0;

		if ( material.texture_flags % 2 == 1 )
			straight = 1;

		made.holdout = ( material.texture_flags / 4 ) % 2 == 1;
		made.catcher = ( material.texture_flags / 8 ) % 2 == 1;

		if ( material.texture_width > 0 && material.texture_height > 0 )
			paint = texture_color ( material.texture_at, material.texture_width, material.texture_height, straight, u, v );

		made.albedo = material.color * paint;

		if ( material.normal_width > 0 && material.normal_height > 0 ) {

			float du1 = extra.uv_b.x - extra.uv_a.x;
			float dv1 = extra.uv_b.y - extra.uv_a.y;
			float du2 = extra.uv_c.x - extra.uv_a.x;
			float dv2 = extra.uv_c.y - extra.uv_a.y;
			float3 across = cross ( item.edge_b, shading );
			float3 along = cross ( shading, item.edge_a );
			float3 tangent = across * du1 + along * du2;
			float3 bitangent = across * dv1 + along * dv2;
			float scale = max ( dot ( tangent, tangent ), dot ( bitangent, bitangent ) );
			float3 coded = texture_color ( material.normal_at, material.normal_width, material.normal_height, 1, u, v );
			float nx = coded.x * 2.0f - 1.0f;
			float ny = coded.y * 2.0f - 1.0f;
			float nz = coded.z * 2.0f - 1.0f;

			if ( material.normal_mode == 2 ) {

				float px = ( nx + ny ) * 0.5f;
				float py = ( nx - ny ) * 0.5f;

				nx = px;
				ny = py;
				nz = 1.0f - abs ( px ) - abs ( py );

			} else if ( material.normal_mode == 1 )
				nz = sqrt ( saturate ( 1.0f - nx * nx - ny * ny ) );

			float size = sqrt ( nx * nx + ny * ny + nz * nz );

			if ( size > 1e-6f ) {

				nx = nx / size;
				ny = ny / size;
				nz = nz / size;

			} else {

				nx = 0.0f;
				ny = 0.0f;
				nz = 1.0f;

			}

			if ( scale > 1e-20f ) {

				float inverse = 1.0f / sqrt ( scale );
				float3 bent = normalize ( tangent * ( inverse * nx ) - bitangent * ( inverse * ny ) + shading * nz );

				if ( dot ( bent, geometric ) > 0.05f )
					made.normal = bent;

			}

		}

		made.emission = material.emission;
		made.roughness = material.roughness;
		made.metallic = material.metallic;
		made.sheen = material.sheen;
		made.transmission = material.transmission;
		made.ior = material.ior;
		made.clearcoat = material.clearcoat;
		made.clearcoat_roughness = material.clearcoat_roughness;
		made.anisotropy = material.anisotropy;
		made.subsurface = material.subsurface;
		made.subsurface_color = material.subsurface_color;
		made.volume_color = material.volume_color;
		made.volume_density = material.volume_density;
		made.subsurface_radius = material.subsurface_radius;
		made.subsurface_scale = max ( material.subsurface_scale, float3 ( 0.0f, 0.0f, 0.0f ) );
		made.priority = material.priority;

		int graph_steps = int ( material.shader_count );

		if ( graph_steps > 0 ) {

			int node_at = int ( material.shader_at );
			int out_at = node_at + 3 + int ( material.shader_out ) * 12;
			int want_color = int ( texels [ out_at + 1 ].word );
			int want_rough = int ( texels [ out_at + 2 ].word );
			int want_metal = int ( texels [ out_at + 3 ].word );
			int want_glow = int ( texels [ out_at + 4 ].word );
			int want_bump = int ( texels [ out_at + 5 ].word );
			int want_height = -1;
			float glow = program_value ( out_at + 6 );
			float bump_strength = 0.0f;
			float bump_distance = 0.1f;
			int passes = 1;

			if ( want_bump >= 0 && want_bump < graph_steps ) {

				int bump_at = node_at + 3 + want_bump * 12;

				if ( int ( texels [ bump_at ].word ) == 13 && int ( texels [ bump_at + 1 ].word ) >= 0 ) {

					want_height = int ( texels [ bump_at + 1 ].word );
					bump_strength = program_value ( bump_at + 6 );
					bump_distance = max ( program_value ( bump_at + 7 ), 1e-4f );
					passes = 3;

				}

			}

			float3 bump_side = float3 ( 0.0f, 1.0f, 0.0f );

			if ( abs ( made.normal.x ) < 0.9f )
				bump_side = float3 ( 1.0f, 0.0f, 0.0f );

			float3 bump_first = normalize ( cross ( made.normal, bump_side ) );
			float3 bump_second = cross ( made.normal, bump_first );
			float height_here = 0.0f;
			float height_first = 0.0f;
			float height_second = 0.0f;

			[loop]
			for ( int round = 0; round < passes; round++ ) {

				float3 probe_at = made.position;

				if ( round == 1 )
					probe_at = made.position + bump_first * bump_distance;
				else if ( round == 2 )
					probe_at = made.position + bump_second * bump_distance;

				float3 got_color;
				float3 got_rough;
				float3 got_metal;
				float3 got_glow;
				float3 got_height;

				node_pass ( node_at, graph_steps, probe_at, made.normal, direction, float2 ( u, v ), want_color, want_rough, want_metal, want_glow, want_height, got_color, got_rough, got_metal, got_glow, got_height );

				if ( round == 0 ) {

					if ( want_color >= 0 )
						made.albedo = max ( got_color, float3 ( 0.0f, 0.0f, 0.0f ) ) * paint;

					if ( want_rough >= 0 )
						made.roughness = saturate ( node_gray ( got_rough ) );

					if ( want_metal >= 0 )
						made.metallic = saturate ( node_gray ( got_metal ) );

					if ( want_glow >= 0 )
						made.emission = max ( got_glow * glow, float3 ( 0.0f, 0.0f, 0.0f ) );

					height_here = node_gray ( got_height );

				} else if ( round == 1 ) {

					height_first = node_gray ( got_height );

				} else {

					height_second = node_gray ( got_height );

				}

			}

			if ( passes == 3 ) {

				float3 bent = made.normal - ( bump_first * ( ( height_first - height_here ) / bump_distance ) + bump_second * ( ( height_second - height_here ) / bump_distance ) ) * bump_strength;

				if ( dot ( bent, bent ) > 1e-12f ) {

					bent = normalize ( bent );

					if ( dot ( bent, made.geometric ) > 0.05f )
						made.normal = bent;

				}

			}

		}

	} else
		made.roughness = 0.6f;

	return true;

}

float3 environment ( float3 direction ) {

	if ( sky_width > 0 ) {

		float u = 0.5f + ( atan2 ( direction.y, direction.x ) + sky_turn ) / 6.2831853f;
		float v = acos ( clamp ( direction.z, -1.0f, 1.0f ) ) / pi;

		u = u - float ( whole_below ( u ) );

		int x = min ( int ( u * float ( sky_width ) ), sky_width - 1 );
		int y = min ( int ( v * float ( sky_height ) ), sky_height - 1 );
		uint word = texels [ sky_at + y * sky_width + x ].word;
		float scale = pow ( 2.0f, float ( word >> 24u ) - 136.0f ) * sky_strength;

		return float3 ( float ( word & 255u ), float ( ( word >> 8u ) & 255u ), float ( ( word >> 16u ) & 255u ) ) * scale;

	}

	float t = saturate ( direction.z * 0.5f + 0.5f );

	t = t * t;

	return sky_horizon + ( sky_top - sky_horizon ) * t;

}

float luminance_of ( float3 c ) {

	return c.x * 0.2126f + c.y * 0.7152f + c.z * 0.0722f;

}

void frame_of ( float3 n, out float3 tangent, out float3 bitangent ) {

	float3 helper = abs ( n.z ) < 0.999f ? float3 ( 0.0f, 0.0f, 1.0f ) : float3 ( 1.0f, 0.0f, 0.0f );

	tangent = normalize ( cross ( helper, n ) );
	bitangent = cross ( n, tangent );

}

float ggx_d ( float3 h, float ax, float ay ) {

	if ( h.z <= 0.0f )
		return 0.0f;

	float x = h.x / ax;
	float y = h.y / ay;
	float e = x * x + y * y + h.z * h.z;

	return 1.0f / ( pi * ax * ay * e * e );

}

float ggx_lambda ( float3 w, float ax, float ay ) {

	float z2 = w.z * w.z;

	if ( z2 <= 1e-12f )
		return 1e6f;

	float tan2 = ( ax * ax * w.x * w.x + ay * ay * w.y * w.y ) / z2;

	return ( -1.0f + sqrt ( 1.0f + tan2 ) ) * 0.5f;

}

float3 ggx_sample ( float3 wo, float ax, float ay, float u1, float u2 ) {

	float3 vh = normalize ( float3 ( ax * wo.x, ay * wo.y, max ( wo.z, 1e-4f ) ) );
	float length_squared = vh.x * vh.x + vh.y * vh.y;
	float3 t1 = length_squared > 1e-12f ? float3 ( -vh.y, vh.x, 0.0f ) / sqrt ( length_squared ) : float3 ( 1.0f, 0.0f, 0.0f );
	float3 t2 = cross ( vh, t1 );
	float r = sqrt ( u1 );
	float p1 = r * cos ( 6.2831853f * u2 );
	float p2 = r * sin ( 6.2831853f * u2 );
	float s = 0.5f * ( 1.0f + vh.z );

	p2 = ( 1.0f - s ) * sqrt ( max ( 1.0f - p1 * p1, 0.0f ) ) + s * p2;

	float3 nh = t1 * p1 + t2 * p2 + vh * sqrt ( max ( 1.0f - p1 * p1 - p2 * p2, 0.0f ) );

	return normalize ( float3 ( ax * nh.x, ay * nh.y, max ( nh.z, 1e-6f ) ) );

}

void lobes_of ( surface_t surface, float cos_o, out float spec, out float coat ) {

	float edge = pow ( max ( 1.0f - cos_o, 0.0f ), 5.0f );
	float keep = 1.0f - surface.transmission * ( 1.0f - surface.metallic );
	float3 f0 = 0.04f + ( surface.albedo - 0.04f ) * surface.metallic;

	f0 = f0 + ( 1.0f - f0 ) * edge;

	float3 diffuse = surface.albedo * ( 1.0f - surface.metallic ) * keep;
	float spec_weight = max ( luminance_of ( f0 ), 0.05f );
	float coat_weight = surface.clearcoat > 0.0f ? max ( surface.clearcoat * ( 0.04f + 0.96f * edge ), 0.05f ) : 0.0f;
	float diffuse_weight = luminance_of ( diffuse );
	float total = spec_weight + coat_weight + diffuse_weight;

	spec = spec_weight / total;
	coat = coat_weight / total;

	if ( diffuse_weight > 0.0f && 1.0f - spec - coat < 0.1f ) {

		float squeeze = 0.9f / max ( spec + coat, 1e-6f );

		spec *= squeeze;
		coat *= squeeze;

	}

}

void evaluate_bsdf ( surface_t surface, float3 wo, float3 wi, out float3 value, out float pdf ) {

	value = float3 ( 0.0f, 0.0f, 0.0f );
	pdf = 0.0f;

	float3 n = surface.normal;
	float cos_i = dot ( n, wi );
	float cos_o = max ( dot ( n, wo ), 1e-4f );

	if ( cos_i <= 0.0f || dot ( surface.geometric, wi ) <= 0.0f )
		return;

	float3 t;
	float3 b;

	frame_of ( n, t, b );

	float3 o_local = float3 ( dot ( wo, t ), dot ( wo, b ), cos_o );
	float3 i_local = float3 ( dot ( wi, t ), dot ( wi, b ), cos_i );
	float3 h = normalize ( o_local + i_local );
	float alpha = max ( surface.roughness * surface.roughness, 0.002f );
	float aniso = clamp ( surface.anisotropy, -0.95f, 0.95f );
	float ax = max ( alpha * ( 1.0f + aniso ), 0.002f );
	float ay = max ( alpha * ( 1.0f - aniso ), 0.002f );
	float d = ggx_d ( h, ax, ay );
	float lambda_o = ggx_lambda ( o_local, ax, ay );
	float g = 1.0f / ( 1.0f + lambda_o + ggx_lambda ( i_local, ax, ay ) );
	float g1 = 1.0f / ( 1.0f + lambda_o );
	float cos_d = saturate ( dot ( h, i_local ) );
	float schlick = pow ( 1.0f - cos_d, 5.0f );
	float alpha_coat = max ( surface.clearcoat_roughness * surface.clearcoat_roughness, 0.002f );
	float d_coat = surface.clearcoat > 0.0f ? ggx_d ( h, alpha_coat, alpha_coat ) : 0.0f;
	float lambda_coat = ggx_lambda ( o_local, alpha_coat, alpha_coat );
	float g_coat = 1.0f / ( 1.0f + lambda_coat + ggx_lambda ( i_local, alpha_coat, alpha_coat ) );
	float g1_coat = 1.0f / ( 1.0f + lambda_coat );
	float fresnel_coat = 0.04f + 0.96f * schlick;
	float coat = surface.clearcoat * d_coat * g_coat * fresnel_coat / ( 4.0f * cos_o * cos_i );
	float under = 1.0f - surface.clearcoat * fresnel_coat;
	float keep = 1.0f - surface.transmission * ( 1.0f - surface.metallic );
	float wrap = surface.subsurface * 0.5f;
	float diffuse_cos = ( cos_i + wrap ) / ( 1.0f + wrap );
	float luminance = max ( luminance_of ( surface.albedo ), 1e-4f );
	float3 f0 = 0.04f + ( surface.albedo - 0.04f ) * surface.metallic;
	float3 fresnel = f0 + ( 1.0f - f0 ) * schlick;
	float3 base_color = surface.albedo + ( surface.subsurface_color * luminance - surface.albedo ) * surface.subsurface * 0.5f;
	float3 diffuse = base_color * ( 1.0f - surface.metallic ) * keep;
	float3 tint = 0.5f + 0.5f * surface.albedo / luminance;
	float3 specular = d * g * fresnel / ( 4.0f * cos_o * cos_i );
	float3 lambert = diffuse * ( 1.0f - fresnel ) / pi;
	float3 sheen = surface.sheen * tint * schlick * ( 1.0f - surface.metallic ) * 0.25f;

	value = ( ( specular * keep + sheen ) * cos_i + lambert * diffuse_cos ) * under + coat * cos_i;

	float p_spec = 0.0f;
	float p_coat = 0.0f;

	lobes_of ( surface, cos_o, p_spec, p_coat );
	pdf = p_spec * d * g1 / ( 4.0f * cos_o ) + p_coat * d_coat * g1_coat / ( 4.0f * cos_o ) + ( 1.0f - p_spec - p_coat ) * cos_i / pi;

}

bool sample_bsdf ( surface_t surface, float3 wo, inout uint state, out float3 wi, out float3 weight ) {

	float3 n = surface.normal;
	float3 tangent;
	float3 bitangent;

	frame_of ( n, tangent, bitangent );
	wi = n;
	weight = float3 ( 0.0f, 0.0f, 0.0f );

	float cos_o = max ( dot ( n, wo ), 1e-4f );
	float3 o_local = float3 ( dot ( wo, tangent ), dot ( wo, bitangent ), cos_o );
	float alpha = max ( surface.roughness * surface.roughness, 0.002f );
	float aniso = clamp ( surface.anisotropy, -0.95f, 0.95f );
	float ax = max ( alpha * ( 1.0f + aniso ), 0.002f );
	float ay = max ( alpha * ( 1.0f - aniso ), 0.002f );
	float glass = surface.transmission * ( 1.0f - surface.metallic );

	if ( glass > 0.0f && random_unit ( state ) < glass ) {

		float u1 = random_unit ( state );
		float u2 = random_unit ( state );
		float3 m_local = ggx_sample ( o_local, ax, ay, u1, u2 );
		float3 m = tangent * m_local.x + bitangent * m_local.y + n * m_local.z;
		float cos_om = dot ( wo, m );

		if ( cos_om <= 0.0f )
			return false;

		float relative = surface.ior / max ( surface.ior_other, 1e-3f );
		float eta = surface.inside ? relative : 1.0f / max ( relative, 1e-3f );
		float f0 = ( relative - 1.0f ) / ( relative + 1.0f );
		float k = 1.0f - eta * eta * ( 1.0f - cos_om * cos_om );
		float cos_fresnel = eta > 1.0f && k > 0.0f ? sqrt ( k ) : cos_om;
		float fresnel = k <= 0.0f ? 1.0f : f0 * f0 + ( 1.0f - f0 * f0 ) * pow ( max ( 1.0f - cos_fresnel, 0.0f ), 5.0f );

		if ( random_unit ( state ) < fresnel ) {

			wi = normalize ( m * ( 2.0f * cos_om ) - wo );
			weight = float3 ( 1.0f, 1.0f, 1.0f );

		} else {

			wi = normalize ( wo * -eta + m * ( eta * cos_om - sqrt ( max ( k, 0.0f ) ) ) );
			weight = surface.albedo;

		}

		return true;

	}

	float p_spec = 0.0f;
	float p_coat = 0.0f;
	float pick = random_unit ( state );
	float u1 = random_unit ( state );
	float u2 = random_unit ( state );

	lobes_of ( surface, cos_o, p_spec, p_coat );

	if ( pick < p_spec + p_coat ) {

		float alpha_coat = max ( surface.clearcoat_roughness * surface.clearcoat_roughness, 0.002f );
		float3 m_local = pick < p_spec ? ggx_sample ( o_local, ax, ay, u1, u2 ) : ggx_sample ( o_local, alpha_coat, alpha_coat, u1, u2 );
		float3 m = tangent * m_local.x + bitangent * m_local.y + n * m_local.z;

		wi = normalize ( m * ( 2.0f * dot ( wo, m ) ) - wo );

	} else {

		float r = sqrt ( u1 );

		wi = normalize ( tangent * ( r * cos ( 6.2831853f * u2 ) ) + bitangent * ( r * sin ( 6.2831853f * u2 ) ) + n * sqrt ( max ( 1.0f - u1, 0.0f ) ) );

	}

	float3 value;
	float pdf = 0.0f;

	evaluate_bsdf ( surface, wo, wi, value, pdf );

	if ( pdf <= 1e-8f )
		return false;

	weight = value / pdf / max ( 1.0f - glass, 1e-4f );

	return true;

}

bool light_sample ( light_t light, float3 from, inout uint state, out float3 wi, out float distance, out float3 incoming ) {

	float3 aim = light.direction;

	wi = float3 ( 0.0f, 0.0f, 1.0f );
	distance = trace_far;
	incoming = float3 ( 0.0f, 0.0f, 0.0f );

	if ( light.kind == 3 ) {

		float3 toward = normalize ( -aim );

		if ( light.radius > 0.0f ) {

			float3 helper = abs ( toward.z ) < 0.9f ? float3 ( 0.0f, 0.0f, 1.0f ) : float3 ( 1.0f, 0.0f, 0.0f );
			float3 side = normalize ( cross ( toward, helper ) );
			float3 lift = cross ( side, toward );
			float spread = light.radius * sqrt ( random_unit ( state ) );
			float angle = 6.28318531f * random_unit ( state );

			toward = normalize ( toward + side * ( cos ( angle ) * spread ) + lift * ( sin ( angle ) * spread ) );

		}

		wi = toward;
		incoming = light.radiance;

		return true;

	}

	float3 target;

	if ( light.kind == 0 || light.kind == 4 ) {

		float3 facing;
		float area = 0.0f;

		if ( light.kind == 0 ) {

			float a = random_unit ( state );
			float b = random_unit ( state );
			float3 across = cross ( light.edge_u, light.edge_v );

			area = length ( across );

			if ( area <= 0.0f )
				return false;

			facing = across / area;
			target = light.corner + light.edge_u * a + light.edge_v * b;

		} else {

			facing = normalize ( aim );

			float3 helper = abs ( facing.z ) < 0.9f ? float3 ( 0.0f, 0.0f, 1.0f ) : float3 ( 1.0f, 0.0f, 0.0f );
			float3 side = normalize ( cross ( facing, helper ) );
			float3 lift = cross ( side, facing );
			float r = light.radius * sqrt ( random_unit ( state ) );
			float angle = 6.28318531f * random_unit ( state );

			target = light.position + side * ( cos ( angle ) * r ) + lift * ( sin ( angle ) * r );
			area = pi * light.radius * light.radius;

			if ( area <= 0.0f )
				return false;

		}

		float3 toward = target - from;
		float distance_squared = dot ( toward, toward );

		distance = sqrt ( distance_squared );

		if ( distance < 1e-4f )
			return false;

		toward = toward / distance;

		float cos_light = -dot ( facing, toward );

		if ( cos_light <= 0.0f )
			return false;

		wi = toward;
		incoming = light.radiance * ( cos_light * area / distance_squared );

		return true;

	}

	float3 jitter = float3 ( 0.0f, 0.0f, 0.0f );

	if ( light.radius > 0.0f ) {

		[loop]
		for ( int tries = 0; tries < 8; tries++ ) {

			jitter.x = random_unit ( state ) * 2.0f - 1.0f;
			jitter.y = random_unit ( state ) * 2.0f - 1.0f;
			jitter.z = random_unit ( state ) * 2.0f - 1.0f;

			if ( dot ( jitter, jitter ) <= 1.0f )
				break;

		}

		jitter = jitter * light.radius;

	}

	target = light.position + jitter;

	float3 toward = target - from;
	float distance_squared = dot ( toward, toward );

	distance = sqrt ( distance_squared );

	if ( distance < 1e-4f )
		return false;

	toward = toward / distance;

	float scale = 1.0f / distance_squared;

	if ( light.kind == 2 ) {

		float along = -dot ( toward, normalize ( aim ) );
		float outer = cos ( light.cone * 0.5f );
		float inner = cos ( light.cone * 0.5f * ( 1.0f - clamp ( light.blend, 0.0f, 1.0f ) ) );
		float t = inner > outer ? clamp ( ( along - outer ) / ( inner - outer ), 0.0f, 1.0f ) : ( along >= outer ? 1.0f : 0.0f );

		scale *= t * t * ( 3.0f - 2.0f * t );

		if ( scale <= 0.0f )
			return false;

	}

	wi = toward;
	incoming = light.radiance * scale;

	return true;

}

bool light_reaches ( light_t light, int material ) {

	if ( light.reach_at < 0.0f )
		return true;

	int slot = material;

	if ( material == -2 )
		slot = int ( light.reach_count );
	else if ( material < 0 )
		slot = int ( light.reach_count ) + 1;

	return texels [ int ( light.reach_at ) + slot ].word != 0u;

}

float3 direct_light ( surface_t surface, float3 wo, inout uint state ) {

	float3 total = float3 ( 0.0f, 0.0f, 0.0f );

	[loop]
	for ( int i = 0; i < light_count; i++ ) {

		float3 wi;
		float distance = 0.0f;
		float3 incoming;

		if ( !light_reaches ( lights [ i ], surface.material ) )
			continue;

		if ( !light_sample ( lights [ i ], surface.position, state, wi, distance, incoming ) )
			continue;

		float3 value;
		float pdf = 0.0f;

		evaluate_bsdf ( surface, wo, wi, value, pdf );

		if ( value.x + value.y + value.z <= 0.0f )
			continue;

		float seen = 0.0f;
		float2 where;
		int found_at = -1;

		if ( trace_scene ( surface.position + surface.geometric * trace_offset, wi, distance - trace_offset * 2.0f, true, seen, where, found_at ) )
			continue;

		total += incoming * value;

	}

	return total;

}

bool light_hit ( light_t light, float3 origin, float3 direction, float limit, out float3 shine ) {

	shine = float3 ( 0.0f, 0.0f, 0.0f );

	if ( light.kind == 3 ) {

		if ( light.radius <= 0.0f || limit < trace_far * 0.5f )
			return false;

		if ( dot ( normalize ( -light.direction ), direction ) < cos ( light.radius ) )
			return false;

		shine = light.radiance / max ( pi * light.radius * light.radius, 1e-6f );

		return true;

	}

	if ( light.kind == 0 || light.kind == 4 ) {

		float3 corner = light.position;
		float3 facing = float3 ( 0.0f, 0.0f, 1.0f );

		if ( light.kind == 0 ) {

			float3 across = cross ( light.edge_u, light.edge_v );
			float area = length ( across );

			if ( area <= 0.0f )
				return false;

			facing = across / area;
			corner = light.corner;

		} else
			facing = normalize ( light.direction );

		float facing_ray = dot ( facing, direction );

		if ( facing_ray >= -1e-6f )
			return false;

		float t = dot ( corner - origin, facing ) / facing_ray;

		if ( t <= 1e-4f || t >= limit )
			return false;

		float3 local = origin + direction * t - corner;

		if ( light.kind == 0 ) {

			float a = dot ( local, light.edge_u ) / dot ( light.edge_u, light.edge_u );
			float b = dot ( local, light.edge_v ) / dot ( light.edge_v, light.edge_v );

			if ( a < 0.0f || a > 1.0f || b < 0.0f || b > 1.0f )
				return false;

		} else if ( dot ( local, local ) > light.radius * light.radius )
			return false;

		shine = light.radiance;

		return true;

	}

	if ( light.radius <= 0.0f )
		return false;

	float3 offset = origin - light.position;
	float half_b = dot ( offset, direction );
	float disc = half_b * half_b - ( dot ( offset, offset ) - light.radius * light.radius );

	if ( disc < 0.0f )
		return false;

	float along_ray = -half_b - sqrt ( disc );

	if ( along_ray <= 1e-4f || along_ray >= limit )
		return false;

	if ( light.kind == 2 ) {

		float3 outward = normalize ( origin + direction * along_ray - light.position );

		if ( dot ( outward, normalize ( light.direction ) ) < cos ( light.cone * 0.5f ) )
			return false;

	}

	shine = light.radiance / ( pi * light.radius * light.radius );

	return true;

}

bool subsurface_walk ( surface_t entry, inout uint state, out surface_t left, out float3 tint ) {

	tint = float3 ( 1.0f, 1.0f, 1.0f );
	left = entry;

	float3 inward = -entry.geometric;
	float3 tangent;
	float3 bitangent;

	frame_of ( inward, tangent, bitangent );

	float spread = sqrt ( random_unit ( state ) );
	float along = sqrt ( max ( 0.0f, 1.0f - spread * spread ) );
	float turn = 6.28318531f * random_unit ( state );
	float3 origin = entry.position + inward * trace_offset;
	float3 direction = tangent * ( spread * cos ( turn ) ) + bitangent * ( spread * sin ( turn ) ) + inward * along;
	float3 wanted = saturate ( entry.subsurface_color );
	float3 s = float3 ( 4.09712f, 4.09712f, 4.09712f ) + wanted * 4.20863f - sqrt ( float3 ( 9.59217f, 9.59217f, 9.59217f ) + wanted * 41.6808f + wanted * wanted * 17.7126f );
	float3 single = saturate ( float3 ( 1.0f, 1.0f, 1.0f ) - s * s );
	float3 sigma = float3 ( 1.0f, 1.0f, 1.0f ) / max ( entry.subsurface_radius * entry.subsurface_scale, float3 ( 1e-6f, 1e-6f, 1e-6f ) );
	bool walking = true;
	bool came_out = false;
	int steps = 0;

	[loop]
	while ( walking && steps < 256 ) {

		steps++;

		surface_t wall;
		bool hit = surface_at ( origin, direction, false, wall );

		if ( !hit || !wall.inside ) {

			walking = false;

		} else {

			float reach = length ( wall.position - origin );
			int channel = min ( int ( random_unit ( state ) * 3.0f ), 2 );
			float picked = channel == 0 ? sigma.x : ( channel == 1 ? sigma.y : sigma.z );
			float travel = -log ( max ( 1.0f - random_unit ( state ), 1e-7f ) ) / picked;
			float3 chance = exp ( -sigma * min ( travel, reach ) );

			if ( travel < reach )
				chance = chance * sigma;

			float spread_pdf = ( chance.x + chance.y + chance.z ) / 3.0f;

			if ( entry.subsurface_scale.x != entry.subsurface_scale.y || entry.subsurface_scale.y != entry.subsurface_scale.z )
				tint = spread_pdf > 1e-30f ? tint * chance / spread_pdf : float3 ( 0.0f, 0.0f, 0.0f );

			if ( travel >= reach ) {

				walking = false;

				if ( wall.material == entry.material ) {

					left = wall;
					left.inside = false;
					left.subsurface = 0.0f;
					left.transmission = 0.0f;
					left.metallic = 0.0f;
					left.normal = -wall.normal;
					left.geometric = -wall.geometric;
					left.subsurface_color = entry.subsurface_color;
					left.albedo = float3 ( 1.0f, 1.0f, 1.0f );
					left.emission = float3 ( 0.0f, 0.0f, 0.0f );
					left.roughness = 1.0f;
					left.clearcoat = 0.0f;
					left.sheen = 0.0f;
					came_out = true;

				}

			} else {

				float turn_z = 1.0f - 2.0f * random_unit ( state );
				float turn_r = sqrt ( max ( 0.0f, 1.0f - turn_z * turn_z ) );
				float around = 6.28318531f * random_unit ( state );

				origin = origin + direction * travel;
				tint = tint * single;
				direction = float3 ( turn_r * cos ( around ), turn_r * sin ( around ), turn_z );

			}

		}

	}

	return came_out;

}

float catcher_shadow ( surface_t surface, inout uint state ) {

	float total = 0.0f;
	float lit = 0.0f;

	[loop]
	for ( int s = 0; s < 2; s++ ) {

		[loop]
		for ( int i = 0; i < light_count; i++ ) {

			float3 wi = float3 ( 0.0f, 0.0f, 1.0f );
			float distance = 0.0f;
			float3 incoming = float3 ( 0.0f, 0.0f, 0.0f );
			bool reached = light_reaches ( lights [ i ], surface.material );

			if ( reached )
				reached = light_sample ( lights [ i ], surface.position, state, wi, distance, incoming );

			float facing = dot ( wi, surface.normal );

			if ( reached && facing > 0.0f ) {

				float amount = luminance_of ( incoming ) * facing;
				float seen = 0.0f;
				float2 where;
				int found_at = -1;

				total += amount;

				if ( !trace_scene ( surface.position + surface.geometric * trace_offset, wi, distance - trace_offset * 2.0f, true, seen, where, found_at ) )
					lit += amount;

			}

		}

	}

	if ( total > 1e-8f )
		return clamp ( 1.0f - lit / total, 0.0f, 1.0f );

	return 0.0f;

}

bool volume_span ( volume_t volume, float3 origin, float3 direction, float limit, out float enter, out float leave ) {

	bool inside = true;

	enter = 0.0f;
	leave = limit;

	if ( abs ( direction.x ) < 1e-9f ) {

		if ( origin.x < volume.low.x || origin.x > volume.high.x )
			inside = false;

	} else {

		float a = ( volume.low.x - origin.x ) / direction.x;
		float b = ( volume.high.x - origin.x ) / direction.x;

		enter = max ( enter, min ( a, b ) );
		leave = min ( leave, max ( a, b ) );

	}

	if ( abs ( direction.y ) < 1e-9f ) {

		if ( origin.y < volume.low.y || origin.y > volume.high.y )
			inside = false;

	} else {

		float c = ( volume.low.y - origin.y ) / direction.y;
		float d = ( volume.high.y - origin.y ) / direction.y;

		enter = max ( enter, min ( c, d ) );
		leave = min ( leave, max ( c, d ) );

	}

	if ( abs ( direction.z ) < 1e-9f ) {

		if ( origin.z < volume.low.z || origin.z > volume.high.z )
			inside = false;

	} else {

		float e = ( volume.low.z - origin.z ) / direction.z;
		float f = ( volume.high.z - origin.z ) / direction.z;

		enter = max ( enter, min ( e, f ) );
		leave = min ( leave, max ( e, f ) );

	}

	return inside && enter < leave;

}

float volume_density ( volume_t volume, float3 place, out float heat ) {

	float lx = clamp ( ( place.x - volume.low.x ) / max ( volume.high.x - volume.low.x, 1e-6f ) * float ( volume.size_x ) - 0.5f, 0.0f, float ( volume.size_x - 1 ) );
	float ly = clamp ( ( place.y - volume.low.y ) / max ( volume.high.y - volume.low.y, 1e-6f ) * float ( volume.size_y ) - 0.5f, 0.0f, float ( volume.size_y - 1 ) );
	float lz = clamp ( ( place.z - volume.low.z ) / max ( volume.high.z - volume.low.z, 1e-6f ) * float ( volume.size_z ) - 0.5f, 0.0f, float ( volume.size_z - 1 ) );
	int x0 = min ( int ( lx ), max ( volume.size_x - 2, 0 ) );
	int y0 = min ( int ( ly ), max ( volume.size_y - 2, 0 ) );
	int z0 = min ( int ( lz ), max ( volume.size_z - 2, 0 ) );
	float fx = lx - float ( x0 );
	float fy = ly - float ( y0 );
	float fz = lz - float ( z0 );
	float density = 0.0f;
	float warm = 0.0f;

	[loop]
	for ( int corner = 0; corner < 8; corner++ ) {

		int dx = corner % 2;
		int dy = ( corner / 2 ) % 2;
		int dz = corner / 4;
		int x = min ( x0 + dx, volume.size_x - 1 );
		int y = min ( y0 + dy, volume.size_y - 1 );
		int z = min ( z0 + dz, volume.size_z - 1 );
		float wx = dx == 1 ? fx : 1.0f - fx;
		float wy = dy == 1 ? fy : 1.0f - fy;
		float wz = dz == 1 ? fz : 1.0f - fz;
		uint word = texels [ volume.at + ( z * volume.size_y + y ) * volume.size_x + x ].word;

		density += float ( word & 65535u ) * ( volume.density_top / 65535.0f ) * wx * wy * wz;
		warm += float ( word >> 16u ) * ( volume.heat_top / 65535.0f ) * wx * wy * wz;

	}

	heat = warm;

	return density * volume.scale;

}

float volume_transmittance ( float3 origin, float3 direction, float distance, inout uint state ) {

	float carried = 1.0f;

	[loop]
	for ( int n = 0; n < int ( volume_total ); n++ ) {

		volume_t volume = volumes [ n ];
		float enter = 0.0f;
		float leave = 0.0f;

		if ( volume.most > 0.0f && volume_span ( volume, origin, direction, distance, enter, leave ) ) {

			float t = enter;
			bool going = true;
			int steps = 0;

			[loop]
			while ( going && steps < 512 && carried > 1e-3f ) {

				steps++;
				t = t - log ( max ( 1.0f - random_unit ( state ), 1e-7f ) ) / volume.most;

				if ( t >= leave ) {

					going = false;

				} else {

					float heat = 0.0f;

					carried = carried * ( 1.0f - volume_density ( volume, origin + direction * t, heat ) / volume.most );

				}

			}

		}

	}

	return carried;

}

float3 volume_light ( float3 from, inout uint state ) {

	float3 total = float3 ( 0.0f, 0.0f, 0.0f );

	[loop]
	for ( int i = 0; i < light_count; i++ ) {

		float3 wi = float3 ( 0.0f, 0.0f, 1.0f );
		float distance = 0.0f;
		float3 incoming = float3 ( 0.0f, 0.0f, 0.0f );

		if ( light_sample ( lights [ i ], from, state, wi, distance, incoming ) ) {

			float seen = 0.0f;
			float2 where;
			int found_at = -1;

			if ( !trace_scene ( from, wi, distance - trace_offset * 2.0f, true, seen, where, found_at ) )
				total += incoming * ( volume_transmittance ( from, wi, distance, state ) * 0.0795774715f );

		}

	}

	return total;

}

bool volume_scatter ( float3 origin, float3 direction, float limit, inout uint state, inout float3 throughput, inout float3 radiance, out float3 next_origin, out float3 next_direction ) {

	bool scattered = false;

	next_origin = origin;
	next_direction = direction;

	[loop]
	for ( int n = 0; n < int ( volume_total ) && !scattered; n++ ) {

		volume_t volume = volumes [ n ];
		float enter = 0.0f;
		float leave = 0.0f;

		if ( volume.most > 0.0f && volume_span ( volume, origin, direction, limit, enter, leave ) ) {

			float t = enter;
			bool going = true;
			int steps = 0;

			[loop]
			while ( going && steps < 512 ) {

				steps++;
				t = t - log ( max ( 1.0f - random_unit ( state ), 1e-7f ) ) / volume.most;

				if ( t >= leave ) {

					going = false;

				} else {

					float3 place = origin + direction * t;
					float heat = 0.0f;
					float density = volume_density ( volume, place, heat );

					if ( volume.fire > 0.0f && heat > 0.15f ) {

						float glow = max ( heat - 0.15f, 0.0f );
						float strength = volume.fire * glow * glow * 6.0f;
						float3 flame = float3 ( strength, strength * ( 0.18f + 0.3f * min ( glow, 1.0f ) ), strength * 0.03f * min ( glow, 1.0f ) );

						radiance += throughput * flame * ( density / volume.most );

					}

					if ( random_unit ( state ) * volume.most < density ) {

						throughput *= volume.color;
						radiance += throughput * volume_light ( place, state );

						float turn_z = random_unit ( state ) * 2.0f - 1.0f;
						float turn_r = sqrt ( max ( 1.0f - turn_z * turn_z, 0.0f ) );
						float turn = 6.28318531f * random_unit ( state );

						next_origin = place;
						next_direction = float3 ( turn_r * cos ( turn ), turn_r * sin ( turn ), turn_z );
						scattered = true;
						going = false;

					}

				}

			}

		}

	}

	return scattered;

}

float3 fog_light ( float3 from, inout uint state ) {

	float3 total = float3 ( 0.0f, 0.0f, 0.0f );

	[loop]
	for ( int i = 0; i < light_count; i++ ) {

		float3 wi;
		float distance = 0.0f;
		float3 incoming;

		if ( !light_sample ( lights [ i ], from, state, wi, distance, incoming ) )
			continue;

		float seen = 0.0f;
		float2 where;
		int found_at = -1;

		if ( trace_scene ( from, wi, distance - trace_offset * 2.0f, true, seen, where, found_at ) )
			continue;

		total += incoming * 0.0795774715f;

	}

	return total;

}

[numthreads ( 8, 8, 1 )]
void cs_trace ( uint3 id : SV_DispatchThreadID ) {

	uint2 pixel = id.xy + uint2 ( uint ( tile_x ), uint ( tile_y ) );

	if ( pixel.x >= uint ( width ) || pixel.y >= uint ( height ) )
		return;

	uint at = pixel.y * uint ( width ) + pixel.x;
	uint state = ( at * 9781u + seed * 6271u ) ^ ( seed * 26699u + uint ( sample_index ) * 31847u );

	state = state * 747796405u + 2891336453u;
	random_unit ( state );

	float jitter_x = ( float ( sample_index % 4 ) + random_unit ( state ) ) * 0.25f;
	float jitter_y = ( float ( ( sample_index / 4 ) % 4 ) + random_unit ( state ) ) * 0.25f;
	float px = ( 2.0f * ( float ( pixel.x ) + jitter_x ) / float ( width ) - 1.0f ) * half_field * aspect;
	float py = ( 1.0f - 2.0f * ( float ( pixel.y ) + jitter_y ) / float ( height ) ) * half_field;
	float3 view_eye = eye;
	float3 view_forward = forward;
	float3 view_right = right;
	float3 view_up = up;
	float view_focus = focus;

	if ( moving != 0 ) {

		float moment = random_unit ( state );
		float3 to_aim = aim_start + ( aim_end - aim_start ) * moment;

		view_eye = eye + ( eye_end - eye ) * moment;
		view_forward = normalize ( to_aim );
		view_right = normalize ( cross ( view_forward, world_up ) );
		view_up = cross ( view_right, view_forward );

		if ( focus_fixed == 0 )
			view_focus = length ( to_aim );

	}

	float3 direction = normalize ( view_forward + view_right * px + view_up * py );
	float3 origin = view_eye;

	if ( aperture > 0.0f ) {

		float along = dot ( direction, view_forward );
		float3 focal = view_eye + direction * ( view_focus / max ( along, 1e-4f ) );
		float radius = aperture * sqrt ( random_unit ( state ) );
		float angle = 6.28318531f * random_unit ( state );

		origin = view_eye + view_right * ( cos ( angle ) * radius ) + view_up * ( sin ( angle ) * radius );
		direction = normalize ( focal - origin );

	}

	float3 radiance = float3 ( 0.0f, 0.0f, 0.0f );
	float3 throughput = float3 ( 1.0f, 1.0f, 1.0f );
	float3 first_albedo = background;
	float3 first_normal = float3 ( 0.0f, 0.0f, 0.0f );
	float3 first_facet = float3 ( 0.0f, 0.0f, 0.0f );
	float first_depth = 0.0f;
	float first_material = -1.0f;
	float fade = 0.0f;
	bool finished = false;
	int media [ 8 ];
	int media_count = 0;
	float alpha = 1.0f;
	bool seek_lights = false;
	bool diffuse_seen = false;

	media [ 0 ] = 0;

	int passed = 0;

	[loop]
	for ( int bounce = 0; bounce <= bounces && !finished; bounce++ ) {

		surface_t surface;
		bool hit = surface_at ( origin, direction, true, surface );

		if ( hit && !surface.floor_hit && surface.material >= 0 && materials [ surface.material ].transmission > 0.0f ) {

			int around = -1;

			for ( int held = 0; held < media_count; held++ ) {

				int other = media [ held ];

				if ( other != surface.material && materials [ other ].transmission > 0.0f && ( around < 0 || materials [ other ].priority >= materials [ around ].priority ) )
					around = other;

			}

			if ( around >= 0 && materials [ around ].priority > surface.priority && passed < 32 ) {

				if ( surface.inside ) {

					int slot = -1;

					for ( int m = 0; m < media_count; m++ )
						if ( media [ m ] == surface.material )
							slot = m;

					if ( slot >= 0 ) {

						for ( int later = slot; later + 1 < media_count; later++ )
							media [ later ] = media [ later + 1 ];

						media_count = media_count - 1;

					}

				} else if ( media_count < 8 ) {

					media [ media_count ] = surface.material;
					media_count = media_count + 1;

				}

				origin = surface.position + direction * trace_offset;
				passed = passed + 1;
				bounce = bounce - 1;

				continue;

			}

			surface.ior_other = around >= 0 ? materials [ around ].ior : 1.0f;

		}

		if ( seek_lights ) {

			float light_reach = trace_far;

			if ( hit )
				light_reach = length ( surface.position - origin );

			[loop]
			for ( int seen_light = 0; seen_light < light_count; seen_light++ ) {

				float3 shine;

				if ( light_hit ( lights [ seen_light ], origin, direction, light_reach, shine ) ) {

					float3 focused = throughput * shine;
					float focused_peak = max ( focused.x, max ( focused.y, focused.z ) );

					if ( focused_peak > trace_firefly )
						focused = focused * ( trace_firefly / focused_peak );

					radiance += focused;

				}

			}

			seek_lights = false;

		}

		if ( volume_total > 0.5f ) {

			float smoke_reach = trace_far;

			if ( hit )
				smoke_reach = length ( surface.position - origin );

			float3 smoke_origin;
			float3 smoke_direction;

			if ( volume_scatter ( origin, direction, smoke_reach, state, throughput, radiance, smoke_origin, smoke_direction ) ) {

				if ( bounce == 0 )
					first_albedo = volumes [ 0 ].color;

				origin = smoke_origin;
				direction = smoke_direction;

				continue;

			}

		}

		float medium_density = 0.0f;
		float3 medium_color = float3 ( 1.0f, 1.0f, 1.0f );

		if ( hit && surface.inside ) {

			medium_density = surface.volume_density;
			medium_color = surface.volume_color;

		}

		if ( media_count > 0 ) {

			material_t around = materials [ media [ media_count - 1 ] ];

			medium_density = around.volume_density;
			medium_color = around.volume_color;

		}

		if ( hit && medium_density > 0.0f ) {

			float inner_reach = length ( surface.position - origin );
			float inner_travel = -log ( max ( 1.0f - random_unit ( state ), 1e-7f ) ) / medium_density;

			if ( inner_travel < inner_reach ) {

				float inner_z = 1.0f - 2.0f * random_unit ( state );
				float inner_r = sqrt ( max ( 0.0f, 1.0f - inner_z * inner_z ) );
				float inner_turn = random_unit ( state ) * 6.2831853f;

				throughput *= medium_color;

				if ( bounce == 0 )
					first_albedo = medium_color;

				origin = origin + direction * inner_travel;
				direction = float3 ( inner_r * cos ( inner_turn ), inner_r * sin ( inner_turn ), inner_z );

				continue;

			}

		}

		if ( fog_density > 0.0f ) {

			float reach = trace_far;

			if ( hit )
				reach = length ( surface.position - origin );

			float travel = -log ( max ( 1.0f - random_unit ( state ), 1e-7f ) ) / fog_density;
			float3 misted = origin + direction * travel;

			if ( travel < reach && misted.z <= fog_height ) {

				throughput *= fog_color;
				radiance += throughput * fog_light ( misted, state );

				float turn_z = random_unit ( state ) * 2.0f - 1.0f;
				float turn_r = sqrt ( max ( 1.0f - turn_z * turn_z, 0.0f ) );
				float turn = 6.28318531f * random_unit ( state );

				if ( bounce == 0 )
					first_albedo = fog_color;

				origin = misted;
				direction = float3 ( turn_r * cos ( turn ), turn_r * sin ( turn ), turn_z );

				continue;

			}

		}

		if ( !hit ) {

			if ( bounce == 0 ) {

				radiance = background;

				if ( see_through > 0.5f ) {

					radiance = float3 ( 0.0f, 0.0f, 0.0f );
					alpha = 0.0f;

				} else if ( sky_width > 0 && sky_shown != 0 ) {

					radiance = environment ( direction );
					first_albedo = radiance;

				}

			} else
				radiance += throughput * environment ( direction );

			finished = true;

			continue;

		}

		float3 wo = -direction;

		if ( bounce == 0 ) {

			fade = surface.floor_hit ? surface.fade : 0.0f;
			first_albedo = surface.albedo;
			first_normal = surface.normal;
			first_facet = surface.geometric;
			first_depth = length ( surface.position - origin );
			first_material = float ( surface.material );

			if ( surface.holdout || surface.catcher || ( surface.floor_hit && see_through > 0.5f ) ) {

				float shade = 0.0f;

				if ( surface.catcher || surface.floor_hit )
					shade = catcher_shadow ( surface, state );

				if ( surface.floor_hit )
					shade = shade * ( 1.0f - surface.fade );

				if ( see_through > 0.5f || surface.holdout ) {

					radiance = float3 ( 0.0f, 0.0f, 0.0f );
					alpha = shade;

				} else
					radiance = background * ( 1.0f - shade );

				fade = 0.0f;
				finished = true;

				continue;

			}

		}

		if ( surface.subsurface > 0.0f && surface.subsurface_radius > 0.0f && !surface.inside && !surface.floor_hit ) {

			if ( random_unit ( state ) < surface.subsurface * ( 1.0f - surface.metallic ) ) {

				surface_t left;
				float3 tint;
				bool through = subsurface_walk ( surface, state, left, tint );

				if ( !through ) {

					finished = true;

					continue;

				}

				surface = left;
				throughput *= tint;
				wo = surface.normal;

			}

		}

		float3 added = throughput * ( direct_light ( surface, wo, state ) + surface.emission );

		if ( bounce > 0 ) {

			float peak = max ( added.x, max ( added.y, added.z ) );

			if ( peak > trace_firefly )
				added *= trace_firefly / peak;

		}

		radiance += added;

		if ( bounce == bounces ) {

			finished = true;

			continue;

		}

		float3 wi;
		float3 weight;

		if ( !sample_bsdf ( surface, wo, state, wi, weight ) ) {

			finished = true;

			continue;

		}

		throughput *= weight;

		bool mirror_like = surface.transmission > 0.05f || ( surface.roughness < 0.2f && surface.metallic > 0.5f );

		seek_lights = caustics_on > 0.5f && diffuse_seen && mirror_like;
		diffuse_seen = diffuse_seen || !mirror_like;

		if ( bounce >= 2 ) {

			float keep = clamp ( max ( throughput.x, max ( throughput.y, throughput.z ) ), 0.05f, 0.95f );

			if ( random_unit ( state ) > keep ) {

				finished = true;

				continue;

			}

			throughput /= keep;

		}

		float side = dot ( wi, surface.geometric ) >= 0.0f ? 1.0f : -1.0f;

		if ( side < 0.0f && !surface.floor_hit && surface.material >= 0 ) {

			if ( surface.inside ) {

				int slot = -1;

				[loop]
				for ( int m = 0; m < media_count; m++ ) {

					if ( media [ m ] == surface.material )
						slot = m;

				}

				if ( slot >= 0 ) {

					[loop]
					for ( int later = slot; later + 1 < media_count; later++ )
						media [ later ] = media [ later + 1 ];

					media_count = media_count - 1;

				}

			} else if ( media_count < 8 ) {

				media [ media_count ] = surface.material;
				media_count = media_count + 1;

			}

		}

		origin = surface.position + surface.geometric * trace_offset * side;
		direction = wi;

	}

	if ( fade > 0.0f ) {

		radiance = radiance * ( 1.0f - fade ) + background * fade;
		first_albedo = first_albedo * ( 1.0f - fade ) + background * fade;

	}

	if ( !all ( isfinite ( radiance ) ) )
		radiance = float3 ( 0.0f, 0.0f, 0.0f );

	if ( !all ( isfinite ( first_albedo ) ) || !isfinite ( first_depth ) ) {

		first_albedo = background;
		first_depth = 0.0f;

	}

	if ( !all ( isfinite ( first_normal ) ) )
		first_normal = float3 ( 0.0f, 0.0f, 0.0f );

	if ( !isfinite ( alpha ) )
		alpha = 1.0f;

	out_color [ at ] = out_color [ at ] + float4 ( radiance, alpha );
	out_albedo [ at ] = out_albedo [ at ] + float4 ( first_albedo, first_depth );
	out_normal [ at ] = out_normal [ at ] + float4 ( first_normal, 0.0f );

	if ( sample_index == 0 )
		out_facet [ at ] = float4 ( first_facet, first_material );

}