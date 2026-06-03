// ========== ItemInventory.h ==========
#pragma once
#include "FrameWork\gameObject.h"
#include <array>

class ItemSlot;

class ItemInventory : public GameObject
{
public:
    void Init() override;
    void Draw() override;
    void Update() override;
    void Release() override;

    // 选择物品（1-4对应上下左右）
    void SelectSlot(int index);

    bool UseSelectedItem();

    // 获取当前选中的槽位
    int GetSelectedSlot() const { return m_SelectedSlot; }

    int GetSlotCount(int index) const;
private:
    std::array<ItemSlot*, 4> m_Slots;  // 4个物品槽
    int m_SelectedSlot;  // 当前选中的槽位（0-3）

    // 布局配置
    static constexpr float BASE_X = 150.0f;      // 左边距
    static constexpr float BASE_Y_OFFSET = 180.0f;  // 距底部距离
    static constexpr float SLOT_SIZE = 70.0f;   // 槽位大小
    static constexpr float SLOT_SPACING = 1.0f;  // 槽位间距
};