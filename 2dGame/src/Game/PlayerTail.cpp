// Bước 20: dạng đuôi (quẫy đuôi, lượn, bay).
// Vẫn là hàm của CPlayer, tách file riêng như PlayerLife.cpp.
#include "Game/Player.h"
#include "Game/Enemy.h"
#include "Game/GameState.h"
#include "Game/AssetIDs.h"
#include "Engine/Collision.h"

using namespace PlayerStats;

// ===================== Copy sẵn =====================

// Hitbox của đuôi lúc quẫy: một dải ngang ngang hông, quét cả hai bên người
// (đuôi quay một vòng nên trúng cả trước lẫn sau).
void CPlayer::GetTailHitBox(float& l, float& t, float& r, float& b)
{
	float feet = y + FEET_OFFSET;
	l = x - TAIL_REACH;
	r = x + TAIL_REACH;
	t = feet - TAIL_HIT_TOP;
	b = feet - TAIL_HIT_BOTTOM;
}

void CPlayer::GainTail()
{
	if (dying)
		return;
	if (form == FORM_TAIL || pendingForm == FORM_TAIL) {
		CGameState::Get()->score += EXTRA_GROW_POINTS;
		DebugOut(L"[PLAYER] +%d diem\n", EXTRA_GROW_POINTS);
		return;
	}
	if (form == FORM_BIG)
		StartTransform(FORM_TAIL);
	else if (form == FORM_SMALL)
		pendingForm = FORM_TAIL;
}

void CPlayer::UpdateFlight(float dt)
{
	if (form != FORM_TAIL) {
		flyTimer = glideTimer = flapTimer = 0;
		return;
	}

	if (in.jumpPressed && isOnGround && IsMeterFull() && flyTimer <= 0) {
		flyTimer = FLY_TIME;
		DebugOut(L"[PLAYER] Cat canh\n");
	}

	if (!isOnGround && in.jumpPressed)
	{
		if (flyTimer > 0)
			flapTimer = FLAP_TIME;
		else if (vy > 0)
			glideTimer = GLIDE_TIME;
	}

	if (flapTimer > 0 && vy > -FLY_RISE_SPEED)
		vy = -FLY_RISE_SPEED;
	else if (glideTimer > 0 && vy > GLIDE_FALL_SPEED)
		vy = GLIDE_FALL_SPEED;
}

void CPlayer::UpdateTailSwipe(std::vector<CGameObject*>* coObjects)
{
	if (form != FORM_TAIL)
	{
		swipeTimer = 0;
		return;
	}

	if (in.runPressed && swipeTimer <= 0)
		swipeTimer = TAIL_SWIPE_TIME;
	if (swipeTimer <= 0)
		return;
	float tl, tt, tr, tb;
	GetTailHitBox(tl, tt, tr, tb);
	for (CGameObject* obj : *coObjects) {
		if (obj == this || obj->IsDeleted())
			continue;
		float l, t, r, b;
		obj->GetBoundingBox(l, t, r, b);
		if (CCollision::Overlap(tl, tt, tr, tb, l, t, r, b))
		{
			CEnemy* e = dynamic_cast<CEnemy*>(obj);
			if (e != nullptr) {
				if (e->IsAlive())
					CGameState::Get()->score += TAIL_KILL_POINTS;
				else
					continue;
			}

			obj->OnHitFromBelow(this);
		}
	}
}

bool CPlayer::UpdateTailState()
{
	if (form != FORM_TAIL)
		return false;
	if (swipeTimer > 0) {
		SetState(PLAYER_STATE_TAIL_SWIPE);
		return true;
	}

	if (!isOnGround || vy < 0)
	{
		if (flyTimer > 0)
		{
			if (flapTimer > 0)
				SetState(PLAYER_STATE_FLAP);
			else
				SetState(PLAYER_STATE_FLY);
			return true;
		}
		if (glideTimer > 0) 
		{
			SetState(PLAYER_STATE_GLIDE);
			return true;
		}
	}
	return false;
}
