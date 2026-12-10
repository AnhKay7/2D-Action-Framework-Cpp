#include "Game/Player.h"
#include "Game/PlayScene.h"
#include "Game/GameState.h"
#include "Game/AssetIDs.h"
#include "Engine/Collision.h"

using namespace PlayerStats;

void CPlayer::StartTransform(bool toBig)
{
    transformToBig = toBig;
    isBig = toBig;
    transformTimer = TRANSFORM_TIME;
    DebugOut(L"[PLAYER] Bien hinh: %s\n", toBig ? L"nho -> to" : L"to -> nho");
}

int CPlayer::GetAniId(bool big)
{
    if (dying)
        return ID_ANI_PLAYER_DIE;
    switch (state)
    {
    case PLAYER_STATE_IDLE: 
        if (big)
            return ID_ANI_BIG_PLAYER_IDLE;
        else return ID_ANI_SMALL_PLAYER_IDLE;
    case PLAYER_STATE_RUN: 
        if (big)
            return ID_ANI_BIG_PLAYER_RUN;
        else return ID_ANI_SMALL_PLAYER_RUN;
    case PLAYER_STATE_JUMP: 
        if (big)
            return ID_ANI_BIG_PLAYER_JUMP;
        else return ID_ANI_SMALL_PLAYER_JUMP;
    case PLAYER_STATE_WALK: 
        if (big)
            return ID_ANI_BIG_PLAYER_WALK;
        else return ID_ANI_SMALL_PLAYER_WALK;
    case PLAYER_STATE_SKID: 
        if (big)
            return ID_ANI_BIG_PLAYER_SKID;
        else return ID_ANI_SMALL_PLAYER_SKID;
    case PLAYER_STATE_FALL: 
        if (big)
            return ID_ANI_BIG_PLAYER_FALL;
        else return ID_ANI_SMALL_PLAYER_FALL;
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
    if (isBig || growPending)
        CGameState::Get()->score += EXTRA_GROW_POINTS;
    else 
        growPending = true;
}

void CPlayer::Hurt()
{
    if (dying || transformTimer > 0 || invulnTimer > 0)
        return;
    if (isBig)
        StartTransform(false);
    else
        Die();
}

void CPlayer::UpdateTransform(float dt)
{
    transformTimer -= dt;
    if (transformTimer > 0)
    {
        bool phase = ((int)(transformTimer / TRANSFORM_BLINK)) % 2 == 0;
        drawBig = phase ? transformToBig : !transformToBig;
    }
    else {
        transformTimer = 0;
        drawBig = isBig;
        if (!transformToBig)
            invulnTimer = HURT_INVULN_TIME;
    }

    animator.Play(GetAniId(drawBig));
}

void CPlayer::Die(bool fellInPit)
{
    if (dying)
        return;
    dying = true;
    deathTimer = 0;
    deathReported = false;
    deathJumped = fellInPit;
    isBig = drawBig = growPending = false;
    vx = vy = 0;
    invulnTimer = transformTimer = 0;
    animator.Play(ID_ANI_PLAYER_DIE, true);
    DebugOut(L"[PLAYER] DIE!");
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
