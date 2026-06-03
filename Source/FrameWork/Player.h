// ========== PLAYER.h（player.h） ==========
// プレイヤーキャラクター本体クラス
// 移動・ダッシュ・体力・エネルギー管理など基本的なプレイヤー機能を実装。
// 戦闘処理はPlayerCombatHandlerに委譲し、明確な責任分離を実現している。
// UI・アイテム・五行属性切替・ノックバックなど多様なゲームプレイ要素を統合管理。

#pragma once
#include "FrameWork\gameObject.h"
#include <string>
#include <functional>
#include "Sword\SwordEffectsManager.h"
#include "Collision/SphereCollider.h"

// 前向声明
enum class BulletType;
class Enemy;
class PlayerCombatHandler;
class AnimationBlendController;
enum class PlayerAnimationState;
class Camera;
class Collider;

class PLAYER : public GameObject {
private:
    // === 动画和渲染 ===
    class AnimationModel* m_AnimationModel;
    AnimationBlendController* m_BlendController;
    std::string m_AnimationName;
    std::string m_AnimationNameNext;
    float m_AnimationBlend;
    unsigned int m_Frame;

    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;

    // === 战斗处理器 ===
    PlayerCombatHandler* m_CombatHandler;
    // === UI和效果 ===
    class Audio* m_SE;
    class SphereCollider* m_PlayerBodyCollider;
    class ShadowVolume* m_Shadow;
    class PlayerHealthBar* m_HealthBar;
    class PlayerEnergyBar* m_EnergyBar;
    class ItemInventory* m_ItemInventory;
    class ElementDisplay* m_ElementDisplay;
    // === 生命值 ===
    int m_CurrentHealth;
    int m_MaxHealth;
    float m_MaxEnergy;
    float m_CurrentEnergy;
    // === 移动系统 ===
    float m_MoveSpeed;
    float m_RunSpeedMultiplier;
    bool m_MouseControlEnabled;
    float m_RotationSpeed;
    bool m_IsMoving;
    Vector3 m_LastMoveDirection;
    // === Dash系统 ===
    float m_DashDistance;
    float m_DashSpeed;
    float m_DashCooldown;
    float m_CurrentDashCooldown;
    bool m_IsDashing;
    Vector3 m_DashDirection;
    float m_DashTime;
    float m_MaxDashTime;
    Vector3 m_DashStartPosition;
    float m_LastWPressTime;
    float m_LastAPressTime;
    float m_LastSPressTime;
    float m_LastDPressTime;
    float m_DoubleClickWindow;

    // === 五行系统状态 ===
    WuXingElement m_CurrentWuXingElement;

    // === 地形平滑移动 ===
    float m_TargetHeight;
    float m_HeightSmoothSpeed;
    bool m_EnableHeightSmoothing;
    float m_HeightDeadZone;
    float m_StableHeight;
    bool m_UseHeightDeadZone;
    float m_FixedHeight;
    bool m_UseFixedHeight;

    //Konkback
    bool m_IsKnockedBack;
    Vector3 m_KnockbackVelocity;
    float m_KnockbackTimer;
    float m_KnockbackDuration;
    float m_KnockbackDecay;
    float m_KnockbackCooldown;
    float m_KnockbackCooldownTimer;


    //死亡系统
    bool m_IsDying;                    // 是否正在死亡
    float m_DeathTimer;                // 死亡计时器
    float m_DeathAnimDuration;         // 死亡动画时长
    int m_DeathAnimCurrentFrame;       // 死亡动画当前帧
    int m_DeathAnimFrameCount;         // 死亡动画总帧数
    bool m_RespawnTriggered;
public:
    //ENERGY
    static constexpr float ENERGY_COST_ATTACK = 10.0f;
    static constexpr float ENERGY_COST_SHOOT = 15.0f;
    static constexpr float ENERGY_COST_DASH = 20.0f;
    static constexpr float ENERGY_COST_ULTIMATE = 50.0f;
    static constexpr float ENERGY_REGEN_RATE = 20.0f;

private:
    // === 移动相关 ===
    void HandleMovementInput();
    void HandleDashInput();
    void HandleDoubleClickDash(Camera* camera);

