#pragma once

#include <map>
#include <string>


class AnimationModel;
enum class EnemyVariant;

class Enemy;
class Elite;
class Boss;

class EnemyModelManager {
private:
    static std::map<EnemyVariant, AnimationModel*> m_SharedModels;

    EnemyModelManager(){}

    static void LoadSoldierAnimations(AnimationModel* model);
    static void LoadEliteAnimations(AnimationModel* model);
    static void LoadBossAnimations(AnimationModel* model);

public:

    static AnimationModel* GetSharedModel(EnemyVariant variant);

    static void PreloadAllModels();


    static void CleanupAllModels();

    static bool IsModelLoaded(EnemyVariant variant);


};