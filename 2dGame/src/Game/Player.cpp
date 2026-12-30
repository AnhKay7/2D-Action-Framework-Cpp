#include "Player.h"
#include <cmath>
#include "Engine/Game.h"
#include "Engine/Input.h"
#include "Engine/Collision.h"
#include "Game/AssetIDs.h"
#include "Game/GameState.h"

using namespace PlayerStats;

static float Approach(float current, float target, float step)
{
	if (current < target) return min(current + step, target);
	if (current > target) return max(current - step, target);
	return current;
}

static int Sign(float v) { return (v > 0) - (v < 0); }

void CPlayer::ReadInput()
{
	in = PlayerInput();
	if (!inputEnabled)
		return;

	CInput* input = CInput::GetInstance();
	in.moveDir = input->IsHeld(KEY_MOVE_RIGHT) - input->IsHeld(KEY_MOVE_LEFT);
	in.jumpPressed = input->IsPressed(KEY_JUMP);
	in.jumpHeld = input->IsHeld(KEY_JUMP);
	in.runHeld = input->IsHeld(KEY_RUN);
	in.runPressed = input->IsPressed(KEY_RUN);
	in.crouchHeld = input->IsHeld(KEY_CROUCH);
}

void CPlayer::Update(float dt, std::vector<CGameObject*>* coObjects)
{
	if (dying)
	{
		UpdateDying(dt);
		return;
	}
	if (transformTimer > 0)
	{
		UpdateTransform(dt);
		return;
	}

	if (coyoteTimer > 0)     coyoteTimer -= dt;
	if (jumpBufferTimer > 0) jumpBufferTimer -= dt;
	if (invulnTimer > 0)     invulnTimer -= dt;
	if (swipeTimer > 0)      swipeTimer -= dt;
	if (glideTimer > 0)      glideTimer -= dt;
	if (flyTimer > 0)        flyTimer -= dt;
	if (flapTimer > 0)       flapTimer -= dt;

	CheckSensors(coObjects);
	if (isOnGround)
		stompChain = 0;
	if (pendingForm >= 0 && HasHeadroom(BIG_BBOX_H, coObjects))
	{
		int newForm = pendingForm;
		pendingForm = -1;
		StartTransform(newForm);
		return;
	}
	ReadInput();
	if (form == FORM_SMALL)
		isCrouching = false;
	else if (isOnGround)
	{
		if (in.crouchHeld)
			isCrouching = true;
		else if (isCrouching && HasHeadroom(BIG_BBOX_H, coObjects))
			isCrouching = false;
	}
	if (CInput::GetInstance()->IsPressed('T')) GainTail();

	UpdateHorizontal(dt);
	UpdateVertical(dt);
	UpdateFlight(dt);

	CCollision::Process(this, dt, coObjects);

	float bl, bt, br, bb;
	GetBoundingBox(bl, bt, br, bb);
	if (bt < 0)
	{
		y -= bt;
		if (vy < 0) vy = 0;
	}

	UpdateTailSwipe(coObjects);
	CheckTouches(coObjects);

	UpdateMeter(dt);
	if (flyTimer > 0)
		meter = METER_MAX;
	UpdateState();

	drawForm = form;
	animator.Play(GetAniId(drawForm));

	if (y > fallLimitY)
	{
		Die(true);
		return;
	}

	animator.Update(dt);
}

void CPlayer::Render()
{
	if (invulnTimer > 0 && ((int)(invulnTimer / 60)) % 2 == 0)
		return;
	float drawX = x, drawY = y;
	if (drawForm != FORM_SMALL)
		drawY -= BIG_SPRITE_OFFSET_Y;
	animator.Render(drawX, drawY, nx > 0);
}

void CPlayer::SetState(int newState)
{
	CGameObject::SetState(newState);
}

void CPlayer::GetBoundingBox(float& l, float& t, float& r, float& b)
{
	l = x - BBOX_W / 2;
	r = x + BBOX_W / 2;
	b = y + FEET_OFFSET;
	t = b - BBoxH();
}

void CPlayer::OnCollisionWith(CCollisionEvent* e)
{
	if (e->ny != 0) vy = 0;  
	if (e->ny > 0)
		e->obj->OnHitFromBelow(this);
	if (e->nx != 0) vx = 0;
}

void CPlayer::CheckSensors(std::vector<CGameObject*>* coObjects)
{
	float pl, pt, pr, pb;
	GetBoundingBox(pl, pt, pr, pb);

	bool ground = false;
	for (CGameObject* obj : *coObjects)
	{
		if (obj == this || obj->IsDeleted() || !obj->IsBlock())
			continue;
		float ol, ot, orr, ob;
		obj->GetBoundingBox(ol, ot, orr, ob);
		if (obj->IsSemiSolid())
		{
			if (vy >= 0 && pb <= ot + 0.5f &&
				CCollision::Overlap(pl + 1, pb, pr - 1, pb + SENSOR_SKIN, ol, ot, orr, ob))
				ground = true;
			continue;
		}
		if (CCollision::Overlap(pl + 1, pb, pr - 1, pb + SENSOR_SKIN, ol, ot, orr, ob))
			ground = true;
	}
	isOnGround = ground;
}

