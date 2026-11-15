#pragma once

#include "xi_table.h"

class CXI_RIBBON : public CXI_TABLE
{
  public:
    CXI_RIBBON();

    void Draw(bool selected, uint32_t deltaTime) override;
    void FrameProcess(uint32_t deltaTime) override;
    void ChangePosition(XYRECT &rect) override;
    void ScrollerChanged(float position) override;
    float GetLineStep() const override;
    void ScrollWheel(int32_t amount);

  protected:
    void LoadIni(INIFILE *ini1, const char *name1, INIFILE *ini2, const char *name2) override;
    void UpdateTableCells() override;
    void UpdateBorders() override;
    int32_t GetLineByPoint(const FXYPOINT &point) override;
    void SelectRow(int32_t row) override;
    void SelectRow(int32_t row, int32_t col) override;
    void SelectLine(int32_t line) override;
    void SetTopIndexForSelect(int32_t selection) override;
    void UpdateSelectImage() override;
    void UpdateScroller() const override;

    float BodyTop() const;
    float BodyHeight() const;
    float MaxScroll() const;
    int32_t ConfigRowHeight(size_t index) const;
    void SetScroll(float position, bool immediate);
    void RefreshVisibleRows();
    void UpdateSlotNodes();
    void UpdateRowNodes();
    void LoadRowNodes(INIFILE &ini, const char *section);
    void PublishTop();

    bool m_loading = true;
    float m_scroll = 0.f;
    float m_targetScroll = 0.f;
    float m_scrollStep = 1.f;
    int32_t m_publishedTop = 0;
    int32_t m_defaultRowHeight = 0;
    std::vector<int32_t> m_configHeights;
    std::vector<float> m_rowTops;
    std::vector<std::vector<std::string>> m_slotNames;
    struct SlotNode
    {
        std::string name;
        XYRECT original;
    };
    std::vector<SlotNode> m_slotNodes;
    struct NodeRow
    {
        int32_t height;
        std::vector<std::string> names;
        std::vector<SlotNode> nodes;
        int32_t originalTop = 0;
        bool resolved = false;
    };
    std::vector<NodeRow> m_nodeRows;
};
