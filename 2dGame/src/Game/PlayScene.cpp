#include "PlayScene.h"
#include "Engine/Textures.h"
#include "Engine/Animations.h"
#include "Engine/Sprites.h"
#include "Engine/Game.h"
#include "Engine/Input.h"
#include "Engine/Debug.h"

#include "Game/AssetIDs.h"
#include "Game/Player.h"
#include "Game/Collider.h"
#include "Game/Coin.h"
#include "Game/QuestionBlock.h"
#include "Game/BreakableBrick.h"
#include "Game/Walker.h"
#include "Game/ShellEnemy.h"
#include "Game/GameState.h"
#include "Game/PiranhaPlant.h"
#include <algorithm>

struct FrameRectt { int l, t, w, h; int ox = 0; bool mirror = false; };

void AddStrip(int texId, int firstSpriteId, int firstFrame, int count,
	int frameW, int frameH, int aniId, int frameTime, bool loop)
{
	CTexture* tex = CTextures::GetInstance()->Get(texId);
	if (tex == NULL)
		return;
	CAnimation* ani = new CAnimation(loop);
	for (int i = 0; i < count; i++)
	{
		int cell = firstFrame + i;
		CSprites::GetInstance()->Add(firstSpriteId + cell, frameW * cell, 0, frameW, frameH, tex);
		ani->AddFrame(firstSpriteId + cell, frameTime);
	}
	CAnimations::GetInstance()->Add(aniId, ani);
}

void AddFrames(int texId, int firstSpriteId, std::initializer_list<FrameRectt> rects,
	int aniId, int frameTime, bool loop)
{
	CTexture* tex = CTextures::GetInstance()->Get(texId);
	if (tex == NULL)
		return;
	CAnimation* ani = new CAnimation(loop);
	int i = 0;
	for (const FrameRectt& r : rects)
	{
		int id = firstSpriteId + i++;
		CSprites::GetInstance()->Add(id, r.l, r.t, r.w, r.h, tex, r.ox, r.mirror);
		ani->AddFrame(id, frameTime);
	}
	CAnimations::GetInstance()->Add(aniId, ani);
}

static void AddTileAnim(int texId, int spriteBase, int aniId, std::initializer_list<int> tileIds, int frameTime, bool loop = true)
{
	CTexture* tex = CTextures::GetInstance()->Get(texId);
	if (tex == NULL)
		return;
	int cols = tex->GetWidth() / 16;

	CAnimation* ani = new CAnimation(loop);
	for (int id : tileIds)
	{
		int spriteId = spriteBase + id;
		CSprites::GetInstance()->Add(spriteId, (id % cols) * 16, (id / cols) * 16, 16, 16, tex);
		ani->AddFrame(spriteId, frameTime);
	}
	CAnimations::GetInstance()->Add(aniId, ani);
}

