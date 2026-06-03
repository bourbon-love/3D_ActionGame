#include "EnemyModelManager.h"
#include "Animation\animationModel.h"
#include <chrono>
#include "MapFramework\AreaConfig.h"
#include "Enemy\EnemyConfig.h"

std::map<EnemyVariant, AnimationModel*> EnemyModelManager::m_SharedModels;

AnimationModel* EnemyModelManager::GetSharedModel(EnemyVariant variant)
{
	//find if there is alread have a model
	auto it = m_SharedModels.find(variant);
	if (it != m_SharedModels.end()) {
		printf("get model from buffer,model:%d\n", (int)variant);
		return it->second;
	}
	printf("firstTime Load model:%d\n", (int)variant);

	auto start = std::chrono::high_resolution_clock::now();

	AnimationModel* model = new AnimationModel();

	model->EnableGPUAnimation(true);

    // 根据变种加载对应的模型文件
    switch (variant) {
    case EnemyVariant::SOLDIER_A:
        model->Load("asset\\model\\Enemy\\enemy.fbx");
        LoadSoldierAnimations(model);
        break;

    case EnemyVariant::SOLDIER_B:
        model->Load("asset\\model\\Enemy\\enemy2.fbx");
        LoadSoldierAnimations(model);
        break;

    case EnemyVariant::SOLDIER_C:
        model->Load("asset\\model\\Enemy\\enemy3.fbx");
        LoadSoldierAnimations(model);
        break;

    case EnemyVariant::ELITE_MUTANT:
        model->Load("asset\\model\\Enemy\\Elite\\Mutant.fbx");
        LoadEliteAnimations(model);
        break;

    case EnemyVariant::ELITE_ASSASSIN:
        model->Load("asset\\model\\Enemy\\Elite\\elite2.fbx");
        LoadEliteAnimations(model);
        break;

    case EnemyVariant::BOSS_TITAN:
        model->Load("asset\\model\\Enemy\\Boss\\boss.fbx");
        LoadBossAnimations(model);
        break;

    default:
        printf("warring: undefinedEnemytype： %d，use defaultModel\n", (int)variant);
        model->Load("asset\\model\\Enemy\\enemy.fbx");
        LoadSoldierAnimations(model);
        break;
    }

    m_SharedModels[variant] = model;
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    printf("modelloaded，variant: %d，timecost: %lld ms\n", (int)variant, duration.count());

    return model;
}
void EnemyModelManager::PreloadAllModels() {
    printf("=== PreloadAllModels ===\n");

    auto totalStart = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < (int)EnemyVariant::COUNT; i++) {
        EnemyVariant variant = (EnemyVariant)i;
        GetSharedModel(variant);  
    }

    auto totalEnd = std::chrono::high_resolution_clock::now();
    auto totalDuration = std::chrono::duration_cast<std::chrono::milliseconds>(totalEnd - totalStart);

    printf("=== PreloadAllModels，total %d model，durationTime: %lld ms ===\n",
        (int)m_SharedModels.size(), totalDuration.count());
}

void EnemyModelManager::CleanupAllModels() {
    printf("=== CleanupAllModels ===\n");

    for (auto& pair : m_SharedModels) {
        AnimationModel* model = pair.second;
        if (model) {
            model->Uninit();
            delete model;
        }
    }

    m_SharedModels.clear();
    printf("=== CleanupAllModels finished ===\n");
}

bool EnemyModelManager::IsModelLoaded(EnemyVariant variant) {
    return m_SharedModels.find(variant) != m_SharedModels.end();
}

void EnemyModelManager::LoadSoldierAnimations(AnimationModel* model) {
    if (!model) return;

    model->LoadAnimation("asset\\model\\Enemy\\Boss\\ManWalking.fbx", "ManWalking");
    model->LoadAnimation("asset\\model\\Enemy\\Elite\\Punch.fbx", "Punch");
    model->LoadAnimation("asset\\model\\Bot_Idle.fbx", "Idle");

    printf("LoadSoldierAnimations\n");
}

void EnemyModelManager::LoadEliteAnimations(AnimationModel* model) {
    if (!model) return;

    model->LoadAnimation("asset\\model\\Enemy\\Boss\\ManWalking.fbx", "ManWalking");
    model->LoadAnimation("asset\\model\\Enemy\\Elite\\Punch.fbx", "Punch");
    model->LoadAnimation("asset\\model\\Bot_Idle.fbx", "Idle");

    model->LoadAnimation("asset\\model\\Enemy\\Elite\\JumpAttack.fbx", "JumpAttack");
    model->LoadAnimation("asset\\model\\Enemy\\Elite\\Swiping.fbx", "Swiping");

    printf("LoadEliteAnimations\n");
}

void EnemyModelManager::LoadBossAnimations(AnimationModel* model) {
    if (!model) return;

    model->LoadAnimation("asset\\model\\Enemy\\Boss\\ManWalking.fbx", "ManWalking");
    model->LoadAnimation("asset\\model\\Enemy\\Boss\\BossIdle.fbx", "Idle");
    model->LoadAnimation("asset\\model\\Enemy\\Boss\\Death.fbx", "Death");

    model->LoadAnimation("asset\\model\\Enemy\\Boss\\Attack1.fbx", "Attack1");//普通攻击
    model->LoadAnimation("asset\\model\\Enemy\\Boss\\Attack3.fbx", "Attack3");//砸地
    model->LoadAnimation("asset\\model\\Enemy\\Boss\\AttackKick.fbx", "AttackKick");
    model->LoadAnimation("asset\\model\\Enemy\\Elite\\Punch.fbx", "Punch");//快速一击
    model->LoadAnimation("asset\\model\\Enemy\\Elite\\Swiping.fbx", "Swiping");//重击
    //model->LoadAnimation("asset\\model\\Enemy\\Elite\\JumpAttack.fbx", "JumpAttack");
    model->LoadAnimation("asset\\model\\Enemy\\Boss\\Jump001.fbx", "JumpAttack");

    printf("LoadBossAnimations\n");
}