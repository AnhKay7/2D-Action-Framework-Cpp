#pragma once
#include "Engine/GameObject.h"
#include "Engine/Animator.h"

constexpr float FIREBALL_LIFETIME = 4000.0F;
	
class CFireball : public CGameObject
{
	CAnimator animator;
	float lifeTimer = FIREBALL_LIFETIME;
public:
	CFireball(float x, float y, float vx,float vy);
	int IsBlock() override { return 0; };
	void Update(float dt, std::vector<CGameObject*>* coObjects = nullptr) override;
	void Render() override { animator.Render(x, y); }
	void GetBoundingBox(float& l, float& t, float& r, float& b) override;	

	void OnPlayerTouch(CGameObject* player) override;

};

