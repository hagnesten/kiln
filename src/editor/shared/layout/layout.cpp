#include "editor/shared/layout/layout.h"
#include "base/strings/strings.h"
#include "base/utility/utility.h"
#include "shell/style/icons/icons.h"

bool layout::horizontal ( edge side ) {

	return side == edge::LEFT || side == edge::RIGHT;

}

int32_t layout::rail_of ( const pane& item ) {

	return item.side == edge::RIGHT ? 1 : 0;

}

bool layout::toggle ( dock& layout, int32_t index ) {

	if ( index < 0 || index >= layout.count )
		return false;

	layout.panes [ index ].shown = !layout.panes [ index ].shown;
	layout.changed = true;

	return layout.panes [ index ].shown;

}

bool layout::collapse_slot ( dock& layout, edge side, int32_t slot ) {

	bool any = false;

	for ( int32_t i = 0; i < layout.count; i++ ) {

		pane& item = layout.panes [ i ];

		if ( item.shown && item.spec.collapsible && item.side == side && item.slot == slot ) {

			item.shown = false;
			any = true;

		}

	}

	layout.changed = layout.changed || any;

	return any;

}

float layout::minimum_of ( const pane& item ) {

	if ( horizontal ( item.side ) == horizontal ( item.spec.home ) )
		return item.spec.minimum;

	return item.spec.cross_minimum > 0.0f ? item.spec.cross_minimum : item.spec.minimum;

}

float layout::default_of ( const pane& item ) {

	if ( horizontal ( item.side ) == horizontal ( item.spec.home ) )
		return item.spec.size;

	return item.spec.cross_size > 0.0f ? item.spec.cross_size : ( horizontal ( item.side ) ? 300.0f : 200.0f );

}

int32_t layout::add_pane ( dock& layout, const pane_spec& spec ) {

	if ( layout.count >= pane_limit )
		return -1;

	pane& made = layout.panes [ layout.count ];

	made = pane ( );
	made.spec = spec;
	made.side = spec.home;
	made.slot = spec.slot;
	made.size = spec.size;
	made.share = spec.share;

	return layout.count++;

}

void layout::reset ( dock& layout ) {

	for ( int32_t i = 0; i < layout.count; i++ ) {

		pane& item = layout.panes [ i ];

		item.side = item.spec.home;
		item.slot = item.spec.slot;
		item.size = item.spec.size;
		item.share = item.spec.share;

	}

	layout.changed = true;

}

int32_t layout::find ( const dock& layout, const char* key ) {

	for ( int32_t i = 0; i < layout.count; i++ ) {

		const char* name = layout.panes [ i ].spec.key;
		int32_t k = 0;

		while ( name [ k ] && key [ k ] && name [ k ] == key [ k ] )
			k++;

		if ( name [ k ] == key [ k ] )
			return i;

	}

	return -1;

}

void layout::show ( dock& layout, int32_t index, bool shown ) {

	if ( index >= 0 && index < layout.count )
		layout.panes [ index ].shown = shown;

}

math::rect layout::area ( const dock& layout, int32_t index ) {

	if ( index < 0 || index >= layout.count || !layout.panes [ index ].shown )
		return math::rect ( );

	return layout.panes [ index ].area;

}

void layout::normalize_slots ( dock& layout ) {

	for ( int32_t side = 0; side < static_cast < int32_t > ( edge::COUNT ); side++ ) {

		int32_t next = 0;

		for ( int32_t wanted = 0; wanted < pane_limit * 2; wanted++ ) {

			bool used = false;

			for ( int32_t i = 0; i < layout.count; i++ )
				used = used || ( static_cast < int32_t > ( layout.panes [ i ].side ) == side && layout.panes [ i ].slot == wanted );

			if ( !used )
				continue;

			for ( int32_t i = 0; i < layout.count; i++ )
				if ( static_cast < int32_t > ( layout.panes [ i ].side ) == side && layout.panes [ i ].slot == wanted )
					layout.panes [ i ].slot = next;

			next++;

		}

	}

}

