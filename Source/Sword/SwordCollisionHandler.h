// ========== SwordCollisionHandler.h ==========
// 飛剣衝突判定システム
// 飛剣の攻撃判定ボックスの生成・更新・無効化を管理する。
// 敵との衝突検出とダメージ処理を実行し、重複ダメージを防止する。
// 攻撃タイプに応じて判定サイズを動的に調整し、ヒットエフェクトを発生させる。
#pragma once
#include "FrameWork\vector3.h"
#include "Collision\Collider.h"
#include <string>
#include <vector>
// 前向声明
class FlyingSword;
class BoxCollider;
class GameObject;
struct CollisionData;


class SwordCollisionHandler {
public:
    SwordCollisionHandler(FlyingSword* sword);
    ~SwordCollisionHandler();

    // === 主要更新接口 ===
    void Update(float deltaTime);

    // === 碰撞体管理 ===
    void SetupSwordCollider();
    void UpdateSwordCollider();
    void ActivateColliderForAttack(const std::string& attackType, int damage);
    void DeactivateCollider();

    // === 伤害系统 ===
    void ResetDamageHistory();
    bool HasAlreadyDamaged(GameObject* target) const;
    void AddToDamageHistory(GameObject* target);

    // === 配置接口 ===
    void SetColliderDamageMultiplier(float multiplier) { m_ColliderDamageMultiplier = multiplier; }
    void SetDamageResetInterval(float interval) { m_DamageResetInterval = interval; }

    // === 状态查询 ===
    bool IsColliderActive() const { return m_IsColliderActive; }
    std::string GetCurrentAttackType() const { return m_CurrentAttackType; }
    int GetCurrentAttackDamage() const { return m_CurrentAttackDamage; }
    void SafeCleanupCollider();
private:
    // === 核心引用 ===
    FlyingSword* m_Sword;

    // === 碰撞体系统 ===
    BoxCollider* m_SwordCollider;
    Vector3 m_ColliderBaseSize;
    Vector3 m_ColliderOffset;

    // === 攻击状态管理 ===
    bool m_IsColliderActive;
    float m_ColliderDamageMultiplier;
    std::string m_CurrentAttackType;
    int m_CurrentAttackDamage;

    // === 防重复伤害系统 ===
    std::vector<GameObject*> m_DamagedTargets;
    float m_DamageResetTimer;
    float m_DamageResetInterval;

private:
    // === 碰撞体计算方法 ===
    Vector3 CalculateColliderOffset() const;
    Vector3 GetColliderSizeForAttack(const std::string& attackType) const;

    // === 碰撞处理方法 ===
    void OnSwordCollision(const CollisionData& data);
    void ProcessEnemyHit(class Enemy* enemy);
    void TriggerHitEffects(const Vector3& hitPosition);

    // === 静态回调函数 ===
    static void StaticOnTriggerEnter(void* userData, const CollisionData& data);
};