#include "PiranhaPlant.h"
#include <cmath>
#include "Engine/Game.h"
#include "Engine/Textures.h"
#include "Game/AssetIDs.h"
#include "Game/Player.h"
#include "Game/PlayScene.h"
#include "Game/Fireball.h"

// ===== Tọa độ (left, top) trong assets\enemies\enemies.png (hàng 3, phần cây 16x32 trên miệng ống) =====
// Mở enemies.png bằng Paint, đo góc trên-trái của cây đỏ (cây 1, 2, 4, 5 ở hàng 3) rồi điền vào đây.
// Muốn test nhanh: điền trước tọa độ 1 cây vào cả 4 cặp rồi chỉnh sau cũng được!
constexpr int PIRANHA_DOWN_CLOSE_X  = 59,       PIRANHA_DOWN_CLOSE_Y    = 62;   // nhìn xuống, ngậm miệng
constexpr int PIRANHA_DOWN_OPEN_X   = 12,       PIRANHA_DOWN_OPEN_Y     = 62;   // nhìn xuống, há miệng
constexpr int PIRANHA_UP_CLOSE_X    = 197,      PIRANHA_UP_CLOSE_Y      = 62;   // nhìn lên, ngậm miệng
constexpr int PIRANHA_UP_OPEN_X     = 151,      PIRANHA_UP_OPEN_Y       = 62;   // nhìn lên, há miệng

CPiranhaPlant::CPiranhaPlant(float x, float pipeTopY)
    : CEnemy(x, pipeTopY), pipeTopY(pipeTopY), topY(pipeTopY)
{
    SetState(PIRANHA_STATE_HIDDEN);
}

void CPiranhaPlant::GetBoundingBox(float& l, float& t, float& r, float& b)
{
    l = x - 7;
    r = x + 7;
    t = topY;
    b = pipeTopY;
}

void CPiranhaPlant::ShootFireball(CPlayer* player)
{
    if (player == nullptr || CPlayScene::current == nullptr)
        return;

    float mouthX = x;
    float mouthY = topY + 8.0f;
    float dx = player->GetX() - mouthX;
    float dy = player->GetY() - mouthY;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 1.0f) len = 1.0f;

    float fvx = (dx / len) * FIREBALL_SPEED;
    float fvy = (dy / len) * FIREBALL_SPEED;
    CPlayScene::current->Spawn(new CFireball(mouthX, mouthY, fvx, fvy));
}

void CPiranhaPlant::Update(float dt, std::vector<CGameObject*>* coObjects)
{
    if (!UpdateCommon(dt))
        return;

    CPlayer* player = (CPlayScene::current != nullptr) ? CPlayScene::current->GetPlayer() : nullptr;

    switch (state)
    {
    case PIRANHA_STATE_HIDDEN:
        stateTimer -= dt;
        if (stateTimer <= 0)
        {
            // Mario đang đứng sát ống thì nằm im chờ, chưa trồi lên
            if (player != nullptr && fabs(player->GetX() - x) < PIRANHA_SAFE_DIST)
                break;
            SetState(PIRANHA_STATE_RISE);
        }
        break;

    case PIRANHA_STATE_RISE:
        topY -= PIRANHA_SPEED * dt;
        if (topY <= pipeTopY - PIRANHA_HEIGHT)
        {
            topY = pipeTopY - PIRANHA_HEIGHT;
            hasShot = false;
            stateTimer = PIRANHA_AIM_TIME;
            SetState(PIRANHA_STATE_AIM);
        }
        break;

    case PIRANHA_STATE_AIM:
        stateTimer -= dt;
        if (!hasShot && stateTimer <= PIRANHA_AIM_TIME / 2.0f)
        {
            hasShot = true;
            ShootFireball(player);
        }
        if (stateTimer <= 0)
            SetState(PIRANHA_STATE_DOWN);
        break;

    case PIRANHA_STATE_DOWN:
        topY += PIRANHA_SPEED * dt;
        if (topY >= pipeTopY)
        {
            topY = pipeTopY;
            stateTimer = PIRANHA_HIDE_TIME;
            SetState(PIRANHA_STATE_HIDDEN);
        }
        break;
    }

    // Đồng bộ y để nếu bị quất đuôi (KnockOut) cây văng ra từ đúng vị trí hiện tại
    y = topY + PIRANHA_HEIGHT / 2.0f;
}

void CPiranhaPlant::Render()
{
    CTexture* tex = CTextures::GetInstance()->Get(ID_TEX_ENEMIES);
    if (tex == nullptr)
        return;

    // Đang bị hất văng chết
    if (knockedOut)
    {
        CGame::GetInstance()->DrawRegion(x, y, tex, PIRANHA_DOWN_CLOSE_X, PIRANHA_DOWN_CLOSE_Y,
            (int)PIRANHA_WIDTH, (int)PIRANHA_HEIGHT, false);
        return;
    }

    // Chỉ vẽ phần cây nhô lên phía trên miệng ống
    int visibleH = (int)(pipeTopY - topY);
    if (visibleH <= 0)
        return;
    if (visibleH > (int)PIRANHA_HEIGHT)
        visibleH = (int)PIRANHA_HEIGHT;

    CPlayer* player = (CPlayScene::current != nullptr) ? CPlayScene::current->GetPlayer() : nullptr;
    bool lookRight = (player != nullptr && player->GetX() > x);
    bool lookUp = (player != nullptr && player->GetY() < topY + 8.0f);
    bool mouthOpen = (state == PIRANHA_STATE_AIM);

    int srcX, srcY;
    if (lookUp)
    {
        srcX = mouthOpen ? PIRANHA_UP_OPEN_X : PIRANHA_UP_CLOSE_X;
        srcY = mouthOpen ? PIRANHA_UP_OPEN_Y : PIRANHA_UP_CLOSE_Y;
    }
    else
    {
        srcX = mouthOpen ? PIRANHA_DOWN_OPEN_X : PIRANHA_DOWN_CLOSE_X;
        srcY = mouthOpen ? PIRANHA_DOWN_OPEN_Y : PIRANHA_DOWN_CLOSE_Y;
    }

    CGame::GetInstance()->DrawRegion(x, topY + visibleH / 2.0f, tex,
        srcX, srcY, (int)PIRANHA_WIDTH, visibleH, lookRight);
}

void CPiranhaPlant::OnPlayerTouch(CGameObject* player)
{
    if (knockedOut || state == PIRANHA_STATE_HIDDEN)
        return;

    CPlayer* p = dynamic_cast<CPlayer*>(player);
    if (p != nullptr)
        p->Hurt();      // Cây ăn thịt KHÔNG đạp lên đầu được, chạm là mất máu
}

void CPiranhaPlant::OnHitFromBelow(CGameObject* by)
{
    if (state == PIRANHA_STATE_HIDDEN)
        return;
    CEnemy::OnHitFromBelow(by);     // Bị quất đuôi hoặc mai rùa húc sẽ văng chết
}