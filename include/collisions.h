#pragma once
// FONTE: Assinaturas dos testes de interseccao (circulo x AABB, circulo x circulo,
// esfera x esfera, setor angular e segmento x AABB) para o trabalho de INF01047 (INF/UFRGS).
#include <glm/glm.hpp>
#include <vector>

struct WallAABB { float minX,maxX,minZ,maxZ; };

// Colisao de entidades com paredes (circulo no plano XZ x AABB)
bool circleIntersectsWall(glm::vec3 center,float radius,const WallAABB& wall);
bool collidesWithMap(glm::vec3 center,float radius,const std::vector<WallAABB>& walls);
glm::vec3 slideAgainstWalls(glm::vec3 start,glm::vec3 delta,float radius,const std::vector<WallAABB>& walls);

// Colisoes entidade x entidade no plano XZ (Teodora x Chad, Teodora x Betinha, Aura/Fedor)
bool circlesIntersectXZ(glm::vec3 a,float radiusA,glm::vec3 b,float radiusB);
glm::vec3 resolveCircleCircleXZ(glm::vec3 mover,float moverRadius,glm::vec3 obstacle,float obstacleRadius,bool* collided=nullptr);

// Colisao 3D esfera x esfera (projetil miau sonico x Chad)
bool spheresIntersect(glm::vec3 a,float radiusA,glm::vec3 b,float radiusB);

// Teste de setor angular no plano XZ (patada da Teodora x Chad)
bool pointInMeleeSectorXZ(glm::vec3 origin,glm::vec3 forwardDir,glm::vec3 target,float maxRange,float minCosAngle);

// Interseccao segmento x AABB no plano XZ (linha de visao do drone e recuo da camera orbital)
bool segmentIntersectsWallXZ(glm::vec3 p0,glm::vec3 p1,const WallAABB& wall,float* tHit=nullptr);
bool hasLineOfSightXZ(glm::vec3 from,glm::vec3 to,const std::vector<WallAABB>& walls);
bool droneSeesTarget(glm::vec3 dronePos,glm::vec3 targetPos,float groundRadius,const std::vector<WallAABB>& walls);
glm::vec3 clampCameraToWalls(glm::vec3 focus,glm::vec3 desiredCam,float margin,const std::vector<WallAABB>& walls);
