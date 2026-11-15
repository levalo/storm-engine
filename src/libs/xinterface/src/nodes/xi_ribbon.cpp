#include "xi_ribbon.h"

#include "../xi_clip.h"
#include "xi_scroller.h"
#include "xi_util.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

CXI_RIBBON::CXI_RIBBON()
{
    m_nNodeType = NODETYPE_RIBBON;
    m_nSelectIndex = -1;
    m_nSelectColIndex = -1;
    m_nLineQuantity = 0;
    m_nRowQuantity = 1;
    m_nColQuantity = 1;
}

void CXI_RIBBON::LoadIni(INIFILE *ini1, const char *name1, INIFILE *ini2, const char *name2)
{
    m_loading = true;
    CXI_TABLE::LoadIni(ini1, name1, ini2, name2);
    m_configHeights = m_anRowsHeights;
    m_defaultRowHeight = m_bVariableLineHeight ? m_nNormalLineHeight : 0;
    if (m_configHeights.empty() || m_configHeights.front() < 0 ||
        std::any_of(std::next(m_configHeights.begin()), m_configHeights.end(), [](int height) { return height <= 0; }) ||
        (m_configHeights.front() == 0 && m_configHeights.size() == 1 && m_defaultRowHeight <= 0))
        throw std::runtime_error("Ribbon body rows must have positive heights");
    m_scrollStep = std::max(GetIniFloat(ini1, name1, ini2, name2, "stepscroll", 1.f), 0.f);
    m_bVariableLineHeight = true;
    m_nNormalLineHeight = m_configHeights.front();

    char names[1024];
    if (ini1 && ini1->ReadString(name1, "slotnodes", names, sizeof(names), ""))
    {
        do
        {
            std::vector<std::string> slot;
            CXI_UTILS::StringFillStringArray(names, slot);
            m_slotNames.push_back(std::move(slot));
        } while (ini1->ReadStringNext(name1, "slotnodes", names, sizeof(names)));
    }
    if (ini1)
        LoadRowNodes(*ini1, name1);
    m_loading = false;
    UpdateTableCells();
}

void CXI_RIBBON::LoadRowNodes(INIFILE &ini, const char *section)
{
    char value[4096];
    if (!ini.ReadString(section, "rownodes", value, sizeof(value), ""))
        return;
    do
    {
        std::vector<std::string> tokens;
        CXI_UTILS::StringFillStringArray(value, tokens);
        if (tokens.empty() || tokens.front().empty() || tokens.front().front() != '#')
            throw std::runtime_error("Ribbon rownodes must start with #height");
        size_t end = 0;
        const auto height = std::stoi(tokens.front().substr(1), &end);
        if (height <= 0 || end != tokens.front().size() - 1)
            throw std::runtime_error("Ribbon rownodes must have a positive integer height");
        NodeRow row;
        row.height = height;
        row.names.assign(std::next(tokens.begin()), tokens.end());
        for (const auto &name : row.names)
        {
            for (const auto &previous : m_nodeRows)
                if (std::find(previous.names.begin(), previous.names.end(), name) != previous.names.end())
                    throw std::runtime_error("Ribbon rownodes contains duplicate node: " + name);
            if (std::count(row.names.begin(), row.names.end(), name) != 1)
                throw std::runtime_error("Ribbon rownodes contains duplicate node: " + name);
        }
        m_nodeRows.push_back(std::move(row));
    } while (ini.ReadStringNext(section, "rownodes", value, sizeof(value)));
    if (!m_slotNames.empty())
        throw std::runtime_error("Ribbon cannot combine rownodes and slotnodes");
}

float CXI_RIBBON::BodyTop() const
{
    return static_cast<float>(m_rect.top + (m_pHeader ? m_pHeader->GetLineHeight() : 0));
}

void CXI_RIBBON::UpdateBorders()
{
    const auto lineHeight = m_nHLineHeight;
    m_nHLineHeight = 0;
    CXI_TABLE::UpdateBorders();
    m_nHLineHeight = lineHeight;
}

float CXI_RIBBON::BodyHeight() const
{
    return std::max(0.f, m_rect.bottom - BodyTop() - m_nBorderWidth);
}

float CXI_RIBBON::MaxScroll() const
{
    return m_rowTops.empty() ? 0.f : std::max(0.f, m_rowTops.back() - BodyHeight());
}

