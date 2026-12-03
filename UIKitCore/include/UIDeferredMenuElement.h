#pragma once

#include <UIMenuElement.h>
#include <vector>

namespace NXKit {
namespace Internal { class MenuPresentation; }

class UIDeferredMenuElement final : public UIMenuElement,
                                    public std::enable_shared_from_this<UIDeferredMenuElement> {
public:
    using Elements = std::vector<std::shared_ptr<UIMenuElement>>;
    using Completion = std::function<void(Elements)>;
    using Provider = std::function<void(Completion)>;

    static std::shared_ptr<UIDeferredMenuElement> elementWithProvider(Provider provider);
    static std::shared_ptr<UIDeferredMenuElement> elementWithUncachedProvider(Provider provider);

private:
    friend class Internal::MenuPresentation;
    UIDeferredMenuElement(Provider provider, bool cached);
    void resolve(Completion completion);

    Provider _provider;
    bool _cached;
    std::optional<Elements> _result;
    std::vector<Completion> _waiting;
};

} // namespace NXKit