int32_t layout::slot_count ( const dock& layout, edge side ) {

	int32_t count = 0;

	for ( int32_t i = 0; i < layout.count; i++ )
		if ( layout.panes [ i ].side == side )
			count = base::max ( count, layout.panes [ i ].slot + 1 );

	return count;

}

float layout::slot_thickness ( const dock& layout, edge side, int32_t slot ) {

	float value = 0.0f;

	for ( int32_t i = 0; i < layout.count; i++ ) {

		const pane& item = layout.panes [ i ];

		if ( item.shown && item.side == side && item.slot == slot )
			value = base::max ( value, item.size );

	}

	return value;

}

void layout::set_slot_thickness ( dock& layout, edge side, int32_t slot, float value ) {

	for ( int32_t i = 0; i < layout.count; i++ )
		if ( layout.panes [ i ].side == side && layout.panes [ i ].slot == slot )
			layout.panes [ i ].size = value;

	layout.changed = true;

}

void layout::arrange ( dock& layout, math::rect body ) {

	normalize_slots ( layout );

	bool railed [ 2 ] = { };

	for ( int32_t i = 0; i < layout.count; i++ )
		if ( layout.panes [ i ].spec.collapsible && !layout.panes [ i ].shown )
			railed [ rail_of ( layout.panes [ i ] ) ] = true;

	layout.rails [ 0 ] = math::rect ( );
	layout.rails [ 1 ] = math::rect ( );

	if ( railed [ 0 ] && body.w > rail_size * 4.0f ) {

		layout.rails [ 0 ] = math::rect ( body.x, body.y, rail_size, body.h );
		body = math::rect ( body.x + rail_size, body.y, body.w - rail_size, body.h );

	}

	if ( railed [ 1 ] && body.w > rail_size * 4.0f ) {

		layout.rails [ 1 ] = math::rect ( body.right ( ) - rail_size, body.y, rail_size, body.h );
		body = math::rect ( body.x, body.y, body.w - rail_size, body.h );

	}

	layout.body = body;

	float thickness [ static_cast < int32_t > ( edge::COUNT ) ] [ pane_limit * 2 ] = { };
	float minimum [ static_cast < int32_t > ( edge::COUNT ) ] [ pane_limit * 2 ] = { };

	for ( int32_t i = 0; i < layout.count; i++ ) {

		const pane& item = layout.panes [ i ];

		if ( !item.shown || item.slot < 0 || item.slot >= pane_limit * 2 )
			continue;

		int32_t side = static_cast < int32_t > ( item.side );

		thickness [ side ] [ item.slot ] = base::max ( thickness [ side ] [ item.slot ], base::max ( item.size, minimum_of ( item ) ) );
		minimum [ side ] [ item.slot ] = base::max ( minimum [ side ] [ item.slot ], minimum_of ( item ) );

	}

	auto fit = [ & ] ( edge first, edge second, float room ) {

		int32_t a = static_cast < int32_t > ( first );
		int32_t b = static_cast < int32_t > ( second );
		float total = 0.0f;
		float floor = 0.0f;

		for ( int32_t s = 0; s < pane_limit * 2; s++ ) {

			total += thickness [ a ] [ s ] + thickness [ b ] [ s ];
			floor += minimum [ a ] [ s ] + minimum [ b ] [ s ];

		}

		room = base::max ( room, 0.0f );

		if ( total <= room || total <= 0.0f )
			return;

		int32_t pair [ 2 ] = { a, b };

		for ( int32_t s = 0; s < pane_limit * 2; s++ ) {

			for ( int32_t k : pair ) {

				float& value = thickness [ k ] [ s ];

				if ( value <= 0.0f )
					continue;

				if ( floor <= room && total > floor )
					value = minimum [ k ] [ s ] + ( value - minimum [ k ] [ s ] ) * ( room - floor ) / ( total - floor );
				else
					value = value * room / total;

			}

		}

	};

	fit ( edge::LEFT, edge::RIGHT, body.w - layout.center_width );

	math::rect slots [ static_cast < int32_t > ( edge::COUNT ) ] [ pane_limit * 2 ];
	float left = body.x;
	float right = body.right ( );

	for ( int32_t s = 0; s < pane_limit * 2; s++ ) {

		float t = thickness [ static_cast < int32_t > ( edge::LEFT ) ] [ s ];

		if ( t > 0.0f ) {

			slots [ static_cast < int32_t > ( edge::LEFT ) ] [ s ] = math::rect ( left, body.y, t, body.h );
			left += t;

		}

		t = thickness [ static_cast < int32_t > ( edge::RIGHT ) ] [ s ];

		if ( t > 0.0f ) {

			right -= t;
			slots [ static_cast < int32_t > ( edge::RIGHT ) ] [ s ] = math::rect ( right, body.y, t, body.h );

		}

	}

	math::rect middle ( left, body.y, base::max ( right - left, 0.0f ), body.h );

	fit ( edge::TOP, edge::BOTTOM, middle.h - layout.center_height );

	float top = middle.y;
	float bottom = middle.bottom ( );

	for ( int32_t s = 0; s < pane_limit * 2; s++ ) {

		float t = thickness [ static_cast < int32_t > ( edge::TOP ) ] [ s ];

		if ( t > 0.0f ) {

			slots [ static_cast < int32_t > ( edge::TOP ) ] [ s ] = math::rect ( middle.x, top, middle.w, t );
			top += t;

		}

		t = thickness [ static_cast < int32_t > ( edge::BOTTOM ) ] [ s ];

		if ( t > 0.0f ) {

			bottom -= t;
			slots [ static_cast < int32_t > ( edge::BOTTOM ) ] [ s ] = math::rect ( middle.x, bottom, middle.w, t );

		}

	}

	layout.center = math::rect ( middle.x, top, middle.w, base::max ( bottom - top, 0.0f ) );

	for ( int32_t side = 0; side < static_cast < int32_t > ( edge::COUNT ); side++ ) {

		for ( int32_t s = 0; s < pane_limit * 2; s++ ) {

			if ( thickness [ side ] [ s ] <= 0.0f )
				continue;

			const math::rect& slot = slots [ side ] [ s ];
			bool along_y = horizontal ( static_cast < edge > ( side ) );
			float length = along_y ? slot.h : slot.w;
			float total = 0.0f;
			int32_t members = 0;

			for ( int32_t i = 0; i < layout.count; i++ ) {

				const pane& item = layout.panes [ i ];

				if ( item.shown && static_cast < int32_t > ( item.side ) == side && item.slot == s ) {

					total += base::max ( item.share, 0.05f );
					members++;

				}

			}

			float at = along_y ? slot.y : slot.x;
			float floor = base::min ( stack_minimum, length / static_cast < float > ( base::max ( members, 1 ) ) );
			float spare = length - floor * static_cast < float > ( members );
			int32_t placed = 0;

			for ( int32_t i = 0; i < layout.count; i++ ) {

				pane& item = layout.panes [ i ];

				if ( !item.shown || static_cast < int32_t > ( item.side ) != side || item.slot != s )
					continue;

				placed++;

				float part = placed == members ? ( along_y ? slot.bottom ( ) : slot.right ( ) ) - at : floor + spare * base::max ( item.share, 0.05f ) / total;

				item.area = along_y ? math::rect ( slot.x, at, slot.w, part ) : math::rect ( at, slot.y, part, slot.h );
				at += part;

			}

		}

	}

}

