#include "Engine/Rendering/Renderer.h"

#include "Engine/Rendering/RenderWorld.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"

Renderer::Renderer()
{
}

Renderer::~Renderer()
{
}

void Renderer::OnEnable()
{
	if (RenderWorld* world = GetWorld())
	{
		world->AddRenderer(this);
	}
}

void Renderer::OnDisable()
{
	if (RenderWorld* world = GetWorld())
	{
		world->RemoveRenderer(this);
	}
}

RenderWorld* Renderer::GetWorld() const
{
	Scene* scene = GetGameObject()->GetScene();
	return scene != nullptr ? &scene->GetRenderWorld() : nullptr;
}