int32_t CXI_RIBBON::ConfigRowHeight(size_t index) const
{
    const auto height = m_configHeights[std::min(index, m_configHeights.size() - 1)];
    if (height > 0)
        return height;
    return m_configHeights.size() > 1 ? m_configHeights[1] : m_defaultRowHeight;
}

void CXI_RIBBON::UpdateTableCells()
{
    if (m_loading)
        return;
    auto *root = core.Entity_GetAttributeClass(g_idInterface, m_nodeName);
    const int requestedTop = root ? static_cast<int32_t>(root->GetAttributeAsDword("top", 0)) : 0;
    const int requestedSelection =
        root ? static_cast<int32_t>(root->GetAttributeAsDword("select", std::max(1, m_nSelectIndex + 1))) - 1 : -1;

    if (auto *header = root && m_nodeRows.empty() ? root->GetAttributeClass("hr") : nullptr)
    {
        if (!m_pHeader)
            m_pHeader = new XI_TableLineDescribe(this);
        m_nNormalLineHeight = m_configHeights.front();
        m_pHeader->SetData(0, header, true);
    }
    else
    {
        STORM_DELETE(m_pHeader);
    }

    m_rowTops.assign(1, 0.f);
    m_nLineQuantity = 0;
    if (!m_nodeRows.empty())
    {
        for (const auto &row : m_nodeRows)
            m_rowTops.push_back(m_rowTops.back() + row.height);
        m_nLineQuantity = static_cast<int32_t>(m_nodeRows.size());
    }
    else if (root)
    {
        for (;;)
        {
            const auto rowName = "tr" + std::to_string(m_nLineQuantity + 1);
            auto *row = root->GetAttributeClass(rowName.c_str());
            if (!row)
                break;
            const auto index = static_cast<size_t>(m_nLineQuantity + (m_pHeader ? 1 : 0));
            const auto defaultHeight = m_defaultRowHeight > 0 ? m_defaultRowHeight : ConfigRowHeight(index);
            const int height = static_cast<int32_t>(row->GetAttributeAsDword("height", defaultHeight));
            if (height <= 0)
                throw std::runtime_error("Ribbon data row must have a positive height");
            m_rowTops.push_back(m_rowTops.back() + height);
            m_nLineQuantity++;
        }
    }
    if (requestedTop != m_nTopIndex)
    {
        const auto top = std::clamp(requestedTop, 0, m_nLineQuantity);
        m_scroll = m_targetScroll = m_rowTops[top];
    }
    m_scroll = std::clamp(m_scroll, 0.f, MaxScroll());
    m_targetScroll = std::clamp(m_targetScroll, 0.f, MaxScroll());
    m_nSelectIndex = m_nodeRows.empty() ? std::clamp(requestedSelection, -1, m_nLineQuantity - 1) : -1;
    RefreshVisibleRows();
    UpdateSelectImage();
    UpdateScroller();
    UpdateRowNodes();
}

void CXI_RIBBON::RefreshVisibleRows()
{
    auto *root = core.Entity_GetAttributeClass(g_idInterface, m_nodeName);
    m_nTopIndex = m_nLineQuantity == 0 ? 0 :
        static_cast<int32_t>(std::upper_bound(m_rowTops.begin(), m_rowTops.end(), m_scroll) - m_rowTops.begin()) - 1;
    if (!m_nodeRows.empty())
    {
        for (auto *line : m_aLine)
            delete line;
        m_aLine.clear();
        if (root)
            root->SetAttributeUseDword("top", m_nTopIndex);
        return;
    }
    size_t visible = 0;
    for (int row = m_nTopIndex; row < m_nLineQuantity &&
         m_rowTops[row] - m_scroll < BodyHeight(); row++, visible++)
    {
        if (visible == m_aLine.size())
            m_aLine.push_back(new XI_TableLineDescribe(this));
        m_nNormalLineHeight = static_cast<int32_t>(m_rowTops[row + 1] - m_rowTops[row]);
        const auto name = "tr" + std::to_string(row + 1);
        m_aLine[visible]->SetData(0, root ? root->GetAttributeClass(name.c_str()) : nullptr, false);
    }
    while (m_aLine.size() > visible)
    {
        delete m_aLine.back();
        m_aLine.pop_back();
    }
    if (root)
        root->SetAttributeUseDword("top", m_nTopIndex);
}

