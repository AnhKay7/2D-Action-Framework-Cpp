#pragma once
#include "Engine/GameObject.h"
#include "Engine/Animator.h"
#include "Game/PlayerStats.h"
#include "Engine/Debug.h"

#define PLAYER_STATE_IDLE       100
#define PLAYER_STATE_WALK       200
#define PLAYER_STATE_RUN        210     
#define PLAYER_STATE_SKID       220     
#define PLAYER_STATE_CROUCH     300
#define PLAYER_STATE_JUMP       400
#define PLAYER_STATE_FALL       500
#define PLAYER_STATE_TAIL_SWIPE 600
#define PLAYER_STATE_GLIDE      700
#define PLAYER_STATE_FLY        800
#define PLAYER_STATE_FLAP       900

#define FORM_SMALL 0
#define FORM_BIG   1
#define FORM_TAIL  2

#define KEY_JUMP        'Z'
#define KEY_RUN         'X'         
#define KEY_MOVE_LEFT   VK_LEFT
#define KEY_MOVE_RIGHT  VK_RIGHT
#define KEY_CROUCH      VK_DOWN

struct PlayerInput
{
    int  moveDir = 0;               
    bool jumpPressed = false;
    bool jumpHeld = false;
    bool runHeld = false;
    bool runPressed = false;
    bool crouchHeld = false;
};

class CPlayer : public CGameObject
{
private:
    CAnimator animator;
    PlayerInput in;
    bool inputEnabled = true;

    bool isOnGround = false;
    bool isSkidding = false;
    bool isCrouching = false;
    int form = FORM_SMALL;
    float meter = 0;                

    float coyoteTimer = 0;
    float jumpBufferTimer = 0;

    float spawnX = 0, spawnY = 0;
    float fallLimitY = 100000.0f;


    float invulnTimer = 0;      
    int   stompChain = 0;
    // ----- Bước 19: dạng, biến hình, chết -----
    int     drawForm = FORM_SMALL;          // đang VẼ hình dạng to (khác isBig trong lúc nhấp nháy biến hình)
    int     pendingForm = -1;      // đã ăn vật phẩm, chờ trên đầu đủ chỗ mới biến to
    float   transformTimer = 0;       // > 0: đang biến hình, cả màn khựng
    int     transformFrom = FORM_SMALL;
    int     transformTo = FORM_SMALL;
    bool    dying = false;
    float   deathTimer = 0;           // ms tính từ lúc chết
    bool    deathJumped = false;
    bool    deathReported = false;    // đã báo PlayScene để nạp lại màn chưa

    float   BBoxH() { return form != FORM_SMALL && !isCrouching ? PlayerStats::BIG_BBOX_H : PlayerStats::BBOX_H; }
    void    StartTransform(int toForm);
    void    UpdateTransform(float dt);                                        
    void    UpdateDying(float dt);                                            
    bool    HasHeadroom(float height, std::vector<CGameObject*>* coObjects);  
    int     GetAniId(int drawnForm);

    // ----- Bước 20: dạng đuôi -----
    float swipeTimer = 0;           // > 0: đang quẫy đuôi
    float glideTimer = 0;           // > 0: đang lượn (rơi chậm)
    float flyTimer = 0;             // > 0: còn được bay
    float flapTimer = 0;            // > 0: đang vỗ (bay lên)

    void GetTailHitBox(float& l, float& t, float& r, float& b);   // copy sẵn
    void UpdateFlight(float dt);                                    // bạn viết
    void UpdateTailSwipe(std::vector<CGameObject*>* coObjects);     // bạn viết
    bool UpdateTailState();                                         // bạn viết

    void ReadInput();
    void CheckSensors(std::vector<CGameObject*>* coObjects);
    void UpdateHorizontal(float dt);
    void UpdateVertical(float dt);
    void UpdateMeter(float dt);
    void UpdateState();

    float JumpSpeedForCurrentRun();

    void CheckTouches(std::vector<CGameObject*>* coObjects);
public:
    CPlayer(float x, float y) : CGameObject(x, y), spawnX(x), spawnY(y) { SetState(PLAYER_STATE_IDLE); }

    void Update(float dt, std::vector<CGameObject*>* coObjects) override;
    void Render() override;
    void SetState(int state) override;
    void GetBoundingBox(float& l, float& t, float& r, float& b) override;
    void OnCollisionWith(CCollisionEvent* e) override;

    bool    IsOnGround() { return isOnGround; }
    bool    IsMeterFull() { return meter >= PlayerStats::METER_MAX; }
    float   GetMeter() { return meter; }
    float   GetVx() { return vx; }
    float   GetVy() { return vy; }

    void SetFallLimit(float y) { fallLimitY = y; }

    int     IsBlock() override { return 0; }
    bool    IsBig() { return form != FORM_SMALL; }     // dạng đuôi cũng tính là to (đập gạch)
    int     GetForm() { return form; }
    float   GetFlyTimer() { return flyTimer; }
    bool    IsInvulnerable() { return invulnTimer > 0; }

    void OnStompEnemy();        
    
    void AddCoin();
    void Grow();  
    void GainTail();                    // bạn viết (PlayerTail.cpp)
    void Hurt();                        
    void Die(bool fellInPit = false);

    bool IsDying() { return dying; }
    bool FreezesWorld() { return dying || transformTimer > 0; }
};