layout::drop layout::drop_at ( const dock& layout, math::vec2 at ) {

	drop made;
	const math::rect& body = layout.body;

	if ( at.x < body.x + body.w * edge_zone )
		made.side = edge::LEFT;
	else if ( at.x > body.right ( ) - body.w * edge_zone )
		made.side = edge::RIGHT;
	else if ( at.y > layout.center.y + layout.center.h * 0.5f )
		made.side = edge::BOTTOM;
	else
		made.side = edge::TOP;

	const pane* moving = layout.dragging >= 0 ? &layout.panes [ layout.dragging ] : nullptr;
	float size = moving ? moving->size : 240.0f;

	for ( int32_t i = 0; i < layout.count; i++ ) {

		const pane& item = layout.panes [ i ];

		if ( !item.shown || item.side != made.side || i == layout.dragging || !item.area.contains ( at ) )
			continue;

		made.slot = item.slot;
		made.preview = horizontal ( made.side ) ? math::rect ( item.area.x, at.y < item.area.center ( ).y ? item.area.y : item.area.center ( ).y, item.area.w, item.area.h * 0.5f ) : math::rect ( at.x < item.area.center ( ).x ? item.area.x : item.area.center ( ).x, item.area.y, item.area.w * 0.5f, item.area.h );
		made.valid = true;

		return made;

	}

	if ( moving && moving->side == made.side ) {

		bool alone = true;

		for ( int32_t i = 0; i < layout.count; i++ )
			alone = alone && ( i == layout.dragging || !layout.panes [ i ].shown || layout.panes [ i ].side != moving->side || layout.panes [ i ].slot != moving->slot );

		if ( alone && moving->area.contains ( at ) )
			return made;

	}

	const math::rect& center = layout.center;

	switch ( made.side ) {

		case edge::LEFT: made.preview = math::rect ( center.x, center.y, base::min ( size, center.w * 0.5f ), center.h ); break;
		case edge::RIGHT: made.preview = math::rect ( center.right ( ) - base::min ( size, center.w * 0.5f ), center.y, base::min ( size, center.w * 0.5f ), center.h ); break;
		case edge::TOP: made.preview = math::rect ( center.x, center.y, center.w, base::min ( size, center.h * 0.5f ) ); break;
		default: made.preview = math::rect ( center.x, center.bottom ( ) - base::min ( size, center.h * 0.5f ), center.w, base::min ( size, center.h * 0.5f ) ); break;

	}

	made.slot = -1;
	made.valid = true;

	return made;

}