void CXI_RIBBON::SetScroll(float position, bool immediate)
{
    m_targetScroll = std::clamp(position, 0.f, MaxScroll());
    if (!immediate || m_scroll == m_targetScroll)
        return;
    m_scroll = m_targetScroll;
    const auto first = std::upper_bound(m_rowTops.begin(), m_rowTops.end(), m_scroll);
    const int top = m_nLineQuantity == 0 ? 0 : static_cast<int>(first - m_rowTops.begin()) - 1;
    const auto last = std::lower_bound(m_rowTops.begin(), m_rowTops.end(), m_scroll + BodyHeight());
    const int end = std::min(static_cast<int>(last - m_rowTops.begin()), m_nLineQuantity);
    if (top != m_nTopIndex || end - top != static_cast<int>(m_aLine.size()))
        RefreshVisibleRows();
    UpdateSelectImage();
    UpdateScroller();
    UpdateSlotNodes();
    UpdateRowNodes();
}

void CXI_RIBBON::PublishTop()
{
    if (m_publishedTop == m_nTopIndex)
        return;
    m_publishedTop = m_nTopIndex;
    core.Event("RibbonTopChange", "sl", m_nodeName, m_nTopIndex);
}

void CXI_RIBBON::FrameProcess(uint32_t deltaTime)
{
    CINODE::FrameProcess(deltaTime);
    if (!m_bUse || m_loading)
        return;
    if (m_scroll != m_targetScroll)
    {
        const float fraction = 1.f - std::exp(-static_cast<float>(deltaTime) / 60.f);
        float position = m_scroll + (m_targetScroll - m_scroll) * fraction;
        if (std::abs(position - m_targetScroll) < .1f)
            position = m_targetScroll;
        const float target = m_targetScroll;
        SetScroll(position, true);
        m_targetScroll = target;
    }
    UpdateSlotNodes();
    UpdateRowNodes();
    PublishTop();
}

void CXI_RIBBON::ScrollWheel(int32_t amount)
{
    if (!m_bUse || m_bLockedNode || m_nLineQuantity == 0)
        return;
    const float height = m_rowTops[m_nTopIndex + 1] - m_rowTops[m_nTopIndex];
    SetScroll(m_targetScroll - amount * height * m_scrollStep, false);
}

void CXI_RIBBON::ScrollerChanged(float position)
{
    if (!std::isfinite(position))
        throw std::invalid_argument("Ribbon scrollbar position must be finite");
    SetScroll(std::clamp(position, 0.f, 1.f) * MaxScroll(), true);
    PublishTop();
}

float CXI_RIBBON::GetLineStep() const
{
    if (MaxScroll() <= 0.f || m_nLineQuantity == 0)
        return 0.f;
    return std::min(1.f, (m_rowTops[m_nTopIndex + 1] - m_rowTops[m_nTopIndex]) / MaxScroll());
}

void CXI_RIBBON::UpdateScroller() const
{
    if (m_loading || m_sScrollerName.empty())
        return;
    auto *node = ptrOwner->FindNode(m_sScrollerName.c_str(), nullptr);
    if (node && node->m_nNodeType == NODETYPE_SCROLLER)
        static_cast<CXI_SCROLLER *>(node)->SetRollerPos(MaxScroll() > 0.f ? m_scroll / MaxScroll() : 0.f);
}

int32_t CXI_RIBBON::GetLineByPoint(const FXYPOINT &point)
{
    if (!m_nodeRows.empty())
        return -1;
    if (point.x < m_rect.left || point.x >= m_rect.right || point.y < BodyTop() ||
        point.y >= m_rect.bottom - m_nBorderWidth || m_nLineQuantity == 0)
        return -1;
    const float position = point.y - BodyTop() + m_scroll;
    if (position >= m_rowTops.back())
        return -1;
    const auto row = static_cast<int32_t>(
        std::upper_bound(m_rowTops.begin(), m_rowTops.end(), position) - m_rowTops.begin()) - 1;
    return row - m_nTopIndex + (m_pHeader ? 1 : 0);
}

void CXI_RIBBON::SelectRow(int32_t row)
{
    SelectRow(row, m_nSelectColIndex);
}

