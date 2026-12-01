#include "systems/SkillAudio.h"
#include "systems/AudioSystem.h"
#include <cmath>
namespace elymon {
using namespace sfx;
namespace {
void Finish(Buffer& b,float peak){for(float& v:b)v=std::tanh(v*1.5f);Normalize(b,peak);FadeOut(b,.04f);}
Buffer Water(Rng& rng,float length,float force,bool swell){
    Buffer b=Make(length);
    Noise(b,rng,0,length,.7f*force,{swell?length*.55f:.008f,.02f,length*.22f},Filter::BandPass,450,1800,.65f);
    Noise(b,rng,.015f,length*.8f,.35f*force,{.015f,.02f,length*.15f},Filter::HighPass,1800,1100,.6f);
    Bubbles(b,rng,.01f,length*.85f,40,force*.22f,280,1700);
    // Tiny fluid resonances, never a sustained note or musical chord.
    Crackle(b,rng,.02f,length*.7f,85,.18f*force,.012f,1700,.55f);
    Finish(b,force>.9f?.9f:force>.6f?.75f:.5f);return b;
}
Buffer Earth(Rng& rng,float length,float force,bool swell){
    Buffer b=Make(length);
    Noise(b,rng,0,length,1.2f,{swell?length*.6f:.001f,.018f,length*.2f},Filter::LowPass,420,100,.65f);
    if(!swell)Noise(b,rng,0,.065f,.8f,{.0005f,0,.012f},Filter::BandPass,1800,700,.65f);
    Crackle(b,rng,.015f,length*.8f,100,force,.018f,1500,.65f);
    for(int i=0;i<6;++i){float at=rng.Range(.02f,length*.7f);Noise(b,rng,at,.08f,force*.6f,{.001f,0,.015f},Filter::BandPass,rng.Range(300,1600),250,.7f);}
    Finish(b,force>.9f?.9f:force>.6f?.75f:.5f);return b;
}
Buffer Electric(Rng& rng,float length,float force,bool swell){
    Buffer b=Make(length);
    Noise(b,rng,0,length,.65f,{swell?length*.7f:.0005f,.005f,length*.12f},Filter::HighPass,2400,1300,.65f);
    Crackle(b,rng,0,length*.75f,180,force,.004f,2800,.45f);
    if(length>.7f)Noise(b,rng,.02f,length,.95f,{.003f,.02f,length*.23f},Filter::LowPass,280,85,.7f);
    Tremolo(b,0,length,67,.8f);Finish(b,force>.9f?.9f:force>.6f?.75f:.5f);return b;
}
}
std::vector<SkillSoundRecipe> RemainingSoundRecipes(){
    std::vector<SkillSoundRecipe> r;
    auto add=[&](const char* name,int element,float seconds,float force,bool charge=false){
        r.push_back({name,[=](Rng& rng,int){return element==0?Water(rng,seconds,force,charge):element==1?Earth(rng,seconds,force,charge):Electric(rng,seconds,force,charge);},3});
    };
    add("water/bubble_cast",0,.22f,.4f);add("water/bubble_pop",0,.26f,.45f);
    add("water/jet_cast",0,.45f,.75f);add("water/splash",0,.55f,.8f);
    add("water/heal",0,.8f,.7f);add("water/spring",0,.35f,.35f);
    add("water/shield_form",0,.65f,.7f,true);add("water/shield_pop",0,.45f,.7f);
    add("water/tidal_charge",0,.35f,.8f,true);add("water/tidal_launch",0,1.2f,1.0f);add("water/tidal_end",0,.7f,.65f);
    add("earth/toss",1,.22f,.4f);add("earth/pebble_hit",1,.3f,.5f);
    add("earth/boulder_cast",1,.6f,.8f);add("earth/boulder_hit",1,.65f,.85f);
    add("earth/armor_form",1,.75f,.75f);add("earth/armor_break",1,.55f,.65f);
    add("earth/slam",1,.85f,.85f);add("earth/charge",1,.35f,.8f,true);add("earth/rupture",1,1.4f,1.0f);
    add("lightning/claw",2,.17f,.45f);add("lightning/dash",2,.35f,.75f);
    add("lightning/zap",2,.3f,.75f);add("lightning/overcharge",2,.65f,.8f);
    add("lightning/discharge",2,.45f,.65f);add("lightning/storm_charge",2,.35f,.8f,true);
    add("lightning/thunder_strike",2,.9f,1.0f);
    return r;
}
void RegisterRemainingSounds(AudioSystem& audio){for(const auto& r:RemainingSoundRecipes())audio.RegisterRecipe(r.name,r.render,r.variations);}
}