void LoadPlayerSmall() 
{
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_SMALL + 0, { { 1,16,16,16 } }, ID_ANI_SMALL_PLAYER_IDLE, 100, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_SMALL + 10, { { 1,16,16,16 },{ 19,16,16,16 } }, ID_ANI_SMALL_PLAYER_WALK, 120, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_SMALL + 20, { { 55,16,16,16 },{ 73,16,16,16 } }, ID_ANI_SMALL_PLAYER_RUN, 60, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_SMALL + 30, { { 37,16,16,16 } }, ID_ANI_SMALL_PLAYER_JUMP, 100, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_SMALL + 40, { { 37,16,16,16 } }, ID_ANI_SMALL_PLAYER_FALL, 100, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_SMALL + 50, { { 109,16,16,16 } }, ID_ANI_SMALL_PLAYER_SKID, 100, true);
}
void LoadPlayerBig() 
{
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_BIG + 0, { { 1,88,16,32 } }, ID_ANI_BIG_PLAYER_IDLE, 100, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_BIG + 10, { { 19,88,16,32 },{ 37,88,16,32 } }, ID_ANI_BIG_PLAYER_WALK, 120, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_BIG + 20, { { 91,88,16,32 },{ 117,88,16,32 },{ 143,88,16,32 } }, ID_ANI_BIG_PLAYER_RUN, 60, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_BIG + 30, { { 73,88,16,32 } }, ID_ANI_BIG_PLAYER_JUMP, 100, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_BIG + 40, { { 37,88,16,32 } }, ID_ANI_BIG_PLAYER_FALL, 100, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_BIG + 50, { { 195,88,16,32} }, ID_ANI_BIG_PLAYER_SKID, 100, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_BIG + 60, { { 55,88,16,32 } }, ID_ANI_BIG_PLAYER_CROUCH, 100, true);
}
void LoadPlayerTail()
{
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_TAIL + 0, { { 1,346,24,32,4 } }, ID_ANI_TAIL_PLAYER_IDLE, 100, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_TAIL + 10, { { 27,346,24,32,4 },{ 53,346,24,32,4 } }, ID_ANI_TAIL_PLAYER_WALK, 120, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_TAIL + 20, { { 183,346,24,32,4 },{ 209,346,24,32,4 },{ 235,346,24,32,4 } }, ID_ANI_TAIL_PLAYER_RUN, 60, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_TAIL + 30, { { 339,346,16,32 } }, ID_ANI_TAIL_PLAYER_SKID, 100, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_TAIL + 40, { { 105,346,24,32,4 } }, ID_ANI_TAIL_PLAYER_JUMP, 100, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_TAIL + 50, { { 131,346,24,32,4 } }, ID_ANI_TAIL_PLAYER_FALL, 100, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_TAIL + 60, { { 131,346,24,32,4 },{ 157,346,24,32,4 } }, ID_ANI_TAIL_PLAYER_GLIDE, 60, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_TAIL + 70, { { 313,346,24,32,4 } }, ID_ANI_TAIL_PLAYER_FLY, 60, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_TAIL + 80,
		{ { 375,346,24,32,4 },           
		  { 357,346,16,32 },             
		  { 375,346,24,32,4,true },      
		  { 401,346,16,32 } },          
		ID_ANI_TAIL_PLAYER_SWIPE, 70, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_TAIL + 90,
		{ { 313,346,24,32,4 },{ 287,346,24,32,4 },{ 261,346,24,32,4 },{ 287,346,24,32,4 } }, ID_ANI_TAIL_PLAYER_FLAP, 60, true);
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_TAIL + 100, { { 79,346,24,32,4 } }, ID_ANI_TAIL_PLAYER_CROUCH, 100, true);
}
void LoadPlayerAssets()
{
	LoadPlayerSmall();
	LoadPlayerBig();
	LoadPlayerTail();
	AddFrames(ID_TEX_PLAYER, ID_SPRITE_PLAYER_DEATH, { { 127,16,16,16 } }, ID_ANI_PLAYER_DIE, 100, false);
}
void CPlayScene::LoadAssets()
{
	CTextures* texs = CTextures::GetInstance();

	texs->Add(ID_TEX_PLAYER, TEX_PATH_PLAYER);
	LoadPlayerAssets();

	texs->Add(ID_TEX_ITEMS, TEX_PATH_ITEMS);
	AddFrames(ID_TEX_ITEMS, ID_SPRITE_GROW_ITEM, { { 300, 189, 16 ,16 } }, ID_ANI_GROW_ITEM, 100, true);
	AddFrames(ID_TEX_ITEMS, ID_SPRITE_FLIGHT_ITEM, { { 300, 207, 16 ,16 } }, ID_ANI_FLIGHT_ITEM, 100, true);
	AddFrames(ID_TEX_ITEMS, ID_SPRITE_1UP_ITEM, { { 318, 189, 16, 16 } }, ID_ANI_1UP_ITEM, 100, true);


	texs->Add(ID_TEX_BRICK, TEX_PATH_BRICK);
	texs->Add(ID_TEX_BBOX, TEX_PATH_BBOX);
	texs->Add(ID_TEX_STAGE_TILES, TEX_PATH_STAGE_TILES);

	AddTileAnim(ID_TEX_STAGE_TILES, ID_SPRITE_STAGE_BASE, ID_ANI_QBLOCK, { TILE_QBLOCK_1, TILE_QBLOCK_2, TILE_QBLOCK_3, TILE_QBLOCK_4 }, 120);
	AddTileAnim(ID_TEX_STAGE_TILES, ID_SPRITE_STAGE_BASE, ID_ANI_QBLOCK_EMPTY, { TILE_QBLOCK_EMPTY }, 100);
	AddTileAnim(ID_TEX_STAGE_TILES, ID_SPRITE_STAGE_BASE, ID_ANI_BRICK, { TILE_BRICK }, 100);
	AddTileAnim(ID_TEX_STAGE_TILES, ID_SPRITE_STAGE_BASE, ID_ANI_COIN, { TILE_COIN_1, TILE_COIN_2, TILE_COIN_3, TILE_COIN_2 }, 120);
	AddTileAnim(ID_TEX_STAGE_TILES, ID_SPRITE_STAGE_BASE, ID_ANI_COIN_POP, { TILE_COIN_1, TILE_COIN_2, TILE_COIN_3, TILE_COIN_2 }, 50);

	CTexture* st = texs->Get(ID_TEX_STAGE_TILES);
	if (st != NULL)
	{
		int cols = st->GetWidth() / 16;
		CSprites::GetInstance()->Add(ID_SPRITE_BRICK_PIECE,
			(TILE_BRICK % cols) * 16, (TILE_BRICK / cols) * 16, 8, 8, st);
		CAnimation* piece = new CAnimation(true);
		piece->AddFrame(ID_SPRITE_BRICK_PIECE, 100);
		CAnimations::GetInstance()->Add(ID_ANI_BRICK_PIECE, piece);
	}

	CSprites::GetInstance()->Add(ID_SPRITE_BRICK, 0, 0, 16, 16, texs->Get(ID_TEX_BRICK));

	// ===== Quái =====
	texs->Add(ID_TEX_WALKER, TEX_PATH_WALKER);
	AddStrip(ID_TEX_WALKER, ID_SPRITE_WALKER, 0, 2, 16, 16, ID_ANI_WALKER_WALK, 150, true);
	AddStrip(ID_TEX_WALKER, ID_SPRITE_WALKER, 2, 1, 16, 16, ID_ANI_WALKER_FLAT, 100, false);
	AddStrip(ID_TEX_WALKER, ID_SPRITE_WALKER, 3, 1, 16, 16, ID_ANI_WALKER_KNOCK, 100, false);

	texs->Add(ID_TEX_SHELL_WALKER, TEX_PATH_SHELL_WALKER);
	AddStrip(ID_TEX_SHELL_WALKER, ID_SPRITE_SHELL_WALKER, 0, 2, 16, 28, ID_ANI_SHELLW_WALK, 150, true);

	texs->Add(ID_TEX_SHELL, TEX_PATH_SHELL);
	AddStrip(ID_TEX_SHELL, ID_SPRITE_SHELL, 0, 1, 16, 16, ID_ANI_SHELL_IDLE, 100, false);
	AddStrip(ID_TEX_SHELL, ID_SPRITE_SHELL, 0, 2, 16, 16, ID_ANI_SHELL_WAKE, 120, true);   // nằm / ló chân xen kẽ
	AddStrip(ID_TEX_SHELL, ID_SPRITE_SHELL, 2, 3, 16, 16, ID_ANI_SHELL_SPIN, 50, true);
	AddStrip(ID_TEX_SHELL, ID_SPRITE_SHELL, 5, 1, 16, 16, ID_ANI_SHELL_KNOCK, 100, false);

	texs->Add(ID_TEX_ENEMIES, TEX_PATH_ENEMIES);
	AddFrames(ID_TEX_ITEMS, ID_SPRITE_FIREBALL, { { 568,120,8,8 },{ 582,120,8,8 } }, ID_ANI_FIREBALL, 80, true);
}

