#import <AppKit/AppKit.h>
#include "TextInputInternal.hpp"
#include <DispatchQueue.h>

namespace NXKit::Internal {
bool showTextOverlay(UITextInput& input, bool multiline, TextCompletion finish) {
    auto value = input.textInRange({{},input.endOfDocument()});
    const bool secure = input.isSecureTextEntry();
    DispatchQueue::main()->async([value,secure,multiline,finish=std::move(finish)] {
        NSAlert *alert = [NSAlert new];
        alert.messageText = @"Enter text";
        [alert addButtonWithTitle:@"OK"];
        [alert addButtonWithTitle:@"Cancel"];
        NSTextField *field = secure ? [NSSecureTextField new] : [NSTextField new];
        field.frame = NSMakeRect(0,0,320,multiline ? 96 : 26);
        field.usesSingleLineMode = !multiline;
        field.stringValue = [NSString stringWithUTF8String:value.c_str()];
        alert.accessoryView = field;
        alert.window.initialFirstResponder = field;
        if ([alert runModal] == NSAlertFirstButtonReturn) finish(std::string(field.stringValue.UTF8String));
        else finish(std::nullopt);
    });
    return true;
}
}
