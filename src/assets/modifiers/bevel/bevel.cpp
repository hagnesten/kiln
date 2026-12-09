#include "assets/modifiers/bevel/bevel.h"
#include "assets/edge_marks/edge_marks.h"
#include "assets/modifiers/basic/basic.h"
#include "base/math/math.h"
#include "base/sort/sort.h"

int32_t assets::corner_root ( base::list < int32_t >& parent, int32_t at ) {

	while ( parent [ static_cast < size_t > ( at ) ] != at ) {

		parent [ static_cast < size_t > ( at ) ] = parent [ static_cast < size_t > ( parent [ static_cast < size_t > ( at ) ] ) ];
		at = parent [ static_cast < size_t > ( at ) ];

	}

	return at;

}

bool assets::bevel_mesh ( mod_mesh& mesh, float width, float angle, bool weighted ) {

	if ( width <= 0.0f || mesh.triangles.count ( ) < 3 )
		return false;

	base::list < float > marks = mesh.edge_marks;

	mesh.uvs.clear ( );
	weld_mesh ( mesh, bevel_weld );

	int32_t count = mesh.positions.count ( ) / 3;
	int32_t faces = mesh.triangles.count ( ) / 3;
	base::list < math::vec3 > normals;
	base::list < uint64_t > keys;
	base::list < int32_t > order;
	auto corner_vertex = [ & ] ( int32_t corner ) { return mesh.triangles [ static_cast < size_t > ( corner ) ]; };
	auto point = [ & ] ( uint32_t v ) { return math::vec3 ( mesh.positions [ v * 3 ], mesh.positions [ v * 3 + 1 ], mesh.positions [ v * 3 + 2 ] ); };

	for ( int32_t f = 0; f < faces; f++ ) {

		math::vec3 a = point ( corner_vertex ( f * 3 ) );
		math::vec3 b = point ( corner_vertex ( f * 3 + 1 ) );
		math::vec3 c = point ( corner_vertex ( f * 3 + 2 ) );
		math::vec3 n = math::cross ( b - a, c - a );
		float length = math::sqrt ( math::dot ( n, n ) );

		normals.push ( length > 1e-12f ? n * ( 1.0f / length ) : math::vec3 ( 0.0f, 0.0f, 1.0f ) );

		for ( int32_t e = 0; e < 3; e++ ) {

			keys.push ( static_cast < uint64_t > ( corner_vertex ( f * 3 + e ) ) << 32 | static_cast < uint64_t > ( corner_vertex ( f * 3 + ( e + 1 ) % 3 ) ) );
			order.push ( f * 3 + e );

		}

	}

	base::sort ( order.data ( ), order.count ( ), [ & ] ( int32_t a, int32_t b ) {

		return keys [ static_cast < size_t > ( a ) ] < keys [ static_cast < size_t > ( b ) ];

	} );

	auto find_edge = [ & ] ( uint32_t from, uint32_t to ) -> int32_t {

		uint64_t wanted = static_cast < uint64_t > ( from ) << 32 | static_cast < uint64_t > ( to );
		int32_t low = 0;
		int32_t high = order.count ( );

		while ( low < high ) {

			int32_t middle = ( low + high ) / 2;

			if ( keys [ static_cast < size_t > ( order [ static_cast < size_t > ( middle ) ] ) ] < wanted )
				low = middle + 1;
			else
				high = middle;

		}

		return low < order.count ( ) && keys [ static_cast < size_t > ( order [ static_cast < size_t > ( low ) ] ) ] == wanted ? order [ static_cast < size_t > ( low ) ] : -1;

	};

	float limit = math::cos ( math::radians ( base::clamp ( angle, 0.0f, 179.0f ) ) );
	base::list < int32_t > twin;
	base::list < uint8_t > sharp;
	base::list < float > amount;

	for ( int32_t h = 0; h < faces * 3; h++ ) {

		int32_t f = h / 3;
		int32_t e = h % 3;
		int32_t other = find_edge ( corner_vertex ( f * 3 + ( e + 1 ) % 3 ), corner_vertex ( f * 3 + e ) );
		float weight = 1.0f;

		if ( weighted && other >= 0 ) {

			uint32_t from = corner_vertex ( f * 3 + e );
			uint32_t to = corner_vertex ( f * 3 + ( e + 1 ) % 3 );

			weight = edge_mark_value ( marks, mesh.positions.data ( ) + from * 3, mesh.positions.data ( ) + to * 3, edge_mark_bevel );

		}

		twin.push ( other );
		amount.push ( weight );
		sharp.push ( other >= 0 && ( weighted ? weight > 0.0f : math::dot ( normals [ static_cast < size_t > ( f ) ], normals [ static_cast < size_t > ( other / 3 ) ] ) < limit ) ? 1 : 0 );

	}

	base::list < int32_t > parent;

	for ( int32_t c = 0; c < faces * 3; c++ )
		parent.push ( c );

	for ( int32_t h = 0; h < faces * 3; h++ ) {

		int32_t other = twin [ static_cast < size_t > ( h ) ];

		if ( other < 0 || sharp [ static_cast < size_t > ( h ) ] )
			continue;

		int32_t f = h / 3;
		int32_t e = h % 3;
		int32_t g = other / 3;
		int32_t ge = other % 3;
		int32_t pairs [ 2 ] [ 2 ] = { { f * 3 + e, g * 3 + ( ge + 1 ) % 3 }, { f * 3 + ( e + 1 ) % 3, g * 3 + ge } };

		for ( const int32_t* pair : pairs ) {

			int32_t a = corner_root ( parent, pair [ 0 ] );
			int32_t b = corner_root ( parent, pair [ 1 ] );

			if ( a != b )
				parent [ static_cast < size_t > ( b ) ] = a;

		}

	}

	base::list < math::vec3 > shift;
	base::list < int32_t > group_vertex;

	shift.fill ( static_cast < size_t > ( faces * 3 ), math::vec3 ( 0.0f, 0.0f, 0.0f ) );
	group_vertex.fill ( static_cast < size_t > ( faces * 3 ), -1 );

	for ( int32_t h = 0; h < faces * 3; h++ ) {

		if ( !sharp [ static_cast < size_t > ( h ) ] )
			continue;

		int32_t f = h / 3;
		int32_t e = h % 3;
		math::vec3 a = point ( corner_vertex ( f * 3 + e ) );
		math::vec3 b = point ( corner_vertex ( f * 3 + ( e + 1 ) % 3 ) );
		math::vec3 c = point ( corner_vertex ( f * 3 + ( e + 2 ) % 3 ) );
		math::vec3 inward = math::normalize ( math::cross ( normals [ static_cast < size_t > ( f ) ], b - a ) );

		if ( math::dot ( inward, c - a ) < 0.0f )
			inward = inward * -1.0f;

		int32_t ends [ 2 ] = { f * 3 + e, f * 3 + ( e + 1 ) % 3 };

		for ( int32_t corner : ends ) {

			int32_t root = corner_root ( parent, corner );

			shift [ static_cast < size_t > ( root ) ] = shift [ static_cast < size_t > ( root ) ] + inward * ( width * amount [ static_cast < size_t > ( h ) ] );

		}

	}

	mod_mesh out;

	for ( int32_t c = 0; c < faces * 3; c++ ) {

		int32_t root = corner_root ( parent, c );

		if ( group_vertex [ static_cast < size_t > ( root ) ] < 0 ) {

			math::vec3 p = point ( corner_vertex ( c ) ) + shift [ static_cast < size_t > ( root ) ];

			group_vertex [ static_cast < size_t > ( root ) ] = out.positions.count ( ) / 3;
			out.positions.push ( p.x );
			out.positions.push ( p.y );
			out.positions.push ( p.z );

		}

	}

	auto group_of = [ & ] ( int32_t corner ) { return static_cast < uint32_t > ( group_vertex [ static_cast < size_t > ( corner_root ( parent, corner ) ) ] ); };

	for ( int32_t c = 0; c < faces * 3; c++ )
		out.triangles.push ( group_of ( c ) );

	for ( int32_t h = 0; h < faces * 3; h++ ) {

		int32_t other = twin [ static_cast < size_t > ( h ) ];

		if ( !sharp [ static_cast < size_t > ( h ) ] || other < h )
			continue;

		int32_t f = h / 3;
		int32_t e = h % 3;
		int32_t g = other / 3;
		int32_t ge = other % 3;
		uint32_t a_f = group_of ( f * 3 + e );
		uint32_t b_f = group_of ( f * 3 + ( e + 1 ) % 3 );
		uint32_t b_g = group_of ( g * 3 + ge );
		uint32_t a_g = group_of ( g * 3 + ( ge + 1 ) % 3 );

		out.triangles.push ( b_f );
		out.triangles.push ( a_f );
		out.triangles.push ( a_g );
		out.triangles.push ( b_f );
		out.triangles.push ( a_g );
		out.triangles.push ( b_g );

	}

	base::list < base::list < int32_t > > around;

	around.resize ( static_cast < size_t > ( count ) );

	for ( int32_t c = 0; c < faces * 3; c++ ) {

		int32_t root = corner_root ( parent, c );
		base::list < int32_t >& groups = around [ corner_vertex ( c ) ];
		bool known = false;

		for ( int32_t g : groups )
			known = known || g == root;

		if ( !known )
			groups.push ( root );

	}

	for ( int32_t v = 0; v < count; v++ ) {

		base::list < int32_t >& groups = around [ static_cast < size_t > ( v ) ];

		if ( groups.count ( ) < 3 )
			continue;

		math::vec3 up ( 0.0f, 0.0f, 0.0f );

		for ( int32_t c = 0; c < faces * 3; c++ )
			if ( corner_vertex ( c ) == static_cast < uint32_t > ( v ) )
				up = up + normals [ static_cast < size_t > ( c / 3 ) ];

		up = math::normalize ( up );

		math::vec3 helper = math::abs ( up.z ) < 0.9f ? math::vec3 ( 0.0f, 0.0f, 1.0f ) : math::vec3 ( 1.0f, 0.0f, 0.0f );
		math::vec3 side = math::normalize ( math::cross ( up, helper ) );
		math::vec3 front = math::cross ( up, side );
		base::list < float > turns;

		for ( int32_t g : groups ) {

			math::vec3 d = shift [ static_cast < size_t > ( g ) ];

			turns.push ( math::atan2 ( math::dot ( d, front ), math::dot ( d, side ) ) );

		}

		base::list < int32_t > ring;

		for ( int32_t i = 0; i < groups.count ( ); i++ )
			ring.push ( i );

		base::sort ( ring.data ( ), ring.count ( ), [ & ] ( int32_t a, int32_t b ) {

			return turns [ static_cast < size_t > ( a ) ] < turns [ static_cast < size_t > ( b ) ];

		} );

		uint32_t first = static_cast < uint32_t > ( group_vertex [ static_cast < size_t > ( groups [ static_cast < size_t > ( ring [ 0 ] ) ] ) ] );

		for ( int32_t i = 1; i + 1 < ring.count ( ); i++ ) {

			uint32_t b = static_cast < uint32_t > ( group_vertex [ static_cast < size_t > ( groups [ static_cast < size_t > ( ring [ static_cast < size_t > ( i ) ] ) ] ) ] );
			uint32_t c = static_cast < uint32_t > ( group_vertex [ static_cast < size_t > ( groups [ static_cast < size_t > ( ring [ static_cast < size_t > ( i + 1 ) ] ) ] ) ] );
			math::vec3 pa ( out.positions [ first * 3 ], out.positions [ first * 3 + 1 ], out.positions [ first * 3 + 2 ] );
			math::vec3 pb ( out.positions [ b * 3 ], out.positions [ b * 3 + 1 ], out.positions [ b * 3 + 2 ] );
			math::vec3 pc ( out.positions [ c * 3 ], out.positions [ c * 3 + 1 ], out.positions [ c * 3 + 2 ] );
			bool flip = math::dot ( math::cross ( pb - pa, pc - pa ), up ) < 0.0f;

			out.triangles.push ( first );
			out.triangles.push ( flip ? c : b );
			out.triangles.push ( flip ? b : c );

		}

	}

	mesh = static_cast < mod_mesh&& > ( out );

	return true;

}