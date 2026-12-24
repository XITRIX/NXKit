#pragma once
#include <UIFeedbackGenerator.h>
#include "../../UIKitCore/lib/platforms/FeedbackBackend.hpp"
#include <vector>

namespace NXKit {
class FeedbackGeneratorTestHarness {
  using Log = std::vector<Internal::FeedbackRequest>;
  struct Recorder : Internal::FeedbackBackend {
    std::shared_ptr<Log> log = std::make_shared<Log>();
    void send(const Internal::FeedbackRequest& request) override { log->push_back(request); }
  };
public:
  static std::shared_ptr<Log> record(UIFeedbackGenerator& generator) {
    auto recorder = std::make_unique<Recorder>();
    auto log = recorder->log;
    generator._backend = std::move(recorder);
    return log;
  }
};
}
