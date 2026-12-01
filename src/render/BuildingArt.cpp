#include "render/BuildingArt.h"
#include "core/MathUtils.h"

namespace elymon {
void DrawBuildingArt(BuildingKind kind, Vector2 base, float scale, float time, float health) {
    const Color ink{57, 41, 35, 255}, bark{128, 79, 48, 255}, wood{195, 138, 77, 255};
    const Color grain{236, 183, 113, 255}, iron{81, 96, 101, 255}, brass{233, 184, 77, 255};
    auto point = [&](float x, float y) { return Vector2{base.x + x * scale, base.y + y * scale}; };
    auto rect = [&](float x, float y, float w, float h, Color c) {
        DrawRectangleRec({base.x + x * scale, base.y + y * scale, w * scale, h * scale}, c);
    };
    auto line = [&](float x, float y, float endX, float endY, float width, Color color) {
        DrawLineEx(point(x, y), point(endX, endY), width * scale, color);
    };
    auto tri = [&](Vector2 a, Vector2 b, Vector2 c, Color color) {
        if ((b.x-a.x)*(c.y-a.y) > (b.y-a.y)*(c.x-a.x)) std::swap(b,c);
        DrawTriangle(point(a.x,a.y), point(b.x,b.y), point(c.x,c.y), color);
    };
    DrawEllipse(static_cast<int>(base.x + 4*scale), static_cast<int>(base.y + 6*scale),
                (kind == BuildingKind::Windmill ? 38 : 29)*scale, 12*scale, Color{31,32,25,75});
    switch (kind) {
        case BuildingKind::Count: return;
        case BuildingKind::Wall:
            for (int i = 0; i < 5; ++i) {
                float x = -28.0f + i * 11, top = -30.0f - (i % 2)*4;
                rect(x, top, 12, 11-top, ink);
                rect(x+2, top, 8, 9-top, i%2 ? wood : bark);
                tri({x,top},{x+6,top-9},{x+12,top},ink);
                tri({x+2,top},{x+6,top-6},{x+10,top},grain);
                line(x+4,top+4,x+4,4,1,grain);
            }
            rect(-30,-15,61,9,ink); rect(-29,-13,59,5,wood);
            for (float x : {-23.f,23.f}) DrawCircleV(point(x,-11),2*scale,iron);
            break;
        case BuildingKind::Spike:
            rect(-25,-9,50,21,ink); rect(-22,-7,44,16,bark);
            for (int i = 0; i < 5; ++i) {
                float x = -17.f + (i%3)*16 + (i/3)*6, y = -2.f + (i/3)*10;
                tri({x-7,y},{x+3,y-27},{x+7,y},ink);
                tri({x-4,y-2},{x+2,y-21},{x+4,y-2},wood);
                tri({x-1,y-11},{x+2,y-21},{x+3,y-11},grain);
            }
            break;
        case BuildingKind::Chest:
            rect(-26,-27,52,39,ink); rect(-23,-24,46,32,bark);
            rect(-23,-23,46,12,wood); rect(-23,-23,46,3,grain);
            rect(-23,-10,46,3,ink);
            for (float x : {-18.f,13.f}) { rect(x,-25,5,34,iron); rect(x+1,-23,1,28,brass); }
            rect(-6,-12,12,12,ink); rect(-4,-10,8,8,brass); rect(-1,-7,2,4,ink);
            break;
        case BuildingKind::Windmill: {
            tri({-29,10},{-13,-52},{28,10},ink);
            tri({28,10},{-13,-52},{14,-52},ink);
            tri({-25,7},{-11,-49},{24,7},wood);
            tri({24,7},{-11,-49},{12,-49},grain);
            rect(-7,-12,14,21,ink); rect(-4,-9,8,16,bark);
            tri({-26,-46},{0,-68},{26,-46},ink);
            tri({-20,-49},{0,-64},{19,-49},bark);
            for (int i=0; i<4; ++i) {
                const float angle = time*math::kTau/6 + i*math::kPi/2 + 0.32f;
                auto blade = [&](float x, float y) {
                    return math::Add({0,-45},math::Rotate({x,y},angle));
                };
                const Vector2 a=blade(0,0), b=blade(40,0), c=blade(38,10), d=blade(12,5);
                tri(a,b,c,ink); tri(a,c,d,ink);
                tri(blade(7,1),blade(38,1),blade(36,8),Color{249,224,170,255});
                tri(blade(7,1),blade(36,8),blade(13,4),Color{220,192,143,255});
            }
            DrawCircleV(point(0,-45),5*scale,ink); DrawCircleV(point(0,-45),3*scale,brass);
            break;
        }
    }
    if (health < 1) {
        rect(-22,15,44,5,ink);
        rect(-21,16,42*math::Clamp(health,0,1),3,Color{134,211,103,255});
    }
}
}  // namespace elymon
