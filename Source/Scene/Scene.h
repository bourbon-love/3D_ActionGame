#pragma once

#include  <list>
#include  <vector>
#include  "Framework\gameObject.h"
#include "MapFramework\meshField.h"

#define LAYER_MAX 5

class Scene
{
private:
	 std::list<GameObject*> m_GameObject[LAYER_MAX];
	 class SwordCursor* m_SwordCursor;
public:
	Scene() { m_SwordCursor = nullptr; }
	virtual void Init();
	virtual void Uninit();
	virtual void Update();
	virtual void Draw();

	class SwordCursor* GetSwordCursor() { return m_SwordCursor; }
	void InitCollisionSystem();
	/*static void AddGameObject()
	{
		T* gameObject = new T();
		gameObject->Init();
		m_GameObject.push_back(gameObject);
	}*/
	//個別コンストラクタ
	template <typename T>
	 T* AddGameObject(int Layer)
	{
		T* gameObject = new T();
		gameObject->Init();
		m_GameObject[Layer].push_back(gameObject);

		return gameObject;
	}
	template <typename T>
	 T* GetGameObject()
	{
		for (int i = 0; i < LAYER_MAX; i++) {
			for (auto gameObject : m_GameObject[i])
			{
				T* find = dynamic_cast<T*>(gameObject);

				if (find != nullptr)

					return find;
			}
		}

		return nullptr;

	}

	template <typename T>
	 std::vector<T*> GetGameObjects()
	{

		std::vector<T*> finds;
		for (int i = 0; i < LAYER_MAX; i++) {
			for (auto gameObject : m_GameObject[i])
			{
				T* find = dynamic_cast<T*>(gameObject);

				if (find != nullptr)

					finds.push_back(find);
			}
		}
		return finds;
	}
	 template <typename T>
	 void SpawnObjects(int count, float minScale, float maxScale, MeshField* meshfield)
	 {
		 for (int i = 0; i < count; i++)
		 {
			 Vector3 position;
			 position.x = (rand() / (float)RAND_MAX) * 100.0f - 50.0f;
			 position.z = (rand() / (float)RAND_MAX) * 100.0f - 50.0f;
			 position.y = meshfield->GetHeight(position);

			 float randScale = minScale + (rand() / (float)RAND_MAX) * (maxScale - minScale);
			 Vector3 scale{ randScale, randScale, 1.0f };

			 auto obj = AddGameObject<T>(1);
			 obj->SetPosition(position);
			 obj->SetScale(scale);
		 }
	 }

};