#include "../src/nodes/xi_ribbon.h"
#include "../src/nodes/xi_rectangle.h"
#include "../src/nodes/xi_scroller.h"
#include "../src/xinterface.h"
#include "../../renderer/src/s_device.h"
#include "core_private.h"

#include <catch2/catch.hpp>
#include <unordered_map>
#include <chrono>
#include <filesystem>
#include <cstdlib>

namespace
{
class RibbonCodec : public VSTRING_CODEC
{
  public:
    uint32_t GetNum() override { return static_cast<uint32_t>(m_strings.size()); }
    uint32_t Convert(const char *text) override { return Convert(text, static_cast<int32_t>(strlen(text))); }
    uint32_t Convert(const char *text, int32_t length) override
    {
        const std::string value(text, length);
        const auto key = MakeHashValue(value.c_str());
        m_strings.emplace(key, value);
        return key;
    }
    const char *Convert(uint32_t key) override { return m_strings.at(key).c_str(); }
    void VariableChanged() override {}
  private:
    std::unordered_map<uint32_t, std::string> m_strings;
};

class RibbonOwner : public XINTERFACE
{
  public:
    bool Init() override { return true; }
    void SetRenderer(VDX9RENDER &renderer) { pRenderService = &renderer; }
    CINODE *FindNode(const char *name, CINODE *root) override
    {
        const auto found = nodes.find(name);
        return found != nodes.end() ? found->second : XINTERFACE::FindNode(name, root);
    }
    std::unordered_map<std::string, CINODE *> nodes;
};
CREATE_CLASS(RibbonOwner)

class TestRibbon : public CXI_RIBBON
{
  public:
    TestRibbon(VDX9RENDER &renderer, XINTERFACE_BASE &owner)
    {
        ptrOwner = &owner;
        m_rs = &renderer;
        m_nodeName = new char[5]{'l', 'i', 's', 't', 0};
        m_rect = XYRECT(0, 0, 100, 60);
        m_configHeights = {20, 20, 20};
        m_anRowsHeights = m_configHeights;
        m_nRowQuantity = 3;
        m_nBorderWidth = 0;
        m_nColQuantity = 1;
        m_anColsWidth = {100};
        m_nHLineHeight = m_nVLineWidth = m_nHeaderLineHeight = 0;
        m_pntSpaceSize = XYPOINT(0, 0);
        m_dwFontCellColor = m_dwFontTitleColor = 0xffffffff;
        m_fFontCellScale = m_fFontTitleScale = 1.f;
        m_nFontCellAlignment = m_nFontTitleAlignment = PR_ALIGN_LEFT;
        m_nFontCellVAlignment = m_nFontTitleVAlignment = 17;
        m_bVariableLineHeight = true;
        m_loading = false;
        m_screenSize = XYPOINT(100, 100);
    }
    using CXI_RIBBON::UpdateTableCells;
    using CXI_RIBBON::GetLineByPoint;
    using CXI_RIBBON::SetTopIndexForSelect;
    using CXI_RIBBON::SelectRow;
    using CXI_RIBBON::SetScroll;
    using CXI_RIBBON::LoadRowNodes;
    using CXI_RIBBON::LoadIni;
    float Scroll() const { return m_scroll; }
    float Target() const { return m_targetScroll; }
    int Top() const { return m_nTopIndex; }
    int Selection() const { return m_nSelectIndex; }
    size_t Visible() const { return m_aLine.size(); }
    void Tick(uint32_t time) { FrameProcess(time); }
    void Slots(std::vector<std::vector<std::string>> names) { m_slotNames = std::move(names); }
    void SetDefaultHeight(int height) { m_defaultRowHeight = height; }
    float Range() const { return MaxScroll(); }
    float HeaderBottom() const { return BodyTop(); }
    size_t NodeRows() const { return m_nodeRows.size(); }
    std::vector<std::string> RowNodeNames() const
    {
        std::vector<std::string> names;
        for (const auto &row : m_nodeRows)
            names.insert(names.end(), row.names.begin(), row.names.end());
        return names;
    }
  protected:
    void UpdateBorders() override {}
};

class RibbonRenderer : public DX9RENDER
{
  public:
    void *LockVertexBuffer(int32_t, uint32_t = 0) override { return nullptr; }
};

class RibbonScroller : public CXI_SCROLLER
{
  public:
    explicit RibbonScroller(VDX9RENDER &renderer)
    {
        m_rs = &renderer;
        m_asOwnedNodes = {"list"};
    }
    using CXI_SCROLLER::MakeOwnedControl;
    using CXI_SCROLLER::DownPress;
};

struct RowConfig
{
    std::filesystem::path path = std::filesystem::temp_directory_path() /
        ("storm-ribbon-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".ini");
    std::unique_ptr<INIFILE> ini = fio->CreateIniFile(path.string().c_str(), true);
    ~RowConfig()
    {
        ini.reset();
        std::filesystem::remove(path);
    }
    void Add(const char *text) { ini->AddString("list", "rownodes", text); }
};

class ImageCell : public XI_TableCellDescribe
{
  public:
    ImageCell() : XI_TableCellDescribe(nullptr, nullptr) {}
    void Add()
    {
        m_aImage.emplace_back();
        m_aImage.back().pImage = new CXI_IMAGE;
    }
    CXI_IMAGE *First() { return m_aImage.front().pImage; }
    void EraseFirst() { m_aImage.erase(m_aImage.begin()); }
};

struct RibbonFixture
{
    RibbonCodec codec;
    ATTRIBUTES attributes{&codec};
    RibbonRenderer renderer;
    entid_t previousId = g_idInterface;
    XINTERFACE *previousInterface = XINTERFACE::pThis;
    entid_t id;
    RibbonOwner *owner;
    ATTRIBUTES *root;

