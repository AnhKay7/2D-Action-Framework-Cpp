#pragma once
#include "Engine/GameObject.h"
#include "Engine/Animator.h"
#include "Game/PlayerStats.h"
#include "Engine/Debug.h"

#define PLAYER_STATE_IDLE   100
#define PLAYER_STATE_WALK   200
#define PLAYER_STATE_RUN    210     
#define PLAYER_STATE_SKID   220     
#define PLAYER_STATE_JUMP   400
#define PLAYER_STATE_FALL   500

#define KEY_JUMP        'Z'
#define KEY_RUN         'X'         
#define KEY_MOVE_LEFT   VK_LEFT
#define KEY_MOVE_RIGHT  VK_RIGHT

struct PlayerInput
{
    int  moveDir = 0;               
    bool jumpPressed = false;
    bool jumpHeld = false;
    bool runHeld = false;
};

class CPlayer : public CGameObject
{
private:
    CAnimator animator;
    PlayerInput in;
    bool inputEnabled = true;

    bool isOnGround = false;
    bool isSkidding = false;
    bool isBig = false;
    float meter = 0;                

    float coyoteTimer = 0;
    float jumpBufferTimer = 0;

    float spawnX = 0, spawnY = 0;
    float fallLimitY = 100000.0f;


    float invulnTimer = 0;      
    int   stompChain = 0;    
    // ----- Bước 19: dạng, biến hình, chết -----
    bool  drawBig = false;          // đang VẼ hình dạng to (khác isBig trong lúc nhấp nháy biến hình)
    bool  growPending = false;      // đã ăn vật phẩm, chờ trên đầu đủ chỗ mới biến to
    float transformTimer = 0;       // > 0: đang biến hình, cả màn khựng
    bool  transformToBig = false;
    bool  dying = false;
    float deathTimer = 0;           // ms tính từ lúc chết
    bool  deathJumped = false;
    bool  deathReported = false;    // đã báo PlayScene để nạp lại màn chưa

    float BBoxH() { return isBig ? PlayerStats::BIG_BBOX_H : PlayerStats::BBOX_H; }
    void  StartTransform(bool toBig);                                       
    void  UpdateTransform(float dt);                                        
    void  UpdateDying(float dt);                                            
    bool  HasHeadroom(float height, std::vector<CGameObject*>* coObjects);  
    int   GetAniId(bool big);                                                       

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

    bool  IsOnGround() { return isOnGround; }
    bool  IsMeterFull() { return meter >= PlayerStats::METER_MAX; }
    float GetMeter() { return meter; }
    float GetVx() { return vx; }
    float GetVy() { return vy; }

    void SetFallLimit(float y) { fallLimitY = y; }

    int  IsBlock() override { return 0; }
    bool IsBig() { return isBig; }
    bool IsInvulnerable() { return invulnTimer > 0; }

    void OnStompEnemy();        
    
    void AddCoin();
    void Grow();                      
    void Hurt();                        
    void Die(bool fellInPit = false);

    bool IsDying() { return dying; }
    bool FreezesWorld() { return dying || transformTimer > 0; }
};