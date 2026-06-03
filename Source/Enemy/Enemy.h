#pragma once
#include  "Framework\gameObject.h"
#include  <string>
#include "UI\healthBar.h"
#include "Enemy\EnemyConfig.h"

class AnimationModel;
class Shadow;
class SphereCollider;
enum class EnemyVariant;
enum class EnemyCategory;
enum class AIBehavior;


enum class EnemyState {
    IDLE,
    PATROL,
    CHASE,
    COMBAT,
    ATTACK,
    DEATH
};

class Enemy :public GameObject
{
protected:
    class AnimationModel* m_AnimationModel;
    std::string m_AnimationName;
    std::string m_AnimationNameNext;
    float m_AnimationBlend;
    EnemyState m_State;
    unsigned int m_Frame;
    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;
    class Shadow*            m_Shadow;
    class HealthBar*      m_HealthBar;

    class SphereCollider* m_BodyCollider;
    bool m_HasHitThisAttack;
	bool m_CanBeKnockbacked;
    int m_CurrentHealth;
    int m_MaxHealth;
    int m_CurrentDefense;
    int m_MaxDefense;
    int m_AttackDamage;          
    float m_MoveSpeed;      
    int m_Armor;            
    float m_AttackRange;    

    //AIBehavior
    AIBehavior m_AIBehavior;
    Vector3 m_SpawnPosition;    
    float m_GuardRadius;        
    float m_AlertRadius;        
    float m_SpawnDelay;         
    float m_SpawnTimer;         
    bool m_HasDetectedPlayer;   
    Vector3 m_WanderTarget;     
    float m_WanderTimer;       
    PatrolType m_PatrolType;
    Vector3 m_PatrolCenter;
    float m_PatrolRadius;
    Vector3 m_PatrolTarget;
    float m_PatrolTimer;
    bool m_PatrolForward;
    float m_LastAttackTime;
    float m_AttackCooldown;
    // 守门员标记
    bool m_IsGuardian;

    EnemyVariant m_EnemyVariant;
    EnemyCategory m_Category;
    bool m_IsElite;

    //smoothmove
    float m_TargetHeight;
    float m_HeightSmoothSpeed;
    bool m_EnableHeightSmoothing;
    float m_MovementSmoothSpeed;
    //stun
    bool m_IsStunned;           
    float m_StunTimer;          
    float m_StunDuration;
    //deadzone
    float m_HeightDeadZone;      
    float m_StableHeight;        
    bool m_UseHeightDeadZone;    

    //
    Vector3 m_Velocity{ 0.0f,0.0f,0.0f };
    Vector3 m_TargetRotation{ 0.0f,0.0f,0.0f };
    float m_FixedHeight;      
    bool m_UseFixedHeight;    

public:
    void Init();
    void Draw();
    void Update();
    void Release();

    virtual void TakeDamage(int damage);
    void  Heal(int amout);

    void SetMaxHealth(int maxHealth);
    void SetHealth(int health);
    void SetDamage(int damage) { m_AttackDamage = damage; }
    void SetMoveSpeed(float speed) { m_MoveSpeed = speed; }
    void SetArmor(int armor) { m_Armor = armor; }
    void SetAttackRange(float range) { m_AttackRange = range; }

    void SetAIBehavior(AIBehavior behavior) { m_AIBehavior = behavior; }
    void SetSpawnPosition(Vector3 pos) { m_SpawnPosition = pos; }
    void SetGuardRadius(float radius) { m_GuardRadius = radius; }
    void SetAlertRadius(float radius) { m_AlertRadius = radius; }
    void SetSpawnDelay(float delay) {
        m_SpawnDelay = delay;
        m_SpawnTimer = delay;
    }

    void SetIsElite(bool isElite) { m_IsElite = isElite; }
    bool IsElite() const { return m_IsElite; }

    void SetEnemyType(const std::string& type);  

    int GetHealth() const { return m_CurrentHealth; }
    int GetMaxHealth() const { return m_MaxHealth; }
    int GetDamage() const { return m_AttackDamage; }
    float GetMoveSpeed() const { return m_MoveSpeed; }
    int GetArmor() const { return m_Armor; }
    float GetAttackRange() const { return m_AttackRange; }
	bool CanBeKnockbacked() const { return m_CanBeKnockbacked; }
    AIBehavior GetAIBehavior() const { return m_AIBehavior; }
    Vector3 GetSpawnPosition() const { return m_SpawnPosition; }
    float GetGuardRadius() const { return m_GuardRadius; }
    float GetAlertRadius() const { return m_AlertRadius; }
    void SetPatrolType(PatrolType type);
    void SetPatrolCenter(const Vector3& center); 
    void SetPatrolRadius(float radius) { m_PatrolRadius = radius; }
    void ApplyStun(float duration);
    bool IsStunned() const { return m_IsStunned; }
    void SetIsGuardian(bool isGuardian) { m_IsGuardian = isGuardian; }
    bool IsGuardian() const { return m_IsGuardian; }
    void SetupEnemyCollider();
    void SetEnemyVariant(EnemyVariant variant);
    void LoadModelByVariant(EnemyVariant variant);
    EnemyVariant GetEnemyVariant() const { return m_EnemyVariant; }
    AnimationModel* GetAnimationModel() const { return m_AnimationModel; }
    void SetEnemyCategory(EnemyCategory category) { m_Category = category; }
    EnemyCategory GetEnemyCategory() const { return m_Category; }
    SphereCollider* GetBodyCollider() const { return m_BodyCollider; }
    void ActivateCollider();
    virtual bool IsAlive() const {
        return m_CurrentHealth > 0 && !m_Destroy; 
    }
protected:
    //AI 行为更新方法
    virtual void UpdateAI();
    void UpdateZoneGuardAI();
    void UpdateChasePlayerAI();
    void UpdateTerrainHeight();
    void UpdatePatrolAI();
    bool UpdateCirclePatrol();
    bool UpdateLinePatrol();
    bool UpdateRandomPatrol();
};
