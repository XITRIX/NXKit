#pragma once
#include <UIColor.h>
#include <algorithm>
#include <cmath>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace NXKit {

struct UITextShadow {
    UIColor color = UIColor::black;
    NXPoint offset;
    NXFloat blurRadius = 0;
    bool operator==(const UITextShadow&) const = default;
};

/** Portable, typed counterpart of an attributed-string attribute dictionary.
    Font sizes use points, font weights use NXKit's existing CSS-weight scale,
    and kern/baseline offsets use points. Unset attributes inherit the label. */
struct UITextAttributes {
    std::optional<NXFloat> fontSize, fontWeight, kern, baselineOffset, paragraphSpacing;
    std::optional<UIColor> foregroundColor, backgroundColor;
    std::optional<bool> underline, strikethrough;
    std::optional<UITextShadow> shadow;
    bool operator==(const UITextAttributes&) const = default;
    void validate() const {
        if(fontSize && (!std::isfinite(*fontSize)||*fontSize<=0))
            throw std::invalid_argument("Text font size must be finite and positive");
        if(paragraphSpacing&&(!std::isfinite(*paragraphSpacing)||*paragraphSpacing<0))throw std::invalid_argument("Paragraph spacing must be finite and nonnegative");
        if (shadow && (!std::isfinite(shadow->offset.x) || !std::isfinite(shadow->offset.y) ||
                       !std::isfinite(shadow->blurRadius) || shadow->blurRadius < 0))
            throw std::invalid_argument("Text shadow geometry must be finite and blur radius nonnegative");
        for(auto value:{fontWeight,kern,baselineOffset}) if(value && !std::isfinite(*value))
            throw std::invalid_argument("Text metrics must be finite");
    }
    [[nodiscard]] UITextAttributes merging(const UITextAttributes& other) const {
        auto result=*this;
#define NXKIT_TEXT_MERGE(field) if(other.field) result.field=other.field;
        NXKIT_TEXT_MERGE(fontSize) NXKIT_TEXT_MERGE(fontWeight)
        NXKIT_TEXT_MERGE(kern) NXKIT_TEXT_MERGE(baselineOffset) NXKIT_TEXT_MERGE(paragraphSpacing)
        NXKIT_TEXT_MERGE(foregroundColor) NXKIT_TEXT_MERGE(backgroundColor)
        NXKIT_TEXT_MERGE(underline) NXKIT_TEXT_MERGE(strikethrough) NXKIT_TEXT_MERGE(shadow)
#undef NXKIT_TEXT_MERGE
        return result;
    }
};
/** Value-semantic attributed UTF-8 text. Ranges are UTF-8 byte ranges, an
    intentional C++ difference from Foundation's UTF-16 NSRange. Mutations
    reject ranges that split a UTF-8 sequence. Later attributes override earlier
    attributes only where their ranges overlap. */
class NSAttributedString {
public:
    struct Run {
        size_t location=0, length=0;
        UITextAttributes attributes;
        bool operator==(const Run&) const = default;
    };
    explicit NSAttributedString(std::string string={},UITextAttributes attributes={})
        :_string(std::move(string)) {
        attributes.validate();
        if(!_string.empty()) _runs.push_back({0,_string.size(),std::move(attributes)});
    }
    [[nodiscard]] const std::string& string() const { return _string; }
    [[nodiscard]] size_t length() const { return _string.size(); }
    [[nodiscard]] const std::vector<Run>& runs() const { return _runs; }
    void addAttributes(UITextAttributes attributes,size_t location,size_t length) {
        attributes.validate(); validateRange(location,length);
        if(length) _runs.push_back({location,length,std::move(attributes)});
    }
    [[nodiscard]] UITextAttributes attributesAtByteIndex(size_t index) const {
        if(index>=_string.size()) throw std::out_of_range("Attributed text index");
        UITextAttributes result;
        for(const auto& run:_runs) if(index>=run.location && index-run.location<run.length)
            result=result.merging(run.attributes);
        return result;
    }
    [[nodiscard]] std::vector<Run> resolvedRuns() const {
        if(_string.empty()) return {};
        std::vector<size_t> boundaries{0,_string.size()};
        for(const auto& run:_runs) { boundaries.push_back(run.location); boundaries.push_back(run.location+run.length); }
        std::sort(boundaries.begin(),boundaries.end());
        boundaries.erase(std::unique(boundaries.begin(),boundaries.end()),boundaries.end());
        std::vector<Run> result;
        for(size_t i=1;i<boundaries.size();++i) {
            auto attributes=attributesAtByteIndex(boundaries[i-1]);
            if(!result.empty() && result.back().attributes==attributes) result.back().length+=boundaries[i]-boundaries[i-1];
            else result.push_back({boundaries[i-1],boundaries[i]-boundaries[i-1],std::move(attributes)});
        }
        return result;
    }
    bool operator==(const NSAttributedString&) const = default;
private:
    void validateRange(size_t location,size_t length) const {
        if(location>_string.size() || length>_string.size()-location)
            throw std::out_of_range("Attributed text range");
        auto boundary=[&](size_t index){ return index==_string.size() || (static_cast<unsigned char>(_string[index])&0xc0)!=0x80; };
        if(!boundary(location)||!boundary(location+length))
            throw std::invalid_argument("Attributed text range splits UTF-8 sequence");
    }
    std::string _string;
    std::vector<Run> _runs;
};
}