void layout::move_pane ( dock& layout, int32_t index, const drop& where ) {

	if ( index < 0 || index >= layout.count || !where.valid )
		return;

	pane& item = layout.panes [ index ];
	edge before = item.side;

	int32_t innermost = slot_count ( layout, where.side );

	item.side = where.side;
	item.slot = where.slot >= 0 ? where.slot : innermost;
	item.share = 1.0f;

	if ( horizontal ( before ) != horizontal ( where.side ) )
		item.size = default_of ( item );

	normalize_slots ( layout );
	layout.changed = true;

}

void layout::handles ( dock& layout, plugin::kit& kit ) {

	const math::rect& body = layout.body;
	plugin::painter& c = kit.paint ( );

	layout.collapse_slot = -1;

	for ( int32_t r = 0; r < 2; r++ ) {

		const math::rect& rail = layout.rails [ r ];

		if ( rail.w < 1.0f )
			continue;

		math::rect inner ( rail.x + area_gap, rail.y + area_gap, rail.w - area_gap * 2.0f, rail.h - area_gap * 2.0f );
		float y = inner.y + 4.0f;

		c.fill ( inner, area_round, kit.ink ( plugin::tone::BASE ) );

		for ( int32_t i = 0; i < layout.count; i++ ) {

			pane& item = layout.panes [ i ];

			if ( !item.spec.collapsible || item.shown || rail_of ( item ) != r )
				continue;

			if ( kit.icon_button ( kit.make_id ( layout.name, 3000 + i ), math::vec2 ( inner.center ( ).x, y + rail_button * 0.5f ), rail_button, item.spec.icon, 13.0f, item.spec.title ) ) {

				item.shown = true;
				layout.changed = true;
				kit.redraw ( 2 );

			}

			y += rail_button + 4.0f;

		}

	}

	for ( int32_t side = 0; side < static_cast < int32_t > ( edge::COUNT ); side++ ) {

		edge current = static_cast < edge > ( side );

		for ( int32_t s = 0; s < slot_count ( layout, current ); s++ ) {

			math::rect slot;
			bool any = false;
			bool foldable = false;
			float floor = 0.0f;

			for ( int32_t i = 0; i < layout.count; i++ ) {

				const pane& item = layout.panes [ i ];

				if ( !item.shown || item.side != current || item.slot != s )
					continue;

				slot = any ? math::rect ( base::min ( slot.x, item.area.x ), base::min ( slot.y, item.area.y ), base::max ( slot.right ( ), item.area.right ( ) ) - base::min ( slot.x, item.area.x ), base::max ( slot.bottom ( ), item.area.bottom ( ) ) - base::min ( slot.y, item.area.y ) ) : item.area;
				floor = base::max ( floor, minimum_of ( item ) );
				foldable = foldable || item.spec.collapsible;
				any = true;

			}

			if ( !any )
				continue;

			math::rect grip;

			switch ( current ) {

				case edge::LEFT: grip = math::rect ( slot.right ( ) - splitter_grip * 0.5f, slot.y, splitter_grip, slot.h ); break;
				case edge::RIGHT: grip = math::rect ( slot.x - splitter_grip * 0.5f, slot.y, splitter_grip, slot.h ); break;
				case edge::TOP: grip = math::rect ( slot.x, slot.bottom ( ) - splitter_grip * 0.5f, slot.w, splitter_grip ); break;
				default: grip = math::rect ( slot.x, slot.y - splitter_grip * 0.5f, slot.w, splitter_grip ); break;

			}

			uint64_t split_id = kit.make_id ( layout.name, 1000 + side * 64 + s );

			if ( foldable && layout.dragging < 0 && kit.active_id ( ) != split_id ) {

				bool upright = horizontal ( current );
				math::vec2 middle = grip.center ( );
				math::rect box = upright ? math::rect ( middle.x - collapse_width * 0.5f, slot.y + slot.h * 0.5f - collapse_height * 0.5f, collapse_width, collapse_height ) : math::rect ( slot.x + slot.w * 0.5f - collapse_height * 0.5f, middle.y - collapse_width * 0.5f, collapse_height, collapse_width );
				math::rect reach = upright ? math::rect ( middle.x - collapse_reach, slot.y, collapse_reach * 2.0f, slot.h ) : math::rect ( slot.x, middle.y - collapse_reach, slot.w, collapse_reach * 2.0f );
				uint64_t fold_id = kit.make_id ( layout.name, 2500 + side * 64 + s );
				plugin::widget& fold = kit.state ( fold_id );
				bool near = reach.contains ( kit.mouse ) && !kit.mouse_down;

				if ( near || box.contains ( kit.mouse ) ) {

					layout.collapse_box = box;
					layout.collapse_side = current;
					layout.collapse_slot = s;

				}

				if ( box.contains ( kit.mouse ) ) {

					if ( kit.interact ( fold_id, box, fold ) ) {

						collapse_slot ( layout, current, s );
						layout.collapse_slot = -1;
						kit.redraw ( 2 );

					}

					kit.tip ( fold_id, L"Collapse this side; its icons stay at the window edge to bring it back", box );

					continue;

				}

			}

			if ( !kit.splitter ( split_id, grip, horizontal ( current ) ) )
				continue;

			float value = 0.0f;

			switch ( current ) {

				case edge::LEFT: value = kit.mouse.x - slot.x; break;
				case edge::RIGHT: value = slot.right ( ) - kit.mouse.x; break;
				case edge::TOP: value = kit.mouse.y - slot.y; break;
				default: value = slot.bottom ( ) - kit.mouse.y; break;

			}

			float limit = horizontal ( current ) ? body.w - layout.center_width : body.h - layout.center_height;

			set_slot_thickness ( layout, current, s, base::clamp ( value, floor, base::max ( limit, floor ) ) );

		}

	}

	for ( int32_t i = 0; i < layout.count; i++ ) {

		pane& first = layout.panes [ i ];

		if ( !first.shown )
			continue;

		for ( int32_t j = i + 1; j < layout.count; j++ ) {

			pane& second = layout.panes [ j ];

			if ( !second.shown || second.side != first.side || second.slot != first.slot )
				continue;

			bool along_y = horizontal ( first.side );
			math::rect grip = along_y ? math::rect ( first.area.x, first.area.bottom ( ) - splitter_grip * 0.5f, first.area.w, splitter_grip ) : math::rect ( first.area.right ( ) - splitter_grip * 0.5f, first.area.y, splitter_grip, first.area.h );

			if ( kit.splitter ( kit.make_id ( layout.name, 1500 + i * pane_limit + j ), grip, !along_y ) ) {

				float start = along_y ? first.area.y : first.area.x;
				float span = along_y ? second.area.bottom ( ) - first.area.y : second.area.right ( ) - first.area.x;
				float total = first.share + second.share;
				float t = span > 1.0f ? base::clamp ( ( ( along_y ? kit.mouse.y : kit.mouse.x ) - start ) / span, 0.1f, 0.9f ) : 0.5f;

				first.share = total * t;
				second.share = total * ( 1.0f - t );
				layout.changed = true;

			}

			break;

		}

	}

	for ( int32_t i = 0; i < layout.count; i++ ) {

		pane& item = layout.panes [ i ];

		if ( !item.shown || item.area.w < 40.0f || item.area.h < 24.0f )
			continue;

		uint64_t id = kit.make_id ( layout.name, 2000 + i );
		plugin::widget& state = kit.state ( id );

		kit.interact ( id, math::rect ( item.area.x, item.area.y, item.area.w, base::min ( item.spec.header, item.area.h ) ), state );

		if ( kit.active_id ( ) == id && kit.press_event ) {

			layout.dragging = i;
			layout.from = kit.mouse;
			layout.moving = false;
			layout.target = drop ( );

		}

	}

	if ( layout.dragging < 0 )
		return;

	if ( !kit.mouse_down ) {

		if ( layout.moving && layout.target.valid )
			move_pane ( layout, layout.dragging, layout.target );

		layout.dragging = -1;
		layout.moving = false;
		layout.target = drop ( );

		return;

	}

	float dx = kit.mouse.x - layout.from.x;
	float dy = kit.mouse.y - layout.from.y;

	layout.moving = layout.moving || dx * dx + dy * dy > drag_threshold * drag_threshold;

	if ( layout.moving ) {

		layout.target = drop_at ( layout, kit.mouse );
		kit.cursor ( plugin::pointer::HAND );
		kit.redraw ( 2 );

	}

}

