#pragma once

#include "dx9render.h"
#include "core.h"
#include "xdefines.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

class XI_Clip
{
  public:
    XI_Clip(VDX9RENDER &renderer, const XYRECT &rect, const XYPOINT &screen)
        : m_renderer(renderer), m_device(static_cast<IDirect3DDevice9 *>(renderer.GetD3DDevice()))
    {
        D3DVIEWPORT9 viewport;
        if (!m_device || screen.x <= 0 || screen.y <= 0 ||
            FAILED(m_device->GetScissorRect(&m_previous)) ||
            FAILED(m_device->GetRenderState(D3DRS_SCISSORTESTENABLE, &m_enabled)) ||
            FAILED(renderer.GetViewport(&viewport)))
            throw std::runtime_error("Unable to read interface clipping state");

        const auto sx = static_cast<float>(viewport.Width) / screen.x;
        const auto sy = static_cast<float>(viewport.Height) / screen.y;
        RECT clip{
            static_cast<LONG>(viewport.X + std::floor(rect.left * sx)),
            static_cast<LONG>(viewport.Y + std::floor(rect.top * sy)),
            static_cast<LONG>(viewport.X + std::ceil(rect.right * sx)),
            static_cast<LONG>(viewport.Y + std::ceil(rect.bottom * sy))};
        const RECT bounds{static_cast<LONG>(viewport.X), static_cast<LONG>(viewport.Y),
                          static_cast<LONG>(viewport.X + viewport.Width),
                          static_cast<LONG>(viewport.Y + viewport.Height)};
        clip.left = std::clamp(clip.left, bounds.left, bounds.right);
        clip.right = std::clamp(clip.right, clip.left, bounds.right);
        clip.top = std::clamp(clip.top, bounds.top, bounds.bottom);
        clip.bottom = std::clamp(clip.bottom, clip.top, bounds.bottom);
        if (m_enabled)
        {
            clip.left = std::max(clip.left, m_previous.left);
            clip.top = std::max(clip.top, m_previous.top);
            clip.right = std::max(clip.left, std::min(clip.right, m_previous.right));
            clip.bottom = std::max(clip.top, std::min(clip.bottom, m_previous.bottom));
        }
        if (FAILED(m_device->SetScissorRect(&clip)))
            throw std::runtime_error("Unable to set interface clip rectangle");
        m_renderer.SetRenderState(D3DRS_SCISSORTESTENABLE, TRUE);
    }

    XI_Clip(const XI_Clip &) = delete;
    XI_Clip &operator=(const XI_Clip &) = delete;

    ~XI_Clip()
    {
        if (FAILED(m_device->SetScissorRect(&m_previous)))
            core.Trace("Unable to restore interface clip rectangle");
        m_renderer.SetRenderState(D3DRS_SCISSORTESTENABLE, m_enabled);
    }

  private:
    VDX9RENDER &m_renderer;
    IDirect3DDevice9 *m_device;
    RECT m_previous{};
    DWORD m_enabled = FALSE;
};
