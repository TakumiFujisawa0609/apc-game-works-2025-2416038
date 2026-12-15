#include "Engine/Rendering/PostEffect.h"

#include "Engine/Rendering/Graphics.h"
#include "Engine/Rendering/RenderPipeline.h"

PostEffect::PostEffect()
{
}

PostEffect::~PostEffect()
{
}

void PostEffect::Blit(int source, int destination)
{
	Graphics::Blit(source, destination);
}

void PostEffect::Blit(int source, int destination, const Material& material)
{
	Graphics::Blit(source, destination, material);
}

void PostEffect::GetScreenSize(int& outWidth, int& outHeight)
{
	outWidth = RenderPipeline::GetWidth();
	outHeight = RenderPipeline::GetHeight();
}
