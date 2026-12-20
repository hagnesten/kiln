#include "shell/mcp/mcp.h"
#include "shell/bridge/bridge.h"
#include "shell/workspaces/workspaces.h"
#include "editor/core/core.h"
#include "platform/files/files.h"
#include "platform/desktop/desktop.h"
#include "base/files/files.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

void shell::write_schema ( const char* params, json::writer& out ) {

	out.open_object ( ).key ( "type" ).string ( "object" ).key ( "properties" ).open_object ( );

	base::list < base::list < char > > required;
	const char* at = params ? params : "";

	while ( *at ) {

		char name [ 64 ] = { };
		char description [ 512 ] = { };
		int32_t n = 0;
		bool needed = false;
		bool number = false;
		bool flag = false;

		while ( *at && *at != '!' && *at != '#' && *at != '?' && *at != ':' && *at != '|' && n < 63 )
			name [ n++ ] = *at++;

		while ( *at == '!' || *at == '#' || *at == '?' ) {

			needed = needed || *at == '!';
			number = number || *at == '#';
			flag = flag || *at == '?';
			at++;

		}

		n = 0;

		if ( *at == ':' ) {

			at++;

			while ( *at && *at != '|' && n < 511 )
				description [ n++ ] = *at++;

		}

		if ( *at == '|' )
			at++;

		if ( !name [ 0 ] )
			continue;

		out.key ( name ).open_object ( ).key ( "type" ).string ( flag ? "boolean" : ( number ? "number" : "string" ) );

		if ( description [ 0 ] )
			out.key ( "description" ).string ( description );

		out.close_object ( );

		if ( needed ) {

			base::list < char >& kept = required.emplace ( );

			for ( const char* c = name; *c; c++ )
				kept.push ( *c );

			kept.push ( 0 );

		}

	}

	out.close_object ( );

	if ( !required.empty ( ) ) {

		out.key ( "required" ).open_array ( );

		for ( const base::list < char >& item : required )
			out.string ( item.data ( ) );

		out.close_array ( );

	}

	out.close_object ( );

}

