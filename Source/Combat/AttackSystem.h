// ========== AttackSystem.h ==========
// 汎用攻撃判定生成システム
// ボックス・球体・扇形など様々な形状の攻撃判定コライダーを動的に生成する。
// 時限式コライダーとして管理し、指定時間経過後に自動的に削除する。
// ダメージコールバックを通じて攻撃ヒット時の処理を外部に委譲する。
#pragma once
#include "FrameWork\gameObject.h"
#include "Collision\Collider.h"
#include <vector>
#include <string>
#include <functional>

struct TimedCollider {
    Collider* collider;
    float lifetime;
    float currentAge;

    TimedCollider(Collider* c, float life)
        : collider(c), lifetime(life), currentAge(0.0f) {
    }
};

class AttackSystem : public GameObject {
public:
    // 攻击配置结构
    struct AttackConfig {
        std::string name;
        ColliderType colliderType;
        Vector3 size;
        float radius;
        float angle;
        int damage;
        float duration;
        Vector3 offset;

        AttackConfig(const std::string& n = "", ColliderType type = ColliderType::BOX)
            : name(n), colliderType(type), size(1, 1, 1), radius(1.0f), angle(0.0f),
            damage(25), duration(0.1f), offset(0, 0, 0) {
        }
    };

private:
    std::vector<TimedCollider> m_TimedColliders;

    std::function<void(class GameObject*, int, const std::string&)> m_DamageCallback;

public:
    void Init() override;
    void Update() override;
    void Draw() override {}
    void Release() override;

    void TriggerAttack(const AttackConfig& config, Vector3 position, Vector3 direction);
    void SetDamageCallback(std::function<void(GameObject*, int, const std::string&)> callback) {
        m_DamageCallback = callback;
    }

private:
    void CreateBoxAttack(const AttackConfig& config, Vector3 position, Vector3 direction);
    void CreateSphereAttack(const AttackConfig& config, Vector3 position, Vector3 direction);
    void CreateArcAttack(const AttackConfig& config, Vector3 position, Vector3 direction);

    std::function<void(const CollisionData&)> CreateCollisionCallback(const AttackConfig& config);
};