void CXI_RIBBON::SelectRow(int32_t row, int32_t col)
{
    const int index = m_nTopIndex + row - (m_pHeader ? 1 : 0);
    if (index < 0 || index >= m_nLineQuantity)
        return;
    if (m_bDoColsSelect)
        m_nSelectColIndex = col >= 0 && col < m_nColQuantity ? col : -1;
    SelectLine(index);
}

void CXI_RIBBON::SelectLine(int32_t line)
{
    if (m_loading)
        return;
    CXI_TABLE::SelectLine(std::clamp(line, -1, m_nLineQuantity - 1));
}

void CXI_RIBBON::SetTopIndexForSelect(int32_t selection)
{
    if (selection < 0 || selection >= m_nLineQuantity)
        return;
    if (m_rowTops[selection] < m_targetScroll)
        SetScroll(m_rowTops[selection], false);
    else if (m_rowTops[selection + 1] > m_targetScroll + BodyHeight())
        SetScroll(m_rowTops[selection + 1] - BodyHeight(), false);
}

void CXI_RIBBON::UpdateSelectImage()
{
    if (m_loading)
        return;
    m_SelectImg.DisableDraw(m_nSelectIndex < 0);
    if (m_nSelectIndex >= 0)
    {
        XYRECT rect = m_rect;
        rect.top = static_cast<int32_t>(BodyTop() + m_rowTops[m_nSelectIndex] - m_scroll);
        rect.bottom = static_cast<int32_t>(BodyTop() + m_rowTops[m_nSelectIndex + 1] - m_scroll);
        if (m_bDoColsSelect && m_nSelectColIndex >= 0 && m_nSelectColIndex < m_nColQuantity)
        {
            rect.left = GetColLeft(m_nSelectColIndex);
            rect.right = rect.left + m_anColsWidth[m_nSelectColIndex];
        }
        m_SelectImg.SetPosition(rect);
    }
    if (auto *root = core.Entity_GetAttributeClass(g_idInterface, m_nodeName))
    {
        root->SetAttributeUseDword("select", m_nSelectIndex + 1);
        root->SetAttributeUseDword("selectcol", m_nSelectColIndex + 1);
    }
}

void CXI_RIBBON::UpdateSlotNodes()
{
    float nominalTop = BodyTop();
    for (size_t slot = 0; slot < m_slotNames.size(); slot++)
    {
        const int row = m_nTopIndex + static_cast<int>(slot);
        const float actualTop = row < m_nLineQuantity ? BodyTop() + m_rowTops[row] - m_scroll : nominalTop;
        for (const auto &name : m_slotNames[slot])
        {
            auto *node = ptrOwner->FindNode(name.c_str(), nullptr);
            if (!node)
                continue; // Nodes are created after their owning ribbon.
            auto found = std::find_if(m_slotNodes.begin(), m_slotNodes.end(),
                                      [&name](const SlotNode &entry) { return entry.name == name; });
            if (found == m_slotNodes.end())
            {
                m_slotNodes.push_back({name, node->m_rect});
                found = std::prev(m_slotNodes.end());
            }
            auto rect = found->original;
            const auto shift = static_cast<int32_t>(std::round(actualTop - nominalTop));
            rect.top += shift;
            rect.bottom += shift;
            if (rect.top != node->m_rect.top || rect.bottom != node->m_rect.bottom)
                node->ChangePosition(rect);
            node->m_clipRect = XYRECT(m_rect.left, static_cast<int32_t>(BodyTop()),
                                      m_rect.right, row < m_nLineQuantity ? m_rect.bottom - m_nBorderWidth :
                                                                          static_cast<int32_t>(BodyTop()));
        }
        nominalTop += ConfigRowHeight(slot + (m_pHeader ? 1 : 0));
    }
}