void layout::frame_area ( plugin::kit& kit, math::rect area ) {

	plugin::painter& c = kit.paint ( );
	float reach = ( area_round + area_gap ) * 0.75f + 1.0f;
	math::rect outer ( area.x - reach, area.y - reach, area.w + reach * 2.0f, area.h + reach * 2.0f );

	c.push_clip ( area );
	c.outline ( outer, area_round + area_gap + reach, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), area_gap + reach, kit.ink ( plugin::tone::SUNKEN ) );
	c.pop_clip ( );

}

void layout::overlay ( dock& layout, plugin::kit& kit ) {

	plugin::painter& c = kit.paint ( );

	for ( int32_t i = 0; i < layout.count; i++ ) {

		const pane& item = layout.panes [ i ];

		if ( item.shown && item.area.w >= 1.0f && item.area.h >= 1.0f )
			frame_area ( kit, item.area );

	}

	if ( layout.center.w >= 1.0f && layout.center.h >= 1.0f )
		frame_area ( kit, layout.center );

	if ( layout.collapse_slot >= 0 && layout.dragging < 0 ) {

		const math::rect& box = layout.collapse_box;
		bool over = box.contains ( kit.mouse );
		uint32_t glyph = layout.collapse_side == edge::LEFT ? icons::CHEVRON_LEFT : ( layout.collapse_side == edge::RIGHT ? icons::CHEVRON_RIGHT : ( layout.collapse_side == edge::TOP ? icons::CHEVRON_UP : icons::CHEVRON_DOWN ) );

		c.outline ( box, plugin::metric::radius, kit.ink ( over ? plugin::tone::HOVER : plugin::tone::RAISED ), 1.0f, kit.ink ( over ? plugin::tone::ACCENT : plugin::tone::LINE_STRONG ) );
		c.icon ( glyph, box.center ( ), 9.0f, kit.ink ( over ? plugin::tone::ACCENT : plugin::tone::INK_SOFT ) );

	}

	if ( layout.dragging < 0 || !layout.moving )
		return;
	const pane& item = layout.panes [ layout.dragging ];

	if ( layout.target.valid ) {

		math::rect preview = layout.target.preview;

		preview = math::rect ( preview.x + 4.0f, preview.y + 4.0f, base::max ( preview.w - 8.0f, 0.0f ), base::max ( preview.h - 8.0f, 0.0f ) );
		c.fill ( preview, plugin::metric::radius, kit.ink ( plugin::tone::BASE ).fade ( 0.88f ) );
		c.outline ( preview, plugin::metric::radius, kit.ink ( plugin::tone::ACCENT ).fade ( 0.16f ), 1.5f, kit.ink ( plugin::tone::ACCENT ).fade ( 0.8f ) );
		c.text ( layout.target.slot >= 0 ? L"Stack here" : ( horizontal ( layout.target.side ) ? ( layout.target.side == edge::LEFT ? L"Dock on the left" : L"Dock on the right" ) : ( layout.target.side == edge::TOP ? L"Dock at the top" : L"Dock at the bottom" ) ), render::font::UI_STRONG, preview.center ( ), kit.ink ( plugin::tone::ACCENT ), render::align::CENTER, preview.w - 16.0f );

	}

	math::rect ghost ( kit.mouse.x + 12.0f, kit.mouse.y + 10.0f, c.measure ( item.spec.title, render::font::UI_STRONG ) + 20.0f, 26.0f );

	c.outline ( ghost, 4.0f, kit.ink ( plugin::tone::RAISED ), 1.0f, kit.ink ( plugin::tone::LINE_STRONG ) );
	c.text ( item.spec.title, render::font::UI_STRONG, math::vec2 ( ghost.x + 10.0f, ghost.center ( ).y ), kit.ink ( plugin::tone::INK ) );

}

