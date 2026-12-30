#include "raylib.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
#include <vector>

namespace {
constexpr int SW=1280, SH=720;
constexpr float EYE=1.65f;
constexpr int MAX_ZOMBIES=64;
enum class Mode { Survival=1, Endless=2, Mission=3 };

struct Zombie {
    Vector3 pos{};
    float hp=100, speed=1.0f, phase=0, attack=0, hitFlash=0;
    bool alive=true;
};
struct Game {
    Vector3 player{0,0,5};
    float yaw=-PI/2, pitch=0, hp=100, fire=0, hurt=0, elapsed=0, spawn=2;
    int score=0, wave=1;
    int survivalSeconds=180, missionTarget=25;
    Mode mode=Mode::Survival;
    bool active=false, gameOver=false, won=false;
    std::vector<Zombie> zombies;
};
float GroundHeight(float x,float z){return 0.30f*sinf(x*0.055f)*cosf(z*0.048f)+0.16f*sinf((x+z)*0.09f);}
Sound MakeTone(float hz,float seconds,float volume){
    int rate=22050, count=(int)(rate*seconds);
    short* samples=(short*)MemAlloc((unsigned int)(count*sizeof(short)));
    for(int i=0;i<count;i++){
        float t=(float)i/rate, env=expf(-t*5.0f);
        samples[i]=(short)(sinf(2*PI*hz*t)*env*volume*32767.0f);
    }
    Wave w{(unsigned int)count,(unsigned int)rate,16,1,samples};
    Sound snd=LoadSoundFromWave(w);UnloadWave(w);return snd;
}
float Rand(float a,float b){ return a+(b-a)*(float)GetRandomValue(0,10000)/10000.0f; }
Vector3 Add(Vector3 a,Vector3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
Vector3 Mul(Vector3 a,float s){return {a.x*s,a.y*s,a.z*s};}
Vector3 Norm(Vector3 a){float l=Vector3Length(a);return l>0.0001f?Mul(a,1/l):Vector3{0,0,0};}
Vector3 Spawn(Vector3 p){float a=Rand(0,2*PI),r=Rand(20,32);return {p.x+cosf(a)*r,0,p.z+sinf(a)*r};}
void DrawLimb(Vector3 a,Vector3 b,float radius,Color c){
    DrawCylinderEx(a,b,radius,radius,6,c);
    DrawSphere(a,radius,c); DrawSphere(b,radius,c);
}
void DrawZombie(const Zombie& z,float t){
    if(!z.alive)return;
    // Body animation: alternating gait, shoulder sway and reaching arms.
    float gait=sinf(t*7.0f+z.phase), sway=sinf(t*3.1f+z.phase)*0.09f;
    Color skin=z.hitFlash>0?Color{235,235,220,255}:Color{105,132,76,255};
    Vector3 p=z.pos;
    DrawCylinder({p.x,p.y+0.72f,p.z},0.31f,0.38f,1.45f,7,Color{48,55,49,255});
    DrawSphere({p.x,p.y+1.92f,p.z},0.34f,skin);
    DrawSphere({p.x-0.13f,p.y+1.98f,p.z+0.29f},0.045f,Color{230,35,25,255});
    DrawSphere({p.x+0.13f,p.y+1.98f,p.z+0.29f},0.045f,Color{230,35,25,255});
    DrawSphere({p.x,p.y+1.77f,p.z+0.31f},0.09f,Color{45,35,30,255});
    // Arms swing forward/back independently.
    Vector3 lShoulder{p.x-0.39f,p.y+1.43f,p.z};
    Vector3 rShoulder{p.x+0.39f,p.y+1.43f,p.z};
    DrawLimb(lShoulder,{p.x-0.55f+sway,p.y+0.88f+gait*0.12f,p.z+0.20f},0.115f,skin);
    DrawLimb(rShoulder,{p.x+0.55f-sway,p.y+0.88f-gait*0.12f,p.z+0.20f},0.115f,skin);
    // Legs have alternating stride.
    DrawLimb({p.x-0.17f,p.y+0.25f,p.z},{p.x-0.20f+gait*0.20f,p.y-0.02f,p.z+0.18f},0.14f,Color{43,48,43,255});
    DrawLimb({p.x+0.17f,p.y+0.25f,p.z},{p.x+0.20f-gait*0.20f,p.y-0.02f,p.z-0.18f},0.14f,Color{43,48,43,255});
}
void House(Vector3 p,float w,float d,float h,int style){
    Color wall=style%3==0?Color{63,59,55,255}:style%3==1?Color{69,66,58,255}:Color{55,60,59,255};
    Color roof=style%2?Color{38,31,31,255}:Color{43,38,34,255};
    DrawCube({p.x,h/2,p.z},w,h,d,wall);
    DrawCube({p.x,h+0.10f,p.z},w+0.35f,0.22f,d+0.35f,roof);
    // Flat dark windows and door on street-facing side.
    DrawCube({p.x-w*.25f,h*.58f,p.z+d/2+.012f},w*.18f,.55f,.035f,Color{15,24,27,255});
    DrawCube({p.x+w*.25f,h*.58f,p.z+d/2+.012f},w*.18f,.55f,.035f,Color{15,24,27,255});
    DrawCube({p.x,h*.36f,p.z+d/2+.025f},.65f,1.35f,.06f,Color{28,24,22,255});
    // occasional upper floor windows
    if(h>4.0f){
      DrawCube({p.x-w*.25f,h*.84f,p.z+d/2+.02f},.55f,.45f,.04f,Color{12,20,24,255});
      DrawCube({p.x+w*.25f,h*.84f,p.z+d/2+.02f},.55f,.45f,.04f,Color{12,20,24,255});
    }
}
void DrawVillage(Vector3 player,float t){
    // Rolling ground and elevated rocky ridges around the settlement.
    DrawPlane({0,-.18f,0},{150,150},Color{20,27,27,255});
    for(int z=-50;z<50;z+=10) for(int x=-50;x<50;x+=10){
        if((abs(x)%20<=5)||(abs(z)%20<=5)) continue;
        float y=GroundHeight((float)x+5,(float)z+5)-.16f;
        DrawCube({x+5.0f,y,z+5.0f},10.0f,.30f,10.0f,Color{22,29,27,255});
    }
    for(int i=0;i<22;i++){
        float a=(float)i*2.399f, r=43.0f+(i%4)*5.0f;
        float x=cosf(a)*r,z=sinf(a)*r;
        DrawCube({x,-1.7f+GroundHeight(x,z),z},14.0f+(i%3)*4.0f,4.4f+(i%4)*2.0f,16.0f+(i%2)*4.0f,Color{18,25,27,255});
    }
    // A connected road grid: main avenues every 20m plus narrower cross streets.
    for(int k=-2;k<=2;k++){
        float q=(float)k*20.0f;
        DrawCube({q,-.02f,0},5.8f,.08f,110,Color{39,40,40,255});
        DrawCube({0,-.02f,q},110,.08f,5.8f,Color{39,40,40,255});
        DrawCube({q,.025f,0},.10f,.02f,110,Color{83,74,58,255});
        DrawCube({0,.025f,q},110,.02f,.10f,Color{83,74,58,255});
    }
    // Dense blocks of attached and closely spaced buildings between roads.
    for(int z=-45;z<=45;z+=10) for(int x=-45;x<=45;x+=10){
        if((abs(x)%20<6)||(abs(z)%20<6)) continue;
        float jx=sinf((float)(x*13+z*7))*0.45f;
        float jz=cosf((float)(z*11-x*5))*0.45f;
        float w=7.2f+0.4f*(0.5f+0.5f*sinf((float)(x+z)));
        float d=7.2f+0.4f*(0.5f+0.5f*cosf((float)(x-z)));
        float h=3.4f+3.0f*(0.5f+0.5f*sinf((float)(x*2-z)));
        float gy=GroundHeight(x+jx,z+jz);
        House({x+jx,gy,z+jz},w,d,h,(x+z+100)%3);
    }
    // Abandoned cars on several streets.
    for(int k=-2;k<=2;k++) for(int side=-1;side<=1;side+=2){
       float x=k*20.0f+side*2.0f,z= k*13.0f;
       DrawCube({x,.55f,z},2.0f,1.1f,3.7f,Color{28,34,34,255});
       DrawCube({x,1.12f,z},1.45f,.42f,1.8f,Color{13,20,23,255});
    }
    // Lamps on multiple roads.
    for(int k=-2;k<=2;k++) for(int z=-40;z<=40;z+=20){
       float x=k*20.0f+3.7f;
       DrawCylinder({x,2.0f,(float)z},.065f,.065f,4.0f,6,Color{31,31,28,255});
       DrawSphere({x,4.05f,(float)z},.19f,Color{190,132,59,255});
       DrawSphere({x,4.05f,(float)z},.65f,Fade(ORANGE,.07f));
    }
    // Ominous moon and distant stars follow the player so the sky stays visible.
    DrawSphere({player.x+34,player.y+42,player.z-72},7.0f,Color{177,184,190,255});
    for(int i=0;i<90;i++){
       float a=(float)i*2.399f, h=25.0f+(i%9)*4.0f;
       Vector3 star{player.x+cosf(a)*75.0f,player.y+h,player.z+sinf(a)*75.0f};
       DrawSphere(star,.10f+(i%3)*.035f,Color{151,169,190,255});
    }
    // Layered low-poly cloud silhouettes for a threatening sky.
    for(int i=0;i<12;i++){
       float x=player.x-55+i*10.0f;
       DrawSphere({x,player.y+27.0f+3.0f*sinf(i),player.z-48.0f},5.5f,Color{17,24,34,255});
    }
    (void)t;
}
void Start(Game& g,Mode m,int survivalSeconds=180,int missionTarget=25){
    g=Game{};g.mode=m;g.active=true;g.player={0,0,5};g.yaw=-PI/2;g.spawn=1.5f;
    g.survivalSeconds=survivalSeconds;g.missionTarget=missionTarget;
    int n=m==Mode::Mission?5:8;
    for(int i=0;i<n;i++){Zombie z;z.pos=Spawn(g.player);z.speed=Rand(.85f,1.2f);z.phase=Rand(0,6.28f);g.zombies.push_back(z);}
}
bool Save(const Game& g){
    std::ofstream f("savegame.dat",std::ios::trunc);if(!f)return false;
    f<<"ZSV3\n"<<(int)g.mode<<' '<<g.player.x<<' '<<g.player.z<<' '<<g.yaw<<' '<<g.pitch<<' '<<g.hp<<' '<<g.elapsed<<' '<<g.spawn<<' '<<g.score<<' '<<g.wave<<' '<<g.gameOver<<' '<<g.won<<' '<<g.survivalSeconds<<' '<<g.missionTarget<<'\n';
    int n=0;for(auto&z:g.zombies)if(z.alive)n++;
    f<<n<<'\n';for(auto&z:g.zombies)if(z.alive)f<<z.pos.x<<' '<<z.pos.z<<' '<<z.hp<<' '<<z.speed<<' '<<z.phase<<' '<<z.attack<<'\n';
    return (bool)f;
}
bool Load(Game& g){
    std::ifstream f("savegame.dat");if(!f)return false;
    std::string tag;std::getline(f,tag);if(tag!="ZSV3")return false;
    int mode;Game t;
    if(!(f>>mode>>t.player.x>>t.player.z>>t.yaw>>t.pitch>>t.hp>>t.elapsed>>t.spawn>>t.score>>t.wave>>t.gameOver>>t.won>>t.survivalSeconds>>t.missionTarget))return false;
    if(mode<1||mode>3||t.hp<0||t.hp>100||t.score<0)return false;
    t.mode=(Mode)mode;t.active=true;int n;if(!(f>>n)||n<0||n>MAX_ZOMBIES)return false;
    for(int i=0;i<n;i++){Zombie z;if(!(f>>z.pos.x>>z.pos.z>>z.hp>>z.speed>>z.phase>>z.attack))return false;z.alive=true;t.zombies.push_back(z);}
    g=t;return true;
}
const char* ModeName(Mode m){return m==Mode::Survival?"SURVIVAL":m==Mode::Endless?"ENDLESS":"MISSION";}
}
void DrawButton(Rectangle r,const char* label,bool hover){
    DrawRectangleRounded(r,0.18f,8,hover?Color{105,72,48,245}:Color{43,48,51,245});
    DrawRectangleRoundedLines(r,0.18f,8,Color{154,125,87,255});
    int tw=MeasureText(label,20);
    DrawText(label,(int)(r.x+r.width/2-tw/2),(int)(r.y+r.height/2-10),20,RAYWHITE);
}
bool ButtonHit(Rectangle r,Vector2 m){return CheckCollisionPointRec(m,r)&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT);}
int main(){
    SetConfigFlags(FLAG_MSAA_4X_HINT);InitWindow(SW,SH,"Zombie Survival FPS - Dark Village v1.0");
    SetTargetFPS(60);SetExitKey(KEY_NULL);DisableCursor();SetRandomSeed((unsigned int)(GetTime()*100000)+731u);
    InitAudioDevice();Sound shotSound=MakeTone(115,0.16f,0.42f),hurtSound=MakeTone(58,0.35f,0.65f),ambientSound=MakeTone(42,1.8f,0.08f);SetSoundVolume(ambientSound,0.35f);PlaySound(ambientSound);
    Camera3D cam{};cam.position={0,EYE,5};cam.target={0,EYE,4};cam.up={0,1,0};cam.fovy=75;cam.projection=CAMERA_PERSPECTIVE;
    Game g;bool menu=true,paused=false,confirmQuit=false;int chosenSeconds=180,chosenKills=25,settingSelection=0;float worldTime=0;std::string notice="F5 SAVE  |  F9 LOAD";
    while(!WindowShouldClose()){
      float dt=GetFrameTime();worldTime+=dt;
      if(!IsSoundPlaying(ambientSound))PlaySound(ambientSound);
      if(menu){
        if(confirmQuit){
          if(IsKeyPressed(KEY_Y))break;
          if(IsKeyPressed(KEY_N)||IsKeyPressed(KEY_ESCAPE))confirmQuit=false;
        }else{
          if(IsKeyPressed(KEY_ESCAPE))confirmQuit=true;
          if(IsKeyPressed(KEY_ONE)){Start(g,Mode::Survival,chosenSeconds,chosenKills);menu=false;DisableCursor();}
          if(IsKeyPressed(KEY_TWO)){Start(g,Mode::Endless,chosenSeconds,chosenKills);menu=false;DisableCursor();}
          if(IsKeyPressed(KEY_THREE)){Start(g,Mode::Mission,chosenSeconds,chosenKills);menu=false;DisableCursor();}
          if(IsKeyPressed(KEY_F9)&&Load(g)){menu=false;DisableCursor();notice="GAME LOADED";}
          if(IsKeyPressed(KEY_UP)||IsKeyPressed(KEY_DOWN))settingSelection=1-settingSelection;
          if(IsKeyPressed(KEY_LEFT)){
            if(settingSelection==0)chosenSeconds=std::max(10,chosenSeconds-10);
            else chosenKills=std::max(5,chosenKills-5);
          }
          if(IsKeyPressed(KEY_RIGHT)){
            if(settingSelection==0)chosenSeconds=std::min(300,chosenSeconds+10);
            else chosenKills=std::min(50,chosenKills+5);
          }
        }
      }else if(paused){
        EnableCursor();
        Rectangle resumeR{SW/2-150,255,300,48},saveR{SW/2-150,315,300,48},loadR{SW/2-150,375,300,48},menuR{SW/2-150,435,300,48},quitR{SW/2-150,495,300,48};
        Vector2 mp=GetMousePosition();
        if(IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_ENTER)||ButtonHit(resumeR,mp)){paused=false;DisableCursor();}
        else if(IsKeyPressed(KEY_F5)||ButtonHit(saveR,mp)){notice=Save(g)?"GAME SAVED":"SAVE FAILED";}
        else if(IsKeyPressed(KEY_F9)||ButtonHit(loadR,mp)){notice=Load(g)?"GAME LOADED":"NO VALID SAVE";}
        else if(IsKeyPressed(KEY_M)||ButtonHit(menuR,mp)){menu=true;paused=false;g=Game{};DisableCursor();}
        else if(IsKeyPressed(KEY_Q)||ButtonHit(quitR,mp)){confirmQuit=true;paused=false;menu=true;}
      }else if(!g.gameOver&&!g.won){
        if(IsKeyPressed(KEY_ESCAPE)){paused=true;EnableCursor();}
        if(IsKeyPressed(KEY_F5))notice=Save(g)?"GAME SAVED":"SAVE FAILED";
        if(IsKeyPressed(KEY_F9))notice=Load(g)?"GAME LOADED":"NO VALID SAVE";
        Vector2 md=GetMouseDelta();g.yaw+=md.x*.0025f;g.pitch=Clamp(g.pitch-md.y*.0025f,-1.25f,1.25f);
        Vector3 fw{cosf(g.yaw),0,sinf(g.yaw)},rt{-sinf(g.yaw),0,cosf(g.yaw)},mv{};
        if(IsKeyDown(KEY_W)) mv=Add(mv,fw);
        if(IsKeyDown(KEY_S)) mv=Add(mv,Mul(fw,-1));
        if(IsKeyDown(KEY_D)) mv=Add(mv,rt);
        if(IsKeyDown(KEY_A)) mv=Add(mv,Mul(rt,-1));
        if(Vector3Length(mv)>.01f){mv=Norm(mv);g.player=Add(g.player,Mul(mv,(IsKeyDown(KEY_LEFT_SHIFT)?6.6f:4.2f)*dt));}
        g.player.x=Clamp(g.player.x,-49,49);g.player.z=Clamp(g.player.z,-49,49);g.player.y=GroundHeight(g.player.x,g.player.z);
        Vector3 look{cosf(g.yaw)*cosf(g.pitch),sinf(g.pitch),sinf(g.yaw)*cosf(g.pitch)};
        cam.position={g.player.x,g.player.y+EYE,g.player.z};cam.target=Add(cam.position,look);
        g.fire=std::max(0.0f,g.fire-dt);g.hurt=std::max(0.0f,g.hurt-dt);
        if(IsMouseButtonDown(MOUSE_BUTTON_LEFT)&&g.fire<=0){
          g.fire=.16f;PlaySound(shotSound);Ray ray{cam.position,look};int idx=-1;float near=9999;
          for(int i=0;i<(int)g.zombies.size();i++){auto&z=g.zombies[i];if(!z.alive)continue;
            BoundingBox b{{z.pos.x-.43f,0,z.pos.z-.43f},{z.pos.x+.43f,2.3f,z.pos.z+.43f}};
            auto hit=GetRayCollisionBox(ray,b);if(hit.hit&&hit.distance<near){near=hit.distance;idx=i;}}
          if(idx>=0){auto&z=g.zombies[idx];z.hp-=50;z.hitFlash=.12f;if(z.hp<=0){z.alive=false;g.score++;}}
        }
        g.elapsed+=dt;g.spawn-=dt;
        int alive=0;for(auto&z:g.zombies)if(z.alive)alive++;
        if(g.spawn<=0&&alive<MAX_ZOMBIES){
          Zombie z;z.pos=Spawn(g.player);z.speed=Rand(.85f,1.35f)+std::min(.5f,g.elapsed/500);z.phase=Rand(0,6.28f);g.zombies.push_back(z);
          g.spawn=g.mode==Mode::Endless?Rand(1.8f,3.4f):Rand(3.0f,5.0f);
        }
        for(auto&z:g.zombies)if(z.alive){
          z.attack=std::max(0.0f,z.attack-dt);z.hitFlash=std::max(0.0f,z.hitFlash-dt);
          Vector3 delta{g.player.x-z.pos.x,0,g.player.z-z.pos.z};float dist=Vector3Length(delta);
          if(dist>1.45f){Vector3 dir=Norm(delta);float speed=z.speed*(dist<8?1.25f:1.0f);
            // slight lateral sway makes pursuit less robotic
            Vector3 side{-dir.z,0,dir.x};float sway=sinf(worldTime*2.1f+z.phase)*.16f;
            z.pos.x+=(dir.x+side.x*sway)*speed*dt;z.pos.z+=(dir.z+side.z*sway)*speed*dt;
          }else if(z.attack<=0){g.hp-=25;z.attack=1.05f;g.hurt=.35f;PlaySound(hurtSound);if(g.hp<=0){g.hp=0;g.gameOver=true;EnableCursor();}}
        }
        if(g.mode==Mode::Survival&&g.elapsed>=g.survivalSeconds){g.won=true;EnableCursor();}
        if(g.mode==Mode::Mission&&g.score>=g.missionTarget){g.won=true;EnableCursor();}
        if(g.mode==Mode::Survival)g.wave=1+(int)(g.elapsed/45);
      }
      BeginDrawing();ClearBackground(Color{9,15,27,255});
      BeginMode3D(cam);
        DrawVillage(g.player,worldTime);
        for(const auto&z:g.zombies)DrawZombie(z,worldTime);
      EndMode3D();
      DrawRectangle(0,0,SW,44,Fade(BLACK,.78f));
      DrawText("DARK VILLAGE  //  ZOMBIE OUTBREAK",18,13,18,RAYWHITE);
      if(!menu){
        DrawText(TextFormat("HP %03i",(int)g.hp),20,62,23,g.hp>30?Color{130,220,130,255}:RED);
        DrawText(TextFormat("KILLS %03i",g.score),20,92,20,GOLD);
        DrawText(TextFormat("MODE %s",ModeName(g.mode)),SW-260,62,20,RAYWHITE);
        if(g.mode==Mode::Survival)DrawText(TextFormat("SURVIVE %i / %i SEC",(int)g.elapsed,g.survivalSeconds),SW-330,92,18,LIGHTGRAY);
        if(g.mode==Mode::Mission)DrawText(TextFormat("MISSION: ELIMINATE %i ZOMBIES",g.missionTarget),SW-360,92,18,LIGHTGRAY);
        if(g.mode==Mode::Survival)DrawText(TextFormat("WAVE %i",g.wave),SW/2-55,60,20,ORANGE);
        DrawText("WASD MOVE | SHIFT RUN | MOUSE AIM | HOLD LMB FIRE | F5 SAVE | F9 LOAD | ESC MENU",18,SH-30,15,RAYWHITE);
        DrawLine(SW/2-9,SH/2,SW/2+9,SH/2,WHITE);DrawLine(SW/2,SH/2-9,SW/2,SH/2+9,WHITE);
        if(g.hurt>0)DrawRectangle(0,0,SW,SH,Fade(Color{130,0,0,255},.28f));
        if(g.hp<75){
          float blood=1.0f-g.hp/100.0f;
          DrawRectangle(0,0,SW,18,Fade(MAROON,blood*.75f));
          DrawRectangle(0,SH-18,SW,18,Fade(MAROON,blood*.75f));
          DrawCircle(35,SH-55,18+blood*28,Fade(MAROON,blood*.55f));
          DrawCircle(SW-30,55,16+blood*24,Fade(MAROON,blood*.55f));
        }
        DrawRectangle(20,122,204,15,Color{35,20,20,220});
        DrawRectangle(22,124,(int)(200*g.hp/100.0f),11,g.hp>50?Color{40,170,65,255}:RED);
        DrawText(TextFormat("BLOOD / HEALTH %i%%",(int)g.hp),20,143,15,RAYWHITE);
      }else{
        DrawRectangle(0,0,SW,SH,Fade(BLACK,.48f));
        DrawText("DARK VILLAGE",SW/2-210,150,52,RAYWHITE);
        DrawText("ZOMBIE SURVIVAL FPS  |  v1.0",SW/2-170,210,20,GRAY);
        DrawText("[1] SURVIVAL  - choose duration below",SW/2-230,292,22,LIGHTGRAY);
        DrawText("[2] ENDLESS   - no time limit",SW/2-230,330,22,LIGHTGRAY);
        DrawText("[3] MISSION   - choose kill target below",SW/2-230,368,22,LIGHTGRAY);
        DrawText(TextFormat("SURVIVAL TIME: %i seconds  [LEFT / RIGHT]",chosenSeconds),SW/2-230,430,19,GOLD);
        DrawText(TextFormat("MISSION TARGET: %i zombies  [LEFT / RIGHT]",chosenKills),SW/2-230,462,19,GOLD);
        DrawText("[F9] LOAD SAVED GAME",SW/2-230,510,20,GOLD);
        DrawText("No reload. Hold left mouse button to fire.",SW/2-210,520,18,GRAY);
      }
      if(paused){
        DrawRectangle(0,0,SW,SH,Fade(BLACK,.76f));
        DrawRectangleRounded({SW/2-205,165,410,420},0.04f,12,Color{17,21,24,248});
        DrawRectangleRoundedLines({SW/2-205,165,410,420},0.04f,12,Color{128,103,76,255});
        DrawText("PAUSED",SW/2-85,190,36,RAYWHITE);
        Vector2 mp=GetMousePosition();
        Rectangle rs{SW/2-150,255,300,48},ss{SW/2-150,315,300,48},ls{SW/2-150,375,300,48},ms{SW/2-150,435,300,48},qs{SW/2-150,495,300,48};
        DrawButton(rs,"RESUME  [ENTER]",CheckCollisionPointRec(mp,rs));
        DrawButton(ss,"SAVE GAME  [F5]",CheckCollisionPointRec(mp,ss));
        DrawButton(ls,"LOAD GAME  [F9]",CheckCollisionPointRec(mp,ls));
        DrawButton(ms,"MAIN MENU  [M]",CheckCollisionPointRec(mp,ms));
        DrawButton(qs,"QUIT GAME  [Q]",CheckCollisionPointRec(mp,qs));
        DrawText("ESC resumes the game. The game is not closed.",SW/2-175,555,15,GRAY);
      }
      if(confirmQuit){
        DrawRectangle(0,0,SW,SH,Fade(BLACK,.78f));
        DrawRectangleRounded({SW/2-220,SH/2-105,440,210},.05f,10,Color{25,28,31,255});
        DrawText("QUIT THE GAME?",SW/2-150,SH/2-65,28,RAYWHITE);
        DrawText("Press Y to quit or N / ESC to cancel",SW/2-180,SH/2+5,18,LIGHTGRAY);
      }
      if(g.gameOver||g.won){
        DrawRectangle(0,0,SW,SH,Fade(BLACK,.78f));
        DrawText(g.won?"MISSION COMPLETE":"YOU DIED",SW/2-190,SH/2-60,48,g.won?LIME:RED);
        DrawText(TextFormat("Zombies eliminated: %i",g.score),SW/2-130,SH/2+5,22,RAYWHITE);
        DrawText("Press ESC to return to menu",SW/2-145,SH/2+55,18,LIGHTGRAY);
      }
      DrawText(notice.c_str(),SW-205,SH-30,15,GOLD);
      EndDrawing();
      if((g.gameOver||g.won)&&IsKeyPressed(KEY_ESCAPE)){menu=true;paused=false;g=Game{};EnableCursor();}
    }
    EnableCursor();UnloadSound(shotSound);UnloadSound(hurtSound);UnloadSound(ambientSound);CloseAudioDevice();CloseWindow();return 0;
}
