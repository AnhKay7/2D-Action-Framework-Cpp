#pragma once
#include"Game/enemy.h"

constexpr float PIRANHA_WIDTH		= 16.0f;
constexpr float PIRANHA_HEIGHT		= 24.0f;
constexpr float PIRANHA_SPEED		= 0.03f; 

constexpr float PIRANHA_HIDE_TIME	= 1500.0f;
constexpr float PIRANHA_AIM_TIME	= 1200.0f;
constexpr float PIRANHA_SAFE_DIST	= 28.0f;
constexpr float FIREBALL_SPEED		= 0.06f;

#define PIRANHA_STATE_HIDDEN	100
#define PIRANHA_STATE_RISE		200
#define PIRANHA_STATE_AIM		300
#define PIRANHA_STATE_DOWN		400

class CPiranhaPlant : public CEnemy
{
	float pipeTopY; // tọa đọ  mép trên ống cống
	float topY;		// tọa độ đỉnh đầu của cây
	float stateTimer = PIRANHA_HIDE_TIME;
	bool hasShot = false;	// trồi lên bắn 1 viên

	void ShootFireball(CPlayer* player);

protected:
	int KnockAniId() override { return -1; }    // tự vẽ ở Render() nên không cần aniId
public:
	CPiranhaPlant(float x, float pipeTopY);

	void Update(float dt, std::vector<CGameObject*>* coObjects = nullptr) override;
	void Render() override;
	void GetBoundingBox(float &l, float &t, float &r, float &b) override;

	void OnPlayerTouch(CGameObject* player) override;
	void OnHitFromBelow(CGameObject* by) override;
	bool IsAlive() override { return !knockedOut && state != PIRANHA_STATE_HIDDEN;}

};

