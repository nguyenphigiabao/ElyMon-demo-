#include "systems/ElementVfx.h"
#include "systems/EffectsSystem.h"
#include "core/MathUtils.h"
#include <cmath>
namespace elymon::vfx {
using namespace math;
namespace {
VfxSpec Drops(Element e) {
    VfxSpec s;
    s.sprite = e == Element::Water ? VfxSprite::WaterOrb : e == Element::Earth ? VfxSprite::EarthRock : VfxSprite::ElectricArc;
    if (e == Element::Water) s.color0 = s.color1 = Color{116,239,249,255};
    s.sizeMin=2; s.sizeMax=5; s.lifeMin=.2f; s.lifeMax=.45f;
    s.speedMin=35; s.speedMax=135; s.gravity=e==Element::Lightning?0:100;
    s.spinMin=-4; s.spinMax=4; s.sizeEnd=.25f;
    if (e == Element::Water) { s.color0=s.color1=WHITE; s.sizeMin=3; s.sizeMax=9; s.lifeMin=.4f; s.lifeMax=.9f; s.gravity=-35; }
    return s;
}
void Main(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float life, float angle=0) {
    VfxSpec s; s.sprite=sprite; s.essential=true; s.randomAngle=false;
    s.direction=angle; s.spread=0; s.speedMin=s.speedMax=0;
    s.sizeMin=s.sizeMax=size; s.lifeMin=s.lifeMax=life; s.popIn=.12f;
    s.sizeEnd=1.15f;
    if (sprite == VfxSprite::EarthCracks || sprite == VfxSprite::WaterRipple) s.layer = VfxLayer::Ground;
    fx.Emit(s,at,1);
}
}
void ElementCast(EffectsSystem& fx, Element e, Vector2 p, float a, bool basic) {
    auto s=Drops(e); s.direction=a; s.spread=.6f; fx.Emit(s,p,basic?4:28);
    const char* sound=e==Element::Water?(basic?"water/bubble_cast":"water/jet_cast"):
        e==Element::Earth?(basic?"earth/toss":"earth/boulder_cast"):(basic?"lightning/claw":"lightning/dash");
    fx.Sound(sound,p,basic?1:4,basic?.5f:.85f,.06f);
}
void ElementTravel(EffectsSystem& fx, Element e, Vector2 p, Vector2 velocity, bool basic, float dt, float& acc) {
    auto s=Drops(e); s.direction=std::atan2(velocity.y,velocity.x)+kPi; s.spread=.4f;
    s.speedMin=10; s.speedMax=35; s.sizeMax=basic?3:8;
    if (e == Element::Water && !basic) s.spawnRadius=35;
    if(e==Element::Earth){s.sprite=basic?VfxSprite::Dust:VfxSprite::EarthRock;s.color0=s.color1=Color{188,160,123,255};s.alpha0=.5f;s.gravity=-10;}
    fx.EmitRate(s,p,basic?14:85,dt,acc);
}
void ElementHit(EffectsSystem& fx, Element e, Vector2 p, bool basic) {
    fx.Emit(Drops(e),p,basic?6:36);
    Main(fx,e==Element::Water?VfxSprite::WaterSplash:e==Element::Earth?VfxSprite::EarthCracks:VfxSprite::ElectricFlash,p,basic?15:32,.32f);
    fx.Sound(e==Element::Water?(basic?"water/bubble_pop":"water/splash"):e==Element::Earth?(basic?"earth/pebble_hit":"earth/boulder_hit"):"lightning/zap",p,basic?1:3,basic?.45f:.8f,.07f);
}
void WaterHeal(EffectsSystem& fx, Vector2 p, float radius, bool passive) {
    Main(fx,VfxSprite::WaterRipple,p,radius*(passive?1.1f:1.8f),.7f);
    if(!passive) Main(fx,VfxSprite::WaterSplash,{p.x,p.y-10},radius*.9f,.55f);
    auto s=Drops(Element::Water); s.gravity=-45;s.speedMin=8;s.speedMax=22;s.spawnRadius=radius*.7f;
    fx.Emit(s,p,passive?3:32); fx.Sound(passive?"water/spring":"water/heal",p,passive?1:4,passive?.25f:.7f,passive?1.2f:.08f);
}
void WaterHealWave(EffectsSystem& fx, Vector2 p, float radius) {
    auto bubbles=Drops(Element::Water); bubbles.spawnRadius=radius*.5f; fx.Emit(bubbles,p,65);
    // A traveling visual ring; healing still occurs instantly at cast time.
    for(int i=0;i<12;++i){float a=i*kTau/12; VfxSpec s;
        s.sprite=VfxSprite::WaterWave;s.essential=true;s.randomAngle=false;s.direction=a;
        s.spread=0;s.alignToVelocity=true;s.sizeMin=s.sizeMax=radius*.075f;
        s.speedMin=s.speedMax=radius/0.65f;s.drag=0;s.lifeMin=s.lifeMax=.65f;s.sizeEnd=1.5f;
        fx.Emit(s,p,1);}
}
void ElementBuff(EffectsSystem& fx, Element e, Vector2 p, float radius, bool ending) {
    auto s=Drops(e);s.spawnRadius=radius;fx.Emit(s,p,ending?28:36);
    if(!ending)Main(fx,e==Element::Water?VfxSprite::WaterRipple:e==Element::Earth?VfxSprite::EarthCracks:VfxSprite::ElectricFlash,p,radius*1.5f,.45f);
    fx.Sound(e==Element::Water?(ending?"water/shield_pop":"water/shield_form"):e==Element::Earth?(ending?"earth/armor_break":"earth/armor_form"):(ending?"lightning/discharge":"lightning/overcharge"),p,3,.7f,.1f);
}
void EarthSlam(EffectsSystem& fx, Vector2 p, float radius, float angle, float spread) {
    const bool directed=spread<kTau-.1f;
    if(directed){
        for(int row=0;row<3;++row) for(int j=0;j<5;++j){
            float a=angle+(j/4.0f-.5f)*spread*.85f;
            Vector2 at=Add(p,Scale(FromAngle(a),radius*(.25f+row*.28f)));
            Main(fx,VfxSprite::EarthCracks,at,radius*.17f,.9f,a);
            VfxSpec s;s.sprite=VfxSprite::EarthPillar;s.essential=true;s.randomAngle=false;
            s.sizeMin=s.sizeMax=radius*(.08f+row*.025f);s.popIn=.08f+row*.04f; // damage and stun are instant: the rock wave rises within 0.25s
            s.lifeMin=s.lifeMax=1.5f;s.speedMin=s.speedMax=0;s.sizeEnd=.9f;
            fx.Emit(s,at,1);
        }
    }else {
        Main(fx,VfxSprite::EarthCracks,p,radius,.7f);
        for (int i=0;i<10;++i) {
            const float a=i*kTau/10;
            Main(fx,VfxSprite::EarthRock,Add(p,Scale(FromAngle(a),radius*.65f)),radius*.09f,.55f,a);
        }
    }
    auto s=Drops(Element::Earth);s.spawnRadius=directed?radius*.12f:radius*.75f;
    fx.Emit(s,directed?Add(p,Scale(FromAngle(angle),radius*.5f)):p,85);
    fx.Shake(directed?.11f:.065f);
    fx.Sound(directed?"earth/rupture":"earth/slam",p,directed?5:4,.9f);
}
void ElectricStrike(EffectsSystem& fx, Vector2 from, Vector2 to, bool ultimate, bool basic) {
    const Color blue{90,170,255,255};
    fx.Bolt(from,to,blue,ultimate?11:4,.19f);
    Vector2 d=Sub(to,from),side=Scale(Vector2{-d.y,d.x},.22f);
    for(int i=1;i<=2;++i){Vector2 at=Add(from,Scale(d,i*.28f));fx.Bolt(at,Add(at,Scale(side,i==1?1:-1)),blue,1.6f,.14f);}
    Main(fx,VfxSprite::ElectricFlash,to,ultimate?52:basic?12:23,.2f);
    fx.Emit(Drops(Element::Lightning),to,basic?3:ultimate?28:10);
    fx.Sound(ultimate?"lightning/thunder_strike":basic?"lightning/claw":"lightning/zap",to,ultimate?5:basic?1:4,basic?.45f:.8f,.07f);
}
void ElementChargeStart(EffectsSystem& fx, Element e, Vector2 p){fx.Sound(e==Element::Water?"water/tidal_charge":e==Element::Earth?"earth/charge":"lightning/storm_charge",p,5,.8f);}
void ElementCharge(EffectsSystem& fx, Element e, Vector2 p, float radius, float dt, float& acc){
    auto s=Drops(e);s.spawnRadius=radius*.4f;s.gravity=-40;s.speedMin=5;s.speedMax=20;fx.EmitRate(s,p,50,dt,acc);
}
void DashArrive(EffectsSystem& fx, Vector2 p){
    Main(fx,VfxSprite::ElectricFlash,p,34,.22f); fx.Emit(Drops(Element::Lightning),p,12);
}
void TidalLaunch(EffectsSystem& fx, Vector2 p, float angle){
    auto s=Drops(Element::Water);s.direction=angle;s.spread=1;fx.Emit(s,p,65);fx.Sound("water/tidal_launch",p,5,.95f);
}
}
