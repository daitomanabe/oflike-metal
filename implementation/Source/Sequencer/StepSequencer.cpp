#include "StepSequencer.h"

namespace KineticFluxSequencer
{
namespace
{
constexpr const char* treeType = "SEQUENCER";
constexpr const char* patternType = "PATTERN";
constexpr int stateVersion = 1;

} // namespace

juce::String encodePattern(const Pattern& pattern)
{
    juce::MemoryOutputStream out;

    out.writeByte(static_cast<char>(static_cast<juce::uint8>(juce::jlimit(1, maxSteps, pattern.length))));

    for (const auto& lane : pattern.lanes)
    {
        out.writeByte(static_cast<char>(static_cast<juce::uint8>(juce::jlimit(1, maxSteps, lane.length))));
        juce::uint8 flags = 0;
        if (lane.mute)
            flags |= 0x01;
        if (lane.solo)
            flags |= 0x02;
        out.writeByte(static_cast<char>(flags));
        out.writeByte(static_cast<char>(static_cast<juce::uint8>(juce::jlimit(0, 100, static_cast<int>(lane.swing)))));
    }

    for (const auto& step : pattern.steps)
    {
        const auto cond = static_cast<juce::uint8>(step.condition);
        const auto ratchet = static_cast<juce::uint8>(juce::jlimit(1, 8, static_cast<int>(step.ratchet)));

        juce::uint8 meta = 0;
        if (step.enabled)
            meta |= 0x01;
        meta |= static_cast<juce::uint8>((cond & 0x03u) << 1);
        meta |= static_cast<juce::uint8>(((ratchet - 1u) & 0x07u) << 3);

        out.writeByte(static_cast<char>(meta));
        out.writeByte(static_cast<char>(static_cast<juce::uint8>(juce::jlimit(1, 127, static_cast<int>(step.velocity)))));
        out.writeByte(static_cast<char>(static_cast<juce::uint8>(juce::jlimit(0, 127, static_cast<int>(step.probability)))));
        out.writeByte(static_cast<char>(static_cast<juce::uint8>(static_cast<juce::int8>(juce::jlimit(-50, 50, static_cast<int>(step.micro))))));
    }

    return juce::Base64::toBase64(out.getData(), out.getDataSize());
}

bool decodePattern(const juce::String& encoded, Pattern& pattern)
{
    juce::MemoryBlock data;
    {
        juce::MemoryOutputStream out(data, false);
        if (!juce::Base64::convertFromBase64(out, encoded))
            return false;
    }

    juce::MemoryInputStream in(data, false);

    if (in.getNumBytesRemaining() < 1)
        return false;

    pattern.length = juce::jlimit(1, maxSteps, static_cast<int>(in.readByte()));

    for (auto& lane : pattern.lanes)
    {
        if (in.getNumBytesRemaining() < 3)
            return false;

        lane.length = juce::jlimit(1, maxSteps, static_cast<int>(in.readByte()));
        const auto flags = static_cast<juce::uint8>(in.readByte());
        lane.mute = (flags & 0x01u) != 0;
        lane.solo = (flags & 0x02u) != 0;
        lane.swing = static_cast<juce::uint8>(juce::jlimit(0, 100, static_cast<int>(in.readByte())));
    }

    for (auto& step : pattern.steps)
    {
        if (in.getNumBytesRemaining() < 4)
            return false;

        const auto meta = static_cast<juce::uint8>(in.readByte());
        step.enabled = (meta & 0x01u) != 0;

        const auto cond = static_cast<juce::uint8>((meta >> 1) & 0x03u);
        if (cond > static_cast<juce::uint8>(StepCondition::notFill))
            step.condition = StepCondition::always;
        else
            step.condition = static_cast<StepCondition>(cond);

        const auto ratchetMinusOne = static_cast<int>((meta >> 3) & 0x07u);
        step.ratchet = static_cast<juce::uint8>(juce::jlimit(1, 8, ratchetMinusOne + 1));

        step.velocity = static_cast<juce::uint8>(juce::jlimit(1, 127, static_cast<int>(in.readByte())));
        step.probability = static_cast<juce::uint8>(juce::jlimit(0, 127, static_cast<int>(in.readByte())));

        const auto microRaw = static_cast<juce::uint8>(in.readByte());
        step.micro = static_cast<juce::int8>(microRaw);
        step.micro = static_cast<juce::int8>(juce::jlimit(-50, 50, static_cast<int>(step.micro)));
    }

    return true;
}

namespace
{
juce::String chainToString(const Chain& chain)
{
    juce::StringArray parts;
    parts.ensureStorageAllocated(maxPatterns);

    for (int i = 0; i < maxPatterns; ++i)
        parts.add(juce::String(chain.order[static_cast<std::size_t>(i)]));

    return parts.joinIntoString(",");
}

void chainFromString(const juce::String& s, Chain& chain)
{
    const auto parts = juce::StringArray::fromTokens(s, ",", "");
    for (int i = 0; i < maxPatterns; ++i)
    {
        const int value = (i < parts.size()) ? parts[i].getIntValue() : i;
        chain.order[static_cast<std::size_t>(i)] = juce::jlimit(0, maxPatterns - 1, value);
    }
}
} // namespace

Step& stepAt(Pattern& pattern, int lane, int step) noexcept
{
    lane = juce::jlimit(0, maxLanes - 1, lane);
    step = juce::jlimit(0, maxSteps - 1, step);
    return pattern.steps[static_cast<std::size_t>(lane * maxSteps + step)];
}

const Step& stepAt(const Pattern& pattern, int lane, int step) noexcept
{
    lane = juce::jlimit(0, maxLanes - 1, lane);
    step = juce::jlimit(0, maxSteps - 1, step);
    return pattern.steps[static_cast<std::size_t>(lane * maxSteps + step)];
}

void makeDefault(Storage& storage) noexcept
{
    for (auto& pat : storage.patterns)
    {
        pat.length = 16;
        for (auto& lane : pat.lanes)
        {
            lane.length = 16;
            lane.mute = false;
            lane.solo = false;
            lane.swing = 0;
        }

        for (auto& step : pat.steps)
        {
            step.enabled = false;
            step.velocity = 100;
            step.probability = 127;
            step.micro = 0;
            step.ratchet = 1;
            step.condition = StepCondition::always;
        }
    }

    storage.chain.enabled = false;
    storage.chain.length = 1;
    for (int i = 0; i < maxPatterns; ++i)
        storage.chain.order[static_cast<std::size_t>(i)] = i;
}

juce::ValueTree toValueTree(const Storage& storage)
{
    juce::ValueTree root(treeType);
    root.setProperty("version", stateVersion, nullptr);

    root.setProperty("chainEnabled", storage.chain.enabled, nullptr);
    root.setProperty("chainLength", juce::jlimit(1, maxPatterns, storage.chain.length), nullptr);
    root.setProperty("chainOrder", chainToString(storage.chain), nullptr);

    for (int i = 0; i < maxPatterns; ++i)
    {
        juce::ValueTree pat(patternType);
        pat.setProperty("index", i, nullptr);
        pat.setProperty("data", encodePattern(storage.patterns[static_cast<std::size_t>(i)]), nullptr);
        root.addChild(pat, -1, nullptr);
    }

    return root;
}

bool fromValueTree(const juce::ValueTree& tree, Storage& storage)
{
    if (!tree.isValid() || !tree.hasType(treeType))
        return false;

    const int version = static_cast<int>(tree.getProperty("version", 0));
    if (version <= 0)
        return false;

    storage.chain.enabled = static_cast<bool>(tree.getProperty("chainEnabled", false));
    storage.chain.length = juce::jlimit(1, maxPatterns, static_cast<int>(tree.getProperty("chainLength", 1)));
    chainFromString(tree.getProperty("chainOrder", "").toString(), storage.chain);

    bool anyPattern = false;
    for (int c = 0; c < tree.getNumChildren(); ++c)
    {
        const auto child = tree.getChild(c);
        if (!child.hasType(patternType))
            continue;

        const int index = juce::jlimit(0, maxPatterns - 1, static_cast<int>(child.getProperty("index", -1)));
        const auto data = child.getProperty("data", "").toString();
        if (data.isNotEmpty())
        {
            anyPattern = true;
            (void) decodePattern(data, storage.patterns[static_cast<std::size_t>(index)]);
        }
    }

    return anyPattern;
}
} // namespace KineticFluxSequencer