void layout::write ( const dock& layout, base::writer& out ) {

	for ( int32_t i = 0; i < layout.count; i++ ) {

		const pane& item = layout.panes [ i ];

		for ( const char* at = item.spec.key; *at; at++ )
			out.add ( static_cast < wchar_t > ( *at ) );

		out.add ( L' ' ).number ( static_cast < int32_t > ( item.side ) ).add ( L' ' ).number ( item.slot ).add ( L' ' ).number ( static_cast < int64_t > ( item.size ) ).add ( L' ' ).number ( static_cast < int64_t > ( item.share * 1000.0f ) ).add ( L' ' ).number ( item.shown ? 1 : 0 ).add ( L'\n' );

	}

}

void layout::read ( dock& layout, const char* text ) {

	const char* at = text;

	while ( at && *at ) {

		char key [ 64 ] = { };
		int32_t length = 0;
		int64_t values [ 5 ] = { };
		bool present [ 5 ] = { };

		while ( *at == ' ' || *at == '\r' || *at == '\n' )
			at++;

		while ( *at && *at != ' ' && *at != '\n' && length < 63 )
			key [ length++ ] = *at++;

		for ( int32_t v = 0; v < 5; v++ ) {

			bool negative = false;

			while ( *at == ' ' )
				at++;

			if ( *at == '-' ) {

				negative = true;
				at++;

			}

			while ( *at >= '0' && *at <= '9' ) {

				values [ v ] = values [ v ] * 10 + ( *at++ - '0' );
				present [ v ] = true;

			}

			values [ v ] = negative ? -values [ v ] : values [ v ];

		}

		while ( *at && *at != '\n' )
			at++;

		int32_t index = length > 0 ? find ( layout, key ) : -1;

		if ( index < 0 || values [ 0 ] < 0 || values [ 0 ] >= static_cast < int64_t > ( edge::COUNT ) || values [ 1 ] < 0 || values [ 1 ] >= pane_limit * 2 )
			continue;

		pane& item = layout.panes [ index ];

		item.side = static_cast < edge > ( values [ 0 ] );
		item.slot = static_cast < int32_t > ( values [ 1 ] );
		item.size = base::max ( static_cast < float > ( values [ 2 ] ), minimum_of ( item ) );
		item.share = base::clamp ( static_cast < float > ( values [ 3 ] ) / 1000.0f, 0.05f, 20.0f );

		if ( present [ 4 ] )
			item.shown = values [ 4 ] != 0;

	}

	normalize_slots ( layout );

}