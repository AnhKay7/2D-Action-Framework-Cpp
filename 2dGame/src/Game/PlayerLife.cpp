#include "Game/Player.h"
#include "Game/PlayScene.h"
#include "Game/GameState.h"
#include "Game/AssetIDs.h"
#include "Engine/Collision.h"

using namespace PlayerStats;

void CPlayer::StartTransform(int toForm)
{
    transformFrom = form;
    transformTo = toForm;
    form = toForm;
    transformTimer = TRANSFORM_TIME;
    swipeTimer = glideTimer = flapTimer = 0;
    isCrouching = false;
    DebugOut(L"[PLAYER] Bien hinh: %d -> %d\n", transformFrom, transformTo);
}

int CPlayer::GetAniId(int drawnForm)
{
    bool big = drawnForm == FORM_BIG;
    bool tail = drawnForm == FORM_TAIL;
    if (dying)
        return ID_ANI_PLAYER_DIE;
    switch (state)
    {
    case PLAYER_STATE_IDLE:
        if (tail)
            return ID_ANI_TAIL_PLAYER_IDLE;
        else if (big)
            return ID_ANI_BIG_PLAYER_IDLE;
        else return ID_ANI_SMALL_PLAYER_IDLE;
    case PLAYER_STATE_RUN: 
        if (tail)
            return ID_ANI_TAIL_PLAYER_RUN;
        else if (big)
            return ID_ANI_BIG_PLAYER_RUN;
        else return ID_ANI_SMALL_PLAYER_RUN;
    case PLAYER_STATE_JUMP: 
        if (tail)
            return ID_ANI_TAIL_PLAYER_JUMP;
        else if (big)
            return ID_ANI_BIG_PLAYER_JUMP;
        else return ID_ANI_SMALL_PLAYER_JUMP;
    case PLAYER_STATE_WALK: 
        if (tail)
            return ID_ANI_TAIL_PLAYER_WALK;
        else if (big)
            return ID_ANI_BIG_PLAYER_WALK;
        else return ID_ANI_SMALL_PLAYER_WALK;
    case PLAYER_STATE_SKID: 
        if (tail)
            return ID_ANI_TAIL_PLAYER_SKID;
        else if (big)
            return ID_ANI_BIG_PLAYER_SKID;
        else return ID_ANI_SMALL_PLAYER_SKID;
    case PLAYER_STATE_FALL:
        if (tail)
            return ID_ANI_TAIL_PLAYER_FALL;
        else if (big)
            return ID_ANI_BIG_PLAYER_FALL;
        else return ID_ANI_SMALL_PLAYER_FALL;
    case PLAYER_STATE_TAIL_SWIPE:
        if (tail)
            return ID_ANI_TAIL_PLAYER_SWIPE;
        else
            return ID_ANI_BIG_PLAYER_IDLE;
    case PLAYER_STATE_GLIDE:
        if (tail)
            return ID_ANI_TAIL_PLAYER_GLIDE;
        else
            return ID_ANI_BIG_PLAYER_FALL;
    case PLAYER_STATE_FLY:
        if (tail) 
            return ID_ANI_TAIL_PLAYER_FLY;
        else
            return ID_ANI_BIG_PLAYER_FALL;
    case PLAYER_STATE_FLAP:
        if (tail)
            return ID_ANI_TAIL_PLAYER_FLAP;
        else
            return ID_ANI_BIG_PLAYER_FALL;
    case PLAYER_STATE_CROUCH:
        if (tail) return ID_ANI_TAIL_PLAYER_CROUCH;
        else if (big) return ID_ANI_BIG_PLAYER_CROUCH;
        else return ID_ANI_SMALL_PLAYER_IDLE;
    }

    return ID_ANI_SMALL_PLAYER_IDLE;
}

bool CPlayer::HasHeadroom(float height, std::vector<CGameObject*>* coObjects)
{
    float pl, pt, pr, pb;
    GetBoundingBox(pl, pt, pr, pb);
    for (CGameObject* obj : *coObjects)
    {
        if (obj == this || obj->IsDeleted() || !obj->IsBlock() || obj->IsSemiSolid())
            continue;
        float l, t, r, b;
        obj->GetBoundingBox(l, t, r, b);
        if (CCollision::Overlap(pl + 1, pb - height, pr - 1, pt, l, t, r, b))
            return false;
    }
    return true;
}

void CPlayer::Grow()
{
    if (dying)
        return;
    if (form != FORM_SMALL || pendingForm >= 0)
    {
        CGameState::Get()->score += EXTRA_GROW_POINTS;
        DebugOut(L"[PLAYER] +%d diem\n", EXTRA_GROW_POINTS);
        return;
    }
    pendingForm = FORM_BIG;
}

void CPlayer::Hurt()
{
    if (dying || transformTimer > 0 || invulnTimer > 0)
        return;
    if (form == FORM_TAIL)
        StartTransform(FORM_BIG);
    else if (form == FORM_BIG)
        StartTransform(FORM_SMALL);
    else
        Die();
}

void CPlayer::UpdateTransform(float dt)
{
    transformTimer -= dt;
    if (transformTimer > 0)
    {
        bool phase = ((int)(transformTimer / TRANSFORM_BLINK)) % 2 == 0;
        drawForm = phase ? transformFrom : form;
    }
    else {
        transformTimer = 0;
        drawForm = form;
        if (transformTo < transformFrom)
            invulnTimer = HURT_INVULN_TIME;
    }

    animator.Play(GetAniId(drawForm));
}

void CPlayer::Die(bool fellInPit)
{
    if (dying)
        return;
    dying = true;
    deathTimer = 0;
    deathReported = false;
    deathJumped = fellInPit;
    form = drawForm = FORM_SMALL;
    pendingForm = -1;
    swipeTimer = glideTimer = flyTimer = flapTimer = 0;
    vx = vy = 0;
    invulnTimer = transformTimer = 0;
    isCrouching = false;
    animator.Play(ID_ANI_PLAYER_DIE, true);
    DebugOut(L"[PLAYER] DIE!\n");
}

void CPlayer::UpdateDying(float dt)
{
    deathTimer += dt;
    if (deathTimer >= DEATH_PAUSE)
    {
        if (!deathJumped)
        {
            vy = -DEATH_JUMP_SPEED;
            deathJumped = true;
        }
        vy += DEATH_GRAVITY * dt;
        y += vy * dt;
    }
    if (deathTimer >= DEATH_TOTAL_TIME && !deathReported)
    {
        deathReported = true;
        if (CPlayScene::current != nullptr)
            CPlayScene::current->OnPlayerDied();
    }
    animator.Update(dt);
}
