#pragma once
#include "Engine/GameObject.h"
#include "Engine/Animator.h"

// ----- Vật phẩm bay (px, ms) -----
constexpr float FLIGHT_ITEM_POP_SPEED     = 0.25f;     // vọt lên khỏi khối...
constexpr float FLIGHT_ITEM_POP_GRAVITY   = 0.0008f;   // ...chậm dần, cao khoảng 40 px thì đứng lại
constexpr float FLIGHT_ITEM_FALL_SPEED    = 0.03f;     // (0.5 px/frame) rơi rất chậm
constexpr float FLIGHT_ITEM_SWAY          = 16.0f;     // px: đung đưa sang mỗi bên
constexpr float FLIGHT_ITEM_SWAY_PERIOD   = 1600.0f;   // ms cho một lần qua rồi lại

#define FLIGHT_ITEM_STATE_RISE 100      // đang vọt lên khỏi khối
#define FLIGHT_ITEM_STATE_FALL 200      // đung đưa rơi xuống

// Vật phẩm biến thành dạng đuôi. Không va chạm với gạch/đất: bay xuyên qua hết,
// rơi khỏi đáy map thì tự xoá.
class CFlightItem : public CGameObject
{
    CAnimator animator;
    float startY;               // y lúc sinh ra (đúng chỗ khối)
    float swayOriginX = 0;      // x giữa của chuyển động đung đưa
    float swayTimer = 0;        // ms tính từ lúc bắt đầu rơi
    float fallLimitY = 100000.0f;

public:
    CFlightItem(float x, float y);

    int IsBlock() override { return 0; }

    void Update(float dt, std::vector<CGameObject*>* coObjects = nullptr) override;  // bạn viết
    void Render() override { animator.Render(x, y, nx < 0); }
    void GetBoundingBox(float& l, float& t, float& r, float& b) override;
    void OnPlayerTouch(CGameObject* player) override;                                // bạn viết
};
