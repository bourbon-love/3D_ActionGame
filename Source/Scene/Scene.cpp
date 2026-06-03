// scene.cpp
#include "FrameWork\main.h"
#include "FrameWork\manager.h"
#include "FrameWork\renderer.h"
#include "FrameWork\camera.h"
#include "Scene\scene.h"
#include "Collision\ColliderManager.h"      
#include "Collision\ColliderLineRenderer.h"   
#include "Collision\Collider.h"            
#include "Sword\SwordCursor.h"

void Scene::Init() {
    printf("\n========== Scene::Init() START ==========\n");

    m_SwordCursor = new SwordCursor();
    m_SwordCursor->Init();

    printf("========== Scene::Init() END ==========\n\n");
}

void Scene::Uninit() {
    printf("\n===== Scene::Uninit() START =====\n");

    if (m_SwordCursor) {
        m_SwordCursor->Release();
        delete m_SwordCursor;
        m_SwordCursor = nullptr;
    }

    // 清理GameObject列表
    try {
        for (int i = LAYER_MAX - 1; i >= 0; i--) {
            if (m_GameObject[i].empty()) {
                continue;
            }

            printf("Releasing Layer %d (%zu objects)...\n", i, m_GameObject[i].size());

            std::vector<GameObject*> tempList;
            tempList.reserve(m_GameObject[i].size());

            for (auto obj : m_GameObject[i]) {
                if (obj) {
                    tempList.push_back(obj);
                }
            }

            m_GameObject[i].clear();

            for (auto obj : tempList) {
                obj->Release();
                delete obj;
            }

            tempList.clear();
        }

        printf("===== Scene::Uninit() COMPLETE =====\n\n");
    }
    catch (const std::exception& e) {
        printf(" Scene::Uninit() Exception: %s\n", e.what());
    }
    catch (...) {
        printf(" Scene::Uninit() Unknown exception\n");
    }
}

void Scene::Update()
{
    if (m_SwordCursor) {
        m_SwordCursor->Update();
    }

    // 更新所有GameObject
    for (int i = 0; i < LAYER_MAX; i++) {
        for (auto gameObject : m_GameObject[i]) {
            gameObject->Update();
        }
    }

    // 清理标记为销毁的对象
    for (int i = 0; i < LAYER_MAX; i++) {
        auto it = m_GameObject[i].begin();
        while (it != m_GameObject[i].end()) {
            GameObject* obj = *it;

            if (obj->GetDestroy()) {
                // 1. 先从列表移除(避免迭代器失效)
                it = m_GameObject[i].erase(it);
                obj->Release();
                delete obj;
            }
            else {
                ++it;
            }
        }
    }
}

void Scene::Draw() {

    // Z-sort
    Camera* camera = GetGameObject<Camera>();
    if (camera != nullptr) {
        Vector3 cameraPosition = camera->GetPosition();
        Vector3 cameraForward = camera->GetForward();
        m_GameObject[1].sort([&](GameObject* object1, GameObject* object2)
            {
                return object1->GetZDistance(cameraPosition, cameraForward)
                > object2->GetZDistance(cameraPosition, cameraForward);
            }
        );
    }

    // 绘制所有GameObject（Layer 0-4）
    for (int i = 0; i < LAYER_MAX; i++) {
        for (auto gameObject : m_GameObject[i]) {
            gameObject->Draw();
        }
    }

    if (m_SwordCursor) {
        m_SwordCursor->Draw();
    }
}

void Scene::InitCollisionSystem()
{
    ColliderManager* colliderManager = AddGameObject<ColliderManager>(0);
    SimpleLineRenderer* lineRenderer = AddGameObject<SimpleLineRenderer>(4);
    if (lineRenderer) {
        Collider::SetLineRenderer(lineRenderer);
    }
    Collider::SetDebugDraw(false);
}