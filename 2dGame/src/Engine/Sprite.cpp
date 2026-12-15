#include "Sprite.h"
#include "Game.h"

CSprite::CSprite(int id, int left, int top, int width, int height, CTexture* tex, int offsetX, bool mirror)
{
	this->id = id;
	this->left = left;
	this->top = top;
	this->width = width;
	this->height = height;
	texture = tex;
	this->offsetX = offsetX;
	this->mirror = mirror;
}

void CSprite::Draw(float x, float y, bool flipX)
{
	bool flip = (flipX != mirror);
	float dx = flip ? -offsetX : offsetX;
    CGame::GetInstance()->DrawRegion(x + dx, y, texture, left, top, width, height, flip);
}
