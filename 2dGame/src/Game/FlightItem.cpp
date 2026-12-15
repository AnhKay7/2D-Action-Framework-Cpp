#include "FlightItem.h"
#include <cmath>
#include "Game/AssetIDs.h"
#include "Game/Player.h"
#include "Game/PlayScene.h"

// ===================== Copy sẵn =====================

CFlightItem::CFlightItem(float x, float y) : CGameObject(x, y)
{
    startY = y;
    vy = -FLIGHT_ITEM_POP_SPEED;
    nx = 1;
    SetState(FLIGHT_ITEM_STATE_RISE);
    animator.Play(ID_ANI_FLIGHT_ITEM);
    if (CPlayScene::current != nullptr)
        fallLimitY = CPlayScene::current->GetMapHeightPx() + 16.0f;
}

void CFlightItem::GetBoundingBox(float& l, float& t, float& r, float& b)
{
    l = x - 7; r = x + 7;
    t = y - 6; b = y + 6;
}

// ===================== Phần bạn viết =====================

void CFlightItem::Update(float dt, std::vector<CGameObject*>* coObjects)
{
    // TODO (bạn viết). KHÔNG gọi CCollision::Process: vật phẩm này bay xuyên mọi thứ.
    //
    // RISE: vy += FLIGHT_ITEM_POP_GRAVITY * dt;  y += vy * dt;
    //       Khi vy >= 0 (lên tới đỉnh): vy = 0, swayOriginX = x, swayTimer = 0,
    //       SetState(FLIGHT_ITEM_STATE_FALL).
    //
    // FALL: swayTimer += dt;
    //       float phase = swayTimer / FLIGHT_ITEM_SWAY_PERIOD * 2 * 3.14159265f;
    //       x = swayOriginX + FLIGHT_ITEM_SWAY * sin(phase);
    //       y += FLIGHT_ITEM_FALL_SPEED * dt;
    //       nx = cos(phase) >= 0 ? 1 : -1;      // quay mặt theo hướng đang trôi
    //
    // Cả hai: y > fallLimitY thì Delete(). Cuối hàm: animator.Update(dt).
    if (state == FLIGHT_ITEM_STATE_RISE) {
        vy += FLIGHT_ITEM_POP_GRAVITY * dt;
        y += vy * dt;
        if (vy >= 0) {
            vy = 0;
            swayOriginX = x;
            swayTimer = 0;
            SetState(FLIGHT_ITEM_STATE_FALL);
        }
    }

    if (state == FLIGHT_ITEM_STATE_FALL) {
        swayTimer += dt;
        float phase = swayTimer / FLIGHT_ITEM_SWAY_PERIOD * 2 * 3.14159265f;
        x = swayOriginX + FLIGHT_ITEM_SWAY * sin(phase);
        y += FLIGHT_ITEM_FALL_SPEED * dt;
        nx = cos(phase) >= 0 ? 1 : -1;
    }

    if (y > fallLimitY)
        Delete();

    animator.Update(dt);
}

void CFlightItem::OnPlayerTouch(CGameObject* player)
{
    // TODO (bạn viết)
    // 1. Còn nằm trong khối thì chưa cho ăn: state RISE mà y > startY - 16 thì return.
    // 2. dynamic_cast sang CPlayer*, khác nullptr thì gọi GainTail() rồi Delete().
    if (state == FLIGHT_ITEM_STATE_RISE && y > startY - 16)
        return;

    CPlayer* p = dynamic_cast<CPlayer*>(player);
    if (p != nullptr) {
        p->GainTail();
        Delete();
    }
}
