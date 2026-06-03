// ========== ItemInventory.cpp ==========
#include "ItemInventory.h"
#include "ItemSlot.h"
#include "FrameWork\main.h"
#include "FrameWork\manager.h"
#include "Scene\scene.h"

void ItemInventory::Init() {
    m_SelectedSlot = 0;

    for (int i = 0; i < 4; i++) {
        m_Slots[i] = Manager::GetScene()->AddGameObject<ItemSlot>(4);
        m_Slots[i]->SetSize(SLOT_SIZE);
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    //  完美十字布局 - 最终正确版本
    //
    //        [上]
    //         │
    //    [左]─●─[右]
    //         │
    //        [下]
    //
    // 所有槽位距离中心点的距离都是 SLOT_SPACING
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

    float centerX = BASE_X;
    float centerY = SCREEN_HEIGHT - BASE_Y_OFFSET;
    float halfSlot = SLOT_SIZE / 2.0f;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 槽位0：上（红色葫芦）
    // 位置：中心上方，水平居中
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    m_Slots[0]->SetItemColor(ItemColor::RED);
    m_Slots[0]->SetScreenPosition(
        centerX - halfSlot,                     // 水平居中
        centerY - halfSlot - SLOT_SPACING - SLOT_SIZE  // 中心上方
    );
    m_Slots[0]->SetSelected(true);
    m_Slots[0]->SetCount(5);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 槽位1：右（蓝色葫芦）
    // 位置：中心右侧，垂直居中
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    m_Slots[1]->SetItemColor(ItemColor::BLUE);
    m_Slots[1]->SetScreenPosition(
        centerX + halfSlot + SLOT_SPACING,      // 中心右侧
        centerY - halfSlot                      // 垂直居中
    );
    m_Slots[1]->SetCount(3);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 槽位2：下（绿色葫芦）
    // 位置：中心下方，水平居中
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    m_Slots[2]->SetItemColor(ItemColor::GREEN);
    m_Slots[2]->SetScreenPosition(
        centerX - halfSlot,                     // 水平居中
        centerY + halfSlot + SLOT_SPACING       // 中心下方
    );
    m_Slots[2]->SetCount(2);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 槽位3：左（黄色葫芦）
    // 位置：中心左侧，垂直居中
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    m_Slots[3]->SetItemColor(ItemColor::YELLOW);
    m_Slots[3]->SetScreenPosition(
        centerX - halfSlot - SLOT_SPACING - SLOT_SIZE+15.0f,  // 中心左侧
        centerY - halfSlot  +3.0f                            // 垂直居中
    );
    m_Slots[3]->SetCount(1);

}

void ItemInventory::Draw() {
    // ItemSlot会自己绘制，这里不需要做什么
}

void ItemInventory::Update() {
    // 处理物品栏输入（可以在Player中调用）
}

void ItemInventory::Release() {
    // ItemSlot会由Scene自动释放
}

void ItemInventory::SelectSlot(int index) {
    if (index < 0 || index >= 4) return;

    if (m_SelectedSlot >= 0 && m_SelectedSlot < 4) {
        m_Slots[m_SelectedSlot]->SetSelected(false);
    }

    // 选中新的
    m_SelectedSlot = index;
    m_Slots[m_SelectedSlot]->SetSelected(true);

}

bool ItemInventory::UseSelectedItem() {
    if (m_SelectedSlot < 0 || m_SelectedSlot >= 4) return false;

    ItemSlot* slot = m_Slots[m_SelectedSlot];
    int currentCount = slot->GetCount();

    if (currentCount > 0) {
        slot->SetCount(currentCount - 1);
        return true;  
    }
    else {
        return false;
    }
}

int ItemInventory::GetSlotCount(int index) const {
    if (index < 0 || index >= 4) return 0;
    return m_Slots[index]->GetCount();
}
