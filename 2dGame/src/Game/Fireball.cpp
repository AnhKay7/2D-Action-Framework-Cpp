#include "Fireball.h"
#include "Game/AssetIDs.h"
#include "Game/Player.h"

CFireball::CFireball(float x, float y, float vx, float vy) :CGameObject(x, y)
{
	this->vx = vx;
	this->vy = vy;
	animator.Play(ID_ANI_FIREBALL);
}

void CFireball::GetBoundingBox(float& l, float& t, float& r, float& b) {
	l = x - 4; r = x + 4;
	t = y - 4; b = y + 4;
}

void CFireball::Update(float dt, std::vector<CGameObject*>* coObjects) {
	x = x + vx * dt;
	y = y + vy * dt;
	lifeTimer -= dt;
	if (lifeTimer <= 0) {
		Delete();
	}
	animator.Update(dt);
}

void CFireball::OnPlayerTouch(CGameObject* player) {
	CPlayer* p = dynamic_cast<CPlayer*>(player);
	if (p != nullptr) {
		p->Hurt();
		Delete();
	}

}