void CXI_RIBBON::UpdateRowNodes()
{
    for (size_t index = 0; index < m_nodeRows.size(); ++index)
    {
        auto &row = m_nodeRows[index];
        if (!row.resolved)
        {
            // Container children are initialized after the ribbon.
            if (std::any_of(row.names.begin(), row.names.end(), [&](const std::string &name)
            {
                return ptrOwner->FindNode(name.c_str(), nullptr) == nullptr;
            }))
                continue;
            for (const auto &name : row.names)
            {
                auto *node = ptrOwner->FindNode(name.c_str(), nullptr);
                row.nodes.push_back({name, node->m_rect});
                row.originalTop = row.nodes.size() == 1 ? node->m_rect.top :
                                                        std::min(row.originalTop, node->m_rect.top);
            }
            row.resolved = true;
        }
        const auto top = static_cast<int32_t>(std::round(BodyTop() + m_rowTops[index] - m_scroll));
        for (const auto &entry : row.nodes)
        {
            auto *node = ptrOwner->FindNode(entry.name.c_str(), nullptr);
            if (!node)
                continue;
            auto rect = entry.original;
            rect.top = entry.original.top + top - row.originalTop;
            rect.bottom = entry.original.bottom + top - row.originalTop;
            if (rect.left != node->m_rect.left || rect.right != node->m_rect.right ||
                rect.top != node->m_rect.top || rect.bottom != node->m_rect.bottom)
                node->ChangePosition(rect);
            node->m_clipRect = XYRECT(m_rect.left, static_cast<int32_t>(BodyTop()),
                                      m_rect.right, m_rect.bottom - m_nBorderWidth);
        }
    }
}

void CXI_RIBBON::ChangePosition(XYRECT &rect)
{
    const int dx = rect.left - m_rect.left;
    const int dy = rect.top - m_rect.top;
    for (auto &slot : m_slotNodes)
    {
        slot.original.left += dx;
        slot.original.right += dx;
        slot.original.top += dy;
        slot.original.bottom += dy;
    }
    for (auto &row : m_nodeRows)
        for (auto &node : row.nodes)
        {
            node.original.left += dx;
            node.original.right += dx;
        }
    m_rect = rect;
    m_BackImg.SetPosition(rect);
    UpdateBorders();
    UpdateTableCells();
    UpdateSlotNodes();
    UpdateRowNodes();
}

void CXI_RIBBON::Draw(bool selected, uint32_t deltaTime)
{
    m_bFirstFrame = false;
    if (m_bBackPresent)
        m_BackImg.Draw();
    if (m_pHeader && m_pHeader->GetLineHeight() > 0)
    {
        m_pHeader->DrawSpecColor(static_cast<float>(m_rect.top));
        m_pHeader->Draw(static_cast<float>(m_rect.top));
    }
    if (BodyHeight() > 0.f)
    {
        const XYRECT body(m_rect.left + m_nBorderWidth, static_cast<int32_t>(BodyTop()),
                          m_rect.right - m_nBorderWidth, m_rect.bottom - m_nBorderWidth);
        XI_Clip clip(*m_rs, body, m_screenSize);
        for (size_t i = 0; i < m_aLine.size(); i++)
            m_aLine[i]->DrawSpecColor(BodyTop() + m_rowTops[m_nTopIndex + i] - m_scroll);
        m_SelectImg.Draw();
        if (m_nHLineHeight > 0)
        {
            for (size_t i = 0; i < m_aLine.size(); i++)
            {
                const float top = BodyTop() + m_rowTops[m_nTopIndex + i + 1] - m_scroll - m_nHLineHeight;
                const float left = static_cast<float>(m_rect.left + m_nBorderWidth);
                const float right = static_cast<float>(m_rect.right - m_nBorderWidth);
                XI_NOTEX_VERTEX line[4];
                line[0].pos = CVECTOR(left, top, 1.f);
                line[1].pos = CVECTOR(left, top + m_nHLineHeight, 1.f);
                line[2].pos = CVECTOR(right, top, 1.f);
                line[3].pos = CVECTOR(right, top + m_nHLineHeight, 1.f);
                for (auto &vertex : line)
                    vertex.color = m_dwBorderColor;
                m_rs->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, XI_NOTEX_FVF, 2, line, sizeof(XI_NOTEX_VERTEX), "iRectangle");
            }
        }
        for (size_t i = 0; i < m_aLine.size(); i++)
            m_aLine[i]->Draw(BodyTop() + m_rowTops[m_nTopIndex + i] - m_scroll);
    }
    if (m_idBorderTexture != -1 && m_idBorderVBuf != -1 && m_idBorderIBuf != -1)
    {
        m_rs->TextureSet(0, m_idBorderTexture);
        m_rs->DrawBuffer(m_idBorderVBuf, sizeof(XI_ONETEX_VERTEX), m_idBorderIBuf, 0, m_nBorderSubQ * 4, 0,
                         m_nBorderSubQ * 2, "iIcon");
    }
}