    // === 碰撞和环境 ===
    bool CanMoveTo(const Vector3& position);
    void TrySlideMovement(const Vector3& attemptedMovement);
    void SetupPlayerCollider();
    void HandlePickup(class Collider* pickupCollider);
    void CheckEnvironmentalHazards();

    // === UI和系统更新 ===
    void UpdateUI();
    void UpdateMovementAnimation();
    void UpdateCombatAnimation();
    void HandleItemInput();       // 处理葫芦输入
    void UseSelectedItem();
    // === 控制方法 ===
    void HandleMouseControl();
    void HandleMouseCombat();
    void SmoothRotateToTarget(float targetRotationY);

    void FireHomingBullet();
    Enemy* FindNearestEnemy();

    class FlyingSword* GetFlyingSword() const;

    bool HasValidWeapons() const;
    // === 五行系统输入 ===
    void HandleWuXingInput();
    void SetWuXingElement(WuXingElement element);
    void TriggerWuXingBurst();

    void ApplyKnockback(Vector3 direction, float force);
    void UpdateKnockback();
    bool IsKnockedBack() const { return m_IsKnockedBack; }

public:
    // === GameObject接口 ===
    void Init();
    void Draw();
    void Update();
    void Release();

    // === 战斗状态查询(转发给CombatHandler) ===
    bool IsAnyWeaponAttacking() const;

    float GetAttackProgress() const;

    // === 生命系统 ===
    void TakeDamage(int damage);
    void Heal(int amount);
    int GetHealth() const { return m_CurrentHealth; }
    int GetMaxHealth() const { return m_MaxHealth; }

    // === Dash系统 ===
    void StartDash(Vector3 direction);
    void UpdateDash();
    bool CanDash() const;

    // === 移动系统 ===
    float GetMoveSpeed() const { return m_MoveSpeed; }
    void SetMoveSpeed(float speed) { m_MoveSpeed = speed; }
    bool CanMoveToTerrain(const Vector3& targetPos);
    bool TrySmoothClimb(const Vector3& currentPos, const Vector3& targetPos, Vector3& outPos);
    Vector3 FindBestSlideDirection(const Vector3& attemptedMovement);
    // === 控制接口 ===
    bool IsMouseControlEnabled() const { return m_MouseControlEnabled; }
    void SetMouseControl(bool enabled) { m_MouseControlEnabled = enabled; }
    void ToggleMouseControl();
    void NotifyWeaponAttackStart(float duration, const std::string& weaponType = "sword");
    void NotifyWeaponAttackEnd();
    void TriggerHitEffects(Vector3 hitPosition, const std::string& attackName);
    void FireBulletTowardsMouse(BulletType bulletType);

    // === 对外接口(供CombatHandler使用) ===
    class AnimationModel* GetAnimationModel() const { return m_AnimationModel; }
    Vector3 GetPlayerPosition() const { return m_Position; }
    Vector3 GetPlayerRotation() const { return m_Rotation; }
    Collider* GetBodyCollider() const { return m_PlayerBodyCollider; }
    Vector3 GetForward() const;
    Vector3 GetRight() const;
    AnimationBlendController* GetBlendController() const { return m_BlendController; }
    std::string CalculateMovementAnimation(const Vector3& moveDirection);
    PlayerCombatHandler* GetCombatHandler() const { return m_CombatHandler; }
    //ENERGY
    float GetCurrentEnergy() const { return m_CurrentEnergy; }
    float GetMaxEnergy() const { return m_MaxEnergy; }
    ItemInventory* GetItemInventory() const { return m_ItemInventory; }
    bool HasEnergy(float amount) const { return m_CurrentEnergy >= amount; }
    bool ConsumeEnergy(float amount);
    void RestoreEnergy(float amount);

    // 死亡相关方法
    void TriggerDeath();               // 触发死亡
    void UpdateDeath(float deltaTime); // 更新死亡逻辑
    bool IsDying() const { return m_IsDying; }
    void Respawn();                    // 重生

    // === 调试 ===
    void PrintDetailedPosition();
};
