#include "../src/Config.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
using namespace Placement;
static bool Near(float a,float b){return std::fabs(a-b)<1e-3f;}
static bool Same(const SlotConfig&a,const SlotConfig&b){return a.enabled==b.enabled&&a.bone==b.bone&&Near(a.pose.pos.x,b.pose.pos.x)&&Near(a.pose.pos.y,b.pose.pos.y)&&Near(a.pose.pos.z,b.pose.pos.z)&&Near(a.pose.angle,b.pose.angle)&&a.pose.flip==b.pose.flip&&Near(a.pose.scale,b.pose.scale)&&Near(a.extraDistance,b.extraDistance)&&a.showEquipped==b.showEquipped;}
int main(int argc,char**v){
  Config def,ini; std::ifstream f(v[1]); assert(f); 
  { SlotConfig* all[]{&ini.twoHandedA,&ini.twoHandedB,&ini.bow,&ini.shield,&ini.ammo}; for(auto s:all) *s={false,"",{{99,99,99},99,false,9}}; ini.shield.showEquipped=false; }
  ini.Load(f);
  // l'ini distribuito deve coincidere con i valori interni (Capovolgi compreso)
  assert(Same(def.twoHandedA,ini.twoHandedA)&&Same(def.twoHandedB,ini.twoHandedB)&&Same(def.bow,ini.bow)&&Same(def.shield,ini.shield)&&Same(def.ammo,ini.ammo));
  { Config off; std::istringstream q("[Scudo]\nAncheEquipaggiato = 0\n"); off.Load(q); assert(!off.shield.showEquipped&&off.shield.enabled); }
  Config bad; std::istringstream s("[Arco]\nX=abc\nScala=-1\nZ = nan\n[Boh]\nX=5\n=\n[Scudo]\r\nAttivo=0\r\n"); bad.Load(s);
  assert(Same(bad.bow,def.bow)&&!bad.shield.enabled);
  for(auto*c:{&def.twoHandedA,&def.twoHandedB,&def.bow,&def.shield,&def.ammo}){
    Vec3 ctr{1.5f,30,0}; auto r=Compute(c->pose,ctr); auto&m=r.rotate;
    float det=m[0][0]*(m[1][1]*m[2][2]-m[1][2]*m[2][1])-m[0][1]*(m[1][0]*m[2][2]-m[1][2]*m[2][0])+m[0][2]*(m[1][0]*m[2][1]-m[1][1]*m[2][0]);
    assert(Near(det,1)); auto p=Mul(m,ctr); assert(Near(p.x+r.translate.x,c->pose.pos.x)&&Near(p.y+r.translate.y,c->pose.pos.y)&&Near(p.z+r.translate.z,c->pose.pos.z));
  }
  auto tip=[](const Pose&p){return Mul(Compute(p,{}).rotate,{0,1,0});};
  auto a=tip(def.twoHandedA.pose),b=tip(def.twoHandedB.pose),bow=tip(def.bow.pose),am=tip(def.ammo.pose),sh=tip(def.shield.pose);
  assert(a.x<0&&a.z<0&&Near(a.x,-b.x)&&Near(a.z,b.z));      // X simmetrica, impugnature in alto
  assert(Near(bow.z,0)&&Near(am.z,0)&&Near(sh.z,1));        // orizzontali / scudo dritto
  assert(Near(Mul(Compute(def.shield.pose,{}).rotate,{0,0,-1}).y,-1)); // fronte dello scudo verso l'esterno
  fprintf(stderr,"test ok\n");
  if(argc>2) def.ammo.pose.pos.y-=def.ammo.extraDistance;
  struct{const char*n;SlotConfig*c;Vec3 k;}o[]={{"A",&def.twoHandedA,{0,36,0}},{"B",&def.twoHandedB,{0,36,0}},{"bow",&def.bow,{-3,0,0}},{"shield",&def.shield,{0,0,0}},{"ammo",&def.ammo,{0,14,0}}};
  for(auto&e:o){auto r=Compute(e.c->pose,e.k);printf("%s",e.n);for(auto&w:r.rotate)for(float x:w)printf(" %f",x);printf(" %f %f %f\n",r.translate.x,r.translate.y,r.translate.z);}
}