void CPlayScene::PurgeDeletedObjects()
{
	for (CGameObject*& obj : objects)
	{
		if (obj->IsDeleted())
		{
			if (obj == player)
			{
				player = nullptr;
				camera.Follow(nullptr);
			}
			delete obj;
			obj = nullptr;
		}
	}

	objects.erase(std::remove(objects.begin(), objects.end(), nullptr), objects.end());
}

void CPlayScene::Load()
{
	current = this;

	if (!assetsLoaded)
	{
		LoadAssets();
		assetsLoaded = true;
	}

	if (!map.Load(MAP_PATH_LEVEL1, ID_TEX_TILESET))
		DebugOut(L"[ERROR] Khong nap duoc map, xem cac dong [MAP] o tren\n");

	BuildColliders(map.FindLayer("Solid"), false);
	BuildColliders(map.FindLayer("SemiSolid"), true);
	SpawnObjects();

	if (player == nullptr)
	{
		DebugOut(L"[MAP] Khong co object Player, dung vi tri mac dinh\n");
		player = new CPlayer(PLAYER_START_X, PLAYER_START_Y);
		objects.push_back(player);
	}
	player->SetFallLimit(map.GetHeightPx() + 32.0f);

	CGame* game = CGame::GetInstance();
	camera.SetViewSize(game->GetBackBufferWidth(), game->GetBackBufferHeight());
	camera.SetBounds(0, 0, map.GetWidthPx(), map.GetHeightPx());
	camera.Follow(player);
	camera.SnapToTarget();
}

