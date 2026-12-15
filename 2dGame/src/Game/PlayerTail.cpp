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

// ===================== Phần bạn viết =====================

void CPlayer::GainTail()
{
	// TODO (bạn viết). Vật phẩm bay gọi hàm này khi player chạm vào.
	// 1. dying thì thôi.
	// 2. Đã là FORM_TAIL (hoặc pendingForm == FORM_TAIL): cộng EXTRA_GROW_POINTS
	//    vào CGameState::Get()->score, DebugOut, return.
	// 3. FORM_BIG: StartTransform(FORM_TAIL). (Bbox không đổi nên khỏi hỏi HasHeadroom.)
	// 4. FORM_SMALL: pendingForm = FORM_TAIL. Update sẽ biến khi trên đầu đủ chỗ,
	//    giống Grow ở bước 19.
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
	// TODO (bạn viết). Update gọi hàm này ngay sau UpdateVertical, nên vy ở đây
	// đã có trọng lực và cú nhảy của frame này. Hàm này chỉ SỬA vy.
	// 1. form != FORM_TAIL: flyTimer = glideTimer = flapTimer = 0, return.
	// 2. Cất cánh: in.jumpPressed && isOnGround && IsMeterFull() && flyTimer <= 0
	//      -> flyTimer = FLY_TIME, DebugOut "[PLAYER] Cat canh".
	//    (Cú nhảy thật thì UpdateVertical đã lo, ở đây chỉ bật đồng hồ bay.)
	// 3. Đang trên không mà in.jumpPressed:
	//      - flyTimer > 0 : flapTimer = FLAP_TIME   (vỗ, bay lên)
	//      - còn lại, vy > 0 (đang rơi): glideTimer = GLIDE_TIME   (lượn)
	// 4. flapTimer > 0 và vy > -FLY_RISE_SPEED: vy = -FLY_RISE_SPEED.
	//    (Điều kiện vy > -FLY_RISE_SPEED để cú vỗ không làm CHẬM một cú nhảy đang mạnh hơn.)
	//    Ngược lại glideTimer > 0 và vy > GLIDE_FALL_SPEED: vy = GLIDE_FALL_SPEED.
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
	// TODO (bạn viết). Update gọi hàm này sau CCollision::Process, TRƯỚC CheckTouches
	// (để đuôi đánh trúng quái trước khi quái kịp làm đau mình).
	// 1. form != FORM_TAIL: swipeTimer = 0, return.
	// 2. in.runPressed && swipeTimer <= 0: swipeTimer = TAIL_SWIPE_TIME.
	// 3. swipeTimer <= 0 thì return.
	// 4. GetTailHitBox(l, t, r, b). Duyệt coObjects, bỏ qua chính mình và đã xoá.
	//    Chồng lên hitbox (CCollision::Overlap) thì:
	//      - là quái còn sống (dynamic_cast<CEnemy*> khác nullptr && IsAlive()):
	//        cộng TAIL_KILL_POINTS vào score.
	//      - gọi obj->OnHitFromBelow(this).
	//    Dùng lại OnHitFromBelow nên không phải sửa quái hay khối: quái bị hất văng
	//    (ra phía xa player), khối "?" nhả đồ, gạch vỡ (dạng đuôi tính là to).
	//    Mỗi thứ chỉ trúng một lần vì sau cú đầu nó đã đổi trạng thái (văng, rỗng, xoá).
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
	// TODO (bạn viết). UpdateState gọi hàm này đầu tiên. Trả về true nếu đã SetState.
	// 1. form != FORM_TAIL: return false.
	// 2. swipeTimer > 0: SetState(PLAYER_STATE_TAIL_SWIPE), return true.
	// 3. Đang trên không (!isOnGround || vy < 0):
	//      - flyTimer > 0 : SetState(PLAYER_STATE_FLY), return true.
	//      - glideTimer > 0: SetState(PLAYER_STATE_GLIDE), return true.
	// 4. return false (để UpdateState chọn IDLE/WALK/... như cũ).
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