void CPlayer::UpdateHorizontal(float dt)
{
	const bool onGround = IsOnGround();
	isSkidding = false;
	if (isCrouching && onGround) {
		vx = Approach(vx, 0.0f, FRICTION * dt);
		return;
	}
	if (in.moveDir == 0)
	{
		if (!onGround)
			return; 

		vx = Approach(vx, 0.0f, FRICTION * dt);
		return;
	}

	float maxSpeed = WALK_MAX;
	if (in.runHeld)
	{
		maxSpeed = IsMeterFull() ?TOP_MAX : RUN_MAX;
	}

	nx = in.moveDir;

	const float target = in.moveDir * maxSpeed;
	const bool isReversing = (vx != 0.0f && Sign(vx) != in.moveDir);
	float acceleration = PlayerStats::ACCEL;

	if (isReversing)
	{
		if (onGround)
		{
			acceleration = SKID_DECEL;
			if (fabs(vx) > SKID_MIN_SPEED)
				isSkidding = true;
		}
	}
	else if (fabs(vx) > maxSpeed)
	{
		if (!onGround)
			return;

		acceleration = FRICTION; 
	}

	vx = Approach(vx, target, acceleration * dt);
}

void CPlayer::UpdateVertical(float dt)
{
	if (IsOnGround())
		coyoteTimer = COYOTE_TIME;
	if (in.jumpPressed)
		jumpBufferTimer = JUMP_BUFFER_TIME;

	if (coyoteTimer > 0 && jumpBufferTimer > 0) 
	{
		vy = -JumpSpeedForCurrentRun();
		coyoteTimer = 0;
		jumpBufferTimer = 0;
	}

	if (vy < 0 && in.jumpHeld)
		vy += GRAVITY_HOLD * dt;
	else
		vy += GRAVITY * dt;

	if (vy > MAX_FALL)
		vy = MAX_FALL;
}

void CPlayer::UpdateMeter(float dt)
{	
	if (IsOnGround()) 
	{
		if (in.runHeld && fabs(vx) >= RUN_MAX - 0.001f)
			meter += dt / METER_FILL_TIME;
		else
			meter -= dt / METER_DRAIN_TIME;
	}

	if (meter > METER_MAX)
		meter = METER_MAX;
	if (meter < 0)
		meter = 0;

}

void CPlayer::UpdateState()
{
	if (UpdateTailState())
		return;
	if (isCrouching) {
		SetState(PLAYER_STATE_CROUCH);
		return;
	}

	if (!IsOnGround() || vy < 0) 
	{
		if (vy < 0)
			SetState(PLAYER_STATE_JUMP);
		else
			SetState(PLAYER_STATE_FALL);
		return;
	}

	if (isSkidding)
	{
		SetState(PLAYER_STATE_SKID);
		return;
	}

	if (vx == 0)
	{
		SetState(PLAYER_STATE_IDLE);
		return;
	}

	if (IsMeterFull() && fabs(vx) >= TOP_MAX - 0.001f)
	{
		SetState(PLAYER_STATE_RUN);
		return;
	}

	SetState(PLAYER_STATE_WALK);
}

float CPlayer::JumpSpeedForCurrentRun()
{
	if (fabs(vx) >= JUMP_FAST_FROM)
		return JUMP_SPEED_FAST;
	if (fabs(vx) >= JUMP_MID_FROM)
		return JUMP_SPEED_MID;
	return JUMP_SPEED_SLOW;
}

void CPlayer::CheckTouches(std::vector<CGameObject*>* coObjects)
{
	for (CGameObject* obj : *coObjects)
	{
		if (obj == this || obj->IsDeleted() || obj->IsBlock())
			continue;

		float pl, pt, pr, pb, l, t, r, b;
		GetBoundingBox(pl, pt, pr, pb);
		obj->GetBoundingBox(l, t, r, b);
		if (CCollision::Overlap(pl, pt, pr, pb, l, t, r, b))
		{
			obj->OnPlayerTouch(this);
		}
	}
}

void CPlayer::OnStompEnemy() 
{
	vy = -STOMP_BOUNCE;
	coyoteTimer = 0;
	CGameState* gs = CGameState::Get();
	if (stompChain < STOMP_POINTS_COUNT)
		gs->score += STOMP_POINTS[stompChain++];
	else
	{
		gs->lives++;
		DebugOut(L"1 UP\n");
	}
	DebugOut(L"Score: %d\n", gs->score);
}
void CPlayer::AddCoin()
{
	CGameState::Get()->coins++;
}
