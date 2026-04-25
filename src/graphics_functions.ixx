//
// Created by nathanial on 2/5/26.
//

export module graphics_functions;
import graphics_types;

//point intersect rect
export bool FPointIntersectsFRect(Rectf rect, Vec2f point)
{
    if (point.x >= rect.pos.x && point.x <= rect.pos.x + rect.w && point.y >= rect.pos.y && point.y <= rect.pos.y + rect.h)
        return true;

    return false;
}


export bool FPointIntersectsFRect(Rectf rect, Vec2d point)
{
    if (point.x >= rect.pos.x && point.x <= rect.pos.x + rect.w && point.y >= rect.pos.y && point.y <= rect.pos.y + rect.h)
        return true;

    return false;
}
