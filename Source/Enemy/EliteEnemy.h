#pragma once
#include "Enemy.h"

enum class EnemyVariant;

class Elite : public Enemy
{
private:
  
    bool m_IsEnraged;  
    float m_AttackCooldown;
    float m_JumpAttackCooldown;
    float m_LastAttackTime;

    EnemyVariant m_EliteVariant;

    

public:
    void Init() override;
    void Draw() override;
    void Update() override;
    void Release();


    void SetupEliteCollider();
    void SetEliteVariant(EnemyVariant variant);
    void CheckEnrageState();
protected:
    void UpdateAI() override;
};