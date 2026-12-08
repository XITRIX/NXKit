//
//  UIFocusEnvironment.cpp
//  SDLTest
//
//  Created by Даниил Виноградов on 02.04.2023.
//

#include <UIFocus.h>

namespace NXKit {

bool UIFocusEnvironment::shouldUpdateFocusIn(UIFocusUpdateContext context) {
    return true;
}

std::vector<std::shared_ptr<UIFocusEnvironment>> UIFocusEnvironment::preferredFocusEnvironments() {
    return {};
}

void UIFocusEnvironment::didUpdateFocusIn(UIFocusUpdateContext, UIFocusAnimationCoordinator*) {}

}