void CPlayScene::Update(float dt)
{
	CInput* input = CInput::GetInstance();

	if (input->IsPressed(VK_F1))
		showBBox = !showBBox;

	if (player != nullptr && player->FreezesWorld())
	{
		// Biến hình hoặc đang chết: cả màn đứng yên, chỉ player chạy
		player->Update(dt, &objects);
	}
	else
	{
		for (CGameObject* obj : objects)
		{
			obj->Update(dt, &objects);
		}
		FlushSpawned();
		PurgeDeletedObjects();
	}

	if (player != nullptr && !player->IsDying())
		camera.Update(dt);

	if (reloadPending)
	{
		reloadPending = false;
		Unload();
		Load();
		return;
	}

	CGameState* gs = CGameState::Get();
	if (player != nullptr)
		DebugOutTitle(L"lives=%d  score=%d  coins=%d  form=%d  state=%d  vx=%.3f  vy=%.3f  meter=%.2f  fly=%.0f",
			gs->lives, gs->score, gs->coins, player->GetForm(),
			player->GetState(), player->GetVx(), player->GetVy(), player->GetMeter(), player->GetFlyTimer());

}

void CPlayScene::Render()
{
	map.Render();
	for (CGameObject* obj : objects)
	{
		obj->Render();
		if (showBBox)
			obj->RenderBoundingBox();
	}
}

void CPlayScene::Unload()
{
	for (CGameObject* obj : objects)
		delete obj;
	for (CGameObject* obj : pendingFront)
		delete obj;
	for (CGameObject* obj : pendingBack)
		delete obj;
	objects.clear();
	pendingFront.clear();
	pendingBack.clear();
	player = nullptr;
	camera.Follow(nullptr);
	if (current == this)
		current = nullptr;
}