bool shell::mcp_call ( app& owner, const char* name, const json::value* args, base::list < wchar_t >& out ) {

	plugin::tool* const tools [ 2 ] = { owner.tool, owner.effects };

	for ( int32_t t = 0, k = 0; t < 2; k++ ) {

		plugin::tool* tool = tools [ t ];

		if ( !tool || k >= tool->mcp_tool_count ( ) ) {

			t++;
			k = -1;

			continue;

		}

		const plugin::mcp_tool_info* info = tool->mcp_tool ( k );

		if ( !info || !base::same_text ( info->name, name ) )
			continue;

		base::list < base::list < wchar_t > > keys;
		base::list < base::list < wchar_t > > values;
		base::list < plugin::mcp_argument > passed;
		int32_t given = args && args->kind == json::type::OBJECT ? args->keys.count ( ) : 0;

		for ( int32_t a = 0; a < given; a++ ) {

			const json::value& item = args->items [ static_cast < size_t > ( a ) ];
			base::list < wchar_t >& key = keys.emplace ( );
			base::list < wchar_t >& value = values.emplace ( );
			base::writer text;

			key.resize ( static_cast < size_t > ( args->keys [ static_cast < size_t > ( a ) ].count ( ) ) + 2 );
			json::to_wide ( args->keys [ static_cast < size_t > ( a ) ].data ( ), key.data ( ), key.count ( ) );

			if ( item.kind == json::type::STRING ) {

				value.resize ( static_cast < size_t > ( item.text.count ( ) ) + 2 );
				json::to_wide ( item.string ( ), value.data ( ), value.count ( ) );

				continue;

			}

			if ( item.kind == json::type::BOOLEAN )
				text.add ( item.flag ? L"true" : L"false" );
			else if ( item.kind == json::type::NUMBER && item.number == static_cast < double > ( static_cast < int64_t > ( item.number ) ) )
				text.number ( static_cast < int64_t > ( item.number ) );
			else if ( item.kind == json::type::NUMBER )
				text.fixed ( item.number, 6 );

			for ( int32_t c = 0; c <= text.size ( ); c++ )
				value.push ( c < text.size ( ) ? text.text ( ) [ c ] : 0 );

		}

		for ( int32_t a = 0; a < given; a++ )
			passed.push ( plugin::mcp_argument { keys [ static_cast < size_t > ( a ) ].data ( ), values [ static_cast < size_t > ( a ) ].data ( ) } );

		base::list < wchar_t > buffer;

		buffer.resize ( plugin::mcp_reply_room );
		buffer [ 0 ] = 0;

		bool ok = tool->mcp_call ( k, passed.data ( ), passed.count ( ), buffer.data ( ), buffer.count ( ) );

		if ( tool == owner.effects && !owner.effects_shown ( ) )
			owner.apply_workspace ( static_cast < int32_t > ( workspace::EFFECTS ) );

		if ( tool == owner.tool ) {

			models::editor* editor = static_cast < models::editor* > ( tool );

			if ( editor->model_workspace_request >= 0 ) {

				owner.apply_workspace ( editor->model_workspace_request );
				editor->model_workspace_request = -1;

			}

		}

		out.clear ( );

		for ( int32_t c = 0; c < buffer.count ( ) && buffer [ static_cast < size_t > ( c ) ]; c++ )
			out.push ( buffer [ static_cast < size_t > ( c ) ] );

		if ( out.empty ( ) )
			for ( const wchar_t* text_at = ok ? L"Done." : L"The call failed."; *text_at; text_at++ )
				out.push ( *text_at );

		return ok;

	}

	for ( const wchar_t* text_at = L"No such tool."; *text_at; text_at++ )
		out.push ( *text_at );

	return false;

}

void shell::mcp_message ( app& owner, const json::value& message, json::writer& reply, base::list < wchar_t >* said ) {

	const json::value* id = message.get ( "id" );
	const json::value* method = message.get ( "method" );
	const char* name = method ? method->string ( ) : "";

	if ( !id || id->kind == json::type::NONE )
		return;

	reply.open_object ( ).key ( "jsonrpc" ).string ( "2.0" ).key ( "id" ).copy ( *id );

	if ( base::same_text ( name, "initialize" ) ) {

		const json::value* params = message.get ( "params" );
		const json::value* version = params ? params->get ( "protocolVersion" ) : nullptr;

		reply.key ( "result" ).open_object ( );
		reply.key ( "protocolVersion" ).string ( version && version->kind == json::type::STRING ? version->string ( ) : "2025-06-18" );
		reply.key ( "capabilities" ).open_object ( ).key ( "tools" ).open_object ( ).key ( "listChanged" ).boolean ( false ).close_object ( ).close_object ( );
		reply.key ( "serverInfo" ).open_object ( ).key ( "name" ).string ( mcp_server_name ).key ( "version" ).string ( mcp_server_version ).close_object ( );
		reply.key ( "instructions" ).string ( mcp_instructions );
		reply.close_object ( );

	} else if ( base::same_text ( name, "ping" ) ) {

		reply.key ( "result" ).open_object ( ).close_object ( );

	} else if ( base::same_text ( name, "tools/list" ) ) {

		reply.key ( "result" ).open_object ( ).key ( "tools" ).open_array ( );

		plugin::tool* const tools [ 2 ] = { owner.tool, owner.effects };

		for ( plugin::tool* each : tools ) {

			for ( int32_t k = 0; each && k < each->mcp_tool_count ( ); k++ ) {

				const plugin::mcp_tool_info* info = each->mcp_tool ( k );

				if ( !info )
					continue;

				reply.open_object ( ).key ( "name" ).string ( info->name ).key ( "description" ).string ( info->description ).key ( "inputSchema" );
				write_schema ( info->params, reply );
				reply.close_object ( );

			}

		}

		reply.close_array ( ).close_object ( );

	} else if ( base::same_text ( name, "tools/call" ) ) {

		const json::value* params = message.get ( "params" );
		const json::value* tool = params ? params->get ( "name" ) : nullptr;
		const json::value* args = params ? params->get ( "arguments" ) : nullptr;
		base::list < wchar_t > text;
		bool ok = mcp_call ( owner, tool ? tool->string ( ) : "", args, text );

		if ( said )
			*said = text;

		reply.key ( "result" ).open_object ( ).key ( "content" ).open_array ( ).open_object ( ).key ( "type" ).string ( "text" ).key ( "text" ).string ( text.data ( ) ? text.data ( ) : L"", text.count ( ) ).close_object ( ).close_array ( );
		reply.key ( "isError" ).boolean ( !ok ).close_object ( );

	} else
		reply.key ( "error" ).open_object ( ).key ( "code" ).number ( -32601 ).key ( "message" ).string ( "Method not found" ).close_object ( );

	reply.close_object ( );

}

