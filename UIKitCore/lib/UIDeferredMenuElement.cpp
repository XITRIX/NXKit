#include <UIDeferredMenuElement.h>
#include <DispatchQueue.h>
#include <algorithm>
#include <atomic>
#include <stdexcept>

namespace NXKit {

UIDeferredMenuElement::UIDeferredMenuElement(Provider provider, bool cached)
    : _provider(std::move(provider)), _cached(cached) {
    if (!_provider) throw std::invalid_argument("A deferred menu element requires a provider");
}

std::shared_ptr<UIDeferredMenuElement> UIDeferredMenuElement::elementWithProvider(Provider provider) {
    return std::shared_ptr<UIDeferredMenuElement>(new UIDeferredMenuElement(std::move(provider), true));
}

std::shared_ptr<UIDeferredMenuElement> UIDeferredMenuElement::elementWithUncachedProvider(Provider provider) {
    return std::shared_ptr<UIDeferredMenuElement>(new UIDeferredMenuElement(std::move(provider), false));
}

void UIDeferredMenuElement::resolve(Completion completion) {
    if (_result) {
        completion(*_result);
        return;
    }

    if (_cached) {
        _waiting.push_back(std::move(completion));
        if (_waiting.size() > 1) return;
    }

    const auto delivered = std::make_shared<std::atomic_bool>();
    _provider([weak = weak_from_this(), delivered, completion = std::move(completion)](Elements elements) {
        if (delivered->exchange(true)) return;
        std::erase(elements, nullptr);
        DispatchQueue::main()->async([weak, completion, elements = std::move(elements)]() mutable {
            const auto self = weak.lock();
            if (!self) return;
            if (!self->_cached) {
                completion(std::move(elements));
                return;
            }
            self->_result = std::move(elements);
            const auto waiting = std::exchange(self->_waiting, {});
            for (const auto& callback : waiting) callback(*self->_result);
        });
    });
}

} // namespace NXKit
