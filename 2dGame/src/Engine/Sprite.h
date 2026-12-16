#pragma once
#include "Texture.h"

class CSprite
{
private:
    int id;
    int left, top, width, height;
    CTexture* texture;
    int offsetX;
    bool mirror;
public:
    CSprite(int id, int left, int top, int width, int height, CTexture* tex, int offsetX = 0, bool mirror = false);
    void Draw(float x, float y, bool flipX = false);
};