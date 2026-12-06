// FONTE: Testes de interseccao (circulo x AABB, circulo x circulo, esfera x esfera,
// setor angular e metodo slab segmento x AABB) baseados nas formulacoes de INF01047 (INF/UFRGS).
#include "collisions.h"
#include <algorithm>
#include <cmath>

bool circleIntersectsWall(glm::vec3 p,float radius,const WallAABB& w){
 float x=std::max(w.minX,std::min(w.maxX,p.x));
 float z=std::max(w.minZ,std::min(w.maxZ,p.z));
 float dx=p.x-x,dz=p.z-z;
 return dx*dx+dz*dz < radius*radius;
}

bool collidesWithMap(glm::vec3 p,float radius,const std::vector<WallAABB>& walls){
 for(const auto& w:walls) if(circleIntersectsWall(p,radius,w))return true;
 return false;
}

glm::vec3 slideAgainstWalls(glm::vec3 p,glm::vec3 d,float r,const std::vector<WallAABB>& walls){
 // Discrete swept subdivision avoids tunneling even under a long delta.
 const float length=std::sqrt(d.x*d.x+d.z*d.z);
 int steps=std::max(1,(int)std::ceil(length/.12f));
 const glm::vec3 step=d/(float)steps;
 for(int i=0;i<steps;i++){
   glm::vec3 x=p;x.x+=step.x;
   if(!collidesWithMap(x,r,walls))p=x;
   glm::vec3 z=p;z.z+=step.z;
   if(!collidesWithMap(z,r,walls))p=z;
 }
 return p;
}

bool circlesIntersectXZ(glm::vec3 a,float radiusA,glm::vec3 b,float radiusB){
 float dx=a.x-b.x, dz=a.z-b.z;
 float r=radiusA+radiusB;
 return dx*dx+dz*dz <= r*r;
}

glm::vec3 resolveCircleCircleXZ(glm::vec3 mover,float moverRadius,glm::vec3 obstacle,float obstacleRadius,bool* collided){
 float dx=mover.x-obstacle.x;
 float dz=mover.z-obstacle.z;
 float minDist=moverRadius+obstacleRadius;
 float distSq=dx*dx+dz*dz;
 if(distSq >= minDist*minDist){
   if(collided)*collided=false;
   return mover;
 }
 if(collided)*collided=true;
 float dist=std::sqrt(distSq);
 float nx=1.f, nz=0.f;
 if(dist>0.0001f){ nx=dx/dist; nz=dz/dist; }
 float push=minDist-dist+0.001f;
 return {mover.x+nx*push, mover.y, mover.z+nz*push};
}

bool spheresIntersect(glm::vec3 a,float radiusA,glm::vec3 b,float radiusB){
 glm::vec3 d=a-b;
 float r=radiusA+radiusB;
 return glm::dot(d,d) <= r*r;
}

bool pointInMeleeSectorXZ(glm::vec3 origin,glm::vec3 forwardDir,glm::vec3 target,float maxRange,float minCosAngle){
 glm::vec3 dif=target-origin;
 dif.y=0.f;
 float dist=glm::length(dif);
 if(dist<=0.01f || dist>=maxRange) return false;
 glm::vec3 fwd(forwardDir.x,0.f,forwardDir.z);
 float fl=glm::length(fwd);
 if(fl<=0.0001f) return false;
 return glm::dot(fwd/fl, dif/dist) > minCosAngle;
}

bool segmentIntersectsWallXZ(glm::vec3 p0,glm::vec3 p1,const WallAABB& w,float* tHit){
 float dx=p1.x-p0.x, dz=p1.z-p0.z;
 float tmin=0.f, tmax=1.f;
 auto clipAxis=[&](float start,float dir,float lo,float hi)->bool{
   if(std::abs(dir)<1e-6f) return start>=lo && start<=hi;
   float inv=1.f/dir;
   float t1=(lo-start)*inv;
   float t2=(hi-start)*inv;
   if(t1>t2) std::swap(t1,t2);
   tmin=std::max(tmin,t1);
   tmax=std::min(tmax,t2);
   return tmin<=tmax;
 };
 if(!clipAxis(p0.x,dx,w.minX,w.maxX)) return false;
 if(!clipAxis(p0.z,dz,w.minZ,w.maxZ)) return false;
 if(tmax<0.f || tmin>1.f) return false;
 if(tHit) *tHit=std::max(0.f,tmin);
 return true;
}

bool hasLineOfSightXZ(glm::vec3 from,glm::vec3 to,const std::vector<WallAABB>& walls){
 for(const auto& w:walls){
   if(segmentIntersectsWallXZ(from,to,w)) return false;
 }
 return true;
}

bool droneSeesTarget(glm::vec3 dronePos,glm::vec3 targetPos,float groundRadius,const std::vector<WallAABB>& walls){
 if(!circlesIntersectXZ(dronePos,groundRadius,targetPos,0.35f)) return false;
 return hasLineOfSightXZ(dronePos,targetPos,walls);
}

glm::vec3 clampCameraToWalls(glm::vec3 focus,glm::vec3 desiredCam,float margin,const std::vector<WallAABB>& walls){
 float bestT=1.f;
 for(const auto& w:walls){
   WallAABB expanded{w.minX-margin,w.maxX+margin,w.minZ-margin,w.maxZ+margin};
   float t=1.f;
   if(segmentIntersectsWallXZ(focus,desiredCam,expanded,&t)){
     if(t<bestT) bestT=t;
   }
 }
 if(bestT<1.f){
   float safeT=std::max(0.15f,bestT-0.02f);
   return focus+(desiredCam-focus)*safeT;
 }
 return desiredCam;
}