    RibbonFixture()
    {
        static const bool initialized = [] { dynamic_cast<CorePrivate &>(core).Init(); return true; }();
        (void)initialized;
        RibbonOwnervmaci.SetHash(MakeHashValue("RibbonOwner"));
        id = core.CreateEntity("RibbonOwner", &attributes);
        owner = static_cast<RibbonOwner *>(core.GetEntityPointer(id));
        owner->SetRenderer(renderer);
        g_idInterface = id;
        root = attributes.CreateSubAClass(&attributes, "list");
    }
    ~RibbonFixture()
    {
        core.Entity_SetAttributePointer(id, nullptr);
        core.EraseEntity(id);
        g_idInterface = previousId;
        XINTERFACE::pThis = previousInterface;
    }
    void Rows(int count)
    {
        for (int i = 1; i <= count; i++)
            root->CreateSubAClass(root, ("tr" + std::to_string(i) + ".td1").c_str());
    }
};
} // namespace

TEST_CASE("Ribbon scrolls continuously without changing selection", "[xinterface][ribbon]")
{
    RibbonFixture fixture;
    fixture.Rows(10);
    fixture.root->SetAttributeUseDword("select", 2);
    TestRibbon ribbon(fixture.renderer, *fixture.owner);
    ribbon.UpdateTableCells();

    CHECK(ribbon.Visible() == 3);
    ribbon.ScrollWheel(-1);
    CHECK(ribbon.Scroll() == 0.f);
    CHECK(ribbon.Target() == 20.f);
    ribbon.Tick(16);
    CHECK(ribbon.Scroll() > 0.f);
    CHECK(ribbon.Scroll() < 20.f);
    CHECK(ribbon.Selection() == 1);
    CHECK(ribbon.Visible() == 4);
    for (int i = 0; i < 50; i++)
        ribbon.Tick(16);
    CHECK(ribbon.Scroll() == Approx(20.f));
    CHECK(fixture.root->GetAttributeAsDword("top") == 1);
    CHECK(fixture.root->GetAttributeAsDword("select") == 2);
}

TEST_CASE("Ribbon scrollbar reaches exact ends and hit testing accounts for partial rows", "[xinterface][ribbon]")
{
    RibbonFixture fixture;
    fixture.Rows(10);
    TestRibbon ribbon(fixture.renderer, *fixture.owner);
    ribbon.UpdateTableCells();
    ribbon.ScrollerChanged(.5f);
    CHECK(ribbon.Selection() == 0);
    CHECK(ribbon.Scroll() == Approx(70.f));
    CHECK(ribbon.Top() == 3);
    CHECK(ribbon.GetLineByPoint(FXYPOINT(10.f, 0.f)) == 0);
    CHECK(ribbon.GetLineByPoint(FXYPOINT(10.f, 10.f)) == 1);
    ribbon.SelectRow(1);
    CHECK(fixture.root->GetAttributeAsDword("select") == 5);
    ribbon.ScrollerChanged(1.f);
    CHECK(ribbon.Scroll() == Approx(140.f));
    CHECK(ribbon.Top() == 7);
    CHECK(ribbon.Visible() == 3);
    CHECK(ribbon.GetLineByPoint(FXYPOINT(10.f, 60.f)) == -1);
    ribbon.ScrollerChanged(0.f);
    CHECK(ribbon.Scroll() == 0.f);
}

TEST_CASE("Ribbon honors script top changes, row heights and headers", "[xinterface][ribbon]")
{
    RibbonFixture fixture;
    fixture.Rows(10);
    fixture.root->CreateSubAClass(fixture.root, "hr.td1");
    fixture.root->GetAttributeClass("tr1")->SetAttributeUseDword("height", 30);
    fixture.root->SetAttributeUseDword("top", 2);
    TestRibbon ribbon(fixture.renderer, *fixture.owner);
    ribbon.UpdateTableCells();
    CHECK(ribbon.Scroll() == Approx(50.f));
    CHECK(ribbon.GetLineByPoint(FXYPOINT(10.f, 19.f)) == -1);
    CHECK(ribbon.GetLineByPoint(FXYPOINT(10.f, 20.f)) == 1);
    ribbon.SetTopIndexForSelect(9);
    CHECK(ribbon.Target() == Approx(170.f));
    ribbon.ScrollerChanged(1.f);
    CHECK(ribbon.Top() == 8);
}

TEST_CASE("Ribbon accepts a hidden header and keeps body rows scrollable", "[xinterface][ribbon]")
{
    RibbonFixture fixture;
    RowConfig config;
    config.ini->AddString("list", "rowquantity", "9");
    config.ini->AddString("list", "colquantity", "1");
    config.ini->AddString("list", "rowsheight", "0,18,18,18,18,18,18,18,18");
    config.ini->AddString("list", "colswidth", "100");
    config.ini->AddString("list", "NormalLineHeight", "18");
    TestRibbon ribbon(fixture.renderer, *fixture.owner);
    ribbon.m_rect = XYRECT(0, 0, 100, 144);
    REQUIRE_NOTHROW(ribbon.LoadIni(config.ini.get(), "list", nullptr, nullptr));

    fixture.Rows(10);
    ribbon.UpdateTableCells();
    CHECK(ribbon.Visible() == 8);
    CHECK(ribbon.Range() == Approx(36.f));
    CHECK(ribbon.GetLineByPoint(FXYPOINT(10.f, 0.f)) == 0);

    fixture.root->CreateSubAClass(fixture.root, "hr.td1");
    ribbon.UpdateTableCells();
    CHECK(ribbon.HeaderBottom() == 0.f);
    CHECK(ribbon.Visible() == 8);
    CHECK(ribbon.Range() == Approx(36.f));
    CHECK(ribbon.GetLineByPoint(FXYPOINT(10.f, 0.f)) == 1);
    ribbon.ScrollerChanged(1.f);
    CHECK(ribbon.Scroll() == Approx(36.f));
    CHECK(ribbon.Top() == 2);

    fixture.root->GetAttributeClass("tr1")->SetAttributeUseDword("height", 0);
    CHECK_THROWS_WITH(ribbon.UpdateTableCells(), "Ribbon data row must have a positive height");
}

TEST_CASE("Ribbon rejects zero-height configured body rows", "[xinterface][ribbon]")
{
    RibbonFixture fixture;
    RowConfig config;
    config.ini->AddString("list", "rowquantity", "3");
    config.ini->AddString("list", "colquantity", "1");
    config.ini->AddString("list", "rowsheight", "18,0,18");
    config.ini->AddString("list", "colswidth", "100");
    TestRibbon ribbon(fixture.renderer, *fixture.owner);
    ribbon.m_rect = XYRECT(0, 0, 100, 36);
    CHECK_THROWS_WITH(ribbon.LoadIni(config.ini.get(), "list", nullptr, nullptr),
                      "Ribbon body rows must have positive heights");
}

TEST_CASE("Ribbon empty and short lists have no scroll range", "[xinterface][ribbon]")
{
    RibbonFixture fixture;
    TestRibbon ribbon(fixture.renderer, *fixture.owner);
    ribbon.UpdateTableCells();
    ribbon.ScrollWheel(-10);
    ribbon.ScrollerChanged(1.f);
    CHECK(ribbon.Scroll() == 0.f);
    CHECK(ribbon.Visible() == 0);
    CHECK(ribbon.GetLineStep() == 0.f);
    fixture.Rows(2);
    ribbon.UpdateTableCells();
    ribbon.ScrollerChanged(1.f);
    CHECK(ribbon.Scroll() == 0.f);
    CHECK(ribbon.Visible() == 2);
}

TEST_CASE("Ribbon moves and clips save and achievement slot nodes", "[xinterface][ribbon]")
{
    RibbonFixture fixture;
    fixture.Rows(10);
    CXI_RECTANGLE slot;
    slot.m_rect = XYRECT(2, 2, 98, 18);
    fixture.owner->nodes.emplace("slot", &slot);
    TestRibbon ribbon(fixture.renderer, *fixture.owner);
    ribbon.Slots({{"slot"}});
    ribbon.UpdateTableCells();
    ribbon.Tick(0);
    ribbon.SetScroll(10.f, true);
    CHECK(slot.m_rect.top == -8);
    REQUIRE(slot.m_clipRect);
    CHECK(slot.m_clipRect->top == 0);
    CHECK(slot.m_clipRect->bottom == 60);
    ribbon.SetScroll(25.f, true);
    CHECK(slot.m_rect.top == -3);
    CHECK(fixture.root->GetAttributeAsDword("top") == 1);
}

TEST_CASE("Ribbon reloads preserve fractional scroll and clamp shrinking data", "[xinterface][ribbon]")
{
    RibbonFixture fixture;
    fixture.Rows(10);
    TestRibbon ribbon(fixture.renderer, *fixture.owner);
    ribbon.SetDefaultHeight(25);
    ribbon.UpdateTableCells();
    ribbon.SetScroll(15.f, true);
    ribbon.UpdateTableCells();
    CHECK(ribbon.Scroll() == 15.f);
    CHECK(ribbon.Target() == 15.f);
    CHECK(ribbon.GetLineStep() == Approx(25.f / 190.f));
    for (int i = 3; i <= 10; i++)
        fixture.root->DeleteAttributeClassX(fixture.root->GetAttributeClass(("tr" + std::to_string(i)).c_str()));
    ribbon.UpdateTableCells();
    CHECK(ribbon.Scroll() == 0.f);
    CHECK(ribbon.Visible() == 2);
}

TEST_CASE("Ribbon factory registration leaves existing tables unchanged", "[xinterface][ribbon]")
{
    RibbonFixture fixture;
    std::unique_ptr<CINODE> ribbon(fixture.owner->NewNode("RIBBON"));
    std::unique_ptr<CINODE> table(fixture.owner->NewNode("TABLE"));
    REQUIRE(ribbon);
    REQUIRE(table);
    CHECK(ribbon->m_nNodeType == NODETYPE_RIBBON);
    CHECK(dynamic_cast<CXI_RIBBON *>(ribbon.get()) != nullptr);
    CHECK(table->m_nNodeType == NODETYPE_TABLE);
    CHECK(dynamic_cast<CXI_RIBBON *>(table.get()) == nullptr);
}

TEST_CASE("Table and ribbon cell images survive vector growth and removal", "[xinterface][ribbon]")
{
    RibbonFixture fixture;
    ImageCell cell;
    cell.Add();
    const auto first = cell.First();
    cell.Add();
    cell.Add();
    CHECK(cell.First() == first);
    CHECK(cell.First()->GetWidth() == 32);
    cell.EraseFirst();
    CHECK(cell.First() != first);
    CHECK(cell.First()->GetWidth() == 32);
}

TEST_CASE("Ribbon rownodes scroll child controls without table data", "[xinterface][ribbon]")
{
    RibbonFixture fixture;
    CXI_RECTANGLE label, slider, footer;
    label.m_rect = XYRECT(2, 100, 40, 116);
    slider.m_rect = XYRECT(42, 102, 98, 118);
    footer.m_rect = XYRECT(2, 300, 98, 316);
    fixture.owner->nodes = {{"label", &label}, {"slider", &slider}, {"footer", &footer}};
    RowConfig config;
    config.Add("#30,label,slider");
    config.Add("#20");
    config.Add("#40,footer");
    TestRibbon ribbon(fixture.renderer, *fixture.owner);
    fixture.owner->nodes.emplace("list", &ribbon);
    ribbon.LoadRowNodes(*config.ini, "list");
    ribbon.UpdateTableCells();
    CHECK(ribbon.NodeRows() == 3);
    CHECK(ribbon.Range() == 30.f);
    CHECK(ribbon.Visible() == 0);
    CHECK(ribbon.Selection() == -1);
    CHECK(label.m_rect.top == 0);
    CHECK(slider.m_rect.top == 2);
    CHECK(footer.m_rect.top == 50);
    REQUIRE(footer.m_clipRect);
    CHECK(footer.m_clipRect->top == 0);
    CHECK(footer.m_clipRect->bottom == 60);
    CHECK(ribbon.GetLineByPoint(FXYPOINT(10.f, 10.f)) == -1);

    ribbon.ScrollWheel(-1);
    CHECK(ribbon.Target() == 30.f);
    for (int i = 0; i < 50; ++i)
        ribbon.Tick(16);
    CHECK(label.m_rect.top == -30);
    CHECK(slider.m_rect.top == -28);
    CHECK(footer.m_rect.top == 20);
    CHECK(ribbon.Selection() == -1);

    RibbonScroller scroller(fixture.renderer);
    scroller.SetRollerPos(.5f);
    scroller.MakeOwnedControl();
    CHECK(ribbon.Scroll() == 15.f);
    CHECK(footer.m_rect.top == 35);
    scroller.SetRollerPos(0.f);
    scroller.MakeOwnedControl();
    scroller.DownPress();
    CHECK(ribbon.Scroll() == 30.f);
    ribbon.UpdateTableCells();
    CHECK(ribbon.Scroll() == 30.f);
    ribbon.ScrollerChanged(0.f);
    CHECK(label.m_rect.top == 0);
    CHECK(slider.m_rect.top == 2);
    CHECK(footer.m_rect.top == 50);

    XYRECT moved(10, 20, 110, 80);
    ribbon.ChangePosition(moved);
    CHECK(label.m_rect.top == 20);
    CHECK(slider.m_rect.top == 22);
    CHECK(footer.m_rect.top == 70);
    CHECK(footer.m_clipRect->left == 10);
    CHECK(footer.m_clipRect->top == 20);
    CHECK(label.m_rect.left == 12);
    CHECK(slider.m_rect.left == 52);
    scroller.CommandExecute(ACTION_DOWNSTEP);
    CHECK(ribbon.Scroll() == 30.f);
    scroller.CommandExecute(ACTION_UPSTEP);
    CHECK(ribbon.Scroll() == Approx(10.f));
    scroller.CommandExecute(ACTION_UPSTEP);
    CHECK(ribbon.Scroll() == 0.f);
}

TEST_CASE("Ribbon rownodes resolve controls created after the ribbon", "[xinterface][ribbon]")
{
    RibbonFixture fixture;
    RowConfig config;
    config.Add("#100,label,slider");
    TestRibbon ribbon(fixture.renderer, *fixture.owner);
    ribbon.LoadRowNodes(*config.ini, "list");
    ribbon.UpdateTableCells();
    ribbon.ScrollerChanged(1.f);
    CXI_RECTANGLE label, slider;
    label.m_rect = XYRECT(0, 100, 50, 116);
    slider.m_rect = XYRECT(50, 102, 100, 118);
    fixture.owner->nodes.emplace("label", &label);
    ribbon.Tick(0);
    CHECK(label.m_rect.top == 100);
    fixture.owner->nodes.emplace("slider", &slider);
    ribbon.Tick(0);
    CHECK(label.m_rect.top == -40);
    CHECK(slider.m_rect.top == -38);
    ribbon.Tick(0);
    CHECK(label.m_rect.top == -40);
}

TEST_CASE("Ribbon rejects invalid rownodes configurations", "[xinterface][ribbon]")
{
    RibbonFixture fixture;
    RowConfig config;
    config.Add(GENERATE("#0,node", "#-1,node", "#20bad,node", "node", "#20,node,node"));
    TestRibbon ribbon(fixture.renderer, *fixture.owner);
    CHECK_THROWS(ribbon.LoadRowNodes(*config.ini, "list"));
}

TEST_CASE("Shipped graphics settings scroll their actual rownodes layout", "[.graphics-settings]")
{
    const auto *path = std::getenv("STORM_GRAPHICS_SETTINGS_INI");
    REQUIRE(path);
    RibbonFixture fixture;
    auto ini = fio->OpenIniFile(path);
    REQUIRE(ini);
    TestRibbon ribbon(fixture.renderer, *fixture.owner);
    ribbon.LoadRowNodes(*ini, "GRAPHICS_LIST");
    REQUIRE(ribbon.NodeRows() > 40);
    std::vector<std::unique_ptr<CXI_RECTANGLE>> children;
    for (const auto &name : ribbon.RowNodeNames())
    {
        char position[256];
        REQUIRE(ini->ReadString(name.c_str(), "position", position, sizeof(position), ""));
        int left, top, right, bottom;
        REQUIRE(std::sscanf(position, "%d,%d,%d,%d", &left, &top, &right, &bottom) == 4);
        auto node = std::make_unique<CXI_RECTANGLE>();
        node->m_rect = XYRECT(left, top, right, bottom);
        fixture.owner->nodes.emplace(name, node.get());
        children.push_back(std::move(node));
    }
    XYRECT viewport(12, 63, 770, 545);
    ribbon.ChangePosition(viewport);
    REQUIRE(ribbon.Range() > 400.f);
    REQUIRE_FALSE(children.empty());
    const auto firstTop = children.front()->m_rect.top;
    const auto lastTop = children.back()->m_rect.top;
    ribbon.ScrollWheel(-1);
    REQUIRE(ribbon.Target() > 0.f);
    for (int i = 0; i < 50; ++i)
        ribbon.Tick(16);
    CHECK(children.front()->m_rect.top < firstTop);
    ribbon.ScrollerChanged(1.f);
    CHECK(ribbon.Scroll() == ribbon.Range());
    CHECK(children.back()->m_rect.top < lastTop);
    CHECK(children.back()->m_rect.bottom <= viewport.bottom);
    CHECK(children.back()->m_rect.top >= viewport.top);
    for (const auto &node : children)
    {
        REQUIRE(node->m_clipRect);
        CHECK(node->m_clipRect->top == viewport.top);
        CHECK(node->m_clipRect->bottom == viewport.bottom);
    }
    ribbon.ScrollerChanged(0.f);
    CHECK(children.front()->m_rect.top == firstTop);
    CHECK(children.back()->m_rect.top == lastTop);
}
