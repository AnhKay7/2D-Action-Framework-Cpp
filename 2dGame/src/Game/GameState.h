#pragma once
#include "Game/PlayerStats.h"

// Những thứ phải SỐNG QUA lần nạp lại màn: mạng, điểm, xu.
// Player bị xoá và tạo lại mỗi lần chết, nên không giữ mấy số này được nữa.
// TẠM ở bước 19, GĐ7 mở rộng thêm (thời gian, world, thẻ cuối màn) và vẽ lên HUD.
class CGameState
{
public:
    int lives = PlayerStats::START_LIVES;
    int score = 0;
    int coins = 0;

    static CGameState* Get()
    {
        static CGameState instance;     // tạo lần đầu gọi, sống tới khi tắt game
        return &instance;
    }

    void ResetForNewGame()
    {
        lives = PlayerStats::START_LIVES;
        score = 0;
        coins = 0;
    }
};
