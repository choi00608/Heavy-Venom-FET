#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <cmath>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

// User presets are shared across formats. All file operations run on the UI thread.
namespace presets {
using juce::File;
using juce::Result;
using juce::String;
using juce::StringArray;
using State = juce::AudioProcessorValueTreeState;

// Append controls without remapping existing choices. Bypass belongs to the host session.
inline constexpr std::array<const char *, 11> ids{
    "input", "output", "attack", "release", "ratioMode", "grOff", "meter", "meterOff", "scHpf", "meterPlus2", "scSource"};
inline constexpr size_t sourceIndex = 10;
using Values = std::array<float, ids.size()>;
inline constexpr auto extension = ".hvpreset";

inline Values capture(State &state) {
    Values values;
    for (size_t i = 0; i < ids.size(); ++i)
        values[i] = state.getRawParameterValue(ids[i])->load(std::memory_order_relaxed);
    return values;
}

inline Values defaults(State &state) {
    Values values;
    for (size_t i = 0; i < ids.size(); ++i) {
        auto *p = state.getParameter(ids[i]);
        values[i] = p->convertFrom0to1(p->getDefaultValue());
    }
    return values;
}

inline void apply(State &state, const Values &values) {
    for (size_t i = 0; i < ids.size(); ++i) {
        auto *p = state.getParameter(ids[i]);
        const auto next = p->convertTo0to1(values[i]);
        if (p->getValue() == next)
            continue;
        p->beginChangeGesture();
        p->setValueNotifyingHost(next);
        p->endChangeGesture();
    }
}

inline File defaultDirectory() {
    return File::getSpecialLocation(File::userApplicationDataDirectory)
        .getChildFile("Audio/Presets/WhiteSnake Studios/Heavy Venom FET");
}

inline Result validateName(const String &name) {
    if (name.isEmpty() || name != name.trim())
        return Result::fail("Enter a name without leading or trailing spaces.");
    if (name.length() > 64)
        return Result::fail("Use up to 64 characters.");
    if (name.startsWithChar('.') || File::isAbsolutePath(name) || name.containsAnyOf("/\\:"))
        return Result::fail("Avoid /, \\, : and names starting with . or ~");
    for (auto c : name)
        if (c < 32 || c == 127)
            return Result::fail("Remove control characters from the name.");
    return Result::ok();
}

inline bool exists(const File &dir, const String &name) {
    return validateName(name).wasOk() && dir.getChildFile(name + extension).exists();
}

inline Result list(const File &dir, StringArray &names) {
    names.clear();
    if (!dir.exists())
        return Result::ok();
    if (!dir.isDirectory() || !dir.hasReadAccess())
        return Result::fail("Cannot read the preset folder.");
    for (const auto &file : dir.findChildFiles(File::findFiles, false, String("*") + extension)) {
        auto name = file.getFileNameWithoutExtension().convertToPrecomposedUnicode();
        if (!file.isSymbolicLink() && validateName(name).wasOk())
            names.add(name);
    }
    names.sortNatural();
    return Result::ok();
}

inline String encode(const Values &values) {
    String text = "HeavyVenomFET 4\n";
    // Snapping a gain to 0 dB may leave a tiny negative float.
    for (size_t i = 0; i < ids.size(); ++i)
        text << ids[i] << "=" << String(std::abs(values[i]) < .005f ? 0.f : values[i], 2) << "\n";
    return text;
}

inline Result save(const File &dir, const String &name, const Values &values, bool overwrite) {
    if (auto valid = validateName(name); valid.failed())
        return valid;
    for (auto v : values)
        if (!std::isfinite(v))
            return Result::fail("Invalid parameter value.");
    if (dir.createDirectory().failed())
        return Result::fail("Cannot create the preset folder.");
    const auto target = dir.getChildFile(name + extension);
    if (target.isSymbolicLink() || target.isDirectory())
        return Result::fail("Choose a different preset name.");
    if (!overwrite && target.exists())
        return Result::fail("A preset with this name already exists.");

    // Commit in one rename on the same volume. RENAME_EXCL also protects against a
    // second instance creating the preset while this instance is saving it.
    const auto data = encode(values).toStdString();
    auto temp = dir.getChildFile(".hvpreset-XXXXXX").getFullPathName().toStdString();
    const int fd = ::mkstemp(temp.data());
    if (fd < 0)
        return Result::fail("Cannot write to the preset folder.");
    const auto written = ::write(fd, data.data(), data.size());
    const bool closed = ::close(fd) == 0;
    if (!closed || written != static_cast<ssize_t>(data.size()) ||
        ::renamex_np(temp.c_str(), target.getFullPathName().toRawUTF8(), overwrite ? 0 : RENAME_EXCL) != 0) {
        ::unlink(temp.c_str());
        return Result::fail("Could not save the preset. Try another name.");
    }
    return Result::ok();
}

inline Result read(const File &dir, const String &name, State &state, Values &result) {
    if (auto valid = validateName(name); valid.failed())
        return valid;
    const auto file = dir.getChildFile(name + extension);
    const int fd = ::open(file.getFullPathName().toRawUTF8(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0)
        return Result::fail("Cannot open this preset.");
    char buffer[1024];
    struct stat info{};
    const auto size = ::fstat(fd, &info) == 0 && S_ISREG(info.st_mode)
                          ? ::read(fd, buffer, sizeof(buffer)) : -1;
    ::close(fd);
    const auto invalid = Result::fail("Invalid or unsupported preset.");
    if (size <= 0 || size != info.st_size || size >= static_cast<ssize_t>(sizeof(buffer)))
        return invalid;
    for (int i = 0; i < size; ++i)
        if (buffer[i] != '\n' && (buffer[i] < ' ' || buffer[i] > '~'))
            return invalid;

    auto text = String::fromUTF8(buffer, static_cast<int>(size));
    // Upgrade in memory before validation. Only controls absent in the old
    // version get defaults, even when loading over an active HPF or +2 meter.
    if (text.startsWith("HeavyVenomFET 1\n"))
        text = "HeavyVenomFET 2\n" + text.fromFirstOccurrenceOf("\n", false, false) + "scHpf=0.00\n";
    if (text.startsWith("HeavyVenomFET 2\n"))
        text = "HeavyVenomFET 3\n" + text.fromFirstOccurrenceOf("\n", false, false) + "meterPlus2=0.00\n";
    if (text.startsWith("HeavyVenomFET 3\n"))
        text = "HeavyVenomFET 4\n" + text.fromFirstOccurrenceOf("\n", false, false) + "scSource=0.00\n";
    const auto lines = StringArray::fromLines(text);
    if (lines.size() != static_cast<int>(ids.size()) + 2 || lines[0] != "HeavyVenomFET 4")
        return invalid;
    Values checked;
    for (size_t i = 0; i < ids.size(); ++i) {
        const auto v = lines[static_cast<int>(i) + 1].fromFirstOccurrenceOf("=", false, false).getFloatValue();
        const auto &range = state.getParameter(ids[i])->getNormalisableRange();
        if (!std::isfinite(v) || v < range.start || v > range.end)
            return invalid;
        checked[i] = range.snapToLegalValue(v);
    }
    // Canonical round-trip rejects missing/duplicate IDs, partial numbers,
    // out-of-step values (including fractional ratios), and trailing data.
    if (encode(checked) != text)
        return invalid;
    result = checked;
    return Result::ok();
}
} // namespace presets
