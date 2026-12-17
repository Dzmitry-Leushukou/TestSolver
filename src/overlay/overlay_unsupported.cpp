#include "overlay/overlay.hpp"

// macOS and Linux have no overlay yet: answers go to the console only.
namespace ts {

std::unique_ptr<Overlay> createOverlay(const OverlaySettings&) {
    return nullptr;
}

}  // namespace ts
