#include "assets/simulate/forces/forces.h"
#include "assets/modifiers/basic/basic.h"
#include "base/math/math.h"

void assets::field_force ( const sim_world& world, const float* point, float time, float* out ) {

	out [ 0 ] = 0.0f;
	out [ 1 ] = 0.0f;
	out [ 2 ] = -world.gravity;

	for ( const sim_field& field : world.fields ) {

		float d [ 3 ] = { point [ 0 ] - field.position [ 0 ], point [ 1 ] - field.position [ 1 ], point [ 2 ] - field.position [ 2 ] };
		float distance = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );
		float fade = 1.0f / ( 1.0f + field.falloff * distance * distance * 0.001f );

		if ( field.kind == field_kind::WIND ) {

			for ( int32_t k = 0; k < 3; k++ )
				out [ k ] += field.axis [ k ] * field.strength * fade;

		} else if ( field.kind == field_kind::VORTEX ) {

			float c [ 3 ] = { field.axis [ 1 ] * d [ 2 ] - field.axis [ 2 ] * d [ 1 ], field.axis [ 2 ] * d [ 0 ] - field.axis [ 0 ] * d [ 2 ], field.axis [ 0 ] * d [ 1 ] - field.axis [ 1 ] * d [ 0 ] };
			float length = math::sqrt ( c [ 0 ] * c [ 0 ] + c [ 1 ] * c [ 1 ] + c [ 2 ] * c [ 2 ] );

			for ( int32_t k = 0; length > 1e-6f && k < 3; k++ )
				out [ k ] += c [ k ] / length * field.strength * fade;

		} else if ( field.kind == field_kind::ATTRACT ) {

			for ( int32_t k = 0; distance > 1e-4f && k < 3; k++ )
				out [ k ] -= d [ k ] / distance * field.strength * fade;

		} else if ( field.kind == field_kind::TURBULENCE ) {

			for ( int32_t k = 0; k < 3; k++ )
				out [ k ] += value_noise ( point [ 0 ] * 0.05f + time, point [ 1 ] * 0.05f, point [ 2 ] * 0.05f, static_cast < float > ( k ) * 17.0f ) * field.strength * fade;

		}

	}

}

void assets::quat_multiply ( const float* a, const float* b, float* out ) {

	float made [ 4 ] = {
		a [ 3 ] * b [ 0 ] + a [ 0 ] * b [ 3 ] + a [ 1 ] * b [ 2 ] - a [ 2 ] * b [ 1 ],
		a [ 3 ] * b [ 1 ] - a [ 0 ] * b [ 2 ] + a [ 1 ] * b [ 3 ] + a [ 2 ] * b [ 0 ],
		a [ 3 ] * b [ 2 ] + a [ 0 ] * b [ 1 ] - a [ 1 ] * b [ 0 ] + a [ 2 ] * b [ 3 ],
		a [ 3 ] * b [ 3 ] - a [ 0 ] * b [ 0 ] - a [ 1 ] * b [ 1 ] - a [ 2 ] * b [ 2 ] };

	for ( int32_t k = 0; k < 4; k++ )
		out [ k ] = made [ k ];

}

void assets::quat_rotate ( const float* q, const float* v, float* out ) {

	float m [ 9 ];

	quat_matrix ( q, m );

	float made [ 3 ] = { m [ 0 ] * v [ 0 ] + m [ 1 ] * v [ 1 ] + m [ 2 ] * v [ 2 ], m [ 3 ] * v [ 0 ] + m [ 4 ] * v [ 1 ] + m [ 5 ] * v [ 2 ], m [ 6 ] * v [ 0 ] + m [ 7 ] * v [ 1 ] + m [ 8 ] * v [ 2 ] };

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = made [ k ];

}

void assets::quat_normalize ( float* q ) {

	float length = math::sqrt ( q [ 0 ] * q [ 0 ] + q [ 1 ] * q [ 1 ] + q [ 2 ] * q [ 2 ] + q [ 3 ] * q [ 3 ] );

	if ( length < 1e-12f ) {

		q [ 0 ] = q [ 1 ] = q [ 2 ] = 0.0f;
		q [ 3 ] = 1.0f;

		return;

	}

	for ( int32_t k = 0; k < 4; k++ )
		q [ k ] /= length;

}

void assets::quat_matrix ( const float* q, float* m ) {

	float x = q [ 0 ];
	float y = q [ 1 ];
	float z = q [ 2 ];
	float w = q [ 3 ];

	m [ 0 ] = 1.0f - 2.0f * ( y * y + z * z );
	m [ 1 ] = 2.0f * ( x * y - z * w );
	m [ 2 ] = 2.0f * ( x * z + y * w );
	m [ 3 ] = 2.0f * ( x * y + z * w );
	m [ 4 ] = 1.0f - 2.0f * ( x * x + z * z );
	m [ 5 ] = 2.0f * ( y * z - x * w );
	m [ 6 ] = 2.0f * ( x * z - y * w );
	m [ 7 ] = 2.0f * ( y * z + x * w );
	m [ 8 ] = 1.0f - 2.0f * ( x * x + y * y );

}