#include "TextInputInternal.hpp"
#include <DispatchQueue.h>
#include <switch.h>
#include <array>
namespace NXKit::Internal {
bool showTextOverlay(UITextInput& input, bool multiline, TextCompletion finish) {
    const auto value = input.textInRange({{},input.endOfDocument()});
    const auto secure = input.isSecureTextEntry();
    const auto type = input.keyboardType();
    DispatchQueue::main()->async([value,secure,type,multiline,finish=std::move(finish)] {
        SwkbdConfig keyboard{};
        if (R_FAILED(swkbdCreate(&keyboard,0))) { finish(std::nullopt); return; }
        if (secure) swkbdConfigMakePresetPassword(&keyboard);
        else swkbdConfigMakePresetDefault(&keyboard);
        if (type==UIKeyboardType::numberPad || type==UIKeyboardType::asciiCapableNumberPad)
            swkbdConfigSetType(&keyboard,SwkbdType_NumPad);
        swkbdConfigSetReturnButtonFlag(&keyboard,multiline);
        swkbdConfigSetInitialText(&keyboard,value.c_str());
        std::array<char,4096> output{};
        const auto result = swkbdShow(&keyboard,output.data(),output.size());
        swkbdClose(&keyboard);
        if (R_SUCCEEDED(result)) finish(std::string(output.data()));
        else finish(std::nullopt);
    });
    return true;
}
}
