#include "link_describe.hpp"

#include "dialog.hpp"

#include <core.h>
#include <dialog/dialog_utils.hpp>
#include <string_compare.hpp>
#include <vma.hpp>
#include <v_file_service.h>

namespace storm::dialog {

namespace {

constexpr float kEditCursorVisibleTime{0.8f};
constexpr float kEditCursorInvisibleTime{0.2f};

bool IsColorMarker(const char character)
{
    return character >= '\x01' && character <= '\x07';
}

uint32_t GetColorForMarker(const char marker, const uint32_t default_color)
{
    // Marker 2 restores the link color; markers 3-7 select fixed inline colors.
    switch (marker)
    {
    case '\x03':
        return ARGB(255, 230, 90, 90);
    case '\x04':
        return ARGB(255, 90, 220, 90);
    case '\x05':
        return ARGB(255, 0, 255, 255);
    case '\x06':
        return 0xFFFFFFFF;
    case '\x07':
        return ARGB(255, 251, 237, 68);
    default:
        return default_color;
    }
}

std::string NormalizeColorMarkers(const std::string_view text)
{
    std::string normalized;
    normalized.reserve(text.size());
    for (size_t i = 0; i < text.size(); ++i)
    {
        if (text[i] == '\\' && i + 1 < text.size() && text[i + 1] >= '1' && text[i + 1] <= '7')
        {
            normalized.push_back(static_cast<char>(text[i + 1] - '0'));
            ++i;
        }
        else
            normalized.push_back(text[i]);
    }
    return normalized;
}

std::string StripColorMarkers(const std::string_view text)
{
    std::string visible;
    visible.reserve(text.size());
    for (const char character : text)
    {
        if (!IsColorMarker(character))
            visible.push_back(character);
    }
    return visible;
}

void CarryColorMarkersAcrossLinks(std::vector<std::string> &lines, const std::vector<int32_t> &link_line_ends)
{
    size_t link_start = 0;
    for (const int32_t link_end : link_line_ends)
    {
        char active_marker = '\x02';
        for (size_t line_index = link_start; line_index < static_cast<size_t>(link_end); ++line_index)
        {
            auto &line = lines[line_index];
            if (active_marker != '\x02')
                line.insert(line.begin(), active_marker);

            for (const char character : line)
            {
                if (IsColorMarker(character))
                    active_marker = (character == '\x01' || character == '\x02') ? '\x02' : character;
            }
        }
        link_start = static_cast<size_t>(link_end);
    }
}

} // namespace

DlgLinkDescribe::~DlgLinkDescribe()
{
    if (renderer_ && fontId_ >= 0)
        renderer_->UnloadFont(fontId_);
}

void DlgLinkDescribe::ChangeText(ATTRIBUTES *pALinks)
{
    editMode_ = false;
    edit_.reset();
    textLines_.clear();
    lineBreaks_.clear();
    if (!pALinks)
        return;

    const size_t number_of_links = pALinks->GetAttributesNum();
    for (size_t i = 0; i < number_of_links; ++i)
    {
        auto *pA = pALinks->GetAttributeClass(i);
        if (pA)
        {
            if (pA->GetAttribute("edit"))
            {
                const bool has_var_target = !iEquals(to_string(pA->GetAttribute("edit")), "string");
                edit_ = EditConfig{
                    .line = static_cast<int32_t>(i),
                    .varIndex = has_var_target ? static_cast<int32_t>(pA->GetAttributeAsDword("edit", 0)) : -1,
                };
            }
            Assert(pA->HasValue());
            const auto link_text = NormalizeColorMarkers(pA->GetValue());
            AddToStringArrayLimitedByWidth(
                link_text, windowWidth_, textLines_, [this](const std::string_view &text) {
                    const auto visible_text = StripColorMarkers(text);
                    return renderer_->StringWidth(visible_text, fontId_, fontScale_);
                });
            lineBreaks_.push_back(textLines_.size());
        }
    }

    CarryColorMarkersAcrossLinks(textLines_, lineBreaks_);

    startIndex_ = 0;
    selectedLine_ = 0;
    currentCursorTime_ = 0.f;
}

void DlgLinkDescribe::Init()
{
    edit_.reset();
}

int32_t DlgLinkDescribe::GetShowHeight()
{
    int32_t n = textLines_.size() - startIndex_;
    if (n > maxLinesPerPage_)
        n = maxLinesPerPage_;
    return (n * lineHeight_);
}

void DlgLinkDescribe::Show(int32_t nY)
{
    int32_t n, nBeg, nEnd, i, y;

    y = nY + offset_.y;
    n = startIndex_;
    nBeg = 0;
    if (selectedLine_ < lineBreaks_.size() && selectedLine_ >= 0)
    {
        if (selectedLine_ > 0)
            nBeg = lineBreaks_[selectedLine_ - 1];
        nEnd = lineBreaks_[selectedLine_];
    }
    else
        nEnd = -1;
    for (i = 0; i < maxLinesPerPage_ && n < textLines_.size(); i++, n++)
    {
        const uint32_t default_color = (n >= nBeg && n < nEnd) ? selectedTextColor_ : textColor_;
        const auto &line = textLines_[n];
        auto current_color = default_color;
        auto segment_start = size_t{0};
        auto x = offset_.x;
        const auto print_segment = [&](const size_t end) {
            if (end <= segment_start)
                return;

            const std::string segment = line.substr(segment_start, end - segment_start);
            renderer_->ExtPrint(fontId_, current_color, 0, PR_ALIGN_LEFT, true, fontScale_, 0, 0, x, y, "%s",
                                segment.c_str());
            x += renderer_->StringWidth(segment, fontId_, fontScale_);
        };
        for (size_t char_index = 0; char_index < line.size(); ++char_index)
        {
            const auto marker = line[char_index];
            if (!IsColorMarker(marker))
                continue;

            print_segment(char_index);
            current_color = GetColorForMarker(marker, default_color);
            segment_start = char_index + 1;
        }
        print_segment(line.size());

        if (edit_.has_value() && (n >= nBeg && n < nEnd) && selectedLine_ == edit_->line)
        {
            editMode_ = true;
            UpdateEditMode(n);
            ShowEditMode(offset_.x, y, n);
        }
        else
            editMode_ = false;

        y += lineHeight_;
    }
}

void DlgLinkDescribe::UpdateEditMode(int32_t nTextIdx)
{
    const auto nKeyQ = core.Controls->GetKeyBufferLength();
    if (nKeyQ > 0)
    {
        const auto *const pKeys = core.Controls->GetKeyBuffer();
        if (pKeys)
        {
            for (int32_t n = 0; n < nKeyQ; n++)
            {
                if (pKeys[n].bSystem)
                {
                    switch (pKeys[n].ucVKey.c)
                    {
                    case VK_LEFT:
                        if (edit_->charIndex > 0)
                            edit_->charIndex--;
                        break;
                    case VK_BACK:
                        if (edit_->charIndex > 0)
                        {
                            edit_->charIndex--;
                            int offset = utf8::u8_offset(textLines_[nTextIdx].c_str(), edit_->charIndex);
                            int length = utf8::u8_inc(textLines_[nTextIdx].c_str() + offset);
                            textLines_[nTextIdx].erase(offset, length);
                        }
                        break;
                    case VK_RIGHT: {
                        int strLength = utf8::Utf8StringLength(textLines_[nTextIdx].c_str());
                        if (edit_->charIndex < strLength)
                            edit_->charIndex++;
                    }
                    break;
                    case VK_DELETE: {
                        int strLength = utf8::Utf8StringLength(textLines_[nTextIdx].c_str());
                        if (edit_->charIndex >= 0 && edit_->charIndex < strLength)
                        {
                            int offset = utf8::u8_offset(textLines_[nTextIdx].c_str(), edit_->charIndex);
                            int length = utf8::u8_inc(textLines_[nTextIdx].c_str() + offset);
                            textLines_[nTextIdx].erase(offset, length);
                        }
                    }
                    break;
                    }
                    continue;
                }
                if (pKeys[n].ucVKey.c < 0x20)
                    continue;

                std::string tmp(pKeys[n].ucVKey.b, pKeys[n].ucVKey.l);
                if (renderer_->StringWidth(textLines_[nTextIdx], fontId_, fontScale_, 0) +
                        renderer_->CharWidth(pKeys[n].ucVKey, fontId_, fontScale_) <=
                    windowWidth_)
                {
                    int offset = utf8::u8_offset(textLines_[nTextIdx].c_str(), edit_->charIndex);
                    textLines_[nTextIdx].insert(offset, tmp.c_str());
                    edit_->charIndex++;
                }
            }
        }
    }
}

void DlgLinkDescribe::ShowEditMode(int32_t nX, int32_t nY, int32_t nTextIdx)
{
    // show cursor
    currentCursorTime_ += core.GetRDeltaTime() * 0.001f;
    if (currentCursorTime_ > kEditCursorVisibleTime + kEditCursorInvisibleTime)
        currentCursorTime_ -= kEditCursorVisibleTime + kEditCursorInvisibleTime;
    if (currentCursorTime_ <= kEditCursorVisibleTime)
    {
        int32_t nW = 0;
        if (!textLines_[nTextIdx].empty())
        {
            int strLength = utf8::Utf8StringLength(textLines_[nTextIdx].c_str());
            if (edit_->charIndex < strLength)
            {
                int offset = utf8::u8_offset(textLines_[nTextIdx].c_str(), edit_->charIndex);
                nW = renderer_->StringWidth(textLines_[nTextIdx].substr(0, offset), fontId_, fontScale_, 0);
            }
            else
                nW = renderer_->StringWidth(textLines_[nTextIdx], fontId_, fontScale_, 0);
        }
        renderer_->ExtPrint(fontId_, selectedTextColor_, 0, PR_ALIGN_LEFT, true, fontScale_, 0, 0, nX + nW, nY, "_");
    }

    if (attributes_) {
        attributes_->SetAttribute("value", textLines_[nTextIdx]);
    }

    if (edit_->varIndex >= 0 && edit_->varIndex < 10)
    {
        auto *pDat = static_cast<VDATA *>(core.GetScriptVariable("dialogEditStrings"));
        if (pDat)
            pDat->Set((char *)textLines_[nTextIdx].c_str(), edit_->varIndex);
    }
}

DlgLinkDescribe &DlgLinkDescribe::SetAttributes(ATTRIBUTES *attributes)
{
    attributes_ = attributes;
    return *this;
}

DlgLinkDescribe &DlgLinkDescribe::SetRenderer(VDX9RENDER *renderer)
{
    renderer_ = renderer;
    return *this;
}

DlgLinkDescribe &DlgLinkDescribe::SetOffset(const POINT &new_offset)
{
    offset_ = new_offset;
    return *this;
}

DlgLinkDescribe &DlgLinkDescribe::SetWindowWidth(int32_t width)
{
    windowWidth_ = width;
    return *this;
}

DlgLinkDescribe &DlgLinkDescribe::SetFont(int32_t font_id)
{
    fontId_ = font_id;
    return *this;
}

DlgLinkDescribe &DlgLinkDescribe::SetFontScale(float scale)
{
    fontScale_ = scale;
    return *this;
}

DlgLinkDescribe &DlgLinkDescribe::SetLineHeight(int32_t line_height)
{
    lineHeight_ = line_height;
    return *this;
}

DlgLinkDescribe &DlgLinkDescribe::SetMaxLinesPerPage(int32_t max_lines)
{
    maxLinesPerPage_ = max_lines;
    return *this;
}

DlgLinkDescribe &DlgLinkDescribe::SetColor(uint32_t color)
{
    textColor_ = color;
    return *this;
}

DlgLinkDescribe &DlgLinkDescribe::SetSelectedColor(uint32_t color)
{
    selectedTextColor_ = color;
    return *this;
}

int32_t DlgLinkDescribe::GetSelectedLine() const noexcept
{
    return selectedLine_;
}

bool DlgLinkDescribe::IsInEditMode() const noexcept
{
    return editMode_;
}

bool DlgLinkDescribe::CanMoveUp() const noexcept
{
    return selectedLine_ > 0;
}

DlgLinkDescribe &DlgLinkDescribe::MoveUp()
{
    if (CanMoveUp()) {
        --selectedLine_;
        if (selectedLine_ > 0) {
            if (startIndex_ > lineBreaks_[selectedLine_ - 1]) {
                startIndex_ = lineBreaks_[selectedLine_ - 1];
            }
        }
        else {
            startIndex_ = 0;
        }
    }
    return *this;
}

bool DlgLinkDescribe::CanMoveDown() const noexcept
{
    return selectedLine_ < lineBreaks_.size() - 1;
}

DlgLinkDescribe &DlgLinkDescribe::MoveDown()
{
    if (CanMoveDown()) {
        ++selectedLine_;
        if (startIndex_ + maxLinesPerPage_ < lineBreaks_[selectedLine_]) {
            startIndex_ = lineBreaks_[selectedLine_] - maxLinesPerPage_;
        }
    }
    return *this;
}

bool DlgLinkDescribe::CanScrollDown() const noexcept
{
    return (startIndex_ + maxLinesPerPage_ < textLines_.size());
}

bool DlgLinkDescribe::CanScrollUp() const noexcept
{
    return startIndex_ > 0;
}

} // namespace storm::dialog