#include <catch2/catch.hpp>

#include "attributes.h"

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

namespace
{
class AttributeCodec : public VSTRING_CODEC
{
  public:
    uint32_t GetNum() override { return static_cast<uint32_t>(strings_.size()); }
    uint32_t Convert(const char *text) override { return Convert(text, static_cast<int32_t>(strlen(text))); }
    uint32_t Convert(const char *text, int32_t length) override
    {
        const std::string value(text, length);
        const auto found = std::find(strings_.begin(), strings_.end(), value);
        if (found != strings_.end())
            return static_cast<uint32_t>(found - strings_.begin());
        strings_.push_back(value);
        return static_cast<uint32_t>(strings_.size() - 1);
    }
    const char *Convert(uint32_t code) override { return strings_.at(code).c_str(); }
    void VariableChanged() override { ++changes; }
    int changes = 0;
  private:
    std::vector<std::string> strings_;
};

void checkParents(const ATTRIBUTES &root)
{
    for (uint32_t i = 0; i < root.GetAttributesNum(); ++i)
    {
        const auto *child = root.GetAttributeClass(i);
        REQUIRE(child);
        CHECK(child->GetParent() == &root);
        checkParents(*child);
    }
}
} // namespace

TEST_CASE("Moving attribute trees reparents children without relocating descendants", "[attributes]")
{
    AttributeCodec codec;
    ATTRIBUTES source(codec);
    auto *leaf = source.CreateSubAClass(&source, "encounters.group.encdata.ship");
    leaf->SetAttributeUseDword("index", 42);
    leaf->SetBreak(true);

    ATTRIBUTES moved(std::move(source));
    CHECK(moved.GetParent() == nullptr);
    CHECK(moved.FindAClass(&moved, "encounters.group.encdata.ship") == leaf);
    CHECK(source.GetAttributesNum() == 0);
    checkParents(moved);
    CHECK(leaf->GetAttributeAsDword("index") == 42);
    leaf->SetValue(std::string_view("changed"));
    CHECK(codec.changes == 1);
}

TEST_CASE("Attribute subtree assignment preserves destination identity and repairs parent chains", "[attributes]")
{
    AttributeCodec codec;
    ATTRIBUTES destination(codec);
    auto *slot = destination.CreateSubAClass(&destination, "encounters.existing.encdata");
    slot->CreateSubAClass(slot, "old.value");
    {
        ATTRIBUTES source(codec);
        auto *leaf = source.CreateSubAClass(&source, "fleet.ship.position");
        leaf->SetAttributeUseFloat("x", 12.5f);
        *slot = source.Copy();
        checkParents(destination);
    }
    CHECK(slot->GetThisName() == std::string("encdata"));
    CHECK(slot->GetParent() == destination.FindAClass(&destination, "encounters.existing"));
    CHECK(slot->GetAttributeClass("old") == nullptr);
    checkParents(destination);
    auto *leaf = slot->FindAClass(slot, "fleet.ship.position");
    REQUIRE(leaf);
    CHECK(leaf->GetAttributeAsFloat("x") == Approx(12.5f));
    const auto *ancestor = leaf;
    for (int i = 0; i < 6; ++i)
    {
        REQUIRE(ancestor);
        ancestor = ancestor->GetParent();
    }
    CHECK(ancestor == &destination);
    CHECK(ancestor->GetParent() == nullptr);
}

TEST_CASE("Deep attribute copies have independent ownership and valid ancestry", "[attributes]")
{
    AttributeCodec codec;
    ATTRIBUTES original(codec);
    original.CreateSubAClass(&original, "labels.island.text")->SetValue(std::string_view("original"));
    original.CreateSubAClass(&original, "encounters.group.encdata.ship")->SetAttributeUseDword("index", 7);
    auto copy = original.Copy();
    checkParents(copy);
    CHECK(copy.GetParent() == nullptr);
    auto *copiedText = copy.FindAClass(&copy, "labels.island.text");
    copiedText->SetValue(std::string_view("copy"));
    CHECK(original.FindAClass(&original, "labels.island.text")->GetValue() == "original");
    CHECK(copiedText->GetValue() == "copy");
    auto *self = &copy;
    copy = std::move(*self);
    checkParents(copy);
    CHECK(copy.FindAClass(&copy, "labels.island.text") == copiedText);
}