bool shell::mcp_mode ( ) {

	if ( !command_flag ( L"--mcp" ) || command_flag ( L"--window" ) )
		return false;

	int64_t input = platform::standard_input ( );
	int64_t output = platform::standard_output ( );

	if ( input < 0 || output < 0 )
		return true;

	render::gpu* device = new render::gpu ( );

	if ( !device->setup ( ) ) {

		delete device;
		device = nullptr;

	}

	app* owner = new app ( );

	if ( !owner->setup ( device ) )
		return true;

	owner->resize ( 1440, 900, 1.0f );

	base::list < char > pending_bytes;
	char chunk [ 65536 ];

	while ( true ) {

		int64_t got = platform::read_some ( input, chunk, sizeof ( chunk ) );

		if ( got <= 0 )
			break;

		for ( int64_t i = 0; i < got; i++ )
			pending_bytes.push ( chunk [ i ] );

		int32_t start = 0;

		for ( int32_t i = 0; i < pending_bytes.count ( ); i++ ) {

			if ( pending_bytes [ static_cast < size_t > ( i ) ] != '\n' )
				continue;

			json::value message;
			json::writer reply;

			if ( i - start >= 3 && static_cast < uint8_t > ( pending_bytes [ static_cast < size_t > ( start ) ] ) == 0xEF && static_cast < uint8_t > ( pending_bytes [ static_cast < size_t > ( start + 1 ) ] ) == 0xBB && static_cast < uint8_t > ( pending_bytes [ static_cast < size_t > ( start + 2 ) ] ) == 0xBF )
				start += 3;

			int32_t length = i - start;

			if ( length > 0 && json::parse ( pending_bytes.data ( ) + start, static_cast < size_t > ( length ), message ) ) {

				if ( message.kind == json::type::ARRAY ) {

					reply.open_array ( );

					for ( const json::value& item : message.items )
						mcp_message ( *owner, item, reply );

					reply.close_array ( );

				} else
					mcp_message ( *owner, message, reply );

			} else if ( length > 1 )
				reply.raw ( "{\"jsonrpc\":\"2.0\",\"id\":null,\"error\":{\"code\":-32700,\"message\":\"Parse error\"}}" );

			if ( reply.size ( ) > 2 ) {

				platform::write ( output, reply.text ( ), static_cast < uint64_t > ( reply.size ( ) ) );
				platform::write ( output, "\n", 1 );

			}

			start = i + 1;

		}

		base::list < char > rest;

		for ( int32_t i = start; i < pending_bytes.count ( ); i++ )
			rest.push ( pending_bytes [ static_cast < size_t > ( i ) ] );

		pending_bytes = base::move ( rest );

	}

	files::settle ( );
	owner->shutdown ( );

	return true;

}