#define MAX_MERGE_TILES 16
void CPlayScene::BuildColliders(const TileLayer* layer, bool semiSolid)
{
	if (layer == nullptr)
		return;

	int tileW = map.GetTileW();
	int tileH = map.GetTileH();
	int newColliderCount = 0;
	for (int row = 0; row < map.GetHeight(); row++)
	{
		int start = -1;
		for (int col = 0; col <= map.GetWidth(); col++)
		{
			bool filled = map.GetTile(layer, col, row) != 0;
			bool full = (start != -1 && col - start >= MAX_MERGE_TILES);

			if (start != -1 && (!filled || full))
			{
				objects.push_back(new CCollider(start * tileW, row * tileH, (col - start) * tileW, tileH, semiSolid));
				newColliderCount++;
				start = -1;
			}

			if (filled && start == -1)
				start = col;
		}
	}
	DebugOut(L"BuildColliders [%S]: Them %d collider vao objects\n", layer->name.c_str(), newColliderCount);
}
void CPlayScene::SpawnObjects()
{
	for (const MapObject& o : map.GetObjects())
	{
		float cx = o.x + o.width / 2;
		float cy = o.y + o.height / 2;
		float bottom = o.y + o.height;

		if (o.type == "Player")
		{
			if (player != nullptr)
			{
				DebugOut(L"Warning: Ton tai hai class player trong scene -> 'khong tao player thu hai'\n");
				continue;
			}
			player = new CPlayer(cx, bottom - PlayerStats::FEET_OFFSET);
			objects.push_back(player);
			continue;
		}

		if (o.type == "Coin")
		{
			objects.push_back(new CCoin(cx, cy));
			continue;
		}

		if (o.type == "BlockCoin")
		{
			objects.push_back(new CQuestionBlock(cx, cy, BlockContent::Coin));
			continue;
		}

		if (o.type == "BlockPower")
		{
			objects.push_back(new CQuestionBlock(cx, cy, BlockContent::Power));
			continue;
		}

		if (o.type == "Block1Up") {
			objects.push_back(new CQuestionBlock(cx, cy, BlockContent::Extralife));
			continue;
		}

		if (o.type == "BtnBrick" || o.type == "BreakableBrick")
		{
			objects.push_back(new CBreakableBrick(cx, cy));
			continue;
		}

		if (o.type == "Walker")
		{
			CWalker* emy = new CWalker(cx, bottom - 8);
			objects.push_back(emy);
			emy->SetTurnAtEdge(o.GetBool("TurnAtEdge"));
			continue;
		}

		if (o.type == "ShellEnemy")
		{
			CShellEnemy* emy = new CShellEnemy(cx, bottom - 8);
			objects.push_back(emy);
			emy->SetTurnAtEdge(o.GetBool("TurnAtEdge"));
			continue;
		}
		
		if (o.type == "Piranha") {
			objects.push_back(new CPiranhaPlant(cx, bottom));
			continue;
		}

		DebugOut(L"[MAP] Chua ho tro Class '%S'\n", o.type.c_str());
	}
}

CPlayScene* CPlayScene::current = nullptr;

void CPlayScene::Spawn(CGameObject* obj, bool behind)
{
	if (behind)
		pendingFront.push_back(obj);
	else
		pendingBack.push_back(obj);
}

void CPlayScene::FlushSpawned()
{
	objects.insert(objects.begin(), pendingFront.begin(), pendingFront.end());
	objects.insert(objects.end(), pendingBack.begin(), pendingBack.end());
	pendingFront.clear();
	pendingBack.clear();
}

void CPlayScene::OnPlayerDied()
{
	CGameState* gs = CGameState::Get();
	gs->lives--;
	DebugOut(L"[GAME] Mat mot mang, con %d\n", gs->lives);
	if (gs->lives <= 0)
	{
		DebugOut(L"[GAME] GAME OVER, choi lai tu dau\n");   // GĐ8: chuyển sang cảnh Game Over
		gs->ResetForNewGame();
	}
	reloadPending = true;     // không Unload ngay: đang ở giữa vòng Update
}