// ========== FastCombatConfig.h ==========
#pragma once

namespace FastCombat {

    struct ComboAttack {
        const char* playerAnim;          // 玩家动画名
        const char* swordAnim;           // 飞剑动画类型
        float targetDuration;            // 目标时长
        float baseDuration;              // 原始动画长度
        float minSpeedMultiplier;        // 最小速度倍率
        float maxSpeedMultiplier;        // 最大速度倍率
        bool allowSpeedAdjust;           // 允许速度调整
    };

    // 基础连击配置
    static const ComboAttack BASIC_COMBOS[4] = {

      {
        "combat2",        // 玩家动画名
        "Thrust",         // 飞剑动画类型
        0.35f,            // 目标时长
        0.8f,             // 原始动画长度
        2.3f,             // 最小速度倍率
        3.5f,             // 最大速度倍率
        true              // 允许速度调整
      },

        // 第2击：上挑 (0.6s)
        {
            "combat3",
            "Uppercut",
            0.6f,
            1.3f,
            2.0f,
            3.0f,
            true
        },

        // 第3击：横扫 (0.8s)
        {
            "combat4",
            "Sweep",
            0.8f,
            3.17f,           
            1.8f,
            3.0f,
            true
        },

        // 第4击：圆斩 (1.2s)
        {
            "combat5",
            "CircleSweep",
            1.2f,
            3.17f,            
            1.5f,
            2.5f,
            true
        },

    };

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 技能配置 
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    struct Skill {
        const char* name;
        const char* keyBinding;  // 按键绑定
        const char* playerAnim;
        const char* swordAnim;
        float cooldown;          // 冷却时间
        float duration;          // 技能持续时间
        float damage;
        float knockback;
        bool hasAOE;
        float aoeRadius;
        const char* description;
    };

    static const Skill SKILLS[1] = {
       

        // 大招：万剑齐发 (F键)
        {
            "barrage_ultimate",
            "F",
            "combat6",
            "Barrage",
            20.0f,              // 20秒CD
            2.5f,               // 2500ms
            15,                 // 单次伤害(会连续打击)
            0.5f,
            true,
            8.0f,               // 8米超大范围
            "Unleash a barrage of sword strikes"
        }
    };

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 输入缓冲配置
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    static const float BUFFER_WINDOW = 0.2f;          // 200ms缓冲窗口
    static const float INPUT_THRESHOLD = 0.5f;        // 50%进度接受输入
    static const float COMBO_RESET_TIME = 1.0f;       // 1秒无操作重置连招

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 动画速度倍率
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    static const float ANIM_SPEED_COMBAT2 = 2.5f;     // combat2加速2.5倍
    static const float ANIM_SPEED_COMBAT3 = 2.0f;     // combat3加速2.0倍
    static const float ANIM_SPEED_COMBAT4 = 1.5f;     // combat4加速1.5倍
    static const float ANIM_SPEED_COMBAT5 = 1.2f;     // combat5加速1.2倍

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 平衡参数
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    static const float DASH_CANCEL_WINDOW = 0.7f;     // 70%进度后可Dash取消
    static const float SKILL_DAMAGE_MULTIPLIER = 1.5f; // 技能伤害倍率

} // namespace FastCombat